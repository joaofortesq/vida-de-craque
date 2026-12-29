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

Cidade::Cidade() : sala(-1), alvo(0), alvoPessoa(-1), naBike(false), vel(0), camGiro(-PI_ / 2), camSobe(0.16f), camDist(4.6f), semMao(9), tempo(0), dtMedio(1 / 60.0f), ultimo(0) {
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
  g_cidade.ligada = true;

  Etapa("Cidade: ruas e casas");
  CarregaMapa();
  Etapa("Cidade: moradores");
  CarregaGente();
  CarregaLugares();

  eu = NovaPessoa("eu", 0);
  eu.pos = Vector3(-84.0f, 31.0f, 0.0f); eu.rumo = -PI_ / 2;
  const char *onde = std::getenv("VDC_CIDADE_POS");  // so para teste: "x,y,rumo[,altura da camera,giro em volta]", em graus
  if (onde) { float x, y, r, c = 0.16f, g = 0; if (sscanf(onde, "%f,%f,%f,%f,%f", &x, &y, &r, &c, &g) >= 3) { eu.pos = Vector3(x, y, 0); eu.rumo = r * PI_ / 180; camGiro = Angulo(eu.rumo + g * PI_ / 180); camSobe = c; } }
  for (size_t i = 0; i < salas.size(); i++) if (std::fabs(eu.pos.coords[0] - salas[i].x) < 15) sala = i;
  eu.pos.coords[2] = Altura(eu.pos.coords[0], eu.pos.coords[1]);
  g_cidade.foco = eu.pos;
  MostraLugar();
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

boost::intrusive_ptr<Geometry> Cidade::Cria(const std::string &nome, Dados dados) {
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
  scene3D->CreateSystemObjects(g);
  g->SetGeometryData(dados);
  raiz->AddObject(g);
  return g;
}

void Cidade::CarregaMapa() {
  Leitor f("media/cidade/cidade.bin");
  if (memcmp(f.Pega(4), "VDC5", 4) != 0) Log(e_FatalError, "Cidade", "CarregaMapa", "pacote de outra versao");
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
      m.diffuseTexture = Textura(n[0] == 'r' ? n.substr(1) + ".jpg" : n + ".png");
      m.self_illumination = Vector3(0, 2, 0);
    }
  }
  int ns = f.I(); solidos = f.V<float>(ns * 5);
  int np = f.I(), E = GetTriangleMeshElementCount();
  for (int p = 0; p < np; p++) {
    int nv = f.I(), ni = f.I(), nf = f.I(), tipo = f.I();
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
      Material mt = mats[m]; if (!tipo) mt.self_illumination.coords[2] = 1;  // predio ao longe nao escurece a rua
      dados->GetResource()->AddTriangleMesh(mt, o, n * 3 * E, ids);
    }
    boost::intrusive_ptr<Geometry> g = Cria("cidade_" + int_to_str(p), dados);
    if (tipo == 2) moveis.push_back(std::make_pair((int)((dados->GetResource()->GetAABB().minxyz.coords[0] - 370) / 60), g));
    else if (tipo == 30) bike.push_back(g);
    else if (tipo >= 10) { size_t c = tipo - 10; if (carros.size() <= c) carros.resize(c + 1); carros[c].malhas.push_back(g); }
    else rua.push_back(g);
  }
}

void Cidade::CarregaGente() {
  Leitor f("media/cidade/gente.bin");
  if (memcmp(f.Pega(4), "VDP5", 4) != 0) Log(e_FatalError, "Cidade", "CarregaGente", "pacote de outra versao");
  int no = f.I(), nc = f.I(), E = GetTriangleMeshElementCount();
  pai = f.V<int>(no);
  clipes.resize(nc);
  for (int c = 0; c < nc; c++) { clipes[c].n = f.I(); clipes[c].v = f.V<float>(clipes[c].n * (no * 4 + 3)); }
  int ng = f.I();
  for (int g = 0; g < ng; g++) {
    std::string nome(f.Pega(24));
    Corpo &c = corpos[nome];
    c.mulher = f.I() != 0;
    std::vector<float> x = f.V<float>(4 + no * 3);
    c.quadril = x[0]; c.escala = Vector3(x[1], x[2], x[3]);
    c.ossos.resize(no);
    for (int i = 0; i < no; i++) c.ossos[i].loc = Vector3(x[4 + i * 3], x[5 + i * 3], x[6 + i * 3]);
    for (int i = 0; i < no; i++) { std::vector<float> m = f.V<float>(16); for (int j = 0; j < 16; j++) c.ossos[i].inv.elements[j] = m[j]; }
    c.dados = Dados(new Resource<GeometryData>("gente_" + nome));
    int nm = f.I();
    for (int m = 0; m < nm; m++) {
      std::string tex(f.Pega(40));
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
      Material mt; mt.diffuseTexture = Textura(tex); mt.shininess = 0.12f; mt.specular_amount = 0.03f; mt.self_illumination = Vector3(-1, 0, 0);
      c.dados->GetResource()->AddTriangleMesh(mt, o, nv * 3 * E, id);
    }
  }
}

// altura 0 = a do proprio modelo (o seu atleta)
Cidade::Gente Cidade::NovaPessoa(const std::string &avatar, float altura) {
  static int n = 0;
  std::map<std::string, Corpo>::iterator c = corpos.find(avatar);
  if (c == corpos.end()) { Log(e_Warning, "Cidade", "NovaPessoa", "sem corpo para " + avatar); c = corpos.find("Male_Adult_06"); }
  Gente g;
  g.proxima = 0; g.corpo = &c->second; g.malha = Cria("gente_" + int_to_str(n++), c->second.dados);
  g.escala = altura > 0 ? altura / 100 : 1;
  g.rumo = g.rumoCasa = g.vel = g.v = g.falando = 0; g.fase = random(0, 1); g.relogio = random(0, 30);
  g.sentado = false; g.fixo = true; g.sentido = 1; for (int i = 0; i < 4; i++) g.rota[i] = 0;
  return g;
}

void Cidade::CarregaLugares() {
  Leitor f("media/cidade/lugares.txt");
  std::string t(f.d.begin(), f.d.end());
  std::vector<std::vector<float> > calcadas;
  for (size_t p = 0; p < t.size();) {
    size_t q = t.find('\n', p); if (q == std::string::npos) q = t.size();
    std::vector<std::string> c; std::string l = t.substr(p, q - p); p = q + 1;
    for (size_t a = 0;;) { size_t b = l.find('|', a); c.push_back(l.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) break; a = b + 1; }
    auto N = [&](size_t i) { return i < c.size() ? (float)atof(c[i].c_str()) : 0.0f; };
    if (c[0] == "sala" && c.size() >= 14) {
      Sala s; s.id = c[1]; s.nome = c[2]; s.x = N(3); s.y = N(4); s.w = N(5); s.d = N(6); s.ex = N(7); s.ey = N(8); s.sx = N(9); s.sy = N(10); s.lx = N(11); s.ly = N(12); s.lado = N(13);
      salas.push_back(s);
    } else if (c[0] == "pessoa" && c.size() > 12) {
      Gente g = NovaPessoa(c[4], N(6));
      g.nome = c[2]; g.papel = c[3]; g.sala = c[5]; g.pos = Vector3(N(7), N(8), 0); g.casa = g.pos; g.rumo = g.rumoCasa = N(9); g.sentado = N(10) > 0.5f; g.v = N(11);
      g.falas.assign(c.begin() + 12, c.end());
      gente.push_back(g);
    } else if (c[0] == "carro") {
      size_t k = 0; while (k < carros.size() && carros[k].vm > 0.1f) k++;
      if (k == carros.size()) continue;
      Carro &a = carros[k]; a.i = (int)N(1); a.vm = N(3); a.v = 0; a.preso = 0;
      for (int i = 0; i < 4; i++) { a.rota[i][0] = N(4 + i * 2); a.rota[i][1] = N(5 + i * 2); }
      const float *de = a.rota[a.i], *ate = a.rota[(a.i + 1) % 4];
      a.x = de[0] + (ate[0] - de[0]) * N(2); a.y = de[1] + (ate[1] - de[1]) * N(2); a.ang = std::atan2(ate[1] - de[1], ate[0] - de[0]);
    } else if (c[0] == "calcada") { std::vector<float> r; for (int i = 1; i < 5; i++) r.push_back(N(i)); calcadas.push_back(r); }
  }
  // Quem passa na rua
  static const char *quem[] = { "Female_Adult_12", "Male_Adult_13", "Female_Adult_08", "Male_Adult_17", "Business_Female_01", "Male_Adult_20", "Female_Adult_17", "Male_Adult_04", "Sports_Female_02", "Business_Male_06", "Male_Child_02", "Female_Adult_03" };
  for (int i = 0; i < 12 && !calcadas.empty(); i++) {
    bool crianca = strstr(quem[i], "Child") != 0, mulher = strstr(quem[i], "Female") != 0;
    Gente g = NovaPessoa(quem[i], crianca ? 150 : mulher ? random(158, 172) : random(168, 186));
    const std::vector<float> &r = calcadas[i % calcadas.size()];
    for (int k = 0; k < 4; k++) g.rota[k] = r[k];
    float t = random(0, 1), dx = r[2] - r[0], dy = r[3] - r[1], c = std::max(0.1f, std::sqrt(dx * dx + dy * dy)), lado = random(-0.5f, 0.5f);
    g.rota[0] -= dy / c * lado; g.rota[2] -= dy / c * lado; g.rota[1] += dx / c * lado; g.rota[3] += dx / c * lado;
    g.pos = Vector3(g.rota[0] + dx * t, g.rota[1] + dy * t, 0); g.v = random(1.1f, 1.6f); g.sentido = i % 3 ? 1 : -1; g.fixo = false;
    gente.push_back(g);
  }
}

// Mesma mistura da versao de navegador: as passadas andam juntas pela fase do ciclo
void Cidade::Anima(Gente &g, float dt, float v, bool pedala) {
  const int NO = pai.size(), Q = NO * 4 + 3;
  float pose[128 * 4 + 3]; std::fill(pose, pose + Q, 0.0f);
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
  const Corpo &corpo = *g.corpo; bool m_ = corpo.mulher;
  Vector3 esc = corpo.escala * g.escala;
  g.relogio += dt; g.falando = std::max(0.0f, g.falando - dt);
  if (pedala) { g.fase += dt * v * 0.16f; g.fase -= std::floor(g.fase); soma(clipes[BIKE], g.fase * clipes[BIKE].n, 1); }
  else if (g.sentado) soma(clipes[SENTADO], g.relogio * 12, 1);
  else {
    float ve = v / esc.coords[2], mov = Suave(0.06f, 0.55f, ve), fala = std::min(1.0f, g.falando * 2.5f);
    soma(clipes[m_ ? M_PARADO : PARADO], g.relogio * 12, (1 - mov) * (1 - fala));
    soma(clipes[m_ ? M_FALA : FALA], g.relogio * 12, (1 - mov) * fala);
    if (mov > 0) {
      int i = 0; while (i < 2 && ve > marca[i + 1]) i++;
      float t = std::min(1.0f, std::max(0.0f, (ve - marca[i]) / (marca[i + 1] - marca[i])));
      float p = passo[i] + (passo[i + 1] - passo[i]) * t;
      g.fase += dt * std::max(ve, 0.35f) / p; g.fase -= std::floor(g.fase);
      const Clipe &a = clipes[i == 0 && m_ ? M_ANDA : ANDA + i], &b = clipes[TROTA + i];
      soma(a, g.fase * a.n, (1 - t) * mov);
      soma(b, g.fase * b.n, t * mov);
    }
  }
  std::vector<Quaternion> q(NO); std::vector<Vector3> p(NO); std::vector<Matrix4> m(NO);
  for (int i = 0; i < NO; i++) {
    Quaternion l(pose[i * 4], pose[i * 4 + 1], pose[i * 4 + 2], pose[i * 4 + 3]); l.Normalize();
    Vector3 d = i == 1 ? Vector3(pose[NO * 4], pose[NO * 4 + 1], pose[NO * 4 + 2]) * corpo.quadril : corpo.ossos[i].loc;
    int a = pai[i];
    q[i] = a < 0 ? l : q[a] * l;
    p[i] = a < 0 ? d : p[a] + q[a] * d;
    Matrix4 k; k.Construct(p[i], Vector3(1, 1, 1), q[i]);
    m[i] = k * corpo.ossos[i].inv;
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) m[i].elements[r * 4 + c] *= esc.coords[r];
  }
  g.malha->SetBoneMatrices(m);
  Quaternion rot; rot.SetAngleAxis(g.rumo + PI_ / 2, Vector3(0, 0, 1));  // o modelo olha para -y
  if (g.sentado && !pedala) g.pos.coords[2] = 0.57f - pose[NO * 4 + 2] * corpo.quadril * esc.coords[2];  // quadril na altura do assento
  g.malha->SetRotation(rot); g.malha->SetPosition(g.pos);
}

bool Cidade::Livre(float x, float y, float r) const {
  for (size_t i = 0; i < solidos.size(); i += 5) { const float *s = &solidos[i]; if (x + r > s[0] && x - r < s[2] && y + r > s[1] && y - r < s[3]) return false; }
  return true;
}

void Cidade::Move(Vector3 &p, float dx, float dy) const {
  int n = std::max(1, (int)std::ceil(std::max(std::fabs(dx), std::fabs(dy)) / 0.2f)); dx /= n; dy /= n;
  for (int i = 0; i < n; i++) {
    if (Livre(p.coords[0] + dx, p.coords[1], 0.32f)) p.coords[0] += dx;
    if (Livre(p.coords[0], p.coords[1] + dy, 0.32f)) p.coords[1] += dy;
  }
  if (p.coords[0] < 200) {
    p.coords[0] = std::min(119.0f, std::max(-119.0f, p.coords[0]));
    p.coords[1] = std::min(91.0f, std::max(-91.0f, p.coords[1]));
  }
}

// A rua fica 21 cm abaixo da calcada
float Cidade::Altura(float x, float y) const {
  if (x > 200) return 0;
  auto col = [](int c) { return c == 1 || c == 5 || c == 10 || c == 15; };
  auto lin = [](int r) { return r == 1 || r == 4 || r == 8 || r == 11; };
  auto rua = [&](int c, int r) { return (col(c) && r >= 1 && r <= 11) || (lin(r) && c >= 1 && c <= 15); };
  float z = -y; int c = (int)std::floor(x / 14 + 8.5f), r = (int)std::floor(z / 14 + 6.5f);
  if (!rua(c, r)) return 0;
  float ex = x - (c - 8) * 14.0f, ez = z - (r - 6) * 14.0f, dx = std::fabs(ex), dz = std::fabs(ez);
  bool na = (col(c) && dx < 6.2f && (rua(c, r + (ez > 0 ? 1 : -1)) || dz < 6.2f)) || (lin(r) && dz < 6.2f && (rua(c + (ex > 0 ? 1 : -1), r) || dx < 6.2f));
  return na ? -0.21f : 0;
}

float Cidade::LivraCamera(const Vector3 &de, const Vector3 &ate, float fo) const {
  float t = 1;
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

// So existe no desenho o lugar onde voce esta: a rua ou uma sala
void Cidade::MostraLugar() {
  bool fora = sala < 0;
  auto liga = [](boost::intrusive_ptr<Geometry> &g, bool sim) { if (sim) g->Enable(); else g->Disable(); };
  for (auto &g : rua) liga(g, fora);
  for (auto &c : carros) for (auto &g : c.malhas) liga(g, fora);
  for (auto &g : bike) liga(g, fora && naBike);
  int k = fora ? -1 : (int)((salas[sala].x - 370) / 60);
  for (auto &m : moveis) liga(m.second, m.first == k);
  for (auto &g : gente) liga(g.malha, false);
  if (fora) sol->Enable(); else sol->Disable();
  for (int i = 0; i < 4; i++) g_cidade.sala[i] = fora ? 0 : i == 0 ? salas[sala].x : i == 1 ? salas[sala].y : i == 2 ? salas[sala].w / 2 : salas[sala].d / 2;
}

void Cidade::AndaCarros(float dt) {
  for (size_t n = 0; n < carros.size(); n++) {
    Carro &c = carros[n]; if (c.vm < 0.1f) continue;
    const float *b = c.rota[(c.i + 1) % 4];
    float dx = b[0] - c.x, dy = b[1] - c.y, d = std::sqrt(dx * dx + dy * dy);
    if (d < 1.2f) { c.i = (c.i + 1) % 4; continue; }
    dx /= d; dy /= d;
    bool freia = false;
    auto ve = [&](float x, float y, float r) { float u = x - c.x, v = y - c.y, f = u * dx + v * dy, l = std::fabs(u * dy - v * dx); if (f > 0 && f < 7.5f && l < r) freia = true; };
    ve(eu.pos.coords[0], eu.pos.coords[1], 1.9f); bool voce = freia;
    for (size_t k = 0; k < carros.size(); k++) if (k != n) ve(carros[k].x, carros[k].y, 1.7f);
    if (!voce && c.preso > 5) { freia = false; if (c.preso > 8) c.preso = 0; }  // dois carros se esperando: um deles vai
    c.preso = freia && c.v < 0.3f ? c.preso + dt : c.preso > 5 ? c.preso + dt : 0;
    c.v += ((freia ? 0 : c.vm * (d < 9 ? 0.55f : 1)) - c.v) * std::min(1.0f, dt * (freia ? 5.0f : 1.4f));
    c.x += dx * c.v * dt; c.y += dy * c.v * dt;
    c.ang = Angulo(c.ang + Angulo(std::atan2(dy, dx) - c.ang) * std::min(1.0f, dt * 4));
    Quaternion r; r.SetAngleAxis(c.ang + PI_ / 2, Vector3(0, 0, 1));
    for (auto &g : c.malhas) { g->SetRotation(r); g->SetPosition(Vector3(c.x, c.y, -0.2f)); }
    // ninguem atravessa lataria
    float u = eu.pos.coords[0] - c.x, v = eu.pos.coords[1] - c.y, f = u * std::cos(c.ang) + v * std::sin(c.ang), l = -u * std::sin(c.ang) + v * std::cos(c.ang);
    if (std::fabs(f) < 2.5f && std::fabs(l) < 1.25f) { float k = (l < 0 ? -1 : 1) * (1.25f - std::fabs(l)); Move(eu.pos, -std::sin(c.ang) * k, std::cos(c.ang) * k); }
  }
}

void Cidade::AndaGente(float dt) {
  int np = 0;
  for (int i = 0; i < 18; i++) g_cidade.pes[i] = 0;
  auto pe = [&](const Gente &g) { if (np < 6) { g_cidade.pes[np * 3] = g.pos.coords[0]; g_cidade.pes[np * 3 + 1] = g.pos.coords[1]; g_cidade.pes[np * 3 + 2] = 1; np++; } };
  if (sala >= 0) pe(eu);
  Vector3 olho = camera->GetPosition(), frente(std::cos(camGiro), std::sin(camGiro), 0);
  for (auto &g : gente) {
    bool aqui = g.fixo ? sala >= 0 && g.sala == salas[sala].id : sala < 0;
    if (!aqui) { g.malha->Disable(); continue; }
    float vx = eu.pos.coords[0] - g.pos.coords[0], vy = eu.pos.coords[1] - g.pos.coords[1], longe = std::sqrt(vx * vx + vy * vy), v = 0, quer = g.rumoCasa;
    if (!g.fixo) {
      float dx = g.rota[2] - g.rota[0], dy = g.rota[3] - g.rota[1], c = std::max(0.1f, std::sqrt(dx * dx + dy * dy)), ux = dx / c * g.sentido, uy = dy / c * g.sentido;
      if (longe > 1.4f) { v = g.v; g.pos.coords[0] += ux * v * dt; g.pos.coords[1] += uy * v * dt; quer = std::atan2(uy, ux); } else quer = std::atan2(vy, vx);
      float t = ((g.pos.coords[0] - g.rota[0]) * dx + (g.pos.coords[1] - g.rota[1]) * dy) / (c * c);
      if (t > 1) g.sentido = -1; if (t < 0) g.sentido = 1;
      g.pos.coords[2] = Altura(g.pos.coords[0], g.pos.coords[1]);
    } else if (g.falando > 0 && !g.sentado && g.v == 0) quer = std::atan2(vy, vx);
    if (!g.sentado) g.rumo = Angulo(g.rumo + Angulo(quer - g.rumo) * std::min(1.0f, dt * 6));
    bool ve = longe < 60 && (longe < 6 || (g.pos - olho).GetDotProduct(frente) > 0);
    if (!ve) { g.malha->Disable(); continue; }
    g.malha->Enable();
    Anima(g, dt, g.fixo ? g.v : v, false);
    if (sala >= 0) pe(g);
  }
}

int Cidade::Perto(int &pessoa) const {
  pessoa = -1;
  if (naBike) return 0;
  float x = eu.pos.coords[0], y = eu.pos.coords[1];
  auto dist = [&](float a, float b) { return std::sqrt((x - a) * (x - a) + (y - b) * (y - b)); };
  if (sala < 0) { for (size_t i = 0; i < salas.size(); i++) if (dist(salas[i].lx, salas[i].ly) < 2.5f) { pessoa = i; return 1; } return 0; }
  float melhor = 2.1f;
  for (size_t i = 0; i < gente.size(); i++) if (gente[i].fixo && gente[i].sala == salas[sala].id && !gente[i].falas.empty()) { float d = dist(gente[i].pos.coords[0], gente[i].pos.coords[1]); if (d < melhor) { melhor = d; pessoa = i; } }
  if (dist(salas[sala].sx, salas[sala].sy) < 1.25f && melhor > 1.2f) { pessoa = -1; return 2; }
  return pessoa >= 0 ? 3 : 0;
}

std::string Cidade::GetAcao() {
  boost::mutex::scoped_lock l(trava);
  if (alvo == 1) return "entra|" + salas[alvoPessoa].nome;
  if (alvo == 2) return "sai|Sair";
  if (alvo == 3) return "fala|" + gente[alvoPessoa].nome;
  return "";
}

std::string Cidade::Agir() {
  boost::mutex::scoped_lock l(trava);
  int p, a = Perto(p);
  if (a == 1) {
    sala = p; eu.pos = Vector3(salas[p].ex, salas[p].ey, 0); eu.rumo = camGiro = PI_ / 2; camSobe = 0.12f;
  } else if (a == 2) {
    const Sala &s = salas[sala]; sala = -1;
    eu.pos = Vector3(s.lx, s.ly - 0.8f * s.lado, 0); eu.rumo = camGiro = s.lado > 0 ? -PI_ / 2 : PI_ / 2; camSobe = 0.16f;
    eu.pos.coords[2] = Altura(eu.pos.coords[0], eu.pos.coords[1]);
  } else if (a == 3) {
    Gente &g = gente[p];
    std::string f = g.falas[g.proxima++ % g.falas.size()];
    g.falando = 1.2f + f.size() * 0.045f;
    eu.rumo = std::atan2(g.pos.coords[1] - eu.pos.coords[1], g.pos.coords[0] - eu.pos.coords[0]);
    return g.nome + "|" + g.papel + "|" + f;
  } else return "";
  vel = 0; camDist = 1.5f; semMao = 9; alvo = 0;
  MostraLugar();
  return "";
}

void Cidade::Bicicleta() {
  boost::mutex::scoped_lock l(trava);
  if (sala >= 0) return;
  naBike = !naBike; eu.fase = 0;
  for (auto &g : bike) { if (naBike) g->Enable(); else g->Disable(); }
}

std::string Cidade::GetLugar() {
  boost::mutex::scoped_lock l(trava);
  if (sala >= 0) return salas[sala].nome;
  static const struct { const char *n; float x, y, r; } L[] = {
    { "Sua casa", -84, 33.4f, 9 }, { "Padaria da Rosana", -28, 33.4f, 7 }, { "Loja Bola Cheia", -14, 33.4f, 7 }, { "Academia Ferro Velho", 0, 33.4f, 7 },
    { "Clínica do Bairro", 14, 33.4f, 7 }, { "Escola Estadual", 63, 33.6f, 12 }, { "Estádio Municipal", -7, -22.6f, 14 }, { "Vestiário do Pinhal", 58, 11.6f, 6 }, { "CT do Pinhal Alto", 46, 10.4f, 14 },
    { "Campo da Vila", -29, -38, 14 }, { "Barbearia do Zé", -14, 64.6f, 7 }, { "Fliper do Zeca", 0, 64.6f, 7 }, { "Praça Central", -70, -4, 24 } };
  for (auto &k : L) if ((eu.pos - Vector3(k.x, k.y, eu.pos.coords[2])).GetLength() < k.r) return k.n;
  return "Pinhal Alto";
}

// Passeio automatico, so para os testes. Fora: atravessa a rua e da a volta na praca; dentro: vai ate a primeira pessoa
void Cidade::Robo(float &dx, float &dy, bool &corre) {
  static const float R[][2] = { { -84, 28 }, { -88, 22.5f }, { -89, 0 }, { -70, 9 }, { -52, 18 }, { -51, 28 }, { -30, 30 }, { -28, 33 } };
  static size_t i = 0; static float preso = 0;
  float ax, ay;
  if (sala >= 0) {
    const Gente *a = 0; for (auto &g : gente) if (g.fixo && g.sala == salas[sala].id && !a) a = &g;
    if (!a) return; ax = a->pos.coords[0]; ay = a->pos.coords[1];
    if (std::fabs(ax - eu.pos.coords[0]) + std::fabs(ay - eu.pos.coords[1]) < 1.8f) return;
  } else { if (i >= sizeof(R) / sizeof(R[0])) return; ax = R[i][0]; ay = R[i][1]; }
  float x = ax - eu.pos.coords[0], y = ay - eu.pos.coords[1], d = std::sqrt(x * x + y * y);
  preso = vel < 0.3f ? preso + dtMedio : 0;
  if (sala < 0 && (d < 1.2f || preso > 4)) { i++; preso = 0; return; }
  float a = std::atan2(y, x) - camGiro; dx = -std::sin(a); dy = -std::cos(a); corre = i >= 2;  // em relacao a camera
}

void Cidade::Put() {
  boost::mutex::scoped_lock l(trava);
  unsigned long long agora = SDL_GetPerformanceCounter();
  float dt = ultimo ? (float)((agora - ultimo) / (double)SDL_GetPerformanceFrequency()) : 0;
  ultimo = agora;
  dt = std::min(dt, 0.1f);
  dtMedio += (dt - dtMedio) * 0.2f; dt = std::min(dt * 1.3f, dtMedio); tempo += dt;  // tira o tremido de um quadro para o outro

  UserEventManager &u = UserEventManager::GetInstance();
  float jx = u.GetJoystickAxis(0, 0), jy = u.GetJoystickAxis(0, 1); bool corre = u.GetJoyButtonState(0, 5);
  if (u.GetKeyboardState(SDLK_LEFT)) jx = -1; if (u.GetKeyboardState(SDLK_RIGHT)) jx = 1; if (u.GetKeyboardState(SDLK_UP)) jy = -1; if (u.GetKeyboardState(SDLK_DOWN)) jy = 1; if (u.GetKeyboardState(SDLK_LSHIFT)) corre = true;
  static const int modo = std::getenv("VDC_ROBO") ? atoi(std::getenv("VDC_ROBO")) : 0;  // 1 a pe, 2 de bicicleta
  const bool robo = modo > 0;
  if (modo == 2 && tempo > 1 && tempo < 1.5f && !naBike && sala < 0) { naBike = true; for (auto &b : bike) b->Enable(); }
  if (robo && tempo > 2) Robo(jx, jy, corre);
  float forca = std::min(1.0f, std::sqrt(jx * jx + jy * jy)); if (forca < 0.12f) forca = 0;
  bool dentro = sala >= 0;

  // camera: arrasto, analogico direito ou volta sozinha para tras do atleta
  float g = g_comandoCidade.giro.exchange(0), s = g_comandoCidade.sobe.exchange(0);
  g += g_comandoCidade.giroVel * 2.6f * dt; s += g_comandoCidade.sobeVel * 1.6f * dt;
  semMao = std::fabs(g) + std::fabs(s) > 0.0005f ? 0 : semMao + dt;
  camGiro = Angulo(camGiro - g); camSobe = std::min(0.95f, std::max(-0.12f, camSobe + s));

  // andar ou pedalar
  float alvoV = forca <= 0 ? 0 : naBike ? (corre ? 10.0f : 4.5f + forca * 3.0f) : dentro ? (corre ? 3.6f : 1.2f + forca * 1.1f) : corre ? 5.6f : 1.4f + forca * 1.3f;
  vel += (alvoV - vel) * (1 - std::exp(-dt * (naBike ? (alvoV > vel ? 1.8f : 2.4f) : alvoV > vel ? 6.0f : 10.0f)));
  if (forca > 0) {
    float quer = Angulo(camGiro + std::atan2(-jx, -jy)), d = Angulo(quer - eu.rumo);
    float lim = naBike ? dt * (3.2f - std::min(1.6f, vel * 0.16f)) : 99;  // a bicicleta faz curva, nao gira no lugar
    d *= 1 - std::exp(-dt * (corre && !naBike ? 8.0f : 11.0f)); eu.rumo = Angulo(eu.rumo + std::max(-lim, std::min(lim, d)));
    if (semMao > 1.1f) { float c = Angulo(eu.rumo - camGiro); if (std::fabs(c) < 2.3f) camGiro = Angulo(camGiro + c * (1 - std::exp(-dt * (naBike ? 2.4f : corre ? 1.5f : 1.0f)))); }
  }
  Vector3 antes = eu.pos;
  if (vel > 0.02f) Move(eu.pos, std::cos(eu.rumo) * vel * dt, std::sin(eu.rumo) * vel * dt);
  float real = dt > 0 ? (eu.pos - antes).Get2D().GetLength() / dt : 0;  // encostado na parede a passada para
  if (naBike && real < vel * 0.4f) vel = real;
  if (!dentro) AndaCarros(dt);
  float chao = Altura(eu.pos.coords[0], eu.pos.coords[1]);
  eu.pos.coords[2] += (chao - eu.pos.coords[2]) * (1 - std::exp(-dt * 12));
  Anima(eu, dt, real < 0.05f ? 0 : std::min(vel, real), naBike);
  if (naBike) for (auto &b : bike) { Quaternion r; r.SetAngleAxis(eu.rumo + PI_ / 2, Vector3(0, 0, 1)); b->SetRotation(r); b->SetPosition(eu.pos); }
  AndaGente(dt);
  alvo = Perto(alvoPessoa);

  Vector3 olhar = eu.pos + Vector3(0, 0, dentro ? 1.35f : 1.25f);
  Vector3 lado(std::sin(camGiro), -std::cos(camGiro), 0); olhar += lado * 0.28f;
  Vector3 tras(-std::cos(camGiro) * std::cos(camSobe), -std::sin(camGiro) * std::cos(camSobe), std::sin(camSobe));
  const float D = dentro ? 3.1f : naBike ? 5.6f : 4.7f;
  Vector3 longe = olhar + tras * D;
  float livre = LivraCamera(olhar, longe, dentro ? 0.18f : 0.35f);
  if (dentro) { // fica dentro das quatro paredes e abaixo do forro
    const Sala &q = salas[sala]; float mx = q.w / 2 - 0.25f, my = q.d / 2 - 0.25f;
    float lo[3] = { q.x - mx, q.y - my, 0.2f }, hi[3] = { q.x + mx, q.y + my, 2.7f };
    for (int k = 0; k < 3; k++) { float v = tras.coords[k] * D; if (v > 0.001f) livre = std::min(livre, (hi[k] - olhar.coords[k]) / v); if (v < -0.001f) livre = std::min(livre, (lo[k] - olhar.coords[k]) / v); }
  }
  livre = std::max(dentro ? 0.6f : 0.9f, D * livre);
  camDist += (livre - camDist) * (1 - std::exp(-dt * (livre < camDist ? 18.0f : 3.0f)));
  Vector3 c = olhar + tras * camDist; c.coords[2] = std::max(c.coords[2], 0.25f);
  Quaternion a1, a2; a1.SetAngleAxis(camGiro - PI_ / 2, Vector3(0, 0, 1)); a2.SetAngleAxis(PI_ / 2 - camSobe, Vector3(1, 0, 0));
  camera->SetPosition(c); camera->SetRotation(a1 * a2);

  // Sombra em volta do atleta e um pouco a frente, presa a grade para nao tremer
  float passo = g_cidade.raioSombra * 2 / 1024 * 8;
  Vector3 fo = eu.pos + Vector3(std::cos(camGiro), std::sin(camGiro), 0) * 20.0f;
  g_cidade.foco = Vector3(std::floor(fo.coords[0] / passo) * passo, std::floor(fo.coords[1] / passo) * passo, 0);
}
