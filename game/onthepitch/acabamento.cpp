// Vida de Craque: acabamento do campo. GPL v3.
#include "acabamento.hpp"

#ifndef GPFB_HEADLESS

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "base/geometry/trianglemeshutils.hpp"
#include "gamedefines.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "proceduralpitch.hpp"
#include "scene/objectfactory.hpp"
#include "systems/graphics/rendering/interface_renderer3d.hpp"

namespace {

boost::intrusive_ptr < Resource<Surface> > Imagem(const std::string &n) { return ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch(n, true, true); }
float Suave(float a, float b, float x) { x = clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }

struct Malha {  // por ponto: posicao, normal, textura, tangente, bitangente
  std::vector<Vector3> v[5]; std::vector<unsigned int> id;
  unsigned int P(const Vector3 &p, const Vector3 &n, const Vector3 &uv, const Vector3 &t = Vector3(1, 0, 0), const Vector3 &b = Vector3(0, 1, 0)) { const Vector3 *q[5] = { &p, &n, &uv, &t, &b }; for (int i = 0; i < 5; i++) v[i].push_back(*q[i]); return v[0].size() - 1; }
  void Q(unsigned int a, unsigned int b, unsigned int c, unsigned int d) { const unsigned int t[6] = { a, b, c, a, c, d }; id.insert(id.end(), t, t + 6); }
  boost::intrusive_ptr < Resource<GeometryData> > Dados(const std::string &nome, const Material &m, bool mexe) {
    const int E = GetTriangleMeshElementCount(), n = v[0].size(); float *o = new float[(size_t)n * 3 * E]; memset(o, 0, sizeof(float) * n * 3 * E);
    for (int e = 0; e < 5 && e < E; e++) for (int i = 0; i < n; i++) for (int j = 0; j < 3; j++) o[(e * n + i) * 3 + j] = v[e][i].coords[j];
    boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>(nome)); if (mexe) d->GetResource()->SetDynamic(true); d->GetResource()->AddTriangleMesh(m, o, n * 3 * E, id); return d;
  }
};

boost::intrusive_ptr<Geometry> Poe(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, const std::string &nome, boost::intrusive_ptr < Resource<GeometryData> > d) {
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry));
  cena->CreateSystemObjects(g); g->SetGeometryData(d); g->SetLocalMode(e_LocalMode_Absolute); no->AddObject(g); return g;
}

struct Corpos { std::map<int, std::vector<Vector3> > g; std::map<int, int> f; };
Corpos g_corpos;

}

bool Acabamento::Comeca(const std::string &cenario) {
  ligado = g_campo.relvas && g_campo.cenario; g_campo.relva = ligado; g_corpos = Corpos(); if (!ligado) return false;
  terra = cenario == "bairro"; const char *lv = std::getenv("VDC_LEVE"), *lh = std::getenv("VDC_H"); const bool alta = !(lv && lv[0] == '1'), leve = !alta && lh && atoi(lh) == 540;
  teto = leve ? 28 : alta ? 90 : 56; tetoRisco = leve ? 12 : alta ? 40 : 24;
  const float par[4][6] = { { 0.80f, 1.10f, 0.0f, 0.42f, 0.185f, 0.070f }, { 0.97f, 0.95f, 1.15f, 0.24f, 0.145f, 0.070f }, { 1.0f, 0.78f, 1.45f, 0.20f, 0.13f, 0.065f }, { 0.96f, 0.90f, 0.95f, 0.24f, 0.15f, 0.075f } };
  memcpy(g_campo.relvaPar, par[cenario == "bairro" ? 0 : cenario == "municipal" ? 1 : cenario == "grande" ? 2 : 3], sizeof(g_campo.relvaPar));
  return true;
}

void Acabamento::Gramado(boost::intrusive_ptr<Node> campo) {
  std::list < boost::intrusive_ptr<Geometry> > l; campo->GetObjects<Geometry>(e_ObjectType_Geometry, l);
  for (auto &g : l) for (MaterializedTriangleMesh &m : g->GetGeometryData()->GetResource()->GetTriangleMeshesRef()) {  // o arquivo do campo fica guardado entre uma partida e outra: desligado, volta ao que era
    { // cada quadro do campo passa a usar a textura de 0 a 1: assim a borda nao se mistura com a do lado oposto. Tirar inteiros nao muda nada no gramado antigo
      const int n = m.verticesDataSize / GetTriangleMeshElementCount() / 3; float *t = m.vertices + (size_t)n * 6, meio[2] = { 0, 0 }; for (int i = 0; i < n; i++) for (int k = 0; k < 2; k++) meio[k] += t[i * 3 + k] / n;
      for (int k = 0; k < 2; k++) { const float inteiro = std::floor(meio[k]); for (int i = 0; i < n; i++) t[i * 3 + k] -= inteiro; }
    }
    if (ligado) { m.material.self_illumination = Vector3(0, 0, 4); m.material.illuminationTexture = Imagem("media/campo/grama.png"); } else if (m.material.self_illumination.coords[2] > 3) { m.material.self_illumination = Vector3(0); m.material.illuminationTexture = boost::intrusive_ptr < Resource<Surface> >(); } }
}

// Cubo inflado em esfera: seis faces iguais, sem polo, para os gomos nao esticarem. A tabela de faces e a de ferramentas/campo/texturas.py
boost::intrusive_ptr<Geometry> Acabamento::Bola(boost::shared_ptr<Scene3D> cena) {
  const Vector3 F[6][3] = { { Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1) }, { Vector3(-1, 0, 0), Vector3(0, -1, 0), Vector3(0, 0, 1) }, { Vector3(0, 1, 0), Vector3(-1, 0, 0), Vector3(0, 0, 1) }, { Vector3(0, -1, 0), Vector3(1, 0, 0), Vector3(0, 0, 1) }, { Vector3(0, 0, 1), Vector3(0, 1, 0), Vector3(-1, 0, 0) }, { Vector3(0, 0, -1), Vector3(0, 1, 0), Vector3(1, 0, 0) } };
  Malha m; const int N = 8; const float folga = 4 / 256.0f;
  for (int f = 0; f < 6; f++) { const unsigned int b = m.v[0].size();
    for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
      const float s = i / (float)N, t = j / (float)N, u = std::tan((s * 2 - 1) * pi / 4), w = std::tan((t * 2 - 1) * pi / 4); const Vector3 d = (F[f][0] + F[f][1] * u + F[f][2] * w).GetNormalized();
      const Vector3 tg = (F[f][1] - d * d.GetDotProduct(F[f][1])).GetNormalized(), bt = (F[f][2] - d * d.GetDotProduct(F[f][2])).GetNormalized();
      m.P(d * 0.11f, d, Vector3((f % 3 + folga + s * (1 - 2 * folga)) / 3.0f, (f / 3 + 1 - folga - t * (1 - 2 * folga)) / 2.0f, 0), tg, bt);
    }
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const unsigned int a = b + j * (N + 1) + i; m.Q(a, a + 1, a + N + 2, a + N + 1); }
  }
  Material mt; mt.diffuseTexture = Imagem("media/campo/bola.png"); mt.normalTexture = Imagem("media/campo/bola_n.png"); mt.shininess = 0.28f; mt.specular_amount = 0.10f; mt.self_illumination = Vector3(0, 0, 0.0f);
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject("bola_nova", e_ObjectType_Geometry));
  cena->CreateSystemObjects(g); g->SetGeometryData(m.Dados("bola_nova", mt, false)); g->SetLocalMode(e_LocalMode_Absolute); return g;
}

boost::intrusive_ptr<Node> Acabamento::Traves(boost::shared_ptr<Scene3D> cena) {
  boost::intrusive_ptr<Node> no(new Node("traves")); no->SetLocalMode(e_LocalMode_Absolute);
  Material ferro; ferro.diffuseTexture = Imagem("media/objects/stadiums/white.png"); ferro.shininess = 0.35f; ferro.specular_amount = 0.12f; ferro.self_illumination = Vector3(0);
  Malha m; const int L = 14; const float R = 0.06f;  // o mesmo encosto que a fisica usa para a bola, 7 cm, com a tinta um pouco para dentro
  auto cano = [&](const Vector3 &a, const Vector3 &b, const Vector3 &x, const Vector3 &y, float r) { const unsigned int p = m.v[0].size(); for (int k = 0; k < 2; k++) for (int i = 0; i <= L; i++) { const float g = 2 * pi * i / L; const Vector3 n = x * std::cos(g) + y * std::sin(g); m.P((k ? b : a) + n * r, n, Vector3(0.5f, 0.5f, 0)); } for (int i = 0; i < L; i++) m.Q(p + i, p + i + 1, p + L + 2 + i, p + L + 1 + i); };
  for (int l = 0; l < 2; l++) { const float s = l ? 1.0f : -1.0f, X = s * pitchHalfW, F = s * (pitchHalfW + goalDepth);
    for (int k = 0; k < 2; k++) { const float y = k ? goalHalfWidth : -goalHalfWidth; cano(Vector3(X, y, 0), Vector3(X, y, goalHeight + R * 0.9f), Vector3(1, 0, 0), Vector3(0, 1, 0), R); }
    cano(Vector3(X, -goalHalfWidth - R * 0.95f, goalHeight), Vector3(X, goalHalfWidth + R * 0.95f, goalHeight), Vector3(0, 0, 1), Vector3(1, 0, 0), R);
    (void)F;
  }
  Poe(cena, no, "traves_novas", m.Dados("traves_novas", ferro, false));
  Material fio; fio.diffuseTexture = ferro.diffuseTexture; fio.shininess = 0.1f; fio.specular_amount = 0; fio.self_illumination = Vector3(0, 0, 5);
  for (int l = 0; l < 2; l++) {
    const float s = l ? 1.0f : -1.0f, X0 = s * (pitchHalfW + 0.05f), X1 = s * (pitchHalfW + goalDepth), W = goalHalfWidth, H = goalHeight; Pano &q = pano[l]; q = Pano(); Malha r;
    // canto, lado, altura, normal para fora, divisoes; os panos dividem as bordas, por isso balancam juntos o bastante
    struct Face { Vector3 o, u, v, n; int a, b; float mu, mv; int tipo; } fs[4] = {
      { Vector3(X1, -W, 0), Vector3(0, 2 * W, 0), Vector3(0, 0, H), Vector3(s, 0, 0), 30, 10, 60, 20, 0 },
      { Vector3(X0, -W, H), Vector3(0, 2 * W, 0), Vector3(X1 - X0, 0, 0), Vector3(0, 0, 1), 30, 10, 60, 20, 1 },
      { Vector3(X0, -W, 0), Vector3(X1 - X0, 0, 0), Vector3(0, 0, H), Vector3(0, -1, 0), 10, 10, 20, 20, 2 },
      { Vector3(X0, W, 0), Vector3(X1 - X0, 0, 0), Vector3(0, 0, H), Vector3(0, 1, 0), 10, 10, 20, 20, 2 } };
    for (const Face &f : fs) { const unsigned int b0 = r.v[0].size();
      for (int j = 0; j <= f.b; j++) for (int i = 0; i <= f.a; i++) {
        const float u = i / (float)f.a, v = j / (float)f.b; Ponto p; p.normal = f.n; p.base = f.o + f.u * u + f.v * v;
        const float meio = std::sin(u * pi) * std::sin(v * pi); if (f.tipo == 1) p.base.coords[2] -= 0.09f * meio; else p.base += f.n * (0.05f * std::sin(v * pi) * std::sin(u * pi)) ;  // pano frouxo: o teto cede, os lados estufam
        const float frente = (f.tipo == 0 ? 1.0f : f.tipo == 1 ? v : u) * goalDepth, chao = f.tipo == 1 ? 1.0f : v * H; p.solto = Suave(0, 0.45f, frente) * (0.35f + 0.65f * Suave(0, 0.5f, chao)) * (f.tipo == 1 ? 1.0f : 1.0f - 0.45f * Suave(H - 0.35f, H, chao));
        const int k = b0 + j * (f.a + 1) + i; p.viz[0] = i ? k - 1 : -1; p.viz[1] = i < f.a ? k + 1 : -1; p.viz[2] = j ? k - f.a - 1 : -1; p.viz[3] = j < f.b ? k + f.a + 1 : -1; q.pontos.push_back(p);
        r.P(p.base, f.n, Vector3(u * f.mu, v * f.mv, 0), Vector3(f.mu, f.mv, 0));
      }
      for (int j = 0; j < f.b; j++) for (int i = 0; i < f.a; i++) { const unsigned int k = b0 + j * (f.a + 1) + i; r.Q(k, k + 1, k + f.a + 2, k + f.a + 1); }
    }
    q.malha = Poe(cena, no, "rede_nova", r.Dados("rede_nova_" + int_to_str(l), fio, true));
  }
  return no;
}

void Acabamento::Corpo(int quem, const Vector3 *t, const Vector3 *p, const Vector3 &quadril, int funcao) {
  if (!g_campo.relva) return;
  std::vector<Vector3> &v = g_corpos.g[quem]; v.assign(t, t + 2); v.insert(v.end(), p, p + 2); v.push_back(quadril); g_corpos.f[quem] = funcao;
}

void Acabamento::Marca(std::vector<float> &o, const Vector3 &c, const Vector3 &u, const Vector3 &v, float tipo, float forca, const Vector3 &tom) {
  static const float k[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
  for (int i = 0; i < 6; i++) { const Vector3 p = c + u * k[i][0] + v * k[i][1]; const float x[10] = { p.coords[0], p.coords[1], 0.006f, k[i][0], k[i][1], tipo, forca, tom.coords[0], tom.coords[1], tom.coords[2] }; o.insert(o.end(), x, x + 10); }
}

void Acabamento::Solta(const Vector3 &onde, const Vector3 &rumo, int quantos, float forca) {
  if (fabs(onde.coords[0]) > pitchFullHalfW - 0.5f || fabs(onde.coords[1]) > pitchFullHalfH - 0.5f) return;
  const float barro = TerraNoCampo(onde.coords[0], onde.coords[1]);
  for (int i = 0; i < quantos && (int)pedacos.size() < (g_efeitos.nivel >= 1 ? teto / 2 : teto); i++) {
    Pedaco p; const float a = Sorte() * 2 * pi, r = Sorte(); p.p = onde.Get2D() + Vector3(std::cos(a), std::sin(a), 0) * (0.10f * r) + Vector3(0, 0, 0.02f);
    p.v = rumo.Get2D() * (0.12f + 0.38f * Sorte()) + Vector3(std::cos(a), std::sin(a), 0) * (0.35f + 0.9f * Sorte()) * forca + Vector3(0, 0, (0.9f + 1.9f * Sorte()) * forca);
    p.giro = a; p.roda = (Sorte() - 0.5f) * 22; p.tam = 0.6f + 0.8f * Sorte(); p.vida = 0.75f + 0.55f * Sorte(); p.terra = Sorte() < barro; pedacos.push_back(p);
  }
}

void Acabamento::Risca(const Vector3 &a, const Vector3 &b, float largura, float forca) {
  if ((int)riscos.size() >= tetoRisco) riscos.pop_front();
  Risco r; r.a = a.Get2D(); r.b = b.Get2D(); r.largura = largura; r.forca = forca; r.idade = 0; riscos.push_back(r);
}

// O pano acompanha a bola enquanto ela o empurra e depois volta balancando. A bola nao sente nada disso: quem a segura e Ball
void Acabamento::Rede(const Vector3 &bola, float dt) {
  for (int l = 0; l < 2; l++) { Pano &q = pano[l]; if (!q.malha) continue;
    const bool perto = (l ? bola.coords[0] : -bola.coords[0]) > pitchHalfW + 0.02f && fabs(bola.coords[0]) < pitchHalfW + goalDepth + 1.6f && fabs(bola.coords[1]) < goalHalfWidth + 1.2f && bola.coords[2] < goalHeight + 1.2f && bolaVel.GetLength() < 80;
    float folga[4] = { 0, 0, 0, 0 };  // quanto a bola passou de cada pano: fundo, teto, lados
    if (perto) { folga[0] = fabs(bola.coords[0]) - (pitchHalfW + goalDepth) + 0.11f; folga[1] = bola.coords[2] - goalHeight + 0.11f; folga[2] = -bola.coords[1] - goalHalfWidth + 0.11f; folga[3] = bola.coords[1] - goalHalfWidth + 0.11f; }
    const bool empurra = folga[0] > 0.005f || folga[1] > 0.005f || folga[2] > 0.005f || folga[3] > 0.005f;
    if (!empurra && !q.mexe) continue;
    std::vector<Ponto> &p = q.pontos; float energia = 0; const int passos = std::max(1, std::min(12, (int)std::ceil(dt / 0.007f))); const float h = std::min(dt / passos, 0.010f);
    for (int k = 0; k < passos; k++) {
      std::vector<Vector3> media(p.size());
      for (size_t i = 0; i < p.size(); i++) { Vector3 m(0); int n = 0; for (int z : p[i].viz) if (z >= 0) { m += p[z].d; n++; } media[i] = m * (1.0f / std::max(1, n)); }
      for (size_t i = 0; i < p.size(); i++) { Ponto &a = p[i]; a.v += (a.d * -70.0f + (media[i] - a.d) * 900.0f - a.v * 3.6f) * h; a.d += a.v * h; a.d *= a.solto > 0.02f ? 1.0f : 0.0f; }
      if (empurra) for (size_t i = 0; i < p.size(); i++) { Ponto &a = p[i];
        const int f = fabs(a.normal.coords[0]) > 0.5f ? 0 : a.normal.coords[2] > 0.5f ? 1 : a.normal.coords[1] < 0 ? 2 : 3; if (folga[f] <= 0.005f) continue;
        Vector3 e = bola - a.base; e -= a.normal * e.GetDotProduct(a.normal); const float r = e.GetLength(), barriga = std::exp(-std::pow(r / (0.42f + folga[f] * 0.55f), 1.35f)), quer = folga[f] * barriga * std::min(1.0f, a.solto * 1.6f), tem = a.d.GetDotProduct(a.normal);
        if (tem < quer) { a.d += a.normal * (quer - tem) + e * (0.10f * barriga * a.solto * h * 20); const float vn = a.v.GetDotProduct(a.normal), vb = std::max(0.0f, bolaVel.GetDotProduct(a.normal)) * barriga; if (vn < vb) a.v += a.normal * (vb - vn); }
      }
    }
    for (Ponto &a : p) { if (a.d.GetLength() > 1.3f) a.d = a.d.GetNormalized() * 1.3f; energia = std::max(energia, a.d.GetLength() + a.v.GetLength() * 0.06f); }
    q.mexe = empurra || energia > 0.004f; if (!q.mexe) for (Ponto &a : p) { a.d = Vector3(0); a.v = Vector3(0); }
    float *o = q.malha->GetGeometryData()->GetResource()->GetTriangleMeshesRef().at(0).vertices; for (size_t i = 0; i < p.size(); i++) for (int j = 0; j < 3; j++) o[i * 3 + j] = p[i].base.coords[j] + p[i].d.coords[j];
    q.malha->OnUpdateGeometryData(false);
  }
}

void Acabamento::Quadro(const Vector3 &bola, const Vector3 &sol, const Vector3 &olho, unsigned long agora) {
  if (!ligado) return;
  const float dt = ultimo && agora > ultimo ? std::min(0.1f, (agora - ultimo) * 0.001f) : 0; ultimo = agora;
  std::map<int, Gente> gente; for (auto &c : g_corpos.g) if (c.second.size() == 5) { Gente g; for (int k = 0; k < 2; k++) { g.pe[k] = c.second[k]; g.ponta[k] = c.second[2 + k]; } g.quadril = c.second[4]; g.funcao = g_corpos.f[c.first]; gente[c.first] = g; }

  // ---------- acontecimentos, tirados so do que se ve ----------
  if (dt > 0) {
    if (bolaOk && (bola - bolaAntes).GetLength() < 5) {
      const Vector3 v = (bola - bolaAntes) * (1 / dt), mudou = v - bolaVel; const float baixo = std::min(bola.coords[2], bolaAntes.coords[2]);
      if (baixo < 0.30f && mudou.Get2D().GetLength() > 8.5f && v.GetLength() > 11 && bolaVel.GetLength() < 60) Solta(bolaAntes, v * 0.35f, 3 + (int)(v.GetLength() * 0.13f), 0.9f);          // chute ou passe forte do chao
      else if (baixo < 0.20f && bolaVel.coords[2] < -4.5f && v.coords[2] > 0.3f) Solta(bola, v * 0.25f, 2 + (int)(-bolaVel.coords[2] * 0.3f), 0.55f);                                             // quique forte
      bolaVel = v;
    } else bolaVel = Vector3(0);
    for (auto &c : gente) { Gente &g = c.second; Antes &a = antes[c.first]; const Vector3 v = a.ok ? (g.quadril - a.quadril) * (1 / dt) : Vector3(0); const float r = v.Get2D().GetLength(); a.espera -= dt; a.desde += dt;
      const bool deitado = g.quadril.coords[2] < 0.42f; if (a.ok && r < 14) {
        if (deitado && !a.deitado && a.desde > 0.8f) { Solta(g.quadril, v * 0.4f, 7, 0.7f); a.desde = 0; }                                                                                          // caiu
        if (deitado && r > 1.2f && a.espera <= 0) { const Vector3 pe = g.pe[g.pe[0].coords[2] < g.pe[1].coords[2] ? 0 : 1]; Solta(pe, v, g.funcao == e_FunctionType_Sliding ? 6 : 3, 0.45f + r * 0.07f); Risca(g.quadril - v * 0.075f, g.quadril + v * 0.075f, 0.13f, clamp(0.20f + r * 0.05f, 0.0f, 0.5f)); a.espera = 0.13f; }  // escorregando
      }
      a.deitado = deitado; a.quadril = g.quadril; a.ok = true;
    }
    for (size_t i = 0; i < pedacos.size();) { Pedaco &p = pedacos[i]; p.vida -= dt; if (p.vida <= 0) { pedacos[i] = pedacos.back(); pedacos.pop_back(); continue; }
      if (p.p.coords[2] > 0.012f || p.v.coords[2] > 0) { p.v.coords[2] -= 9.81f * dt; p.v *= std::exp(-1.6f * dt); p.p += p.v * dt; p.giro += p.roda * dt; if (p.p.coords[2] < 0.012f) { p.p.coords[2] = 0.012f; p.v = Vector3(0); } } i++; }
    for (Risco &r : riscos) r.idade += dt; while (!riscos.empty() && riscos.front().idade > 70) riscos.pop_front();
    Rede(bola, dt);
  }
  bolaAntes = bola; bolaOk = true;

  // ---------- desenho ----------
  std::vector<float> marcas, soltos; marcas.reserve(90 * 60); const Vector3 sombra(0.20f, 0.23f, 0.25f), revirada = terra ? Vector3(0.62f, 0.56f, 0.52f) : Vector3(0.62f, 0.42f, 0.36f);
  for (const Risco &r : riscos) { const Vector3 m = (r.a + r.b) * 0.5f, u = (r.b - r.a) * 0.62f, w = u.GetNormalized(Vector3(1, 0, 0)).GetRotated2D(0.5f * pi) * r.largura; Marca(marcas, m, u, w, 1.5f, r.forca * (1 - Suave(40, 70, r.idade)), revirada); }
  const float so = std::max(0.30f, sol.coords[2]);
  for (auto &c : gente) { const Gente &g = c.second;
    for (int k = 0; k < 2; k++) { const float h = std::max(0.0f, std::min(g.pe[k].coords[2] - 0.075f, g.ponta[k].coords[2] - 0.02f)), f = 0.80f * (1 - Suave(0.0f, 0.20f, h)); if (f < 0.02f) continue; Vector3 e = (g.ponta[k] - g.pe[k]).Get2D(); const float n = e.GetLength(); e = n > 0.02f ? e * (1 / n) : Vector3(1, 0, 0); Marca(marcas, g.pe[k].Get2D() * 0.5f + g.ponta[k].Get2D() * 0.5f, e * (0.19f + h * 0.4f), e.GetRotated2D(0.5f * pi) * (0.105f + h * 0.4f), 0.15f, f, sombra); }
    if (g_campo.refletor > 0.5f && g_efeitos.haTorres && g_efeitos.nivel < 2) for (int i = 0; i < 4; i++) { // jogo noturno: uma sombra fraca para cada torre, alem da principal
      const Vector3 torre(g_efeitos.torres[i * 3], g_efeitos.torres[i * 3 + 1], 0), chao = ((g.pe[0] + g.pe[1]) * 0.35f + g.quadril * 0.3f).Get2D(); Vector3 d = chao - torre; const float longe = d.GetLength(); if (longe < 1) continue; d = d * (1 / longe); const float comp = clamp(longe * 1.55f / std::max(6.0f, g_efeitos.torres[i * 3 + 2]), 0.5f, 3.4f), perto = 1 - Suave(45, 125, longe);
      Marca(marcas, chao + d * (comp * 0.52f), d * (comp * 0.62f), d.GetRotated2D(0.5f * pi) * 0.24f, 0.0f, 0.10f + 0.26f * perto, sombra); }
    const float q = g.quadril.coords[2], baixo = 1 - Suave(0.25f, 0.85f, q), meio = 0.24f + 0.36f * baixo; Marca(marcas, (g.quadril * 0.6f + (g.pe[0] + g.pe[1]) * 0.2f).Get2D(), Vector3(0.42f + 0.18f * baixo, 0, 0), Vector3(0, 0.42f + 0.18f * baixo, 0), 0.0f, meio, sombra);
  }
  for (int l = 0; l < 2; l++) for (int k = 0; k < 2; k++) Marca(marcas, Vector3(l ? pitchHalfW : -pitchHalfW, k ? goalHalfWidth : -goalHalfWidth, 0), Vector3(0.17f, 0, 0), Vector3(0, 0.17f, 0), 0.2f, 0.5f, sombra);
  if (bola.coords[2] > 0 && bola.coords[2] < 30) { const float h = std::max(0.0f, bola.coords[2] - 0.11f);
    const Vector3 raso = sol.Get2D().GetNormalized(Vector3(1, 0, 0)); const float r = 0.112f + h * 0.030f, dura = clamp(0.78f - h * 0.20f, 0.0f, 0.78f), forca = 0.66f * clamp(1.0f - h * 0.055f, 0.42f, 1.0f);
    Marca(marcas, bola.Get2D() - sol.Get2D() * (bola.coords[2] / so), raso * (r / so * (1 + 0.0f)), raso.GetRotated2D(0.5f * pi) * r, dura, forca * (1 - 0.45f * g_campo.noite), sombra);   // a luz principal; anda para longe conforme a bola sobe
    const float toque = 0.95f * std::exp(-h * 5.0f); if (toque > 0.03f) Marca(marcas, bola.Get2D(), Vector3(0.20f + h * 0.4f, 0, 0), Vector3(0, 0.20f + h * 0.4f, 0), 0.05f, toque, sombra * 0.6f);  // encosto
  }
  for (const Pedaco &p : pedacos) { const float d = (p.p - olho).GetLength(), t = p.tam * std::max(1.0f, std::min(2.2f, d / 9.0f)) * Suave(0, 0.25f, p.vida); const Vector3 cor = p.terra ? Vector3(g_campo.relvaPar[3], g_campo.relvaPar[4], g_campo.relvaPar[5]) * (0.75f + 0.4f * p.tam * 0.7f) : Vector3(0.085f, 0.21f, 0.040f) * (0.6f + 0.8f * p.tam * 0.7f);
    const Vector3 a(std::cos(p.giro), std::sin(p.giro), 0.55f * std::sin(p.giro * 1.7f)), b = p.terra ? a.GetRotated2D(1.9f) : a.GetRotated2D(1.5f) * 0.30f; const float g = p.terra ? 0.012f : 0.024f; const Vector3 q[3] = { p.p + a * (g * t), p.p - a * (g * t) + b * (g * t), p.p - a * (g * t) - b * (g * t) };
    for (const Vector3 &z : q) { const float x[10] = { z.coords[0], z.coords[1], std::max(0.004f, z.coords[2]), 0, 0, 0, 1, cor.coords[0], cor.coords[1], cor.coords[2] }; soltos.insert(soltos.end(), x, x + 10); } }
  boost::mutex::scoped_lock t(g_campo.travaChao); g_campo.marcas.swap(marcas); g_campo.pedacos.swap(soltos);
}

#endif
