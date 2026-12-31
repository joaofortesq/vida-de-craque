// Vida de Craque: cenarios de futebol e torcida. GPL v3.
#include "cenario.hpp"

#ifndef GPFB_HEADLESS

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>

#include <SDL.h>

#include "base/log.hpp"
#include "base/geometry/trianglemeshutils.hpp"
#include "carreira/carreira.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "player/humanoid/atleta.hpp"
#include "scene/objectfactory.hpp"
#include "systems/graphics/rendering/interface_renderer3d.hpp"

namespace {

bool Arquivo(const std::string &n, std::vector<char> &d) {
  SDL_RWops *f = SDL_RWFromFile(n.c_str(), "rb"); if (!f) return false;
  Sint64 t = SDL_RWsize(f); d.resize(t > 0 ? (size_t)t : 0); size_t k = 0;
  while (k < d.size()) { size_t q = SDL_RWread(f, &d[k], 1, d.size() - k); if (!q) break; k += q; }
  SDL_RWclose(f); return k == d.size() && k > 0;
}

struct Leitor {
  const std::vector<char> &d; size_t p = 0; bool ruim = false;
  explicit Leitor(const std::vector<char> &x) : d(x) {}
  const char *Pega(size_t n) { static const char zero[64] = { 0 }; if (n > d.size() || p > d.size() - n) { ruim = true; return n <= sizeof(zero) ? zero : 0; } const char *r = &d[0] + p; p += n; return r; }
  int I() { int v; memcpy(&v, Pega(4), 4); return v; }
  template <class T> std::vector<T> V(int n) { std::vector<T> v; if (n < 0 || n > 8000000) { ruim = true; return v; } if (!n) return v; const char *q = Pega((size_t)n * sizeof(T)); if (ruim) return std::vector<T>(); v.resize(n); memcpy(&v[0], q, (size_t)n * sizeof(T)); return v; }
};

boost::intrusive_ptr < Resource<Surface> > Imagem(const std::string &n) { return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(n, true, true); }

// sorteio proprio: o do motor decide lances e nao pode mudar de sequencia
unsigned int g_semente = 1;
float Sorte() { g_semente ^= g_semente << 13; g_semente ^= g_semente >> 17; g_semente ^= g_semente << 5; return (g_semente & 0xffffff) / 16777216.0f; }

boost::intrusive_ptr<Geometry> Cria(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, const std::string &nome, boost::intrusive_ptr < Resource<GeometryData> > dados) {
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
  cena->CreateSystemObjects(g); g->SetGeometryData(dados); g->SetLocalMode(e_LocalMode_Absolute); no->AddObject(g); return g;
}

struct Corpo { std::vector<unsigned int> id; std::vector<float> uv, camisa, pose[2]; int n = 0; };  // pose: sentado e em pe; por ponto: posicao, normal, festa, palmas

bool LeCorpos(std::vector<Corpo> &c) {
  std::vector<char> d; if (!Arquivo("media/estadios/publico.bin", d)) return false;
  Leitor f(d); if (memcmp(f.Pega(4), "VDT1", 4) != 0) return false;
  int q = f.I(); if (f.ruim || q < 1 || q > 32) return false; c.resize(q);
  for (Corpo &k : c) { k.n = f.I(); int ni = f.I(); k.id = f.V<unsigned int>(ni); k.uv = f.V<float>(k.n * 2); k.camisa = f.V<float>(k.n); for (int p = 0; p < 2; p++) k.pose[p] = f.V<float>(k.n * 12); if (f.ruim) return false; for (unsigned int i : k.id) if (i >= (unsigned int)k.n) return false; }
  return true;
}

Vector3 CorSolta() {  // roupa de quem nao veio com a camisa do time
  static const char *c[] = { "#f1efe8", "#23252e", "#6d7278", "#2f3b57", "#a33a24", "#d9c08a", "#4c6b4a", "#7fa6c9", "#5a3d2c", "#c9c4b6", "#8f2f45", "#e0a13a" };
  return CorpoAtleta::Cor(c[(int)(Sorte() * 11.99f)]) * (0.75f + Sorte() * 0.4f);
}

}

std::string Cenario::Escolha() {
  static const char *ok[] = { "bairro", "municipal", "grande", "ct" };
  const char *e = std::getenv("VDC_CENARIO"); const char *t = std::getenv("TRAINING_MODE"); std::string s = e && *e ? e : !Carreira::Get().Ligada() && t && t[0] == '1' ? "ct" : Carreira::Get().Cena();
  if (!g_campo.cenarios) return "classico";
  for (const char *o : ok) if (s == o) return s;
  return "classico";
}

bool Cenario::Carrega(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, const std::string &uniformeCasa, const std::string &uniformeFora) {
  const std::string qual = Escolha(); g_campo.cenario = false; if (qual == "classico") return false;
  std::vector<char> d; if (!Arquivo("media/estadios/" + qual + ".bin", d)) { Log(e_Warning, "Cenario", "Carrega", "sem o arquivo de " + qual + ": segue o estadio classico"); return false; }
  Leitor f(d); if (memcmp(f.Pega(4), "VDE1", 4) != 0) { Log(e_Warning, "Cenario", "Carrega", "arquivo de outra versao: " + qual); return false; }
  const int E = GetTriangleMeshElementCount(); if (E < 7) return false;

  std::vector<Material> mats(std::max(0, std::min(64, f.I())));
  for (Material &m : mats) {
    std::string n(f.Pega(16)); m.shininess = 0.1f; m.specular_amount = 0.05f; m.self_illumination = Vector3(0, 0, 1);
    if (n == "grade") { m.diffuseTexture = Imagem("media/estadios/grade.png"); m.self_illumination = Vector3(0, 0, 2); }
    else if (n[0] == 'x') { m.diffuseTexture = Imagem("media/cidade/" + n + ".png"); m.self_illumination = Vector3(0, 0, 2); }
    else if (n == "placas" || n == "cadeiras") { m.diffuseTexture = Imagem("media/estadios/" + (n == "placas" ? n + Carreira::Get().Placas() : n) + ".png"); m.normalTexture = Imagem("media/cidade/lison.png"); }
    else { m.diffuseTexture = Imagem("media/cidade/" + (n == "liso" ? "liso.png" : n + ".jpg")); m.normalTexture = Imagem("media/cidade/" + (n == "liso" ? "lison.png" : "n" + n.substr(1) + ".jpg")); }
  }
  const int np = f.I();
  for (int p = 0; p < np && !f.ruim; p++) {
    int m = f.I(), n = f.I(), ni = f.I(); if (m < 0 || m >= (int)mats.size() || n < 0 || n > 400000) { f.ruim = true; break; }
    const unsigned char *v = (const unsigned char*)f.Pega((size_t)n * 32); std::vector<unsigned int> id = f.V<unsigned int>(ni); if (f.ruim || !v) break;
    float *o = new float[(size_t)n * 3 * E]; memset(o, 0, sizeof(float) * n * 3 * E); float longe = 0;
    for (int i = 0; i < n; i++) {
      const unsigned char *b = v + (size_t)i * 32; float x[5]; unsigned short c[3]; memcpy(x, b, 20); memcpy(c, b + 20, 6); const signed char *nn = (const signed char*)(b + 26);
      for (int j = 0; j < 3; j++) { o[i * 3 + j] = x[j]; o[(n + i) * 3 + j] = nn[j] / 127.0f; o[(3 * n + i) * 3 + j] = c[j] / 65535.0f * 4.0f; o[(4 * n + i) * 3 + j] = b[29 + j] / 255.0f; }
      o[(2 * n + i) * 3] = x[3]; o[(2 * n + i) * 3 + 1] = x[4]; longe += std::sqrt(x[0] * x[0] + x[1] * x[1]) / n;
    }
    boost::intrusive_ptr < Resource<GeometryData> > dados(new Resource<GeometryData>("cenario_" + int_to_str(p))); dados->GetResource()->AddTriangleMesh(mats[m], o, n * 3 * E, id);
    Cria(cena, no, (longe > 105 ? "torcida_fundo_" : "cenario_") + int_to_str(p), dados);  // o que esta longe nao faz sombra no campo
  }
  if (f.ruim) { Log(e_Warning, "Cenario", "Carrega", "arquivo incompleto: " + qual); return false; }

  // ---- torcida ----
  const char *lv = std::getenv("VDC_LEVE"), *lh = std::getenv("VDC_H"); const bool alta = !(lv && lv[0] == '1'), leve = !alta && lh && atoi(lh) == 540;
  std::vector<Corpo> corpos; const bool comMalha = LeCorpos(corpos);
  float cheio = clamp(Carreira::Get().Publico(), 0.0f, 1.0f) * (leve ? 0.72f : alta ? 1.0f : 0.88f); if (qual == "bairro") cheio = std::min(1.0f, cheio * 1.15f);
  alcance = leve ? 13.0f : alta ? 34.0f : 21.0f; if (qual == "bairro") alcance *= 1.5f;
  const std::vector<std::string> kit[2] = { CorpoAtleta::Cores(uniformeCasa), CorpoAtleta::Cores(uniformeFora) }; const bool emCasa = Carreira::Get().EmCasa();
  Material foto, malha; foto.diffuseTexture = Imagem("media/estadios/publico.png"); foto.normalTexture = Imagem("media/estadios/publico_m.png"); foto.self_illumination = Vector3(-7, 0, 3); foto.shininess = 0.08f; foto.specular_amount = 0;
  malha = foto; malha.diffuseTexture = Imagem("media/estadios/publico3d.png"); malha.normalTexture = boost::intrusive_ptr < Resource<Surface> >(); malha.self_illumination = Vector3(-8, 0, 3);
  g_semente = 2463534242u; const int nb = f.I(); int grandes = 0;
  for (int b = 0; b < nb; b++) {
    int n = f.I(), n1 = f.I(), n2 = f.I(), np_ = alta ? n2 : n1; std::vector<float> s = f.V<float>(n * 6); if (f.ruim) { Log(e_Warning, "Cenario", "Carrega", "lista de lugares incompleta"); break; }
    struct Pessoa { float x, y, z, ang, luz, semente, lado; bool pe; Vector3 cor; int foto; float esc; }; std::vector<Pessoa> gente[2];  // 0 pode chegar perto da camera, 1 sempre longe
    for (int i = 0; i < n; i++) {
      const float *q = &s[i * 6]; float r = Sorte(), t = Sorte(), u = Sorte(), w = Sorte(), k = Sorte(), h = Sorte(); Vector3 solta = CorSolta(); if (r > cheio) continue;
      int cod = (int)(q[5] + 0.5f), setor = cod & 3; Pessoa p; p.x = q[0]; p.y = q[1]; p.z = q[2]; p.ang = q[3]; p.luz = q[4] * (0.88f + 0.24f * h); p.pe = cod >= 4; p.semente = 0.001f + 0.997f * t; p.foto = (int)(u * 15.99f); p.esc = 0.95f + 0.11f * k;
      const bool visita = setor == 1; p.lado = visita == emCasa ? 1.0f : 0.0f;  // jogando fora, a torcida da casa e a do adversario
      const float doTime = qual == "bairro" ? 0.18f : visita ? 0.76f : qual == "grande" ? 0.56f : 0.46f; const std::vector<std::string> &c = kit[p.lado > 0.5f ? 1 : 0];
      p.cor = w < doTime ? CorpoAtleta::Cor(c[w < doTime * 0.74f ? 0 : 1]) * (0.70f + 0.42f * k) : w < doTime + 0.55f * (1 - doTime) ? Vector3(-1, 0, 0) : solta;
      gente[i < np_ && comMalha ? 0 : 1].push_back(p); pessoas++;
    }
    for (int g = 0; g < 2; g++) {
      const std::vector<Pessoa> &l = gente[g]; const int m = l.size(); if (!m) continue; Bloco bl; Vector3 lo(1e9f), hi(-1e9f);
      { // foto: um retangulo por pessoa
        const int nv = m * 4; float *o = new float[(size_t)nv * 3 * E]; memset(o, 0, sizeof(float) * nv * 3 * E); std::vector<unsigned int> id;
        for (int i = 0; i < m; i++) {
          const Pessoa &p = l[i]; bl.meio += Vector3(p.x, p.y, p.z + 1) / (float)m;
          for (int c = 0; c < 4; c++) {
            const int a = i * 4 + c; const float cu = c == 1 || c == 2, cv = c > 1;
            const float x[21] = { p.x, p.y, p.z + (cv ? 2.2f : 0.0f),  // em cima so para a caixa de corte do motor; o programa desconta
              std::cos(p.ang), std::sin(p.ang), p.esc, cu, cv, (float)p.foto, p.pe ? 1.0f : 0.0f, 0, 0, 0, 0, 0, p.cor.coords[0], p.cor.coords[1], p.cor.coords[2], p.semente, p.lado, p.luz };
            for (int e = 0; e < 7; e++) memcpy(o + (e * nv + a) * 3, x + e * 3, 12);
          }
          const unsigned int a = i * 4, t[6] = { a, a + 1, a + 2, a, a + 2, a + 3 }; id.insert(id.end(), t, t + 6);
        }
        boost::intrusive_ptr < Resource<GeometryData> > dd(new Resource<GeometryData>("torcida_f" + int_to_str(b * 2 + g))); dd->GetResource()->AddTriangleMesh(foto, o, nv * 3 * E, id);
        bl.longe = Cria(cena, no, "torcida_f" + int_to_str(b * 2 + g), dd);
      }
      if (!g) {
        std::vector<int> qual_; int nv = 0; size_t ni = 0; for (const Pessoa &p : l) { int k = p.foto % corpos.size(); qual_.push_back(k); nv += corpos[k].n; ni += corpos[k].id.size(); }
        float *o = new float[(size_t)nv * 3 * E]; memset(o, 0, sizeof(float) * nv * 3 * E); std::vector<unsigned int> id; id.reserve(ni); int a0 = 0;
        for (int i = 0; i < m; i++) {
          const Pessoa &p = l[i]; const Corpo &k = corpos[qual_[i]]; const float g0 = p.ang + 1.5707963f, c = std::cos(g0) * p.esc, q = std::sin(g0) * p.esc; const std::vector<float> &v = k.pose[p.pe ? 1 : 0];  // o modelo olha para -y
          for (int j = 0; j < k.n; j++) {
            const int a = a0 + j; auto gira = [&](int e, int bloco, bool soma) { const float *w = &v[(size_t)(e * k.n + j) * 3]; float *z = o + ((size_t)bloco * nv + a) * 3; z[0] = c * w[0] - q * w[1] + (soma ? p.x : 0); z[1] = q * w[0] + c * w[1] + (soma ? p.y : 0); z[2] = w[2] * p.esc + (soma ? p.z : 0); };
            gira(0, 0, true); gira(1, 1, false); gira(2, 3, false); gira(3, 4, false);
            float *u = o + ((size_t)2 * nv + a) * 3; u[0] = k.uv[j * 2]; u[1] = k.uv[j * 2 + 1]; u[2] = (k.camisa[j] > 0.5f ? -2.0f : -1.0f) - 0.39f * clamp(v[(size_t)j * 3 + 2] / 1.8f, 0.0f, 1.0f);
            const float x[6] = { p.cor.coords[0], p.cor.coords[1], p.cor.coords[2], p.semente, p.lado, p.luz }; memcpy(o + ((size_t)5 * nv + a) * 3, x, 12); memcpy(o + ((size_t)6 * nv + a) * 3, x + 3, 12);
          }
          for (unsigned int t : k.id) id.push_back(a0 + t); a0 += k.n;
        }
        boost::intrusive_ptr < Resource<GeometryData> > dd(new Resource<GeometryData>("torcida_m" + int_to_str(b))); dd->GetResource()->AddTriangleMesh(malha, o, nv * 3 * E, id);
        bl.perto = Cria(cena, no, "torcida_m" + int_to_str(b), dd); bl.perto->Disable(); grandes += m;
      }
      blocos.push_back(bl);
    }
  }
  g_campo.cenario = true; g_campo.sobra = qual == "grande" ? 0.42f : qual == "municipal" ? 0.60f : 0.80f;
  printf("CENARIO %s: %d pecas, %d pessoas (%d com malha), alcance %.0f m\n", qual.c_str(), np, pessoas, grandes, alcance);
  return true;
}

void Cenario::Olha(const Vector3 &camera) {
  for (Bloco &b : blocos) {
    if (!b.perto) continue;
    const float d = (b.meio - camera).GetLength(); const bool quer = d < alcance + 6.0f + (b.deTao ? 3.0f : 0.0f);  // folga para nao ficar trocando
    if (quer == b.deTao) continue;
    b.deTao = quer; if (quer) { b.perto->Enable(); b.longe->Disable(); } else { b.longe->Enable(); b.perto->Disable(); }
  }
}

void Cenario::Tempo(float s, float agito) {
  float *t = g_campo.torcida; t[0] = std::fmod(s, 3600.0f); t[1] += (clamp(agito, 0.0f, 1.0f) - t[1]) * 0.02f;
  static float antes = 0; float dt = clamp(s - antes, 0.0f, 0.5f); antes = s; t[3] = std::min(999.0f, t[3] + dt); t[6] = std::min(999.0f, t[6] + dt);
}
void Cenario::Gol(bool casa) { printf("TORCIDA gol: comemora a torcida %s\n", casa ? "do Pinhal" : "adversaria"); g_campo.torcida[3] = 0; g_campo.torcida[4] = casa ? 0.0f : 1.0f; }
void Cenario::Quase(bool casa) { if (g_campo.torcida[3] < 12) return; g_campo.torcida[6] = 0; g_campo.torcida[7] = casa ? 0.0f : 1.0f; }

#else
std::string Cenario::Escolha() { return "classico"; }
#endif
