// Vida de Craque: a cidade dentro do motor do campo. GPL v3.
// O mapa sai da versao de navegador por ferramentas/cidade (ver LEIA-ME de la).

#include "cidade.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <sstream>
#include <SDL.h>
#ifdef __ANDROID__
#include <SDL_system.h>
#include <jni.h>
#endif

#include "main.hpp"
#include "../onthepitch/player/humanoid/atleta.hpp"
#include "base/gamecontext.hpp"
#include "base/log.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "managers/usereventmanager.hpp"
#include "scene/objectfactory.hpp"
#include "systems/graphics/rendering/interface_renderer3d.hpp"
#include "systems/graphics/graphics_system.hpp"

ComandoCidade g_comandoCidade;

namespace {

const float PI_ = 3.14159265f;

float Angulo(float a) { while (a > PI_) a -= 2 * PI_; while (a < -PI_) a += 2 * PI_; return a; }
void Esconde(boost::intrusive_ptr<Geometry> &a, boost::intrusive_ptr<Geometry> &b) { a->Disable(); if (b) b->Disable(); }
float Suave(float a, float b, float x) { x = std::min(1.0f, std::max(0.0f, (x - a) / (b - a))); return x * x * (3 - 2 * x); }

}

// Leitura do pacote binario
struct Cidade::Leitor {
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

namespace {

boost::intrusive_ptr < Resource<Surface> > Textura(const std::string &n) {
  return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(n[0] == '/' || n.compare(0, 3, "eu/") == 0 ? n : "media/cidade/" + n, true, true);
}

// Materiais comprimidos moram em media/cidade/mat; o proprio motor cai para a reserva se um deles faltar (graphics_geometry.cpp)
boost::intrusive_ptr < Resource<Surface> > Material3(const std::string &n) {
  if (g_cidade.antiga) return boost::intrusive_ptr < Resource<Surface> >();
  return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch("media/cidade/mat/" + n + ".etc", false, true);
}
bool Inteiro(const char *arq) {  // o pacote novo termina com "FIMC": cortado ou ausente, segue o antigo
  SDL_RWops *f = SDL_RWFromFile(arq, "rb"); if (!f) return false;
  char c[4] = { 0 }; bool ok = SDL_RWseek(f, -4, RW_SEEK_END) >= 0 && SDL_RWread(f, c, 1, 4) == 4 && memcmp(c, "FIMC", 4) == 0; SDL_RWclose(f); return ok;
}

void Etapa(const char *s) { Log(e_Notice, "Match", "Match", s); }  // a tela de carregamento acompanha por aqui

}

Cidade::Cidade() : ultEstado("0|0|0|0|0|casa|0|0|0"), aspecto(0), sala(-1), meuCorpo(0), foco(-1), cena(0), carga(-1), cargaLado(0), naGarupa(false), bolaT(0), bolaDura(0.7f), bolaAlta(0.5f), bolaZ(0), bolaV(0), embaixa(false), pertoOk(false), volta(0), preso(false), naBike(false), rosto(false), pose(false), comBike(true), poseZ(0), poseGiro(0), lento(1), minuto(600), chegou(0), passoRota(0), camSolta(false), vel(0), camGiro(-PI_ / 2), camSobe(0.16f), camDist(4.6f), semMao(9), tempo(0), dtMedio(1 / 60.0f), ultimo(0) {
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
  Hora(600);
  MostraLugar();
  if (const char *arq = std::getenv("VDC_ORDENS")) { Leitor f(arq); std::string t(f.d.begin(), f.d.end()); for (size_t p = 0; p < t.size();) { size_t q = t.find('\n', p); if (q == std::string::npos) q = t.size(); if (q > p) ordens.push_back(t.substr(p, q - p)); p = q + 1; } }  // so para teste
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
  delete meuCorpo;
}

boost::intrusive_ptr<Geometry> Cidade::Cria(const std::string &nome, Dados dados) {
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
  scene3D->CreateSystemObjects(g);
  g->SetGeometryData(dados);
  raiz->AddObject(g);
  return g;
}

void Cidade::CarregaMapa() {
  const char *novo = "media/cidade/cidade_tex.bin";
  if (!g_cidade.antiga && !Inteiro(novo)) { Log(e_Warning, "Cidade", "CarregaMapa", "sem o pacote de materiais; segue a cidade antiga"); g_cidade.antiga = true; }
  const bool rica = !g_cidade.antiga;
  Leitor f(rica ? novo : "media/cidade/cidade.bin");
  if (memcmp(f.Pega(4), "VDC5", 4) != 0) Log(e_FatalError, "Cidade", "CarregaMapa", "pacote de outra versao");
  int nm = f.I();
  std::vector<Material> mats(nm);
  boost::intrusive_ptr < Resource<Surface> > chaoTex = Textura(rica ? "mat/chao.png" : "chao.png");
  for (int i = 0; i < nm; i++) {
    std::string n(f.Pega(16));
    Material &m = mats[i];
    m.shininess = 0.1f; m.specular_amount = 0.05f;
    if (rica && n != "s24" && (n[0] == 'm' || n[0] == 's' || n == "detalhe")) {
      m.diffuseTexture = Material3(n);
      m.normalTexture = Material3(n[0] == 's' ? "n" + n.substr(1) : n + "_n");
      m.illuminationTexture = chaoTex;
      m.self_illumination = Vector3(0, 1, 0);
    } else if (n == "liso" || n[0] == 's') {
      m.diffuseTexture = Textura(n == "liso" ? "liso.png" : n + ".jpg");
      m.normalTexture = Textura(n == "liso" ? "lison.png" : "n" + n.substr(1) + ".jpg");
      m.illuminationTexture = chaoTex;
      m.self_illumination = Vector3(0, 1, 0);
    } else {
      m.diffuseTexture = rica && n[0] == 'r' ? Material3(n.substr(1)) : Textura(n[0] == 'r' ? n.substr(1) + ".jpg" : n + ".png");
      m.self_illumination = Vector3(0, 2, 0);
    }
  }
  int ns = f.I(); solidos = f.V<float>(ns * 5);
  if (SDL_RWops *q = SDL_RWFromFile("media/cidade/moveis_rua.txt", "rb")) {  // bancos, postes, canteiros e mesas da rua: uma caixa por linha (ferramentas/cidade/colisoes.py)
    SDL_RWclose(q); Leitor t("media/cidade/moveis_rua.txt"); std::istringstream l(std::string(t.d.begin(), t.d.end())); float c[4];
    while (l >> c[0] >> c[1] >> c[2] >> c[3]) { solidos.insert(solidos.end(), c, c + 4); solidos.push_back(0); }
  }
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
    else if (tipo >= 40) { std::vector< boost::intrusive_ptr<Geometry> > &c = cargas[tipo]; c.push_back(g); c.push_back(Cria("cidade_" + int_to_str(p) + "b", dados)); for (auto &x : c) x->Disable(); }
    else if (tipo >= 10) { size_t c = tipo - 10; if (carros.size() <= c) carros.resize(c + 1); carros[c].malhas.push_back(g); }
    else rua.push_back(g);
  }
}

void Cidade::CarregaGente() {
  Leitor f("media/cidade/gente.bin");
  if (memcmp(f.Pega(4), "VDP6", 4) != 0) Log(e_FatalError, "Cidade", "CarregaGente", "pacote de outra versao");
  int no = f.I(), nc = f.I();
  pai = f.V<int>(no);
  clipes.resize(nc);
  for (int c = 0; c < nc; c++) { clipes[c].n = f.I(); clipes[c].v = f.V<float>(clipes[c].n * (no * 4 + 3)); }
  int ng = f.I();
  std::vector<std::string> ordem;
  for (int g = 0; g < ng; g++) {
    std::string nome(f.Pega(24)); ordem.push_back(nome);
    LeCorpo(f, corpos[nome], nome);
  }
  CarregaSimples(ordem);
}

// Moradores longe da camera: os mesmos vertices e texturas, com um terco dos triangulos. Sem o arquivo, segue a malha inteira
void Cidade::CarregaSimples(const std::vector<std::string> &ordem) {
  SDL_RWops *q = SDL_RWFromFile("media/cidade/gente_longe.bin", "rb"); if (!q) return; SDL_RWclose(q);
  Leitor f("media/cidade/gente_longe.bin"); if (memcmp(f.Pega(4), "VDL1", 4) != 0) return;
  const int E = GetTriangleMeshElementCount();
  for (const std::string &nome : ordem) {
    Corpo &c = corpos[nome]; Dados d(new Resource<GeometryData>("simples_" + nome));
    std::vector<MaterializedTriangleMesh> &ms = c.dados->GetResource()->GetTriangleMeshesRef();
    for (MaterializedTriangleMesh &m : ms) {
      std::vector<unsigned int> id = f.V<unsigned int>(f.I()); const int nv = m.verticesDataSize / (3 * E); std::vector<int> novo(nv, -1), usa;
      for (unsigned int &i : id) { if (i >= (unsigned int)nv) { Log(e_Warning, "Cidade", "CarregaSimples", "indice fora de " + nome); return; } if (novo[i] < 0) { novo[i] = usa.size(); usa.push_back(i); } i = novo[i]; }
      const int n = usa.size(); if (!n) continue; float *o = new float[(size_t)n * 3 * E];
      for (int e = 0; e < E; e++) for (int i = 0; i < n; i++) memcpy(o + (e * n + i) * 3, m.vertices + (e * nv + usa[i]) * 3, 3 * sizeof(float));
      d->GetResource()->AddTriangleMesh(m.material, o, n * 3 * E, id);
    }
    c.simples = d;
  }
}

void Cidade::LeCorpo(Leitor &f, Corpo &c, const std::string &nome) {
  const int no = pai.size(), E = GetTriangleMeshElementCount();
  c.mulher = f.I() != 0;
  std::vector<float> x = f.V<float>(4 + no * 3);
  c.quadril = x[0]; c.escala = Vector3(x[1], x[2], x[3]);
  c.ossos.resize(no);
  for (int i = 0; i < no; i++) c.ossos[i].loc = Vector3(x[4 + i * 3], x[5 + i * 3], x[6 + i * 3]);
  for (int i = 0; i < no; i++) { std::vector<float> m = f.V<float>(16); for (int j = 0; j < 16; j++) c.ossos[i].inv.elements[j] = m[j]; }
  c.dados = Dados(new Resource<GeometryData>("gente_" + nome));
  int nm = f.I();
  for (int m = 0; m < nm; m++) {
    std::string tex(f.Pega(160));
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
    Material mt;
    if (tex.compare(0, 10, "@uniforme:") == 0) {  // "@uniforme:clube:#pele": a mesma folha que o campo usa
      size_t p = tex.find(':', 10); mt.diffuseTexture = CorpoAtleta::Uniforme(tex.substr(10, p == std::string::npos ? p : p - 10)); mt.tinta[0] = CorpoAtleta::Cor(p == std::string::npos ? "#c98d62" : tex.substr(p + 1)) * 1.28f;
    } else { size_t t = tex.size(); mt.diffuseTexture = !g_cidade.antiga && t > 4 && tex.compare(0, 2, "g_") == 0 && tex.compare(0, 4, "g_eu") != 0 && tex.compare(t - 4, 4, ".jpg") == 0 ? Material3(tex.substr(0, t - 4)) : Textura(tex); } mt.shininess = 0.12f; mt.specular_amount = 0.03f; mt.self_illumination = Vector3(tex[0] == '@' ? -3 : -1, 0, 0);
    c.dados->GetResource()->AddTriangleMesh(mt, o, nv * 3 * E, id);
  }
}

// altura 0 = a do proprio modelo (o seu atleta)
Cidade::Gente Cidade::NovaPessoa(const std::string &avatar, float altura) {
  static int n = 0;
  std::map<std::string, Corpo>::iterator c = corpos.find(avatar);
  if (c == corpos.end()) { Log(e_Warning, "Cidade", "NovaPessoa", "sem corpo para " + avatar); c = corpos.find("Male_Adult_06"); }
  Gente g;
  g.corpo = &c->second; g.malha = Cria("gente_" + int_to_str(n), c->second.dados);
  if (c->second.simples) { g.simples = Cria("simples_" + int_to_str(n), c->second.simples); g.simples->Disable(); }
  n++;
  g.escala = altura > 0 ? altura / 100 : 1; g.larg = 1;
  g.rumo = g.rumoCasa = g.vel = g.v = g.falando = 0; g.fase = random(0, 1); g.relogio = random(0, 30);
  g.modo = DE_PE; g.anda = 0; g.leva = false; g.perna = 0; g.malabar = 0; g.fixo = g.ativo = true; g.novo = false; g.sentido = 1; for (int i = 0; i < 4; i++) g.rota[i] = 0;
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
    } else if (c[0] == "poste") {
      postes.push_back(Vector3(N(1), N(2), 5.6f));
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
  Vector3 esc = corpo.escala * g.escala; esc.coords[0] *= g.larg; esc.coords[1] *= g.larg;
  g.relogio += dt; g.falando = std::max(0.0f, g.falando - dt);
  if (pedala) { g.fase += dt * v * 0.16f; g.fase -= std::floor(g.fase); soma(clipes[BIKE], g.fase * clipes[BIKE].n, 1); }
  else if (g.modo == SENTA) soma(clipes[SENTADO], g.relogio * 12, 1);
  else if (g.modo == EMPURRA) soma(clipes[SUPINO], g.fase * clipes[SUPINO].n, 1);
  else if (g.modo == DEITA) soma(clipes[PARADO], 0, 1);
  else if (g.modo == DANCA) soma(clipes[m_ ? M_FALA : FALA], g.relogio * 22, 1);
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
  Quaternion braco[2];
  if (g.leva && !pedala) for (int k = 0; k < 2; k++) {  // bracos a frente do corpo: os da bicicleta, sem a inclinacao das costas
    int j = 8 + k * 4; std::vector<int> cad; for (int a = j; a >= 0; a = pai[a]) cad.push_back(a);
    const float *v = &clipes[BIKE].v[0];
    for (int i = (int)cad.size() - 1; i >= 0; i--) { const float *x = v + cad[i] * 4; Quaternion l(x[0], x[1], x[2], x[3]); l.Normalize(); braco[k] = i == (int)cad.size() - 1 ? l : braco[k] * l; }
    for (int i = j + 1; i < j + 4; i++) for (int n = 0; n < 4; n++) pose[i * 4 + n] = v[i * 4 + n];
  }
  const Malabar *mb = g.malabar && !pedala && g.modo == DE_PE ? g.malabar : 0; float baixa = 0;
  if (mb) { const float z = mb->bola.coords[2]; baixa = 0.50f - 0.42f * Suave(0.35f, 1.25f, z); }  // olhos na bola
  float bate = g.modo == DANCA ? std::sin(g.relogio * 6.6f) : 0;
  for (int i = 0; i < NO; i++) {
    Quaternion l(pose[i * 4], pose[i * 4 + 1], pose[i * 4 + 2], pose[i * 4 + 3]); l.Normalize();
    Vector3 d = i == 1 ? Vector3(pose[NO * 4], pose[NO * 4 + 1], pose[NO * 4 + 2]) * corpo.quadril : corpo.ossos[i].loc;
    int a = pai[i];
    q[i] = a < 0 ? l : q[a] * l;
    if (g.leva && !pedala && (i == 8 || i == 12)) q[i] = braco[i / 4 - 2];
    auto gira = [&](float ang, float x, float y, float z) { Quaternion r; r.SetAngleAxis(ang, Vector3(x, y, z)); q[i] = r * q[i]; };
    if (g.perna > 0.01f && i == 20) gira(-0.75f * g.perna, 1, 0, 0);
    if (g.perna > 0.01f && i == 21) gira(0.35f * g.perna, 1, 0, 0);
    if (mb) { // pernas, tronco, bracos e cabeca acompanham a bola
      for (int l = 0; l < 2; l++) { const int b0 = l ? 20 : 16; const float e = mb->ergue[l], c = mb->coxa[l]; if (e < 0.01f) continue; if (i == b0) gira(-(0.85f + 0.55f * c) * e, 1, 0, 0); if (i == b0 + 1) gira((0.70f + 0.72f * c) * e, 1, 0, 0); if (i == b0 + 2) gira(-0.18f * e * (1 - c), 1, 0, 0); }
      const float pende = (mb->ergue[1] - mb->ergue[0]) * 0.07f, mexe = 0.10f * std::sin(mb->relogio * 7.8f);
      if (i == 2) { gira(pende, 0, 1, 0); gira(0.10f, 1, 0, 0); } if (i == 5) gira(baixa * 0.55f, 1, 0, 0); if (i == 6) gira(baixa * 0.45f, 1, 0, 0);
      for (int l = 0; l < 2; l++) { const int a0 = l ? 13 : 9; const float s = l ? 1.0f : -1.0f, abre = 0.42f + 0.28f * mb->ergue[1 - l] + (mb->fase == Malabar::ESCAPOU ? 0.5f : 0.0f) + mexe * s; if (i == a0) { gira(s * abre, 0, 1, 0); gira(-0.22f - 0.25f * mb->ergue[1 - l], 1, 0, 0); } if (i == a0 + 1) gira(-0.55f, 1, 0, 0); }
    }
    if (bate != 0) { if (i == 2) gira(0.13f * bate, 0, 1, 0); if (i == 4) gira(-0.10f * bate, 0, 0, 1); if (i == 9) gira(0.5f + 0.35f * bate, 0, 1, 0); if (i == 13) gira(-0.5f + 0.35f * bate, 0, 1, 0); }
    p[i] = a < 0 ? d : p[a] + q[a] * d;
    Matrix4 k; k.Construct(p[i], Vector3(1, 1, 1), q[i]);
    m[i] = k * corpo.ossos[i].inv;
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) m[i].elements[r * 4 + c] *= esc.coords[r];
  }
  boost::intrusive_ptr<Geometry> &malha = g.simples && g.simples->IsEnabled() ? g.simples : g.malha;
  malha->SetBoneMatrices(m);
  Quaternion rot; rot.SetAngleAxis(g.rumo + PI_ / 2, Vector3(0, 0, 1));  // o modelo olha para -y
  Vector3 onde = g.pos;
  if (g.modo == SENTA && !pedala) onde.coords[2] = 0.57f - pose[NO * 4 + 2] * corpo.quadril * esc.coords[2] + g.v;  // quadril na altura do assento
  if ((g.modo == DEITA || g.modo == EMPURRA) && !pedala) { Quaternion d; d.SetAngleAxis(-PI_ / 2, Vector3(1, 0, 0)); rot = rot * d; onde.coords[2] = g.v * esc.coords[2]; }  // o apoio e nos pes, com a cabeca para tras
  if (g.modo == DANCA) onde.coords[2] += std::fabs(std::sin(g.relogio * 6.6f)) * 0.025f;
  malha->SetRotation(rot); malha->SetPosition(onde);
  if (mb) for (int l = 0; l < 2; l++) { // onde a bola encosta em cada perna, no jeito do Malabar: direita, frente, cima
    const int b0 = l ? 20 : 16; const Vector3 pe = p[b0 + 2] * 0.35f + p[b0 + 3] * 0.65f, co = p[b0] * 0.30f + p[b0 + 1] * 0.70f, x = mb->coxa[l] > 0.5f ? co : pe; const float cima = mb->coxa[l] > 0.5f ? 0.185f : 0.150f;
    g.toque[l] = Vector3(-x.coords[0] * esc.coords[0], -x.coords[1] * esc.coords[1], x.coords[2] * esc.coords[2] + cima);
  }
  for (int k = 0; k < 2; k++) { Vector3 h = p[11 + k * 4]; for (int r = 0; r < 3; r++) h.coords[r] *= esc.coords[r]; g.mao[k] = onde + rot * h; }
}

// O que o atleta tem nas maos (ou na garupa da bicicleta) e a bola da embaixadinha
void Cidade::Leva(const std::string &o) {
  static const char *nomes[] = { "saco", "caixa", "paes", "bola", "feira", "carteira", "marmita", "massa", "pratos", "mochila" };
  carga = -1; for (int i = 0; i < 10; i++) if (o == nomes[i]) carga = 40 + i;
  if (!cargas.count(carga)) carga = -1;
  eu.leva = carga == 41 || carga == 42 || carga == 47 || carga == 48;
}

void Cidade::MostraCarga(float dt) {
  int quem = eu.modo == DEITA || eu.modo == EMPURRA ? -1 : carga; if (embaixa || malabar.ligado) quem = 43;
  Vector3 daBola;
  if (malabar.ligado) { // o ponto do toque segue o pe de verdade
    for (int l = 0; l < 2; l++) if (malabar.ergue[l] > 0.90f) { Vector3 &a = malabar.toque[l][malabar.coxa[l] > 0.5f ? 1 : 0]; a += (eu.toque[l] - a) * std::min(1.0f, dt * 30); }
    const Vector3 fr(std::cos(eu.rumo), std::sin(eu.rumo), 0), di(std::sin(eu.rumo), -std::cos(eu.rumo), 0), &b = malabar.bola; daBola = eu.pos + di * b.coords[0] + fr * b.coords[1] + Vector3(0, 0, b.coords[2]);
  }
  for (auto &c : cargas) for (size_t i = 0; i < c.second.size(); i++) {
    auto &g = c.second[i]; if (c.first != quem || ((i & 1) && c.first != 44)) { g->Disable(); continue; }
    g->Enable();
    Quaternion r; r.SetAngleAxis(eu.rumo + PI_ / 2, Vector3(0, 0, 1)); Vector3 f(std::cos(eu.rumo), std::sin(eu.rumo), 0), p;
    if (malabar.ligado) { Quaternion rola; rola.SetAngleAxis(-malabar.gira, Vector3(1, 0, 0)); r = r * rola; p = daBola; }
    else if (embaixa) p = eu.pos + f * 0.34f + Vector3(0, 0, bolaZ);
    else if (naBike) p = eu.pos - f * 0.62f + Vector3(0, 0, 0.92f);
    else if (eu.leva) p = (eu.mao[0] + eu.mao[1]) * 0.5f + f * (carga == 41 ? 0.16f : 0.20f) - Vector3(0, 0, 0.02f);
    else p = eu.mao[(i & 1) ? 0 : 1] - Vector3(0, 0, carga == 43 ? 0.10f : 0.06f);
    g->SetRotation(r); g->SetPosition(p);
  }
  if (!embaixa) { eu.perna = 0; return; }
  bolaT += dt;
  if (bolaT < bolaDura) { float t = bolaT / bolaDura; bolaZ = 0.42f + bolaAlta * 4 * t * (1 - t); }
  else { if (bolaV == 0) bolaV = -3; bolaV -= 9.8f * dt; bolaZ += bolaV * dt; if (bolaZ < 0.11f) { bolaZ = 0.11f; bolaV = std::fabs(bolaV) > 0.8f ? -bolaV * 0.55f : 0.0001f; } }
  float perto = std::min(std::fabs(bolaT), std::fabs(bolaDura - bolaT)); eu.perna = bolaV == 0 ? std::max(0.0f, 1 - perto / 0.17f) : 0;
}

bool Cidade::Livre(float x, float y, float r) const {
  for (size_t i = 0; i < solidos.size(); i += 5) { const float *s = &solidos[i]; if (x + r > s[0] && x - r < s[2] && y + r > s[1] && y - r < s[3]) return false; }
  return true;
}

void Cidade::Desprende(Vector3 &p) const {
  if (Livre(p.coords[0], p.coords[1], 0.30f)) return;
  // o ponto precisa dar em espaco aberto, e nao num vao fechado entre dois carros
  auto aberto = [&](float x, float y) {
    const int R = 9, L = 2 * R + 1; bool visto[L * L] = { false }; int fila[L * L], n = 1; fila[0] = R * L + R; visto[fila[0]] = true;
    for (int i = 0; i < n; i++) {
      const int a = fila[i] % L, b = fila[i] / L; if (a == 0 || b == 0 || a == L - 1 || b == L - 1) return true;
      static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
      for (int k = 0; k < 4; k++) { const int j = (b + dy[k]) * L + a + dx[k]; if (!visto[j] && Livre(x + (a + dx[k] - R) * 0.4f, y + (b + dy[k] - R) * 0.4f, 0.32f)) { visto[j] = true; fila[n++] = j; } }
    }
    return false;
  };
  for (float r = 0.25f; r < 9.0f; r += 0.25f) for (int k = 0; k < 24; k++) {
    const float a = k * PI_ / 12, x = p.coords[0] + std::cos(a) * r, y = p.coords[1] + std::sin(a) * r;
    if (Livre(x, y, 0.34f) && aberto(x, y)) { p.coords[0] = x; p.coords[1] = y; return; }
  }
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
  for (auto &g : bike) liga(g, fora && naBike && cena == 0);
  int k = fora ? -1 : (int)((salas[sala].x - 370) / 60);
  for (auto &m : moveis) liga(m.second, m.first == k);
  for (auto &g : gente) Esconde(g.malha, g.simples);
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
  if (sala >= 0 && eu.modo != DEITA && eu.modo != EMPURRA) pe(eu);
  Vector3 olho = camera->GetPosition(), frente(std::cos(camGiro), std::sin(camGiro), 0);
  for (auto &g : gente) {
    bool aqui = cena == 0 && g.ativo && (g.fixo ? g.sala == (sala >= 0 ? salas[sala].id : "cidade") : sala < 0 && (minuto > 360 && minuto < 1290 || &g - &gente[0] < 3));  // de madrugada quase ninguem passa
    if (!aqui) { Esconde(g.malha, g.simples); continue; }
    float vx = eu.pos.coords[0] - g.pos.coords[0], vy = eu.pos.coords[1] - g.pos.coords[1], longe = std::sqrt(vx * vx + vy * vy), v = 0, quer = g.rumoCasa;
    if (!g.fixo) {
      float dx = g.rota[2] - g.rota[0], dy = g.rota[3] - g.rota[1], c = std::max(0.1f, std::sqrt(dx * dx + dy * dy)), ux = dx / c * g.sentido, uy = dy / c * g.sentido;
      if (longe > 1.4f) { v = g.v; g.pos.coords[0] += ux * v * dt; g.pos.coords[1] += uy * v * dt; quer = std::atan2(uy, ux); } else quer = std::atan2(vy, vx);
      float t = ((g.pos.coords[0] - g.rota[0]) * dx + (g.pos.coords[1] - g.rota[1]) * dy) / (c * c);
      if (t > 1) g.sentido = -1; if (t < 0) g.sentido = 1;
      g.pos.coords[2] = Altura(g.pos.coords[0], g.pos.coords[1]);
    } else if (g.anda && g.modo == DE_PE) {
      Vector3 ate = g.casa; float folga = 0.12f, rapido = g.v;
      if (g.anda == 2) {   // segue o caminho que o atleta fez
        float r = 0; ate = eu.pos; for (int i = (int)trilha.size() - 1; i >= 0; i--) { r += (ate - trilha[i]).Get2D().GetLength(); ate = trilha[i]; if (r > 1.5f) break; }
        if (longe < 1.6f) ate = g.pos; if (longe > 5) rapido = std::max(rapido, 3.4f); if (longe > 16) g.pos = ate;
      }
      float dx = ate.coords[0] - g.pos.coords[0], dy = ate.coords[1] - g.pos.coords[1], d = std::sqrt(dx * dx + dy * dy);
      if (d > folga && !(g.anda == 1 && longe < 0.75f && dx * vx + dy * vy > 0)) {
        v = std::min(rapido, d * 3); float k = std::min(d, v * dt) / d;
        if (g.anda == 2) { g.pos.coords[0] += dx * k; g.pos.coords[1] += dy * k; } else Move(g.pos, dx * k, dy * k);
        quer = std::atan2(dy, dx);
      } else if (g.falando > 0 || foco >= 0 || g.anda == 2) quer = std::atan2(vy, vx);
    } else if ((g.falando > 0 || foco >= 0 && &g == &gente[foco]) && g.modo == DE_PE && g.v == 0) quer = std::atan2(vy, vx);
    if (g.modo == DE_PE) g.rumo = Angulo(g.rumo + Angulo(quer - g.rumo) * std::min(1.0f, dt * 6));
    bool ve = longe < 60 && (longe < 6 || (g.pos - olho).GetDotProduct(frente) > 0);
    if (!ve) { Esconde(g.malha, g.simples); continue; }
    const float olhar = (g.pos - olho).Get2D().GetLength(); const bool usaSimples = g.simples && olhar > (g.simples->IsEnabled() ? 12.5f : 14.0f);  // folga para nao ficar trocando
    if (usaSimples) { g.simples->Enable(); g.malha->Disable(); } else { g.malha->Enable(); if (g.simples) g.simples->Disable(); }
    if (g.fixo && g.modo == DE_PE) g.pos.coords[2] = Altura(g.pos.coords[0], g.pos.coords[1]);
    Anima(g, dt, g.fixo && !g.anda && g.modo == DE_PE ? g.v : v, false);
    if (sala >= 0 && g.modo != DEITA && g.modo != EMPURRA) pe(g);
  }
}

namespace {
std::vector<std::string> Parte(const std::string &t, char sep) {
  std::vector<std::string> c;
  for (size_t a = 0;;) { size_t b = t.find(sep, a); c.push_back(t.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) return c; a = b + 1; }
}
float Num(const std::vector<std::string> &c, size_t i, float d = 0) { return i < c.size() && !c[i].empty() ? (float)atof(c[i].c_str()) : d; }
float DaWeb(float ang) { return ang - 1.5707963f; }   // la o zero olha para +z; aqui, para +x
}

std::string Cidade::Estado() {
  std::unique_lock<boost::mutex> l(trava, std::try_to_lock); if (!l.owns_lock()) return ultEstado;
  char t[256];
  snprintf(t, sizeof(t), "%.2f|%.2f|%.3f|%.2f|%d|%s|%.3f|%d|%.1f|%d|%d", eu.pos.coords[0], -eu.pos.coords[1], Angulo(eu.rumo + 1.5707963f), vel, naBike ? 1 : 0, sala >= 0 ? salas[sala].id.c_str() : "cidade", Angulo(camGiro + 1.5707963f), rota.empty() ? (chegou > 0 ? 2 : 0) : 1, tempo, malabar.ligado ? malabar.feitos : -1, malabar.ligado && malabar.Pronto() ? 1 : 0);
  ultEstado = t;
  return ultEstado;
}

std::vector<float> Cidade::Marcas() { boost::mutex::scoped_lock l(travaOrdens); return ultMarcas; }

// Feito na linha do jogo: a camera tem trava propria, presa enquanto o aplicativo esta em segundo plano
std::vector<float> Cidade::MarcasNaTela() {
  std::vector<float> r; if (cena || foco >= 0) return r;
  Vector3 de = camera->GetPosition();
  float f = 1 / std::tan(camera->GetFOV() * PI_ / 360);
  Quaternion inv = camera->GetRotation().GetInverse();
  for (size_t i = 0; i < marcas.size(); i++) {
    Vector3 p(marcas[i].coords[0], marcas[i].coords[1], marcas[i].coords[2] > 2.5f ? 1.95f : marcas[i].coords[2] > 1.5f ? 3.4f : 2.3f), v = inv * (p - de);
    float z = -v.coords[2], x = v.coords[0] * f / aspecto, y = v.coords[1] * f;
    bool ve = z > 0.3f && std::fabs(x) < z * 0.96f && std::fabs(y) < z * 0.94f;
    if (ve) { x = x / z * 0.5f + 0.5f; y = 0.5f - y / z * 0.5f; }
    else { float a = v.coords[0], b = z, n = std::max(0.01f, std::sqrt(a * a + b * b)); x = a / n; y = b / n; }   // para que lado virar
    float q[5] = { x, y, (marcas[i] - eu.pos).Get2D().GetLength(), marcas[i].coords[2], ve ? 1.0f : 0.0f };
    r.insert(r.end(), q, q + 5);
  }
  return r;
}

// Pedidos da carreira. Coordenadas no jeito da versao de navegador (x, z), que e o dos dados
void Cidade::Cumpre(const std::string &ordem) {
  std::vector<std::string> c = Parte(ordem, '|');
  const std::string &o = c[0];
  auto liga = [](boost::intrusive_ptr<Geometry> &g, bool sim) { if (sim) g->Enable(); else g->Disable(); };
  if (o == "poe") {           // poe|area|x|z|ang|giro
    sala = -1; for (size_t i = 0; i < salas.size(); i++) if (salas[i].id == c[1]) sala = i;
    eu.pos = Vector3(Num(c, 2), -Num(c, 3), 0); if (sala < 0) Desprende(eu.pos); eu.pos.coords[2] = Altura(eu.pos.coords[0], eu.pos.coords[1]);
    eu.rumo = Angulo(DaWeb(Num(c, 4))); camGiro = c.size() > 5 ? Angulo(DaWeb(Num(c, 5))) : eu.rumo;
    camSobe = sala >= 0 ? 0.12f : 0.16f; camDist = sala >= 0 ? 1.5f : 4.0f; semMao = 9; vel = 0; naBike = false; foco = -1; eu.modo = DE_PE; pose = false; rota.clear(); chegou = 0; camSolta = false;
    MostraLugar();
  } else if (o == "pose") {   // pose|modo|x|z|y|ang|vel|giro ; so "pose" solta
    if (c.size() < 2 || c[1].empty()) { if (pose) { eu.modo = DE_PE; eu.v = 0; poseZ = 0; pose = false; camDist = std::min(camDist, 1.6f); } }
    else {
      eu.modo = c[1] == "sentado" ? SENTA : c[1] == "deitado" ? DEITA : c[1] == "supino" ? EMPURRA : c[1] == "danca" ? DANCA : DE_PE;
      eu.pos = Vector3(Num(c, 2, eu.pos.coords[0]), -Num(c, 3, -eu.pos.coords[1]), 0); poseZ = Num(c, 4); eu.v = eu.modo == DE_PE || eu.modo == DANCA ? 0 : poseZ;
      if (c.size() > 5 && !c[5].empty()) eu.rumo = Angulo(DaWeb(Num(c, 5)));
      vel = Num(c, 6); if (c.size() > 7 && !c[7].empty()) camGiro = Angulo(DaWeb(Num(c, 7)));
      pose = true; naBike = false; rota.clear(); semMao = 0;
    }
  } else if (o == "mao") Leva(c.size() > 1 ? c[1] : "");
  else if (o == "embaixa") { embaixa = Num(c, 1) > 0; bolaT = 0; bolaDura = 0.7f; bolaAlta = 0.5f; bolaV = 0; bolaZ = 0.42f; }
  else if (o == "toca") { bolaT = 0; bolaDura = Num(c, 1, 0.6f); bolaAlta = Num(c, 2, 0.5f); bolaV = 0; }
  else if (o == "malabar") { // malabar|1 comeca, malabar|0 mata a bola, malabar| desliga
    const int k = (int)Num(c, 1, -1); if (k == 1) { malabar.Liga(); eu.malabar = &malabar; pertoOk = false; } else if (k == 0) malabar.Acaba(); else { malabar.ligado = false; eu.malabar = 0; volta = 0.7f; } }
  else if (o == "serie") malabar.Serie((int)Num(c, 1), (int)Num(c, 2));   // serie|quantos toques|0 limpo, 1 balancou, 2 caiu
  else if (o == "fliper") { if (Num(c, 1) > 0) { fliper.Liga(scene3D, raiz, (int)Num(c, 2, 10), (int)Num(c, 3)); pertoOk = false; } else { fliper.Desliga(); volta = 0.7f; } }
  else if (o == "mira") fliper.Mira(Num(c, 1), Num(c, 2), Num(c, 3), Num(c, 4));
  else if (o == "chuta") fliper.Chuta(Num(c, 1), Num(c, 2), (int)Num(c, 3));
  else if (o == "fimfliper") fliper.Acaba((int)Num(c, 1), Num(c, 2) > 0);
  else if (o == "empurra") eu.fase = Num(c, 1);
  else if (o == "elenco") Elenco(c);
  else if (o == "foca") Foca(c.size() > 1 ? c[1] : "", c.size() > 2 ? c[2] : "", Num(c, 3, 172));
  else if (o == "fala") { for (auto &g : gente) if (g.fixo && g.id == c[1]) g.falando = Num(c, 2); }
  else if (o == "hora") Hora(Num(c, 1));
  else if (o == "bordas") { const float antes = g_efeitos.baseBordas; if (c[1] == "auto") { if (g_efeitos.fixas) { const char *h = std::getenv("VDC_H"); g_efeitos.baseBordas = h && atoi(h) == 540 ? 0 : 1; } g_efeitos.fixas = false; } else { g_efeitos.fixas = true; g_efeitos.baseBordas = c[1] == "sim" ? 1 : 0; } if (antes != g_efeitos.baseBordas || g_efeitos.fixas) g_efeitos.Aplica(); }
  else if (o == "chuva") { g_efeitos.chuva = std::min(1.0f, std::max(0.0f, Num(c, 1))); Hora(minuto); }
  else if (o == "corpo" && c.size() > 3) NovoCorpo(c[1], Num(c, 2, 1), Num(c, 3, 1));
  else if (o == "cena") { cena = (int)Num(c, 1); rosto = Num(c, 2) > 0; if (cena == 2) { eu.modo = DE_PE; eu.v = 0; pose = false; naBike = false; if (sala >= 0 || c.size() > 3) { sala = -1; } } MostraLugar(); if (c.size() > 3) camSolta = false; }
  else if (o == "gira") eu.rumo = Angulo(eu.rumo + Num(c, 1));
  else if (o == "preso") { preso = Num(c, 1) > 0; if (preso) rota.clear(); }
  else if (o == "lento") lento = Num(c, 1, 1);
  else if (o == "marcas") { marcas.clear(); for (size_t i = 1; i < c.size(); i++) { std::vector<std::string> q = Parte(c[i], ';'); if (q.size() > 2) marcas.push_back(Vector3(Num(q, 0), -Num(q, 1), Num(q, 2))); } }
  else if (o == "vai") Rota(Num(c, 1), -Num(c, 2));
  else if (o == "para") { rota.clear(); chegou = 0; }
  else if (o == "bike") { if (sala < 0 && cena == 0 && !pose) { naBike = Num(c, 1) > 1 ? !naBike : Num(c, 1) > 0; eu.fase = 0; for (auto &g : bike) liga(g, naBike); } }
}

// elenco|id;avatar;altura;x;z;ang;area;modo;vel|...
void Cidade::Elenco(const std::vector<std::string> &c) {
  for (auto &g : gente) if (g.fixo) { g.novo = g.ativo; g.ativo = false; }
  std::string quem = foco >= 0 ? gente[foco].id : "";
  for (size_t i = 1; i < c.size(); i++) {
    std::vector<std::string> q = Parte(c[i], ';'); if (q.size() < 9) continue;
    size_t k = 0; while (k < gente.size() && !(gente[k].fixo && gente[k].id == q[0])) k++;
    if (k == gente.size()) { gente.push_back(NovaPessoa(q[1], Num(q, 2, 172))); gente[k].id = q[0]; }
    Gente &g = gente[k]; bool estava = g.novo; g.ativo = true; g.novo = true;
    float x = Num(q, 3), y = -Num(q, 4), r = DaWeb(Num(q, 5));
    int anda = q[7] == "anda" ? 1 : q[7] == "segue" ? 2 : 0;
    if (anda && estava && g.sala == q[6]) { g.anda = anda; g.casa = Vector3(x, y, 0); g.rumoCasa = Angulo(r); g.v = Num(q, 8, 1.3f); g.modo = DE_PE; continue; }
    if (g.anda != anda) { g.anda = anda; if (!anda) g.casa = Vector3(9999, 9999, 0); }
    if (g.sala != q[6] || std::fabs(g.casa.coords[0] - x) + std::fabs(g.casa.coords[1] - y) > 0.01f) { g.sala = q[6]; g.casa = Vector3(x, y, 0); g.pos = Vector3(x, y, 0); g.rumo = g.rumoCasa = Angulo(r); g.modo = q[7] == "sentado" ? SENTA : q[7] == "danca" ? DANCA : DE_PE; g.v = Num(q, 8); }
  }
  foco = -1; if (!quem.empty()) for (size_t i = 0; i < gente.size(); i++) if (gente[i].fixo && gente[i].id == quem) { foco = i; gente[i].ativo = true; }
}

// Em conversa: quem esta longe se aproxima e os dois ficam de frente
void Cidade::Foca(const std::string &id, const std::string &avatar, float altura) {
  foco = -1; if (id.empty()) return;
  size_t k = 0; while (k < gente.size() && !(gente[k].fixo && gente[k].id == id)) k++;
  if (k == gente.size()) { gente.push_back(NovaPessoa(avatar, altura)); gente[k].id = id; gente[k].sala = ""; }
  Gente &g = gente[k]; const std::string aqui = sala >= 0 ? salas[sala].id : "cidade";
  float dx = g.pos.coords[0] - eu.pos.coords[0], dy = g.pos.coords[1] - eu.pos.coords[1];
  if (!g.ativo || g.sala != aqui || std::sqrt(dx * dx + dy * dy) > 3.1f) {
    float bx = eu.pos.coords[0] + 1.6f, by = eu.pos.coords[1]; bool achou = false;
    for (float r = 1.7f; r < 3 && !achou; r += 0.4f) for (int i = 0; i < 10 && !achou; i++) {
      float a = eu.rumo + (i % 2 ? 1 : -1) * ((i + 1) / 2) * 0.62f, x = eu.pos.coords[0] + std::cos(a) * r, y = eu.pos.coords[1] + std::sin(a) * r;
      if (Livre(x, y, 0.32f) && Livre((x + eu.pos.coords[0]) / 2, (y + eu.pos.coords[1]) / 2, 0.32f)) { bx = x; by = y; achou = true; }
    }
    g.pos = Vector3(bx, by, 0); g.casa = Vector3(9999, 9999, 0); g.sala = aqui; g.ativo = true; g.modo = DE_PE; g.v = 0; g.anda = 0;   // a casa falsa faz voltar ao lugar no proximo elenco
  }
  if (g.modo == DE_PE && g.v == 0) g.rumo = std::atan2(eu.pos.coords[1] - g.pos.coords[1], eu.pos.coords[0] - g.pos.coords[0]);
  if (!pose) eu.rumo = std::atan2(g.pos.coords[1] - eu.pos.coords[1], g.pos.coords[0] - eu.pos.coords[0]);
  naBike = false; for (auto &b : bike) b->Disable();
  foco = k; vel = 0;
}

// Aparencia escolhida na criacao, no guarda-roupa ou no barbeiro: chega pronta num arquivo
void Cidade::NovoCorpo(const std::string &arquivo, float largura, float altura) {
  Leitor f(arquivo.c_str());
  if (f.d.size() < 100 || memcmp(f.Pega(4), "VDP6", 4) != 0) return;
  static int n = 0;
  Corpo *c = new Corpo(); LeCorpo(f, *c, "meu_" + int_to_str(n++));
  if (eu.malha) raiz->DeleteObject(eu.malha);
  eu.corpo = c; eu.malha = Cria("meu_" + int_to_str(n), c->dados); eu.escala = altura; eu.larg = largura;
  delete meuCorpo; meuCorpo = c;
}

// Sol, lua e ceu de acordo com o relogio do jogo
void Cidade::Hora(float m) {
  minuto = m;
  float t = (m - 350) / (1115 - 350), dia = Suave(335, 420, m) * (1 - Suave(1050, 1135, m)), baixo = 1 - Suave(0.05f, 0.30f, std::sin(std::min(1.0f, std::max(0.0f, t)) * PI_));
  Vector3 s, cor;
  if (m > 350 && m < 1115) { float q = std::floor(t * 90) / 90; s = Vector3(std::cos(q * PI_) * 0.85f, -0.55f, std::sin(q * PI_) * 0.95f + 0.13f); cor = Vector3(1.30f, 1.14f - baixo * 0.40f, 0.96f - baixo * 0.62f) * 0.95f * (0.12f + dia * 0.88f); }
  else { s = Vector3(-0.42f, -0.50f, 0.85f); cor = Vector3(0.10f, 0.13f, 0.22f); }
  s.Normalize();
  const float ch = g_efeitos.chuva; if (ch > 0 && m > 350 && m < 1115) cor = cor * (0.75f - 0.35f * ch) + Vector3(0.20f, 0.21f, 0.23f) * dia;
  sol->SetColor(cor); if ((s - g_cidade.sol).GetLength() > 0.002f) sol->SetPosition(s * 10000.0f);
  g_cidade.sol = s; g_cidade.noite = 1 - dia; g_cidade.poente = baixo * dia; g_cidade.luzCeu = 0.055f + (0.245f + 0.06f * ch) * dia; if (ch > 0) g_cidade.poente *= 0.3f;
}

// Caminho a pe ate um ponto do mapa: A* em quadrados de um metro
void Cidade::Rota(float x, float y) {
  rota.clear(); chegou = 0; if (sala >= 0) return;
  const int L = 240, A = 184; const int N = L * A;
  auto cel = [&](float a, float b) { return std::min(A - 1, std::max(0, (int)std::floor(b + 92))) * L + std::min(L - 1, std::max(0, (int)std::floor(a + 120))); };
  std::vector<char> livre(N); for (int i = 0; i < N; i++) livre[i] = Livre(i % L - 119.5f, i / L - 91.5f, 0.42f);
  int de = cel(eu.pos.coords[0], eu.pos.coords[1]), ate = cel(x, y); livre[de] = livre[ate] = 1;
  std::vector<float> g(N, 1e9f); std::vector<int> v(N, -1); std::vector<std::pair<float, int> > h;
  auto estima = [&](int i) { float a = i % L - ate % L, b = i / L - ate / L; return std::sqrt(a * a + b * b); };
  auto maior = [](const std::pair<float, int> &a, const std::pair<float, int> &b) { return a.first > b.first; };
  g[de] = 0; h.push_back(std::make_pair(0.0f, de)); int perto = de;
  while (!h.empty()) {
    std::pop_heap(h.begin(), h.end(), maior); int i = h.back().second; float f = h.back().first; h.pop_back();
    if (f > g[i] + estima(i) + 0.01f && i != de) continue;
    if (estima(i) < estima(perto)) perto = i;
    if (i == ate) break;
    for (int k = 0; k < 8; k++) {
      static const int dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
      int a = i % L + dx[k], b = i / L + dy[k]; if (a < 0 || b < 0 || a >= L || b >= A) continue;
      int j = b * L + a; if (!livre[j] || (k > 3 && (!livre[i + dx[k]] || !livre[i + dy[k] * L]))) continue;
      float q = g[i] + (k > 3 ? 1.414f : 1) * (Altura(a - 119.5f, b - 91.5f) < 0 ? 1.5f : 1);   // prefere a calcada
      if (q < g[j]) { g[j] = q; v[j] = i; h.push_back(std::make_pair(q + estima(j), j)); std::push_heap(h.begin(), h.end(), maior); }
    }
  }
  std::vector<Vector3> r; if (perto == ate) r.push_back(Vector3(x, y, 0));
  for (int i = v[perto]; i >= 0 && i != de; i = v[i]) r.push_back(Vector3(i % L - 119.5f, i / L - 91.5f, 0));
  std::reverse(r.begin(), r.end()); rota = r; passoRota = 0;
}

std::string Cidade::GetLugar() {
  std::unique_lock<boost::mutex> l(trava, std::try_to_lock);
  if (!l.owns_lock()) return "Nova Araçá";
  if (sala >= 0) return salas[sala].nome;
  static const struct { const char *n; float x, y, r; } L[] = {
    { "Sua casa", -84, 33.4f, 9 }, { "Padaria da Rosana", -28, 33.4f, 7 }, { "Loja Bola Cheia", -14, 33.4f, 7 }, { "Academia Ferro Velho", 0, 33.4f, 7 },
    { "Clínica do Bairro", 14, 33.4f, 7 }, { "Escola Estadual", 63, 33.6f, 12 }, { "Estádio Municipal", -7, -22.6f, 14 }, { "Vestiário do Pinhal", 58, 11.6f, 6 }, { "CT do Pinhal Alto", 46, 10.4f, 14 },
    { "Campo da Vila", -29, -38, 14 }, { "Barbearia do Zé", -14, 64.6f, 7 }, { "Fliper do Zeca", 0, 64.6f, 7 }, { "Praça Central", -70, -4, 24 } };
  for (auto &k : L) if ((eu.pos - Vector3(k.x, k.y, eu.pos.coords[2])).GetLength() < k.r) return k.n;
  return "Nova Araçá";
}

// Passeio automatico, so para os testes
void Cidade::Robo(float &dx, float &dy, bool &corre) {
  static const float R[][2] = { { -84, 28 }, { -88, 22.5f }, { -89, 0 }, { -70, 9 }, { -52, 18 }, { -51, 28 }, { -30, 30 }, { -28, 33 } };
  static size_t i = 0; static float parado = 0;
  if (sala >= 0 || i >= sizeof(R) / sizeof(R[0])) return;
  float x = R[i][0] - eu.pos.coords[0], y = R[i][1] - eu.pos.coords[1], d = std::sqrt(x * x + y * y);
  parado = vel < 0.3f ? parado + dtMedio : 0;
  if (d < 1.2f || parado > 4) { i++; parado = 0; return; }
  float a = std::atan2(y, x) - camGiro; dx = -std::sin(a); dy = -std::cos(a); corre = i >= 2;  // em relacao a camera
}

void Cidade::Olha(const Vector3 &de, const Vector3 &para, float dt, float rapidez) {
  float k = camSolta ? 1 - std::exp(-dt * rapidez) : 1; camSolta = true;
  camPos += (de - camPos) * k; camAlvo += (para - camAlvo) * k;
  Vector3 d = camAlvo - camPos; float l = std::max(0.01f, d.GetLength());
  Quaternion a1, a2; a1.SetAngleAxis(std::atan2(d.coords[1], d.coords[0]) - PI_ / 2, Vector3(0, 0, 1)); a2.SetAngleAxis(PI_ / 2 + std::asin(d.coords[2] / l), Vector3(1, 0, 0));
  camera->SetPosition(camPos); camera->SetRotation(a1 * a2);
}

// Embaixadinha e fliper: a camera chega perto, fica enquanto a atividade dura e volta sozinha
bool Cidade::CameraDaAtividade(float dt) {
  if (!malabar.ligado && !fliper.Ligado()) return false;
  if (!pertoOk) {
    pertoOk = true; camPos = camera->GetPosition(); const Vector3 frente = camera->GetRotation() * Vector3(0, 0, -1); camAlvo = camPos + frente * 3.5f; camSolta = (camPos - eu.pos).GetLength() < 9;
    if (fliper.Ligado()) { perto = Fliperama::Centro() + Vector3(0.84f, 0.0f, 0.03f); pertoAlvo = Fliperama::Centro() + Vector3(0, 0, -0.01f); }
    else { // de frente e um pouco de lado, no primeiro angulo sem parede no caminho
      pertoAlvo = eu.pos + Vector3(0, 0, 0.80f);
      const float A[] = { -0.55f, 0.55f, -0.95f, 0.95f, 0.15f, -1.5f, 1.5f, 3.0f };
      for (float a : A) { const float q = eu.rumo + a, D = sala >= 0 ? 2.4f : 3.0f; perto = eu.pos + Vector3(std::cos(q) * D, std::sin(q) * D, 1.10f); pertoAlvo = eu.pos + Vector3(-std::sin(q), std::cos(q), 0) * 0.55f + Vector3(0, 0, 0.74f); if (Livre(perto.coords[0], perto.coords[1], 0.25f) && LivraCamera(eu.pos + Vector3(0, 0, 1.1f), perto, 0.2f) > 0.98f) break; }
    }
  }
  Olha(perto, pertoAlvo, dt, 4.2f);
  if (fliper.Ligado() && (camPos - eu.pos).Get2D().GetLength() < 0.75f) eu.malha->Disable();   // a camera passa por dentro do corpo: vira o olho de quem joga
  voltaPos = camPos; voltaGiro = camera->GetRotation(); return true;
}

void Cidade::Put() {
  if (aspecto <= 0) { Vector3 tela = GetContext()->graphicsSystem->GetContextSize(); aspecto = tela.coords[0] / std::max(1.0f, tela.coords[1]); }
  std::vector<std::string> pedidos; { boost::mutex::scoped_lock o(travaOrdens); pedidos.swap(ordens); }
  boost::mutex::scoped_lock l(trava);
  for (size_t i = 0; i < pedidos.size(); i++) Cumpre(pedidos[i]);
  { std::vector<float> m = MarcasNaTela(); boost::mutex::scoped_lock o(travaOrdens); ultMarcas.swap(m); }
  unsigned long long agora = SDL_GetPerformanceCounter();
  float dt = ultimo ? (float)((agora - ultimo) / (double)SDL_GetPerformanceFrequency()) : 0;
  ultimo = agora;
  dt = std::min(dt, 0.1f);
  dtMedio += (dt - dtMedio) * 0.2f;
  float r = g_cidade.ritmo / 1000;  // o passo segue o tempo que o quadro fica na tela, nao o instante em que o processador acordou
  dt = r > 0 && std::fabs(dtMedio - r) < r * 0.2f ? r : std::min(dt * 1.3f, dtMedio); tempo += dt;
  chegou = std::max(0.0f, chegou - dt);

  if (cena == 1) {  // tela inicial: volta lenta em torno do estadio
    float a = tempo * 0.045f + 0.6f; eu.malha->Disable(); AndaCarros(dt); AndaGente(dt);
    Olha(Vector3(-7 + std::sin(a) * 46, -40 - std::cos(a) * 36, 13), Vector3(-7, -30, 3), dt, 99); g_cidade.foco = Vector3(-7, -45, 0);
    return;
  }
  if (cena == 2) {  // criacao do atleta: ele fica a esquerda, o painel a direita
    eu.pos = Vector3(-7, -49, 0); eu.malha->Enable(); g_comandoCidade.sobe.exchange(0); eu.rumo = Angulo(eu.rumo + g_comandoCidade.giro.exchange(0) * 1.6f + g_comandoCidade.giroVel * 2.6f * dt);
    Anima(eu, dt, 0, false); AndaCarros(dt); AndaGente(dt);
    float e = eu.escala * eu.corpo->escala.coords[2] / 0.95f, D = rosto ? 1.25f : 4.1f, h = rosto ? 1.6f * e : 1.02f, lado = D * 0.42f;
    Olha(Vector3(-7 + lado, -49 - D, h + (rosto ? 0.03f : 0.25f)), Vector3(-7 + lado, -49, h - (rosto ? 0.02f : 0.05f)), dt, 5); g_cidade.foco = eu.pos;
    return;
  }
  eu.malha->Enable();

  UserEventManager &u = UserEventManager::GetInstance();
  float jx = u.GetJoystickAxis(0, 0), jy = u.GetJoystickAxis(0, 1); bool corre = u.GetJoyButtonState(0, 5);
  if (u.GetKeyboardState(SDLK_LEFT)) jx = -1; if (u.GetKeyboardState(SDLK_RIGHT)) jx = 1; if (u.GetKeyboardState(SDLK_UP)) jy = -1; if (u.GetKeyboardState(SDLK_DOWN)) jy = 1; if (u.GetKeyboardState(SDLK_LSHIFT)) corre = true;
  static const int modo = std::getenv("VDC_ROBO") ? atoi(std::getenv("VDC_ROBO")) : 0;  // 1 a pe, 2 de bicicleta
  if (modo == 2 && tempo > 1 && tempo < 1.5f && !naBike && sala < 0) { naBike = true; for (auto &b : bike) b->Enable(); }
  if (modo > 0 && tempo > 2) Robo(jx, jy, corre);
  bool parado = preso || pose || foco >= 0;
  if (parado) jx = jy = 0;
  float forca = std::min(1.0f, std::sqrt(jx * jx + jy * jy)); if (forca < 0.12f) forca = 0;
  bool dentro = sala >= 0;

  // caminho marcado no mapa: qualquer toque no direcional cancela
  float querRota = 0; bool naRota = false;
  if (forca > 0) rota.clear();
  if (!rota.empty() && !parado) {
    while (passoRota < rota.size() && (rota[passoRota] - eu.pos).Get2D().GetLength() < (passoRota + 1 < rota.size() ? naBike ? 2.2f : 1.1f : 1.3f)) passoRota++;
    if (passoRota >= rota.size()) { rota.clear(); chegou = 1.5f; }
    else { size_t k = passoRota; Vector3 d = rota[k] - eu.pos; querRota = std::atan2(d.coords[1], d.coords[0]); naRota = true; forca = 1; corre = !naBike || rota.size() - passoRota > 12; }
  }

  // camera: arrasto, analogico direito ou volta sozinha para tras do atleta
  float g = g_comandoCidade.giro.exchange(0), s = g_comandoCidade.sobe.exchange(0);
  g += g_comandoCidade.giroVel * 2.6f * dt; s += g_comandoCidade.sobeVel * 1.6f * dt;
  semMao = std::fabs(g) + std::fabs(s) > 0.0005f ? 0 : semMao + dt;
  camGiro = Angulo(camGiro - g); camSobe = std::min(0.95f, std::max(-0.12f, camSobe + s));

  // andar ou pedalar
  float alvoV = forca <= 0 ? 0 : naBike ? (corre ? 10.0f : 4.5f + forca * 3.0f) : dentro ? (corre ? 3.6f : 1.2f + forca * 1.1f) : corre ? 5.6f : 1.4f + forca * 1.3f;
  alvoV *= lento;
  if (!pose) vel += (alvoV - vel) * (1 - std::exp(-dt * (naBike ? (alvoV > vel ? 1.8f : 2.4f) : alvoV > vel ? 6.0f : 10.0f)));
  if (forca > 0) {
    float quer = naRota ? querRota : Angulo(camGiro + std::atan2(-jx, -jy)), d = Angulo(quer - eu.rumo);
    float lim = naBike ? dt * (3.2f - std::min(1.6f, vel * 0.16f)) : 99;  // a bicicleta faz curva, nao gira no lugar
    d *= 1 - std::exp(-dt * (corre && !naBike ? 8.0f : 11.0f)); eu.rumo = Angulo(eu.rumo + std::max(-lim, std::min(lim, d)));
    if (semMao > 1.1f) { float c = Angulo(eu.rumo - camGiro); if (std::fabs(c) < 2.3f || naRota) camGiro = Angulo(camGiro + c * (1 - std::exp(-dt * (naBike ? 2.4f : corre ? 1.5f : 1.0f)))); }
  }
  if (!pose && !dentro) Desprende(eu.pos);
  Vector3 antes = eu.pos;
  if (vel > 0.02f && !pose) Move(eu.pos, std::cos(eu.rumo) * vel * dt, std::sin(eu.rumo) * vel * dt);
  float real = pose ? vel : dt > 0 ? (eu.pos - antes).Get2D().GetLength() / dt : 0;  // encostado na parede a passada para
  if (naBike && real < vel * 0.4f) vel = real;
  if (!dentro) AndaCarros(dt);
  float chao = pose ? poseZ : Altura(eu.pos.coords[0], eu.pos.coords[1]);
  if (eu.modo == DE_PE || eu.modo == DANCA) eu.pos.coords[2] += (chao - eu.pos.coords[2]) * (1 - std::exp(-dt * 12)); else eu.pos.coords[2] = 0;
  if (eu.modo == EMPURRA) { eu.fase += dt * 0.4f; eu.fase -= std::floor(eu.fase); }
  malabar.Passo(dt); fliper.Quadro(dt);
  Anima(eu, dt, real < 0.05f ? 0 : std::min(vel, real), naBike);
  if (naBike) for (auto &b : bike) { Quaternion r; r.SetAngleAxis(eu.rumo + PI_ / 2, Vector3(0, 0, 1)); b->SetRotation(r); b->SetPosition(eu.pos); }
  if (trilha.empty() || (eu.pos - trilha.back()).Get2D().GetLength() > 0.35f) { trilha.push_back(eu.pos); if (trilha.size() > 60) trilha.erase(trilha.begin(), trilha.begin() + 20); }
  AndaGente(dt);
  MostraCarga(dt);

  // postes de luz mais proximos do que se ve
  Vector3 vista = eu.pos + Vector3(std::cos(camGiro), std::sin(camGiro), 0) * 12.0f;
  if (g_cidade.noite > 0.02f && !dentro) {
    std::vector<std::pair<float, int> > d; for (size_t i = 0; i < postes.size(); i++) d.push_back(std::make_pair((postes[i] - vista).Get2D().GetLength(), (int)i));
    std::partial_sort(d.begin(), d.begin() + std::min<size_t>(5, d.size()), d.end());
    for (int i = 0; i < 5; i++) for (int k = 0; k < 3; k++) g_cidade.postes[i * 3 + k] = i < (int)d.size() ? postes[d[i].second].coords[k] : -999;
  }

  if (foco >= 0) {  // conversa: camera por cima do ombro
    const Gente &f = gente[foco]; float dx = f.pos.coords[0] - eu.pos.coords[0], dy = f.pos.coords[1] - eu.pos.coords[1], d = std::max(0.6f, std::sqrt(dx * dx + dy * dy)), ux = dx / d, uy = dy / d;
    Vector3 para(f.pos.coords[0] - ux * 0.2f, f.pos.coords[1] - uy * 0.2f, (f.modo == SENTA ? 0.72f : 0.95f) * std::max(0.8f, f.escala / 1.72f)), de;
    for (int i = 0; i < 4; i++) { float q = (i % 2 ? -1 : 1) * (i < 2 ? 1.15f : 0.55f); de = Vector3(eu.pos.coords[0] - ux * 1.5f + uy * q, eu.pos.coords[1] - uy * 1.5f - ux * q, 1.75f); if (Livre(de.coords[0], de.coords[1], 0.12f) && LivraCamera(Vector3(eu.pos.coords[0], eu.pos.coords[1], 1.7f), de, 0.1f) > 0.99f) break; }
    if (!camSolta) { camPos = camera->GetPosition(); camAlvo = para; camSolta = true; }
    Olha(de, para, dt, 6);
    return;
  }
  if (CameraDaAtividade(dt)) return;
  camSolta = false;

  float topo = eu.modo == DE_PE || eu.modo == DANCA ? 1 : eu.modo == SENTA ? 0.8f : 0.55f;
  Vector3 olhar = Vector3(eu.pos.coords[0], eu.pos.coords[1], eu.modo == DE_PE || eu.modo == DANCA ? eu.pos.coords[2] : 0) + Vector3(0, 0, (dentro ? 1.35f : 1.25f) * topo);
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
  Quaternion giroFim = a1 * a2;
  if (volta > 0) { volta -= dt; const float k = Suave(0, 0.7f, volta); c = c * (1 - k) + voltaPos * k; giroFim = giroFim.GetSlerped(k, voltaGiro).GetNormalized(); }  // sai da atividade sem corte
  camera->SetPosition(c); camera->SetRotation(giroFim);

  // Sombra em volta do atleta e um pouco a frente, presa a grade para nao tremer
  float passo = g_cidade.raioSombra * 2 / 1024 * 8;
  Vector3 fo = eu.pos + Vector3(std::cos(camGiro), std::sin(camGiro), 0) * 20.0f;
  g_cidade.foco = Vector3(std::floor(fo.coords[0] / passo) * passo, std::floor(fo.coords[1] / passo) * passo, 0);
}
