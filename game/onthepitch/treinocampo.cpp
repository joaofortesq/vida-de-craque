// Vida de Craque: o material dos treinos no gramado. GPL v3.
#include "treinocampo.hpp"

#ifndef GPFB_HEADLESS

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "base/geometry/trianglemeshutils.hpp"
#include "gamedefines.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "scene/objectfactory.hpp"

namespace {
enum { LARANJA, BRANCO, OURO, AZUL, CINZA, VERMELHO, LIMAO, PRETO };
const int PONTOS = 8400;   // tres por triangulo: o motor so aceita a lista de triangulos uma vez, na criacao
const float CHAO = 0.018f;   // tinta um dedo acima da grama, para as duas nao brigarem na tela
boost::intrusive_ptr<Geometry> Poe(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, const std::string &nome, int pontos, float brilho) {
  const int E = GetTriangleMeshElementCount(); float *o = new float[(size_t)pontos * 3 * E]; memset(o, 0, sizeof(float) * pontos * 3 * E);
  for (int i = 0; i < 8 && i < pontos; i++) { o[i * 3] = i & 1 ? pitchHalfW + 3 : -pitchHalfW - 3; o[i * 3 + 1] = i & 2 ? pitchHalfH : -pitchHalfH; o[i * 3 + 2] = i & 4 ? 3.0f : 0; } // a caixa da peca cobre o campo: nunca e descartada fora de hora
  Material m; m.shininess = 0.15f; m.specular_amount = 0.04f; m.self_illumination = Vector3(brilho, 0, 0); m.diffuseTexture = ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch("media/campo/treino.png", true, true);
  boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>(nome)); d->GetResource()->SetDynamic(true); std::vector<unsigned int> id(pontos); for (int i = 0; i < pontos; i++) id[i] = i; d->GetResource()->AddTriangleMesh(m, o, pontos * 3 * E, id);
  boost::intrusive_ptr<Geometry> g = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Geometry)); cena->CreateSystemObjects(g); g->SetGeometryData(d); g->SetLocalMode(e_LocalMode_Absolute); no->AddObject(g); return g;
}
void Manda(boost::intrusive_ptr<Geometry> g, const std::vector<Vector3> &v, const std::vector<Vector3> &n, const std::vector<Vector3> &t, const std::vector<unsigned int> &id) {
  boost::intrusive_ptr < Resource<GeometryData> > d = g->GetGeometryData(); d->resourceMutex.lock(); MaterializedTriangleMesh &m = d->GetResource()->GetTriangleMeshesRef().at(0);
  const int N = m.verticesDataSize / GetTriangleMeshElementCount() / 3; for (int i = 0; i < N; i++) { const bool ha = i < (int)id.size(); const unsigned int k = ha ? id[i] : 0; for (int j = 0; j < 3; j++) { m.vertices[i * 3 + j] = ha ? v[k].coords[j] : 0; m.vertices[(N + i) * 3 + j] = ha ? n[k].coords[j] : j == 2; m.vertices[(2 * N + i) * 3 + j] = ha ? t[k].coords[j] : 0; m.vertices[(3 * N + i) * 3 + j] = j == 0; m.vertices[(4 * N + i) * 3 + j] = j == 1; } }
  d->resourceMutex.unlock(); g->OnUpdateGeometryData(false);
}
}

void TreinoCampo::Comeca(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no) {
  Carreira &c = Carreira::Get(); if (!c.Exercicio() || !c.Material()) return;
  modo = c.Modo(); ligado = true; geral = Poe(cena, no, "material_do_treino", PONTOS, 0);
  // seta que sobe e desce em cima do proximo ponto
  aponta = Poe(cena, no, "seta_do_treino", 90, 1); v.clear(); n.clear(); t.clear(); id.clear();
  Tubo(Vector3(0), Vector3(0, 0, 1), Vector3(1, 0, 0), 0, 0.42f, 0.01f, 0.24f, OURO, 6); const unsigned int c0 = Ponto(Vector3(0, 0, 0.42f), Vector3(0, 0, 1), OURO); for (int i = 0; i < 6; i++) { const float a = 2 * pi * i / 6; Ponto(Vector3(std::cos(a) * 0.24f, std::sin(a) * 0.24f, 0.42f), Vector3(0, 0, 1), OURO); } for (unsigned int i = 0; i < 6; i++) { id.push_back(c0); id.push_back(c0 + 1 + i); id.push_back(c0 + 1 + (i + 1) % 6); }
  Manda(aponta, v, n, t, id); aponta->SetPosition(Vector3(0, 0, -50), false);
}

unsigned int TreinoCampo::Ponto(const Vector3 &p, const Vector3 &nn, int cor) { v.push_back(p); n.push_back(nn); t.push_back(Vector3((cor + 0.5f) / 8.0f, 0.5f, 0)); return v.size() - 1; }

void TreinoCampo::Tubo(const Vector3 &pe, const Vector3 &eixo, const Vector3 &lado, float h0, float h1, float r0, float r1, int cor, int lados) {
  const Vector3 outro = eixo.GetCrossProduct(lado); const float abre = (r0 - r1) / std::max(0.01f, h1 - h0); const unsigned int b = v.size();
  for (int i = 0; i <= lados; i++) { const float a = 2 * pi * i / lados; const Vector3 d = lado * std::cos(a) + outro * std::sin(a), nn = (d + eixo * abre).GetNormalized(eixo); Ponto(pe + eixo * h0 + d * r0, nn, cor); Ponto(pe + eixo * h1 + d * r1, nn, cor); }
  for (int i = 0; i < lados; i++) { const unsigned int p = b + i * 2, q[6] = { p, p + 2, p + 3, p, p + 3, p + 1 }; id.insert(id.end(), q, q + 6); }
}

void TreinoCampo::Faixa(const Vector3 &a, const Vector3 &b, float larg, int cor) {
  const Vector3 d = (b - a).Get2D().GetNormalized(Vector3(1, 0, 0)), l = d.GetRotated2D(0.5f * pi) * (larg * 0.5f), z(0, 0, CHAO), c(0, 0, 1); const unsigned int p = Ponto(a.Get2D() - l + z, c, cor); Ponto(b.Get2D() - l + z, c, cor); Ponto(b.Get2D() + l + z, c, cor); Ponto(a.Get2D() + l + z, c, cor); const unsigned int q[6] = { p, p + 1, p + 2, p, p + 2, p + 3 }; id.insert(id.end(), q, q + 6);
}

void TreinoCampo::Anel(const Vector3 &c, float r0, float r1, int cor, int lados) {
  const unsigned int b = v.size(); for (int i = 0; i <= lados; i++) { const float a = 2 * pi * i / lados; const Vector3 d(std::cos(a), std::sin(a), 0); Ponto(c.Get2D() + d * r0 + Vector3(0, 0, CHAO), Vector3(0, 0, 1), cor); Ponto(c.Get2D() + d * r1 + Vector3(0, 0, CHAO), Vector3(0, 0, 1), cor); }
  for (int i = 0; i < lados; i++) { const unsigned int p = b + i * 2, q[6] = { p, p + 1, p + 3, p, p + 3, p + 2 }; id.insert(id.end(), q, q + 6); }
}

void TreinoCampo::Aro(const Vector3 &c, float r, int cor) { // argola de pe, na boca do gol
  const int L = 28; const unsigned int b = v.size(); const float x = -signSide(c.coords[0]); for (int i = 0; i <= L; i++) { const float a = 2 * pi * i / L; const Vector3 d(0, std::cos(a), std::sin(a)); for (int k = 0; k < 4; k++) { const float g = k * 0.5f * pi; const Vector3 nn = d * std::cos(g) + Vector3(1, 0, 0) * std::sin(g); Ponto(c + d * r + nn * 0.042f, nn, (i / 4) % 2 ? BRANCO : cor); } }
  for (int i = 0; i < L; i++) for (int k = 0; k < 4; k++) { const unsigned int p = b + i * 4 + k, q = b + i * 4 + (k + 1) % 4, w[6] = { p, q, q + 4, p, q + 4, p + 4 }; id.insert(id.end(), w, w + 6); }
  // preso no travessao por uma fita
  Tubo(c + Vector3(x * 0.02f, 0, 0), Vector3(0, 0, 1), Vector3(1, 0, 0), r, goalHeight - c.coords[2], 0.012f, 0.012f, PRETO, 3);
}

void TreinoCampo::Seta(const Vector3 &p, const Vector3 &dir, float tam, int cor) {
  const Vector3 d = dir.Get2D().GetNormalized(Vector3(1, 0, 0)), l = d.GetRotated2D(0.5f * pi), z(0, 0, CHAO), c(0, 0, 1); // divisa no chao
  for (int s = -1; s < 2; s += 2) { const Vector3 a = p.Get2D() + d * tam * 0.5f, b = p.Get2D() - d * tam * 0.2f + l * (s * tam * 0.5f), g = d * (-tam * 0.32f); const unsigned int k = Ponto(a + z, c, cor); Ponto(b + z, c, cor); Ponto(b + g + z, c, cor); Ponto(a + g + z, c, cor); const unsigned int u[6] = { k, k + 1, k + 2, k, k + 2, k + 3 }, w[6] = { k, k + 2, k + 1, k, k + 3, k + 2 }; id.insert(id.end(), s > 0 ? u : w, (s > 0 ? u : w) + 6); }
}

// O que cada exercicio pede. Tudo sai das posicoes que ele ja usa
void TreinoCampo::Monta(const Carreira::Plano &p) {
  pecas.clear(); const float s = p.lado, L = pitchHalfW; auto poe = [&](int tipo, int cor, float x, float y, const Vector3 &u = Vector3(1, 0, 0)) { Peca q; q.tipo = tipo; q.cor = cor; q.p = Vector3(x, y, 0); q.u = u; q.tomba = 0; q.vai = 0; pecas.push_back(q); };
  if (!p.alvos.empty()) { // corrida, conducao e circuito: um portao de cones em cada ponto e bandeiras na chegada
    for (size_t i = 0; i < p.alvos.size(); i++) { const Vector3 a = p.alvos[i].Get2D(), de = i ? p.alvos[i - 1].Get2D() : p.inicio.Get2D(), para = i + 1 < p.alvos.size() ? p.alvos[i + 1].Get2D() : a * 2 - de, d = ((a - de).GetNormalized(0) + (para - a).GetNormalized(0)).GetNormalized(Vector3(s, 0, 0)), l = d.GetRotated2D(0.5f * pi) * 1.45f; const bool fim = i + 1 == p.alvos.size();
      for (int k = -1; k < 2; k += 2) { const Vector3 q = a + l * (float)k; poe(fim ? 2 : 0, fim ? VERMELHO : LARANJA, q.coords[0], q.coords[1], d); } }
    if (modo == "conducao" || modo == "circuito") for (const Vector3 &a : p.alvos) poe(1, (int)(&a - &p.alvos[0]) % 2 ? AZUL : LIMAO, a.coords[0], 0); // estacas no meio: o ziguezague passa em volta delas
    for (int k = -1; k < 2; k += 2) poe(3, BRANCO, p.inicio.coords[0], p.inicio.coords[1] + k * 1.2f);
  } else if (modo == "passe" || modo == "bobinho") { const float R = modo == "passe" ? 15.0f : 10.5f; const int N = modo == "passe" ? 20 : 16; for (int i = 0; i < N; i++) { const float a = 2 * pi * i / N; poe(i % 4 ? 3 : 0, i % 4 ? BRANCO : LARANJA, p.inicio.coords[0] + std::cos(a) * R, p.inicio.coords[1] + std::sin(a) * R); } }
  else if (modo == "finalizacao") { const float x = p.inicio.coords[0], y = p.inicio.coords[1]; for (int k = 0; k < 4; k++) poe(0, k % 2 ? LARANJA : BRANCO, x + (k & 1 ? 2.6f : -2.6f), y + (k & 2 ? 3.0f : -3.0f)); }
  else if (modo == "duelo" || modo == "desarme") { const float a = modo == "duelo" ? s * (L - 35) : -s * (L - 39), b = modo == "duelo" ? s * (L - 17.5f) : -s * (L - 17.5f), W = modo == "duelo" ? 13.5f : 17.0f; for (int i = 0; i < 7; i++) for (int k = -1; k < 2; k += 2) poe(i % 3 ? 3 : 0, i % 3 ? BRANCO : LARANJA, a + (b - a) * i / 6, k * W); }
  else if (modo == "cruzamento") { const float x = p.inicio.coords[0], y = p.inicio.coords[1]; for (int k = 0; k < 4; k++) poe(0, LARANJA, x + (k & 1 ? 3.0f : -3.0f), y + (k & 2 ? 2.6f : -2.6f)); }
  else if (modo == "cabeceio") { const float y = -signSide(p.inicio.coords[1]) * 26.0f; for (int k = -1; k < 2; k += 2) poe(0, LARANJA, s * (L - 13) + k * 2.2f, y); for (int k = -1; k < 2; k += 2) poe(3, BRANCO, s * (L - 11) + k * 2.6f, 0); }
  else if (modo == "falta") { for (int k = -1; k < 2; k += 2) poe(0, LARANJA, p.inicio.coords[0] + s * 0.2f, p.inicio.coords[1] + k * 2.2f); }
}

void TreinoCampo::Malha(const Carreira::Plano &p) {
  v.clear(); n.clear(); t.clear(); id.clear(); const float s = p.lado, L = pitchHalfW; const Vector3 X(1, 0, 0), Z(0, 0, 1);
  // ---------- caminho e areas ----------
  if (!p.alvos.empty()) { Vector3 de = p.alvo > 0 && p.alvo <= p.alvos.size() ? p.alvos[p.alvo - 1].Get2D() : p.inicio.Get2D();
    for (size_t i = p.alvo; i < p.alvos.size(); i++) { const Vector3 a = p.alvos[i].Get2D(), d = (a - de).GetNormalized(X); const float k = (a - de).GetLength(); const int cor = i == p.alvo ? OURO : BRANCO; for (float q = 1.7f; q < k - 1.7f; q += 1.35f) Seta(de + d * q, d, i == p.alvo ? 0.62f : 0.42f, cor); de = a; }
    if (p.alvo < p.alvos.size()) { Anel(p.alvos[p.alvo], 1.05f, 1.22f, OURO); Anel(p.alvos[p.alvo], 0.18f, 0.30f, OURO, 16); }
    if (p.alvos.size() > 1 && p.alvo + 1 < p.alvos.size()) { const Vector3 a = p.alvos.back(); Anel(a, 1.08f, 1.16f, BRANCO); }
    if (modo == "circuito" && p.alvo >= p.alvos.size()) { const Vector3 a = p.alvos.back().Get2D(), d = (Vector3(s * L, 0, 0) - a).GetNormalized(X); for (float q = 2; q < 9; q += 1.35f) Seta(a + d * q, d, 0.62f, OURO); } }
  else if (modo == "passe" || modo == "bobinho") { if (p.temMarcado) { Anel(p.marcado, 0.95f, 1.15f, OURO); Vector3 d = (p.marcado - p.inicio).Get2D().GetNormalized(X); for (float q = 2.2f; q < 7; q += 1.35f) Seta(p.inicio + d * q, d, 0.5f, OURO); } }
  else if (modo == "cruzamento") for (int k = -1; k < 2; k += 2) { const Vector3 c(s * (L - (k > 0 ? 8.5f : 10.5f)), signSide(p.inicio.coords[1]) * k * 4.2f, 0); Anel(c, 2.05f, 2.2f, k > 0 ? OURO : BRANCO); } // primeiro e segundo pau
  else if (modo == "cabeceio") Anel(Vector3(s * (L - 11), 0, 0), 1.7f, 1.88f, OURO);
  else if (modo == "finalizacao") { const Vector3 d = (Vector3(s * L, 0, 0) - p.inicio).Get2D().GetNormalized(X); for (float q = 3.4f; q < 7; q += 1.35f) Seta(p.inicio + d * q, d, 0.55f, OURO); }
  if (modo == "finalizacao" || modo == "falta" || modo == "penalti") for (int k = -1; k < 2; k += 2) for (int h = 0; h < 2; h++) if (h || modo != "falta") Aro(Vector3(s * (L + 0.02f), k * (goalHalfWidth - 0.58f), h ? goalHeight - 0.56f : 0.56f), 0.46f, h ? OURO : AZUL);
  // ---------- cones, estacas, bandeiras e pratos ----------
  for (const Peca &q : pecas) { const float a = q.tomba * 1.52f; const Vector3 e = Z * std::cos(a) + q.u * std::sin(a), lado = q.u.GetRotated2D(0.5f * pi), pe = q.p + Vector3(0, 0, 0.012f + 0.10f * std::sin(a));
    if (q.tipo == 0) { Tubo(pe, e, lado, 0, 0.035f, 0.20f, 0.20f, q.cor, 8); Tubo(pe, e, lado, 0.035f, 0.036f, 0.20f, 0.135f, q.cor, 8); Tubo(pe, e, lado, 0.035f, 0.21f, 0.135f, 0.090f, q.cor, 10); Tubo(pe, e, lado, 0.21f, 0.33f, 0.090f, 0.058f, q.cor == BRANCO ? LARANJA : BRANCO, 10); Tubo(pe, e, lado, 0.33f, 0.50f, 0.058f, 0.016f, q.cor, 10); }
    else if (q.tipo == 1) { Tubo(pe, e, lado, 0, 0.05f, 0.13f, 0.09f, PRETO, 8); for (int k = 0; k < 5; k++) Tubo(pe, e, lado, 0.05f + k * 0.32f, 0.37f + k * 0.32f, 0.021f, 0.021f, k % 2 ? BRANCO : q.cor, 6); }
    else if (q.tipo == 2) { Tubo(pe, e, lado, 0, 0.05f, 0.14f, 0.09f, PRETO, 8); Tubo(pe, e, lado, 0.05f, 1.75f, 0.018f, 0.018f, BRANCO, 6); const Vector3 b = pe + e * 1.72f; const Vector3 pts[3] = { b, b - e * 0.42f, b - e * 0.21f + lado * 0.55f }; for (int f = 0; f < 2; f++) { const Vector3 nn = q.u * (f ? 1.0f : -1.0f); const unsigned int k = Ponto(pts[0], nn, q.cor); Ponto(pts[1], nn, q.cor); Ponto(pts[2], nn, q.cor); id.push_back(k); id.push_back(k + (f ? 1 : 2)); id.push_back(k + (f ? 2 : 1)); } }
    else { Tubo(pe, e, lado, 0, 0.055f, 0.10f, 0.035f, q.cor, 8); } }
  if ((int)id.size() > PONTOS) id.resize(PONTOS);
  if (std::getenv("VDC_CONTA")) { printf("MATERIAL %s %d pontos\n", modo.c_str(), (int)id.size()); fflush(stdout); }
  Manda(geral, v, n, t, id);
}

void TreinoCampo::Quadro(const Vector3 &bola, const Vector3 &eu, unsigned long agora) {
  if (!ligado) return;
  const Carreira::Plano p = Carreira::Get().OPlano(); if (!p.vez) return; const float dt = antes && agora > antes ? std::min(0.1f, (agora - antes) * 0.001f) : 0; antes = agora;
  bool refaz = false; if (p.vez != vez) { vez = p.vez; Monta(p); refaz = true; } if (p.alvo != alvo) { alvo = p.alvo; refaz = true; }
  if (p.temMarcado && (p.marcado - marcado).GetLength() > 0.12f) { marcado = p.marcado; refaz = true; }
  for (Peca &q : pecas) { // encostou, tombou. A bola e o corpo seguem como se nada houvesse
    if (q.vai == 0) { const float r = q.tipo == 3 ? 0 : 0.24f; const Vector3 b = q.p - bola, c = q.p - eu; if (r > 0 && bola.coords[2] < 0.4f && b.Get2D().GetLength() < r) { q.vai = 1; q.u = b.Get2D().GetNormalized(Vector3(1, 0, 0)); } else if (r > 0 && c.Get2D().GetLength() < r + 0.04f) { q.vai = 1; q.u = c.Get2D().GetNormalized(Vector3(1, 0, 0)); } }
    if (q.vai > 0 && q.tomba < 1) { q.tomba = std::min(1.0f, q.tomba + dt * (1.2f + q.tomba * 7)); refaz = true; } }
  if (refaz) Malha(p);
  const bool ha = p.valendo && p.alvo < p.alvos.size(); aponta->SetPosition(ha ? p.alvos[p.alvo].Get2D() + Vector3(0, 0, 1.55f + 0.14f * std::sin(agora * 0.005f)) : Vector3(0, 0, -50), false);
}

#endif
