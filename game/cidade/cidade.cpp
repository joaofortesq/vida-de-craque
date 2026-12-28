// Vida de Craque: a cidade dentro do motor do campo. GPL v3.
// O mapa sai da versao de navegador por ferramentas/cidade (ver LEIA-ME de la).

#include "cidade.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <SDL.h>
#ifdef __ANDROID__
#include <SDL_system.h>
#include <jni.h>
#endif

#include "main.hpp"
#include "base/gamecontext.hpp"
#include "base/log.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "managers/usereventmanager.hpp"
#include "scene/objectfactory.hpp"
#include "systems/graphics/rendering/interface_renderer3d.hpp"

ComandoCidade g_comandoCidade;

namespace {

const float PI_ = 3.14159265f;

float Angulo(float a) { while (a > PI_) a -= 2 * PI_; while (a < -PI_) a += 2 * PI_; return a; }
float Suave(float a, float b, float x) { x = std::min(1.0f, std::max(0.0f, (x - a) / (b - a))); return x * x * (3 - 2 * x); }

// Leitura do pacote binario
struct Leitor {
  std::vector<char> d; size_t p = 0;
  explicit Leitor(const char *arq) {
    SDL_RWops *f = SDL_RWFromFile(arq, "rb");
    if (!f) { Log(e_FatalError, "Cidade", "Leitor", std::string("nao abriu ") + arq); return; }
    d.resize((size_t)SDL_RWsize(f));
    size_t n = 0; while (n < d.size()) { size_t k = SDL_RWread(f, &d[n], 1, d.size() - n); if (!k) break; n += k; }
    SDL_RWclose(f);
    if (n != d.size()) Log(e_FatalError, "Cidade", "Leitor", std::string("arquivo cortado: ") + arq);
  }
  const char *Pega(size_t n) { if (p + n > d.size()) Log(e_FatalError, "Cidade", "Leitor", "pacote curto"); const char *r = &d[0] + p; p += n; return r; }
  int I() { int v; memcpy(&v, Pega(4), 4); return v; }
  template <class T> std::vector<T> V(size_t n) { std::vector<T> v(n); if (n) memcpy(&v[0], Pega(n * sizeof(T)), n * sizeof(T)); return v; }
};

boost::intrusive_ptr < Resource<Surface> > Textura(const std::string &n) {
  return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch("media/cidade/" + n, true, true);
}

void Etapa(const char *s) { Log(e_Notice, "Match", "Match", s); }  // a tela de carregamento acompanha por aqui

}

Cidade::Cidade() : pos(-84.0f, 31.0f, 0.0f), chao(0), rumo(-PI_ / 2), vel(0), fase(0), tParado(0), camGiro(-PI_ / 2), camSobe(0.16f), camDist(4.6f), semMao(9), ultimo(0), dtMedio(1 / 60.0f), tempo(0) {
  const char *onde = std::getenv("VDC_CIDADE_POS");  // so para teste: "x,y,rumo[,altura da camera,giro em volta]", em graus
  if (onde) { float x, y, r, s = 0.16f, g = 0; if (sscanf(onde, "%f,%f,%f,%f,%f", &x, &y, &r, &s, &g) >= 3) { pos = Vector3(x, y, 0); rumo = r * PI_ / 180; camGiro = Angulo(rumo + g * PI_ / 180); camSobe = s; } }

  scene3D = GetContext()->scene3D;
  raiz = boost::intrusive_ptr<Node>(new Node("cidade"));
  scene3D->AddNode(raiz);

  camera = boost::static_pointer_cast<Camera>(ObjectFactory::GetInstance().CreateObject("camera_cidade", e_ObjectType_Camera));
  scene3D->CreateSystemObjects(camera);
  camera->Init();
  camera->SetFOV(48);
  camera->SetCapping(0.35f, 420.0f);
  raiz->AddObject(camera);

  Vector3 s = Vector3(-0.52f, -0.62f, 0.95f).GetNormalized();
  sol = boost::static_pointer_cast<Light>(ObjectFactory::GetInstance().CreateObject("sol_cidade", e_ObjectType_Light));
  scene3D->CreateSystemObjects(sol);
  sol->SetType(e_LightType_Directional);
  sol->SetShadow(true);
  sol->SetRadius(1000000.0f);
  sol->SetColor(Vector3(1.30f, 1.14f, 0.96f) * 0.95f);
  sol->SetPosition(s * 10000.0f);
  raiz->AddObject(sol);

  g_cidade.sol = s;
  g_cidade.foco = pos;
  g_cidade.ligada = true;

  Etapa("Cidade: ruas e casas");
  CarregaMapa();
  Etapa("Cidade: seu atleta");
  CarregaPessoa();
  chao = Altura(pos.coords[0], pos.coords[1]);
  Etapa("Cidade pronta");
#ifdef __ANDROID__
  if (JNIEnv *env = (JNIEnv*)SDL_AndroidGetJNIEnv()) {
    if (jobject tela = (jobject)SDL_AndroidGetActivity()) {
      jclass cls = env->GetObjectClass(tela);
      jmethodID m = env->GetMethodID(cls, "setMatchMode", "(Z)V");
      if (m) env->CallVoidMethod(tela, m, JNI_TRUE);
      env->DeleteLocalRef(cls);
      env->DeleteLocalRef(tela);
    }
  }
#endif
}

Cidade::~Cidade() {
  g_cidade.ligada = false;
  scene3D->DeleteNode(raiz);
}

boost::intrusive_ptr<Geometry> Cidade::Cria(const std::string &nome, boost::intrusive_ptr < Resource<GeometryData> > dados) {
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
  scene3D->CreateSystemObjects(g);
  g->SetGeometryData(dados);
  raiz->AddObject(g);
  return g;
}

void Cidade::CarregaMapa() {
  Leitor f("media/cidade/cidade.bin");
  if (memcmp(f.Pega(4), "VDC4", 4) != 0) Log(e_FatalError, "Cidade", "CarregaMapa", "pacote de outra versao");
  int nm = f.I();
  std::vector<Material> mats(nm);
  boost::intrusive_ptr < Resource<Surface> > chaoTex = Textura("chao.png");
  for (int i = 0; i < nm; i++) {
    std::string n(f.Pega(16));
    Material &m = mats[i];
    m.shininess = 0.1f; m.specular_amount = 0.05f;
    if (n == "liso" || n[0] == 's') {
      m.diffuseTexture = Textura(n == "liso" ? "liso.png" : n + ".jpg");
      m.normalTexture = Textura(n == "liso" ? "lison.png" : "n" + n.substr(1) + ".jpg");
      m.illuminationTexture = chaoTex;
      m.self_illumination = Vector3(0, 1, 0);
    } else {
      m.diffuseTexture = Textura(n + ".png");
      m.self_illumination = Vector3(0, 2, 0);
    }
  }
  int ns = f.I(); solidos = f.V<float>(ns * 5);
  int np = f.I(), E = GetTriangleMeshElementCount();
  for (int p = 0; p < np; p++) {
    int nv = f.I(), ni = f.I(), nf = f.I(), sombra = f.I();
    std::vector<int> fx = f.V<int>(nf * 3);
    const unsigned char *v = (const unsigned char*)f.Pega((size_t)nv * 32);
    std::vector<unsigned int> id = f.V<unsigned int>(ni);
    boost::intrusive_ptr < Resource<GeometryData> > dados(new Resource<GeometryData>("cidade_" + int_to_str(p)));
    std::vector<int> novo(nv);
    for (int k = 0; k < nf; k++) {
      int m = fx[k * 3], ini = fx[k * 3 + 1], q = fx[k * 3 + 2];
      std::fill(novo.begin(), novo.end(), -1);
      std::vector<int> usa; std::vector<unsigned int> ids(q);
      for (int i = 0; i < q; i++) { int a = id[ini + i]; if (novo[a] < 0) { novo[a] = usa.size(); usa.push_back(a); } ids[i] = novo[a]; }
      int n = usa.size();
      float *o = new float[(size_t)n * 3 * E];
      memset(o, 0, sizeof(float) * n * 3 * E);
      for (int i = 0; i < n; i++) {
        const unsigned char *b = v + (size_t)usa[i] * 32;
        float x[5]; unsigned short c[3]; memcpy(x, b, 20); memcpy(c, b + 20, 6);
        const signed char *nn = (const signed char*)(b + 26);
        float *P = o + i * 3, *N = o + (n + i) * 3, *U = o + (2 * n + i) * 3, *C = o + (3 * n + i) * 3, *X = o + (4 * n + i) * 3;
        for (int j = 0; j < 3; j++) { P[j] = x[j]; N[j] = nn[j] / 127.0f; C[j] = c[j] / 65535.0f * 4.0f; X[j] = b[29 + j] / 255.0f; }
        U[0] = x[3]; U[1] = x[4];
      }
      Material mt = mats[m]; if (!sombra) mt.self_illumination.coords[2] = 1;  // predio ao longe nao escurece a rua
      dados->GetResource()->AddTriangleMesh(mt, o, n * 3 * E, ids);
    }
    Cria("cidade_" + int_to_str(p), dados);
  }
}

void Cidade::CarregaPessoa() {
  Leitor f("media/cidade/pessoa.bin");
  if (memcmp(f.Pega(4), "VDP4", 4) != 0) Log(e_FatalError, "Cidade", "CarregaPessoa", "pacote de outra versao");
  int nm = f.I(), E = GetTriangleMeshElementCount();
  boost::intrusive_ptr < Resource<GeometryData> > dados(new Resource<GeometryData>("pessoa_cidade"));
  const char *tex[2] = { "corpo.jpg", "cabeca.jpg" };
  for (int m = 0; m < nm; m++) {
    int nv = f.I(), ni = f.I();
    std::vector<float> v = f.V<float>(nv * 14);
    std::vector<unsigned int> id = f.V<unsigned int>(ni);
    float *o = new float[(size_t)nv * 3 * E];
    memset(o, 0, sizeof(float) * nv * 3 * E);
    for (int i = 0; i < nv; i++) {
      const float *b = &v[i * 14];
      for (int j = 0; j < 3; j++) { o[i * 3 + j] = b[j]; o[(nv + i) * 3 + j] = b[3 + j]; o[(5 * nv + i) * 3 + j] = b[8 + j]; o[(6 * nv + i) * 3 + j] = b[11 + j]; }
      o[(2 * nv + i) * 3] = b[6]; o[(2 * nv + i) * 3 + 1] = b[7];
    }
    Material mt; mt.diffuseTexture = Textura(tex[m]); mt.shininess = 0.12f; mt.specular_amount = 0.03f; mt.self_illumination = Vector3(-1, 0, 0);
    dados->GetResource()->AddTriangleMesh(mt, o, nv * 3 * E, id);
  }
  int no = f.I(); ossos.resize(no);
  std::vector<int> pai = f.V<int>(no); std::vector<float> loc = f.V<float>(no * 3);
  for (int i = 0; i < no; i++) { ossos[i].pai = pai[i]; ossos[i].loc = Vector3(loc[i * 3], loc[i * 3 + 1], loc[i * 3 + 2]); }
  for (int i = 0; i < no; i++) { std::vector<float> m = f.V<float>(16); for (int j = 0; j < 16; j++) ossos[i].inv.elements[j] = m[j]; }
  std::vector<float> e = f.V<float>(3); escala = Vector3(e[0], e[1], e[2]);
  int nc = f.I(); clipes.resize(nc);
  for (int c = 0; c < nc; c++) { clipes[c].n = f.I(); clipes[c].v = f.V<float>(clipes[c].n * (no * 4 + 3)); }
  pessoa = Cria("pessoa_cidade", dados);
}

// Mesma mistura da versao de navegador: as passadas andam juntas pela fase do ciclo
void Cidade::Anima(float dt, float v) {
  const int NO = ossos.size(), Q = NO * 4 + 3;
  std::vector<float> pose(Q, 0.0f);
  auto soma = [&](const Clipe &c, float fr, float w) {
    if (w < 0.004f) return;
    int i = (int)std::floor(fr); float t = fr - i; i = ((i % c.n) + c.n) % c.n; int j = (i + 1) % c.n;
    const float *a = &c.v[i * Q], *b = &c.v[j * Q];
    for (int k = 0; k < NO; k++) {
      const float *x = a + k * 4, *y = b + k * 4; float *o = &pose[k * 4], q[4];
      float s = x[0] * y[0] + x[1] * y[1] + x[2] * y[2] + x[3] * y[3] < 0 ? -t : t;
      for (int n = 0; n < 4; n++) q[n] = x[n] * (1 - t) + y[n] * s;
      float d = q[0] * o[0] + q[1] * o[1] + q[2] * o[2] + q[3] * o[3] < 0 ? -w : w;
      for (int n = 0; n < 4; n++) o[n] += q[n] * d;
    }
    for (int n = 0; n < 3; n++) pose[NO * 4 + n] += (a[NO * 4 + n] * (1 - t) + b[NO * 4 + n] * t) * w;
  };
  static const float passo[4] = { 1.22f, 1.85f, 2.10f, 3.53f }, marca[4] = { 1.02f, 2.42f, 2.95f, 5.90f };
  float ve = v / escala.coords[2], mov = Suave(0.06f, 0.55f, ve);
  tParado += dt;
  soma(clipes[0], tParado * 12, 1 - mov);
  if (mov > 0) {
    int i = 0; while (i < 2 && ve > marca[i + 1]) i++;
    float t = std::min(1.0f, std::max(0.0f, (ve - marca[i]) / (marca[i + 1] - marca[i])));
    float p = passo[i] + (passo[i + 1] - passo[i]) * t;
    fase += dt * std::max(ve, 0.35f) / p; fase -= std::floor(fase);
    soma(clipes[1 + i], fase * clipes[1 + i].n, (1 - t) * mov);
    soma(clipes[2 + i], fase * clipes[2 + i].n, t * mov);
  }
  std::vector<Quaternion> q(NO); std::vector<Vector3> p(NO); std::vector<Matrix4> m(NO);
  for (int i = 0; i < NO; i++) {
    Quaternion l(pose[i * 4], pose[i * 4 + 1], pose[i * 4 + 2], pose[i * 4 + 3]); l.Normalize();
    Vector3 d = i == 1 ? Vector3(pose[NO * 4], pose[NO * 4 + 1], pose[NO * 4 + 2]) : ossos[i].loc;
    int a = ossos[i].pai;
    q[i] = a < 0 ? l : q[a] * l;
    p[i] = a < 0 ? d : p[a] + q[a] * d;
    Matrix4 g; g.Construct(p[i], Vector3(1, 1, 1), q[i]);
    m[i] = g * ossos[i].inv;
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) m[i].elements[r * 4 + c] *= escala.coords[r];
  }
  pessoa->SetBoneMatrices(m);
}

bool Cidade::Livre(float x, float y, float r) const {
  for (size_t i = 0; i < solidos.size(); i += 5) { const float *s = &solidos[i]; if (x + r > s[0] && x - r < s[2] && y + r > s[1] && y - r < s[3]) return false; }
  return true;
}

void Cidade::Move(float dx, float dy) {
  int n = std::max(1, (int)std::ceil(std::max(std::fabs(dx), std::fabs(dy)) / 0.2f)); dx /= n; dy /= n;
  for (int i = 0; i < n; i++) {
    if (Livre(pos.coords[0] + dx, pos.coords[1], 0.32f)) pos.coords[0] += dx;
    if (Livre(pos.coords[0], pos.coords[1] + dy, 0.32f)) pos.coords[1] += dy;
  }
  pos.coords[0] = std::min(119.0f, std::max(-119.0f, pos.coords[0]));
  pos.coords[1] = std::min(91.0f, std::max(-91.0f, pos.coords[1]));
}

// A rua fica 21 cm abaixo da calcada
float Cidade::Altura(float x, float y) const {
  auto col = [](int c) { return c == 1 || c == 5 || c == 10 || c == 15; };
  auto lin = [](int r) { return r == 1 || r == 4 || r == 8 || r == 11; };
  auto rua = [&](int c, int r) { return (col(c) && r >= 1 && r <= 11) || (lin(r) && c >= 1 && c <= 15); };
  float z = -y; int c = (int)std::floor(x / 14 + 8.5f), r = (int)std::floor(z / 14 + 6.5f);
  if (!rua(c, r)) return 0;
  float ex = x - (c - 8) * 14.0f, ez = z - (r - 6) * 14.0f, dx = std::fabs(ex), dz = std::fabs(ez);
  bool na = (col(c) && dx < 6.2f && (rua(c, r + (ez > 0 ? 1 : -1)) || dz < 6.2f)) || (lin(r) && dz < 6.2f && (rua(c + (ex > 0 ? 1 : -1), r) || dx < 6.2f));
  return na ? -0.21f : 0;
}

float Cidade::LivraCamera(const Vector3 &de, const Vector3 &ate) const {
  float t = 1; const float fo = 0.35f;
  for (size_t i = 0; i < solidos.size(); i += 5) {
    const float *s = &solidos[i]; if (s[4] <= 0) continue;
    float lo[3] = { s[0] - fo, s[1] - fo, -1 }, hi[3] = { s[2] + fo, s[3] + fo, s[4] + 0.2f }, a = 0, b = 1;
    for (int k = 0; k < 3; k++) {
      float o = de.coords[k], d = ate.coords[k] - o;
      if (std::fabs(d) < 1e-6f) { if (o < lo[k] || o > hi[k]) { a = 2; break; } continue; }
      float p = (lo[k] - o) / d, q = (hi[k] - o) / d; if (p > q) std::swap(p, q);
      a = std::max(a, p); b = std::min(b, q);
    }
    if (a <= b && a < t) t = a;
  }
  return t;
}

std::string Cidade::GetLugar() const {
  static const struct { const char *n; float x, y, r; } L[] = {
    { "Sua casa", -84, 33.4f, 9 }, { "Padaria da Rosana", -28, 33.4f, 7 }, { "Loja Bola Cheia", -14, 33.4f, 7 }, { "Academia Ferro Velho", 0, 33.4f, 7 },
    { "Clínica do Bairro", 14, 33.4f, 7 }, { "Escola Estadual", 63, 33.6f, 12 }, { "Estádio Municipal", -7, -22.6f, 14 }, { "CT do Pinhal Alto", 46, 10.4f, 14 },
    { "Campo da Vila", -29, -38, 14 }, { "Barbearia do Zé", -14, 64.6f, 7 }, { "Fliper do Zeca", 0, 64.6f, 7 }, { "Praça Central", -70, -4, 24 } };
  for (auto &l : L) if ((pos - Vector3(l.x, l.y, pos.coords[2])).GetLength() < l.r) return l.n;
  return "Pinhal Alto";
}

// Passeio automatico, so para os testes: atravessa a rua, da a volta na praca correndo e volta
void Cidade::Robo(float &dx, float &dy, bool &corre) {
  static const float R[][2] = { { -84, 28 }, { -88, 22.5f }, { -89, 0 }, { -70, 9 }, { -52, 18 }, { -51, 28 }, { -30, 30 } };
  static size_t i = 0; if (i >= sizeof(R) / sizeof(R[0])) return;
  float x = R[i][0] - pos.coords[0], y = R[i][1] - pos.coords[1], d = std::sqrt(x * x + y * y);
  static float preso = 0; preso = vel < 0.3f ? preso + dtMedio : 0;
  if (d < 1.2f || preso > 4) { i++; preso = 0; return; }
  // em relacao a camera
  float a = std::atan2(y, x) - camGiro; dx = -std::sin(a); dy = -std::cos(a); corre = i >= 2;
}

void Cidade::Put() {
  unsigned long long agora = SDL_GetPerformanceCounter();
  float dt = ultimo ? (float)((agora - ultimo) / (double)SDL_GetPerformanceFrequency()) : 0;
  ultimo = agora;
  dt = std::min(dt, 0.1f);
  dtMedio += (dt - dtMedio) * 0.2f; dt = std::min(dt * 1.3f, dtMedio); tempo += dt;  // tira o tremido de um quadro para o outro

  UserEventManager &u = UserEventManager::GetInstance();
  float jx = u.GetJoystickAxis(0, 0), jy = u.GetJoystickAxis(0, 1); bool corre = u.GetJoyButtonState(0, 5);
  if (u.GetKeyboardState(SDLK_LEFT)) jx = -1; if (u.GetKeyboardState(SDLK_RIGHT)) jx = 1; if (u.GetKeyboardState(SDLK_UP)) jy = -1; if (u.GetKeyboardState(SDLK_DOWN)) jy = 1; if (u.GetKeyboardState(SDLK_LSHIFT)) corre = true;
  static const bool robo = std::getenv("VDC_ROBO") && std::string(std::getenv("VDC_ROBO")) == "1";
  if (robo && tempo > 2) Robo(jx, jy, corre);
  float forca = std::min(1.0f, std::sqrt(jx * jx + jy * jy)); if (forca < 0.12f) forca = 0;

  // camera: arrasto, analogico direito ou volta sozinha para tras do atleta
  float g = g_comandoCidade.giro.exchange(0), s = g_comandoCidade.sobe.exchange(0);
  g += g_comandoCidade.giroVel * 2.6f * dt; s += g_comandoCidade.sobeVel * 1.6f * dt;
  semMao = std::fabs(g) + std::fabs(s) > 0.0005f ? 0 : semMao + dt;
  camGiro = Angulo(camGiro - g); camSobe = std::min(0.95f, std::max(-0.12f, camSobe + s));

  // andar
  float alvo = forca > 0 ? (corre ? 5.6f : 1.4f + forca * 1.3f) : 0;
  vel += (alvo - vel) * (1 - std::exp(-dt * (alvo > vel ? 6.0f : 10.0f)));
  if (forca > 0) {
    float quer = Angulo(camGiro + std::atan2(-jx, -jy));
    float d = Angulo(quer - rumo); rumo = Angulo(rumo + d * (1 - std::exp(-dt * (corre ? 8.0f : 11.0f))));
    if (semMao > 1.1f) { float c = Angulo(rumo - camGiro); if (std::fabs(c) < 2.3f) camGiro = Angulo(camGiro + c * (1 - std::exp(-dt * (corre ? 1.5f : 1.0f)))); }
  }
  Vector3 antes = pos;
  if (vel > 0.02f) Move(std::cos(rumo) * vel * dt, std::sin(rumo) * vel * dt);
  float real = dt > 0 ? (pos - antes).Get2D().GetLength() / dt : 0;  // encostado na parede a passada para
  Anima(dt, std::min(vel, real + 0.4f) < 0.45f && real < 0.05f ? 0 : std::min(vel, real));
  chao += (Altura(pos.coords[0], pos.coords[1]) - chao) * (1 - std::exp(-dt * 12)); pos.coords[2] = chao;

  // O modelo olha para -y
  Quaternion rot; rot.SetAngleAxis(rumo + PI_ / 2, Vector3(0, 0, 1));
  pessoa->SetRotation(rot); pessoa->SetPosition(pos);

  Vector3 olhar = pos + Vector3(0, 0, 1.25f);
  Vector3 lado(std::sin(camGiro), -std::cos(camGiro), 0); olhar += lado * 0.28f;
  Vector3 tras(-std::cos(camGiro) * std::cos(camSobe), -std::sin(camGiro) * std::cos(camSobe), std::sin(camSobe));
  const float D = 4.7f; float livre = std::max(0.9f, D * LivraCamera(olhar, olhar + tras * D));
  camDist += (livre - camDist) * (1 - std::exp(-dt * (livre < camDist ? 18.0f : 3.0f)));
  Vector3 c = olhar + tras * camDist; c.coords[2] = std::max(c.coords[2], 0.25f);
  Quaternion a1, a2; a1.SetAngleAxis(camGiro - PI_ / 2, Vector3(0, 0, 1)); a2.SetAngleAxis(PI_ / 2 - camSobe, Vector3(1, 0, 0));
  camera->SetPosition(c); camera->SetRotation(a1 * a2);

  // Sombra em volta do atleta e um pouco a frente, presa a grade para nao tremer
  float passo = g_cidade.raioSombra * 2 / 1024 * 8;
  Vector3 fo = pos + Vector3(std::cos(camGiro), std::sin(camGiro), 0) * 20.0f;
  g_cidade.foco = Vector3(std::floor(fo.coords[0] / passo) * passo, std::floor(fo.coords[1] / passo) * passo, 0);
}
