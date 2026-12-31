// Vida de Craque: o corpo novo dos jogadores em campo. GPL v3.
// Malhas e texturas: ferramentas/atleta (fonte Microsoft Rocketbox, MIT).

#include "atleta.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>

#include <SDL.h>

#include "base/geometry/trianglemeshutils.hpp"
#include "base/log.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "scene/objectfactory.hpp"

namespace {

const int NO = 24, VERT = 17;  // posicao, normal, uv, tangente, 3 ossos, 3 pesos
const float ESC = 1.056f;      // do modelo para a altura do esqueleto do jogo
const char *PASTA = "media/atleta/";

bool Arquivo(const std::string &n, std::vector<char> &d) {
  SDL_RWops *f = SDL_RWFromFile(n.c_str(), "rb"); if (!f) return false;
  Sint64 t = SDL_RWsize(f); d.resize(t > 0 ? (size_t)t : 0); size_t k = 0;
  while (k < d.size()) { size_t q = SDL_RWread(f, &d[k], 1, d.size() - k); if (!q) break; k += q; }
  SDL_RWclose(f); return k == d.size() && k > 0;
}

struct Leitor {
  const std::vector<char> &d; size_t p = 0; bool ruim = false;
  explicit Leitor(const std::vector<char> &x) : d(x) {}
  const char *Pega(size_t n) { static const char zero[256] = { 0 }; if (n > d.size() || p > d.size() - n) { ruim = true; return n <= sizeof(zero) ? zero : 0; } const char *r = &d[0] + p; p += n; return r; }
  int I() { int v; memcpy(&v, Pega(4), 4); return v; }
  template <class T> std::vector<T> V(int n) { std::vector<T> v; if (n < 0 || n > 4000000) { ruim = true; return v; } const char *q = n ? Pega((size_t)n * sizeof(T)) : 0; if (ruim || !n) return v; v.resize(n); memcpy(&v[0], q, (size_t)n * sizeof(T)); return v; }
};

struct Peca { std::vector<float> v; std::vector<unsigned int> i; };
struct Osso { Vector3 p; Quaternion giro; Vector3 esc; };
struct Cabeca { std::string nome; Peca rosto[3], fios[3]; };
struct Costa { int nx = 0, nz = 0; float x0, x1, z0, z1; std::vector<float> g; };  // 12 por ponto: posicao, normal, ossos, pesos

struct Acervo {
  bool tentou = false, bom = false;
  Osso ossos[NO]; Peca corpo[3]; Costa costa; std::vector<Cabeca> cabecas;
  std::map<std::string, std::vector<std::string> > cores;
};

Peca LePeca(Leitor &f) { Peca q; int nv = f.I(), ni = f.I(); q.v = f.V<float>(nv * VERT); q.i = f.V<unsigned int>(ni); return q; }

Acervo &Tudo() {
  static Acervo a; if (a.tentou) return a; a.tentou = true;
  std::vector<char> d;
  if (!Arquivo(std::string(PASTA) + "atleta.bin", d)) { Log(e_Warning, "CorpoAtleta", "Tudo", "sem atleta.bin: segue o corpo classico"); return a; }
  Leitor f(d); if (memcmp(f.Pega(4), "VDA1", 4) != 0) { Log(e_Warning, "CorpoAtleta", "Tudo", "atleta.bin de outra versao"); return a; }
  int no = f.I(), nl = f.I(), nc = f.I(); if (no != NO || nl != 3 || nc < 1 || nc > 40) return a;
  for (int b = 0; b < NO; b++) { std::vector<float> x = f.V<float>(10); if (f.ruim) return a; a.ossos[b].p = Vector3(x[0], x[1], x[2]); a.ossos[b].giro = Quaternion(x[3], x[4], x[5], x[6]); a.ossos[b].esc = Vector3(x[7], x[8], x[9]); }
  for (int l = 0; l < 3; l++) a.corpo[l] = LePeca(f);
  a.costa.nx = f.I(); a.costa.nz = f.I(); { std::vector<float> x = f.V<float>(4); if (f.ruim) return a; a.costa.x0 = x[0]; a.costa.x1 = x[1]; a.costa.z0 = x[2]; a.costa.z1 = x[3]; } a.costa.g = f.V<float>(a.costa.nx * a.costa.nz * 12);
  for (int c = 0; c < nc; c++) { Cabeca h; h.nome = std::string(f.Pega(24)); for (int l = 0; l < 3; l++) { h.rosto[l] = LePeca(f); h.fios[l] = LePeca(f); } a.cabecas.push_back(h); }
  std::vector<char> t; if (Arquivo(std::string(PASTA) + "uniformes.txt", t)) { std::istringstream s(std::string(t.begin(), t.end())); std::string l; while (std::getline(s, l)) { if (l.empty() || l[0] == '#') continue; std::istringstream q(l); std::string n, x; q >> n; std::vector<std::string> v; while (q >> x) v.push_back(x); if (v.size() >= 7) a.cores[n] = v; } }
  a.bom = !f.ruim && !a.cores.empty(); if (!a.bom) Log(e_Warning, "CorpoAtleta", "Tudo", "atleta.bin incompleto: segue o corpo classico");
  return a;
}

float Lin(float s) { return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); }
Vector3 Hex(const std::string &h) { unsigned int c = 0; if (h.size() > 6) c = std::strtoul(h.c_str() + 1, 0, 16); return Vector3(Lin(((c >> 16) & 255) / 255.0f), Lin(((c >> 8) & 255) / 255.0f), Lin((c & 255) / 255.0f)); }
unsigned int Mistura(unsigned int x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); }

boost::intrusive_ptr < Resource<Surface> > Imagem(const std::string &n) { return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(n, true, true); }

std::string Chave(const std::string &arq) { if (arq.compare(0, 1, "#") == 0) return arq; size_t a = arq.find_last_of('/'), b = arq.find_last_of('.'); a = a == std::string::npos ? 0 : a + 1; return arq.substr(a, b == std::string::npos || b < a ? std::string::npos : b - a); }
// nome da folha; "nome+#cor" troca a chuteira; "#a,#b,..." traz as cores no proprio nome (roupa escolhida no armario)
std::vector<std::string> Cores(const std::string &nome) {
  const size_t mais = nome.find('+'); if (mais != std::string::npos) { std::vector<std::string> v = Cores(nome.substr(0, mais)); if (v.size() > 6 && nome.size() > mais + 6) v[6] = nome.substr(mais + 1); return v; }
  if (nome.compare(0, 1, "#") == 0) { std::vector<std::string> v; std::istringstream q(nome); std::string x; while (std::getline(q, x, ',')) v.push_back(x); if (v.size() == 7) return v; }
  const std::string &arq = nome; Acervo &a = Tudo(); std::map<std::string, std::vector<std::string> >::iterator i = a.cores.find(Chave(arq)); if (i == a.cores.end()) i = a.cores.find("almost_white"); if (i == a.cores.end()) i = a.cores.begin(); return i->second;
}

// O motor guarda cada atributo em sequencia: posicao, normal, uv, tangente, bitangente, ossos, pesos
void Junta(GeometryData *g, const Material &m, const Peca &q, float u0 = 0, float ue = 1) {
  const int n = q.v.size() / VERT, E = GetTriangleMeshElementCount(); if (!n || q.i.empty()) return;
  float *o = new float[(size_t)n * 3 * E]; memset(o, 0, sizeof(float) * n * 3 * E);
  for (int i = 0; i < n; i++) {
    const float *b = &q.v[i * VERT]; Vector3 N(b[3], b[4], b[5]), T(b[8], b[9], b[10]), B = N.GetCrossProduct(T);
    for (int j = 0; j < 3; j++) { o[i * 3 + j] = b[j]; o[(n + i) * 3 + j] = b[3 + j]; o[(3 * n + i) * 3 + j] = b[8 + j]; o[(4 * n + i) * 3 + j] = B.coords[j]; o[(5 * n + i) * 3 + j] = b[11 + j]; o[(6 * n + i) * 3 + j] = b[14 + j]; }
    o[(2 * n + i) * 3] = u0 + b[6] * ue; o[(2 * n + i) * 3 + 1] = b[7];
  }
  g->AddTriangleMesh(m, o, n * 3 * E, q.i);
}

// O pacote do seu atleta: o mesmo formato que a cidade le, montado sobre este corpo (peca 0 corpo, 1 rosto, 2 fios)
bool LePacote(const std::string &arq, std::vector< std::pair<std::string, Peca> > &r) {
  std::vector<char> d; if (arq.empty() || !Arquivo(arq, d)) return false;
  Leitor f(d); if (memcmp(f.Pega(4), "VDP6", 4) != 0) return false;
  f.I(); f.V<float>(4 + NO * 3 + NO * 16); int nm = f.I(); if (f.ruim || nm < 2 || nm > 8) return false;
  for (int m = 0; m < nm; m++) {
    std::string tex(f.Pega(160)); int nv = f.I(), ni = f.I(); std::vector<float> v = f.V<float>(nv * 14); Peca q; q.i = f.V<unsigned int>(ni); if (f.ruim) return false;
    for (size_t i = 0; i < q.i.size(); i++) if (q.i[i] >= (unsigned int)nv) return false;
    q.v.resize(nv * VERT, 0); for (int i = 0; i < nv; i++) { const float *b = &v[i * 14]; float *o = &q.v[i * VERT]; memcpy(o, b, 8 * sizeof(float)); o[8] = 1; memcpy(o + 11, b + 8, 6 * sizeof(float)); }
    if (m) r.push_back(std::make_pair(tex, q));
  }
  return !r.empty();
}

Material Pano(boost::intrusive_ptr < Resource<Surface> > tex, float modo, const Vector3 &a, const Vector3 &b) { Material m; m.diffuseTexture = tex; m.shininess = 0.12f; m.specular_amount = 0.03f; m.self_illumination = Vector3(modo, 0, 0); m.tinta[0] = a; m.tinta[1] = b; return m; }

struct Quadro { Vector3 x, y, z, p; };  // colunas da matriz
Quadro Gira(const Quaternion &q, const Vector3 &p) { Quadro r; r.x = q * Vector3(1, 0, 0); r.y = q * Vector3(0, 1, 0); r.z = q * Vector3(0, 0, 1); r.p = p; return r; }

// Do modelo para o corpo na pose do quadro: leva o osso para a origem, ajusta giro e tamanho, e poe na junta
Matrix4 Poe(const Quadro &q, const Osso &o, const Vector3 &esc) {
  Vector3 c[3]; for (int k = 0; k < 3; k++) { Vector3 e(k == 0, k == 1, k == 2); e = o.giro * e; c[k] = q.x * (e.coords[0] * esc.coords[0]) + q.y * (e.coords[1] * esc.coords[1]) + q.z * (e.coords[2] * esc.coords[2]); }
  Vector3 t = q.p - c[0] * o.p.coords[0] - c[1] * o.p.coords[1] - c[2] * o.p.coords[2]; Matrix4 m;
  for (int l = 0; l < 3; l++) { for (int k = 0; k < 3; k++) m.elements[l * 4 + k] = c[k].coords[l]; m.elements[l * 4 + 3] = t.coords[l]; m.elements[12 + l] = 0; } m.elements[15] = 1; return m;
}
Matrix4 Meio(const Matrix4 &a, const Matrix4 &b, float t) { Matrix4 m; for (int i = 0; i < 16; i++) m.elements[i] = a.elements[i] * (1 - t) + b.elements[i] * t; return m; }
Vector3 Vezes(const Vector3 &a, const Vector3 &b) { return Vector3(a.coords[0] * b.coords[0], a.coords[1] * b.coords[1], a.coords[2] * b.coords[2]); }

}

bool CorpoAtleta::Ligado() {
#ifdef GPFB_HEADLESS
  return false;
#else
  const char *c = std::getenv("VDC_CORPO"); if (c && std::string(c) == "classico") return false;
  return GetTriangleMeshElementCount() >= 7 && Tudo().bom;
#endif
}

Vector3 CorpoAtleta::CorDePele(int tom, unsigned int semente) {
  static const char *c[6] = { "#f3cfb0", "#e3b08a", "#c98d62", "#a56a42", "#7b4a2d", "#50301f" };
  float t = tom <= 1 ? 0.2f : tom == 2 ? 1.3f : tom == 3 ? 2.7f : 4.1f; t += (Mistura(semente * 7 + 1) % 100) / 100.0f * 0.8f - 0.4f; t = clamp(t, 0.0f, 4.7f);
  int i = (int)t; float f = t - i; return Hex(c[i]) * (1 - f) + Hex(c[i + 1]) * f;
}
Vector3 CorpoAtleta::CorDeCabelo(const std::string &n) { return Hex(n == "blonde" ? "#d9c08a" : n == "darkblonde" ? "#8f6a3a" : n == "brown" ? "#3a2316" : n == "red" ? "#a33a24" : "#1f1814"); }

std::vector<std::string> CorpoAtleta::Cores(const std::string &uniforme) { if (Tudo().cores.empty()) return std::vector<std::string>(7, "#8a8f98"); return ::Cores(uniforme); }
void CorpoAtleta::PoeCores(const std::string &nome, const std::string &cores) { std::vector<std::string> v; std::istringstream q(cores); std::string x; while (q >> x) v.push_back(x); if (v.size() >= 7) Tudo().cores[Chave(nome)] = v; }
Vector3 CorpoAtleta::Cor(const std::string &hex) { return Hex(hex); }

// Os rostos rodam pelo elenco, para o time nao ter gemeos; dreads e black so com pele que combine
int CorpoAtleta::CabecaPara(const std::string &estilo, int tom, unsigned int vez) {
  static const int roda[10] = { 0, 4, 9, 2, 8, 3, 1, 6, 7, 5 }; const int n = Tudo().cabecas.size(); int c = roda[vez % 10];
  if (estilo == "bald") { static const int raspa[4] = { 8, 0, 8, 5 }; c = tom > 3 ? 9 : raspa[vez % 4]; }  // cabeca raspada: so as de cabelo rente
  if ((c == 3 || c == 7) && tom < 3) c = c == 3 ? 4 : 2;
  if (c == 9 && tom < 3) c = vez % 2 ? 0 : 8;
  if (c == 5 && tom > 3) c = 9;
  return std::min(c, n - 1);
}

boost::intrusive_ptr < Resource<Surface> > CorpoAtleta::Uniforme(const std::string &nome) {
  static std::map<std::string, boost::intrusive_ptr < Resource<Surface> > > feitos; std::string ch = Chave(nome); if (ch[0] != '#') for (const std::string &x : Cores(nome)) ch += x;  // o mesmo time pode vir com outra roupa
  if (feitos.count(ch)) return feitos[ch];
  boost::intrusive_ptr < Resource<Surface> > base = Imagem(std::string(PASTA) + "corpo.jpg"), molde = Imagem(std::string(PASTA) + "molde.png"), r(new Resource<Surface>("uniforme_" + ch));
  SDL_Surface *b = base->GetResource()->GetData(), *m = molde->GetResource()->GetData(); const std::vector<std::string> c = Cores(nome);
  if (!b || !m || b->w != m->w || b->h != m->h || b->format->BytesPerPixel != 4 || m->format->BytesPerPixel != 4) { Log(e_Warning, "CorpoAtleta", "Uniforme", "folha do uniforme com formato inesperado"); return base; }
  const char *lv = std::getenv("VDC_LEVE"); const int passo = lv && lv[0] == '1' ? 2 : 1, W = b->w, H = b->h;  // meia resolucao na Leve e na Media
  Vector3 cam = Hex(c[0]), det = Hex(c[1]), cal = Hex(c[2]), mei = Hex(c[3]), chu = Hex(c[6]), luva = c.size() > 7 ? Hex(c[7]) : cam; const size_t mais = c[4].find('+'); const std::string pad = c[4].substr(0, mais); const bool tres = mais != std::string::npos; const Vector3 ter = tres ? Hex(c[4].substr(mais + 1)) : det; const bool goleiro = c.size() > 7;
  unsigned int tab[7][3]; const Vector3 *cs[7] = { &cam, &det, &cal, &mei, &chu, &luva, &ter }; for (int k = 0; k < 7; k++) for (int j = 0; j < 3; j++) tab[k][j] = (unsigned int)(std::sqrt(cs[k]->coords[j] * 1.6f) * 256 + 0.5f);
  auto igual = [&](const Vector3 &x, const Vector3 &y) { return std::fabs(x.coords[0] - y.coords[0]) + std::fabs(x.coords[1] - y.coords[1]) + std::fabs(x.coords[2] - y.coords[2]) < 0.05f; };
  const int barra = igual(cal, det) ? 0 : 1, faixaMeia = igual(mei, det) ? 2 : 1; std::vector<unsigned char> cheia((size_t)W * H * 4);
  for (int y = 0; y < H; y++) {
    const unsigned char *qb = (const unsigned char*)b->pixels + y * b->pitch, *qm = (const unsigned char*)m->pixels + y * m->pitch; unsigned char *o = &cheia[(size_t)y * W * 4];
    const float v = (y + 0.5f) / H;
    for (int x = 0; x < W; x++, o += 4, qb += 4, qm += 4) {
      const float u = (x + 0.5f) / W; int cor = 4; bool pele = false; unsigned int cz[3] = { qb[0], qb[1], qb[2] };
      if (qm[0] > 127) {
        cor = 0; const bool frente = v > 0.475f; const float h = frente ? (v - 0.475f) / 0.37f : (0.475f - v) / 0.40f, t = (u - 0.33f) / 0.34f, g = (u - 0.5f) * (u - 0.5f) / (0.062f * 0.062f) + (v - 0.475f) * (v - 0.475f) / (0.046f * 0.046f); // h: da gola a barra
        if (t > 0 && t < 1) {
          const bool limpo = !frente && t > 0.23f && t < 0.77f && h < 0.68f;  // costas lisas: o nome e o numero precisam de fundo
          if (pad == "listras") { if ((int)(t * 7) % 2 == 0 && !limpo) cor = 1; if (tres && !limpo) { const float r = t * 7 - (int)(t * 7 + 0.5f); if (std::fabs(r) < 0.13f) cor = 6; } }  // a terceira cor e o friso entre as listras
          else if (pad == "faixa") { if (h > 0.42f && h < 0.60f && !limpo) cor = tres ? (h < 0.495f ? 1 : h > 0.525f ? 6 : 0) : 1; }
          else if (pad == "diagonal") { if (frente && std::fabs(h - 0.22f - t * 0.5f) < 0.09f) cor = 1; }
          else if (pad == "metade") { if (t > 0.5f) cor = 1; }
          else if (pad == "aros") { if (h > 0.12f && !limpo) { const int a = (int)(h * 9); cor = tres ? (a % 3 == 1 ? 6 : a % 3 == 2 ? 1 : 0) : (int)(h * 8) % 2 == 1 ? 1 : 0; } }
        } else if (pad == "mangas" && !goleiro) cor = 1;
        else if (!goleiro && (u < 0.279f || u > 0.721f) && v > 0.31f && v < 0.60f) cor = 1;  // punho da manga
        if (g < 0.92f) cor = 1;  // gola
      } else if (qm[1] > 127) cor = v > 0.188f ? barra : 2;
      else if (qm[2] > 127) cor = v > 0.345f && v < 0.375f ? faixaMeia : 3;
      else if (qm[3] > 127) {
        if (goleiro && v > 0.45f) { cor = v > 0.80f ? 5 : 0; unsigned int t = std::min(255u, (cz[0] + cz[1] + cz[2]) * 125 / 300); cz[0] = cz[1] = cz[2] = t; }
        else pele = true;
      }
      for (int j = 0; j < 3; j++) o[j] = pele ? cz[j] : std::min(255u, cz[j] * tab[cor][j] >> 8);
      o[3] = pele ? 204 : 255;
    }
  }
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W / passo, H / passo, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) for (int j = 0; j < 4; j++) {
    unsigned int t = 0; for (int k = 0; k < passo * passo; k++) t += cheia[((size_t)(y * passo + k / passo) * W + x * passo + k % passo) * 4 + j];
    ((unsigned char*)s->pixels)[y * s->pitch + x * 4 + j] = t / (passo * passo);
  }
  r->GetResource()->SetData(s); feitos[ch] = r; return r;
}

CorpoAtleta::CorpoAtleta(const VisualAtleta &visual, boost::intrusive_ptr<Node> no, boost::shared_ptr<Scene3D> cena, int id) : v(visual) {
  Acervo &a = Tudo(); v.cabeca = clamp(v.cabeca, 0, (int)a.cabecas.size() - 1); const Cabeca &h = a.cabecas[v.cabeca];
  std::vector< std::pair<std::string, Peca> > meu; const bool eu = LePacote(v.pacote, meu);
  boost::intrusive_ptr < Resource<Surface> > uni = Uniforme(v.uniforme), rosto = eu ? boost::intrusive_ptr < Resource<Surface> >() : Imagem(PASTA + h.nome + ".png");
  const bool fios = !h.fios[0].i.empty(); const char *lv = std::getenv("VDC_LEVE"); const bool leve = lv && lv[0] == '1';
  for (int l = 0; l < 4; l++) {  // 0 perto, 1 meio, 2 longe, 3 a sombra
    const int q = std::min(l, 2); const bool s = l == 3;
    boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>(s ? std::string("atleta_sombra") : "atleta_" + (eu ? std::string("eu") : int_to_str(v.cabeca)) + "_" + int_to_str(q))); d->GetResource()->SetDynamic(false);
    Material m = Pano(uni, -3, v.pele, v.cabelo); if (q == 0 && !leve) m.normalTexture = Imagem(std::string(PASTA) + "relevo.jpg");
    Junta(d->GetResource(), m, a.corpo[q]);
    if (eu && !s) for (size_t k = 0; k < meu.size(); k++) Junta(d->GetResource(), Pano(Imagem(meu[k].first), -5, v.pele, v.cabelo), meu[k].second);
    else { const Cabeca &c = s ? a.cabecas[0] : h; Material r = Pano(s ? uni : rosto, -3, v.pele, v.cabelo); Junta(d->GetResource(), r, c.rosto[q], 0, fios && !s ? 0.5f : 1); if (fios && !s) Junta(d->GetResource(), r, h.fios[q], 0.5f, 0.5f); }
    boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject("atleta_" + int_to_str(id) + "_" + int_to_str(l), e_ObjectType_Geometry));
    cena->CreateSystemObjects(g); g->SetGeometryData(d); g->SetPasse(s ? 2 : 1); no->AddObject(g); (s ? sombra : niveis[l]) = g;
  }
  Costas(cena, no, id); Escolhe(1);
}

void CorpoAtleta::Vista(const std::string &uniforme) {
  if (uniforme.empty() || Chave(uniforme) == Chave(v.uniforme)) return; v.uniforme = uniforme;
  for (int l = 0; l < 3; l++) { boost::intrusive_ptr < Resource<GeometryData> > d = niveis[l]->GetGeometryData(); d->resourceMutex.lock(); d->GetResource()->GetTriangleMeshesRef().at(0).material.diffuseTexture = Uniforme(uniforme); d->resourceMutex.unlock(); niveis[l]->OnUpdateGeometryData(); }
  if (costas) { boost::intrusive_ptr < Resource<GeometryData> > d = costas->GetGeometryData(); d->resourceMutex.lock(); d->GetResource()->GetTriangleMeshesRef().at(0).material.tinta[0] = Hex(Cores(uniforme)[5]); d->resourceMutex.unlock(); costas->OnUpdateGeometryData(); }
}

// Nome e numero: letras pousadas sobre a folha das costas, com os mesmos ossos da camisa
void CorpoAtleta::Costas(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, int id) {
  if (v.numero < 1) return; const Costa &c = Tudo().costa; Peca p;
  auto ponto = [&](float x, float z, float u, float w) {
    float a = clamp((x - c.x0) / (c.x1 - c.x0) * (c.nx - 1), 0.0f, c.nx - 1.001f), b = clamp((z - c.z0) / (c.z1 - c.z0) * (c.nz - 1), 0.0f, c.nz - 1.001f); int i = (int)a, j = (int)b; a -= i; b -= j;
    float o[12] = { 0 }; std::map<int, float> peso; for (int k = 0; k < 4; k++) { const float *g = &c.g[((j + k / 2) * c.nx + i + k % 2) * 12], t = (k % 2 ? a : 1 - a) * (k / 2 ? b : 1 - b); for (int q = 0; q < 6; q++) o[q] += g[q] * t; for (int q = 0; q < 3; q++) peso[(int)g[6 + q]] += g[9 + q] * t; }
    std::vector< std::pair<float, int> > l; for (std::map<int, float>::iterator q = peso.begin(); q != peso.end(); ++q) l.push_back(std::make_pair(q->second, q->first)); std::sort(l.rbegin(), l.rend()); l.resize(3, std::make_pair(0.0f, 0)); const float s = l[0].first + l[1].first + l[2].first;
    Vector3 n = Vector3(o[3], o[4], o[5]).GetNormalized(Vector3(0, 1, 0)); const float d = 0.010f;  // folga para as malhas simplificadas
    float r[VERT] = { o[0] + n.coords[0] * d, o[1] + n.coords[1] * d, o[2] + n.coords[2] * d, n.coords[0], n.coords[1], n.coords[2], u, w, 1, 0, 0, (float)l[0].second, (float)l[1].second, (float)l[2].second, l[0].first / s, l[1].first / s, l[2].first / s }; p.v.insert(p.v.end(), r, r + VERT);
  };
  auto letra = [&](float x, float z, float larg, float alt, float u, float w, float du, float dw, int nx, int nz) {  // x: borda esquerda de quem olha
    unsigned int b = p.v.size() / VERT; for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) ponto(x - larg * i / nx, z - alt * j / nz, u + du * i / nx, w + dw * j / nz);
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { unsigned int q = b + j * (nx + 1) + i, k[6] = { q, q + nx + 1, q + 1, q + 1, q + nx + 1, q + nx + 2 }; p.i.insert(p.i.end(), k, k + 6); }
  };
  std::string n = int_to_str(v.numero); const float L = 0.128f, H = 0.20f; for (size_t k = 0; k < n.size(); k++) { int d = n[k] - '0'; letra((n.size() * 0.5f - k) * L * 0.92f + L * 0.04f, 1.315f, L, H, (d % 5) * 102 / 512.0f, (80 + d / 5 * 88) / 256.0f, 102 / 512.0f, 88 / 256.0f, 3, 4); }
  std::string t; for (size_t i = 0; i < v.nome.size(); i++) { unsigned char q = v.nome[i]; if (q == 0xC3 && i + 1 < v.nome.size()) { static const char *sem = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY"; q = sem[(unsigned char)v.nome[++i] & 63]; } if (q >= 'a' && q <= 'z') q -= 32; if ((q >= 'A' && q <= 'Z') || q == ' ') t += (char)q; }
  if (t.size() > 12) { size_t e = t.find_last_of(' '); if (e != std::string::npos) t = t.substr(e + 1); t = t.substr(0, 12); }
  if (!t.empty()) { const float l = std::min(0.027f, 0.24f / t.size()), h = 0.044f; for (size_t k = 0; k < t.size(); k++) if (t[k] != ' ') { int q = t[k] - 'A'; letra((t.size() * 0.5f - k) * l + 0.006f, 1.378f, 0.039f * l / 0.027f, h, (q % 13) * 39 / 512.0f, (q / 13) * 40 / 256.0f, 39 / 512.0f, 40 / 256.0f, 1, 1); } }
  boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>("atleta_costas_" + int_to_str(id))); d->GetResource()->SetDynamic(false);
  Junta(d->GetResource(), Pano(Imagem(std::string(PASTA) + "letras.png"), -4, Hex(Cores(v.uniforme)[5]), Vector3(0)), p);
  costas = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject("atleta_costas_" + int_to_str(id), e_ObjectType_Geometry));
  cena->CreateSystemObjects(costas); costas->SetGeometryData(d); costas->SetPasse(1); no->AddObject(costas);
}

void CorpoAtleta::Escolhe(float f) {
  const char *lv = std::getenv("VDC_LEVE"), *vh = std::getenv("VDC_H"); const bool leve = lv && lv[0] == '1', minimo = leve && vh && atoi(vh) == 540;
  const float k = minimo ? 1.35f : leve ? 1.0f : 0.7f, a = 0.30f * k, b = 0.11f * k; int n = f > a ? 0 : f > b ? 1 : 2;
  if (nivel >= 0 && n != nivel) { const float borda = std::max(n, nivel) == 2 && std::min(n, nivel) >= 1 ? b : a; if (std::abs(n - nivel) == 1 && std::fabs(f - borda) < borda * 0.10f) return; }
  if (n == nivel) return; nivel = n;
  for (int l = 0; l < 3; l++) { if (l == n) niveis[l]->Enable(); else niveis[l]->Disable(); }
  if (costas) { if (n < 2) costas->Enable(); else costas->Disable(); }
}

void CorpoAtleta::Move(const PoseAtleta &j, float z) {
  const Osso *o = Tudo().ossos; std::vector<Matrix4> m(NO); const float g = v.porte; Vector3 q[NO]; Quadro R[NO];
  auto sai = [&](int b, const Quaternion &r, const Vector3 &p, const Vector3 &e) { R[b] = Gira(r, p * z); q[b] = p; m[b] = Poe(R[b], o[b], e * z); };
  auto lugar = [&](int b, int de) { Vector3 d = (o[b].p - o[de].p) * ESC; d.coords[0] *= g; d.coords[1] *= g; return d; };
  const Vector3 T(ESC * g, ESC * g, ESC);
  // tronco: a cintura fica entre o quadril e o peito
  const Vector3 q0 = j.pos[0] + j.giro[0] * Vector3(0, 0, -0.01f), q1 = j.pos[1] + j.giro[1] * Vector3(0, 0, -0.16f);
  sai(1, j.giro[0], q0, T); m[0] = m[1]; const Matrix4 peito = Poe(Gira(j.giro[1], q1 * z), o[1], T * z);
  m[2] = Meio(m[1], peito, 0.45f); m[3] = Meio(m[1], peito, 0.85f); m[4] = peito;
  // pescoco divide o giro com a cabeca
  const Quaternion pg = j.giro[1].GetSlerped(0.5f, j.giro[2]); const Vector3 pc = q1 + j.giro[1] * lugar(5, 1); sai(5, pg, pc, Vector3(ESC * (0.5f + g * 0.5f), ESC * (0.5f + g * 0.5f), ESC));
  const Vector3 cb = pc + pg * ((o[6].p - o[5].p) * ESC), ec(ESC * v.rosto, ESC, ESC * (2 - v.rosto)); sai(6, j.giro[2], cb, ec); sai(7, j.giro[2], cb + j.giro[2] * Vezes(o[7].p - o[6].p, ec) + j.giro[2] * Vector3(0, -v.queixo * 0.35f, -v.queixo), ec);
  // bracos: o ombro sobe um pouco junto com o braco
  for (int k = 0; k < 2; k++) {
    const int c = k ? 12 : 8, a = c + 1, e = c + 2, h = c + 3, s = k ? 5 : 3, t = s + 1; const float l = k ? -1.0f : 1.0f;
    Vector3 de(0.72f * l, 0, -0.694f), pa = j.giro[1].GetInverse() * (j.giro[s] * Vector3(0, 0, -1)), eixo = de.GetCrossProduct(pa); const float se = eixo.GetLength(), ang = std::atan2(se, de.GetDotProduct(pa)); Quaternion sobe(0, 0, 0, 1);
    if (se > 0.001f) sobe.SetAngleAxis(clamp(ang * 0.20f, 0.0f, 0.45f), eixo * (1 / se));
    const Quaternion cg = j.giro[1] * sobe; const Vector3 pcl = q1 + j.giro[1] * lugar(c, 1); sai(c, cg, pcl, T);
    Vector3 d = lugar(a, c); d.coords[0] -= 0.012f * l; d.coords[1] -= 0.012f; d.coords[2] += 0.030f;
    const Vector3 ombro = pcl + cg * d, eg(o[a].esc.coords[0] * g, o[a].esc.coords[1] * g, o[a].esc.coords[2]); sai(a, j.giro[s], ombro, eg);
    const Vector3 cot = ombro + j.giro[s] * Vector3(0, 0, -(o[e].p - o[a].p).GetLength() * o[a].esc.coords[2]); sai(e, j.giro[t], cot, Vector3(o[e].esc.coords[0] * g, o[e].esc.coords[1] * g, o[e].esc.coords[2]));
    sai(h, j.giro[t] * j.mao[k], cot + j.giro[t] * Vector3(0, 0, -(o[h].p - o[e].p).GetLength() * o[e].esc.coords[2]), o[h].esc);
  }
  for (int k = 0; k < 2; k++) {
    const int c = k ? 20 : 16, s = k ? 10 : 7; const Vector3 gg(g, g, 1); sai(c, j.giro[s], j.pos[s], Vezes(o[c].esc, gg)); sai(c + 1, j.giro[s + 1], j.pos[s + 1], Vezes(o[c + 1].esc, gg)); sai(c + 2, j.giro[s + 2], j.pos[s + 2], o[c + 2].esc);
    Quaternion r; r.SetAngleAxis(j.dedos[k], Vector3(1, 0, 0)); sai(c + 3, j.giro[s + 2] * r, j.pos[s + 2] + j.giro[s + 2] * Vezes(o[c + 3].giro * (o[c + 3].p - o[c + 2].p), o[c + 2].esc), o[c + 3].esc);
  }
  if (nivel >= 0) niveis[nivel]->SetBoneMatrices(m); sombra->SetBoneMatrices(m); if (costas && nivel < 2) costas->SetBoneMatrices(m);
}
