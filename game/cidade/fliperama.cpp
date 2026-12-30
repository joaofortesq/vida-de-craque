// Vida de Craque: o jogo do fliperama, desenhado na tela da propria maquina. GPL v3.
#include "fliperama.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <SDL.h>

#include "base/geometry/trianglemeshutils.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "scene/objectfactory.hpp"

namespace {
const int MAX = 170;                                   // retangulos por quadro
const float LARG = 0.66f, ALT = 0.56f, TW = 480, TH = 408; // a tela em metros e em pontos do desenho
const float GX = 60, GY = 104, GW = 360, GH = 136;     // o gol dentro do desenho (ferramentas/cidade/fliper.py)
float Suave(float a, float b, float x) { x = std::min(1.0f, std::max(0.0f, (x - a) / (b - a))); return x * x * (3 - 2 * x); }
const Vector3 OURO(1.0f, 0.62f, 0.03f), CREME(1.0f, 0.94f, 0.80f), VERM(0.85f, 0.10f, 0.05f), VERDE(0.12f, 0.75f, 0.25f);
}

void Fliperama::Liga(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> raiz, int total_, int recorde_) {
  Desliga();
  SDL_RWops *f = SDL_RWFromFile("media/cidade/fliper.txt", "rb"); if (!f) return;
  std::string t((size_t)SDL_RWsize(f), ' '); size_t lidos = SDL_RWread(f, &t[0], 1, t.size()); SDL_RWclose(f); t.resize(lidos);
  std::istringstream s(t); std::string n; float x, y, w, h; pecas.clear();
  while (s >> n >> x >> y >> w >> h) { Peca p; p.u0 = (x + 0.5f) / 1024; p.v0 = (y + 0.5f) / 512; p.u1 = (x + w - 0.5f) / 1024; p.v1 = (y + h - 0.5f) / 512; p.w = w; p.h = h; pecas[n] = p; }
  if (!pecas.count("fundo") || !pecas.count("cor")) return;
  const int E = GetTriangleMeshElementCount(); nv = MAX * 4; float *v = new float[(size_t)nv * 3 * E]; memset(v, 0, sizeof(float) * nv * 3 * E);
  std::vector<unsigned int> id; for (unsigned int i = 0; i < (unsigned int)MAX; i++) { const unsigned int b = i * 4, q[6] = { b, b + 1, b + 2, b, b + 2, b + 3 }; id.insert(id.end(), q, q + 6); }
  for (int i = 0; i < nv; i++) { const Vector3 c = Centro(); v[i * 3] = c.coords[0] + (i % 2 ? 0.03f : 0); v[i * 3 + 1] = c.coords[1] + (i % 4 < 2 ? -LARG : LARG) / 2; v[i * 3 + 2] = c.coords[2] + (i % 3 ? ALT : -ALT) / 2; v[(nv + i) * 3] = 1; v[(4 * nv + i) * 3 + 1] = 2; } // extra.y = 2: tela acesa (recorte.frag)
  Material m; m.shininess = 0; m.specular_amount = 0; m.self_illumination = Vector3(0, 2, 0);
  m.diffuseTexture = ResourceManagerPool::GetInstance().GetManager<Surface>(e_ResourceType_Surface)->Fetch("media/cidade/fliper.png", true, true);
  boost::intrusive_ptr < Resource<GeometryData> > d(new Resource<GeometryData>("fliperama")); d->GetResource()->SetDynamic(true); d->GetResource()->AddTriangleMesh(m, v, nv * 3 * E, id);
  malha = boost::static_pointer_cast<Geometry>(ObjectFactory::GetInstance().CreateObject("fliperama", e_ObjectType_Geometry));
  cena->CreateSystemObjects(malha); malha->SetGeometryData(d); no = raiz; no->AddObject(malha);
  total = std::max(1, total_); recorde = recorde_; pontos = mostra = 0; feitos.clear(); mirando = chutou = fim = novo = false; tempo = 0; desde = 9; golX = golDe = golPara = 0.5f; papeis.clear(); ligado = true;
  Quadro(0);
}

void Fliperama::Desliga() { if (malha && no) no->DeleteObject(malha); malha.reset(); no.reset(); ligado = false; papeis.clear(); }

void Fliperama::Mira(float a_, float l_, float f, float v) {
  const bool outra = !mirando || std::fabs(a - a_) > 0.001f; a = a_; l = l_; fase = f; vel = v; mirando = true;
  if (outra) { golDe = golX; golPara = a + l / 2 > 0.5f ? 0.24f : 0.76f; if (desde > 0.6f) chutou = false; } // o goleiro cobre o outro lado
}

void Fliperama::Chuta(float q_, float onde_, int p) {
  q = q_; onde = onde_; pontos = p; feitos.push_back(q >= 0.75f ? 2 : q > 0 ? 1 : 0); desde = 0; chutou = true; mirando = false; alto = 0.25f + 0.55f * Sorte();
  golDe = golX; golPara = q >= 0.75f ? golX + (onde > golX ? 1 : -1) * 0.22f : q > 0 ? onde + (onde > golX ? -0.13f : 0.13f) : onde; // gol: cai para o lado certo, mas atrasado
  if (q >= 0.75f) for (int i = 0; i < 34; i++) { Papel k; k.x = GX + onde * GW; k.y = GY + 40; k.vx = (Sorte() - 0.5f) * 420; k.vy = -120 - Sorte() * 220; k.giro = Sorte() * 6; k.roda = (Sorte() - 0.5f) * 14; k.tam = 5 + 5 * Sorte(); k.cor = i % 3 == 0 ? OURO : i % 3 == 1 ? Vector3(0.05f, 0.18f, 0.75f) : CREME; papeis.push_back(k); }
}

void Fliperama::Acaba(int p, bool n) { pontos = p; fim = true; novo = n; fimEm = tempo; mirando = false; }

void Fliperama::Q(const Peca &p, float x, float y, float w, float h, int camada, const Vector3 &cor, bool vira, float giro) {
  if (usados >= MAX) return; const Vector3 c = Centro(); const float X = c.coords[0] + 0.004f + camada * 0.0016f, cx = x + w / 2, cy = y + h / 2, co = std::cos(giro), si = std::sin(giro);
  const float k[4][2] = { { -1, 1 }, { 1, 1 }, { 1, -1 }, { -1, -1 } }; const int b = usados++ * 4;
  for (int i = 0; i < 4; i++) {
    float dx = k[i][0] * w / 2, dy = k[i][1] * h / 2; float px = cx + dx * co - dy * si, py = cy + dx * si + dy * co; float u = k[i][0] < 0 ? p.u0 : p.u1; if (vira) u = p.u0 + p.u1 - u;
    float z = k[i][1] < 0 ? p.v0 : p.v1; if (giro == 0) { // nada passa da moldura
      const float fx = std::min(TW, std::max(0.0f, px)), fy = std::min(TH, std::max(0.0f, py)); if (w > 0.01f) u += (fx - px) / w * (p.u1 - p.u0) * (vira ? -1 : 1); if (h > 0.01f) z += (fy - py) / h * (p.v1 - p.v0); px = fx; py = fy; }
    else { px = std::min(TW, std::max(0.0f, px)); py = std::min(TH, std::max(0.0f, py)); }
    float *P = o + (b + i) * 3, *U = o + (2 * nv + b + i) * 3, *C = o + (3 * nv + b + i) * 3;
    P[0] = X; P[1] = c.coords[1] + (px / TW - 0.5f) * LARG; P[2] = c.coords[2] + (0.5f - py / TH) * ALT; U[0] = u; U[1] = z; for (int j = 0; j < 3; j++) C[j] = cor.coords[j];
  }
}

void Fliperama::Texto(const std::string &t, float x, float y, float tam, int camada, const Vector3 &cor, int alinha) {
  const float e = tam / 34; float larg = 0; std::vector<const Peca*> l; // o texto chega em latin-1, um numero por letra
  for (unsigned char c : t) { std::map<std::string, Peca>::iterator i = pecas.find("l" + int_to_str(c)); l.push_back(i == pecas.end() ? 0 : &i->second); larg += (l.back() ? l.back()->w - 1 : 11) * e; }
  if (alinha == 1) x -= larg / 2; else if (alinha == 2) x -= larg;
  for (const Peca *p : l) { if (p) Q(*p, x, y - 38 * e, p->w * e, p->h * e, camada, cor); x += (p ? p->w - 1 : 11) * e; }
}

void Fliperama::Quadro(float dt) {
  if (!ligado || !malha) return;
  tempo += dt; desde += dt; if (mirando) { fase += dt * vel; fase -= 2 * std::floor(fase / 2); }
  boost::intrusive_ptr < Resource<GeometryData> > d = malha->GetGeometryData(); d->resourceMutex.lock(); o = d->GetResource()->GetTriangleMeshesRef().at(0).vertices; usados = 0;
  const Peca &cor = pecas["cor"]; const float mx = GX + 14, mw = GW - 28; auto px = [&](float t) { return mx + t * mw; };
  mostra += (int)std::ceil((pontos - mostra) * std::min(1.0f, dt * 9)); if (mostra > pontos) mostra = pontos;

  // ---------- fundo, placar e os chutes ja dados ----------
  Q(pecas["fundo"], 0, 0, TW, TH, 0);
  Texto("PONTOS", 12, 17, 10, 9, OURO); char n[32]; snprintf(n, sizeof(n), "%06d", mostra); Texto(n, 12, 39, 20, 9, CREME);
  Texto("RECORDE", TW - 12, 17, 10, 9, OURO, 2); snprintf(n, sizeof(n), "%06d", std::max(recorde, mostra)); Texto(n, TW - 12, 39, 20, 9, mostra > recorde && mostra > 0 ? OURO : CREME, 2);
  const float passo = std::min(17.0f, 170.0f / total); for (int i = 0; i < total; i++) { const bool ja = i < (int)feitos.size(), vez = i == (int)feitos.size() && !fim; const float g = vez ? 12 + 2 * std::sin(tempo * 8) : 11; Q(pecas["ponto"], TW / 2 + (i - (total - 1) / 2.0f) * passo - g / 2, 23 - g / 2, g, g, 9, ja ? feitos[i] == 2 ? VERDE : feitos[i] == 1 ? OURO : VERM : vez ? CREME : Vector3(0.10f, 0.12f, 0.22f)); }

  // ---------- goleiro: no chute ele vai antes de a bola chegar ----------
  const float voo = 0.42f, vai = 0.13f; const bool noAr = chutou && desde < 0.95f; const float t = (desde - vai) / voo;
  if (chutou && desde < 0.95f) golX = golDe + (golPara - golDe) * Suave(vai, vai + voo * 0.95f, desde); else golX += ((mirando ? golPara : 0.5f) + 0.025f * std::sin(tempo * 2.6f) - golX) * std::min(1.0f, dt * 7);
  { const float lado = golPara > golDe ? 1.0f : -1.0f; const bool mergulha = noAr && desde > vai + 0.06f && q > 0, agarrou = noAr && q == 0 && desde > vai + voo * 0.8f; const float sobe = mergulha ? 30 * std::sin(std::min(1.0f, std::max(0.0f, t)) * 3.14f) * (1 - alto * 0.3f) : agarrou || (noAr && q == 0) ? 18 * std::sin(std::min(1.0f, std::max(0.0f, t)) * 3.14f) : 0;
    const Peca &p = pecas[mergulha ? "gol2" : agarrou ? "gol3" : std::fmod(tempo, 0.56f) < 0.28f ? "gol0" : "gol1"]; const float x = px(std::min(1.0f, std::max(0.0f, golX)));
    Q(pecas["sombra"], x - 30, GY + GH - 6, 60, 12, 2); Q(p, x - p.w / 2, GY + GH + 4 - p.h - sobe, p.w, p.h, 3, Vector3(1), mergulha && lado < 0); }

  // ---------- lado aberto e mira ----------
  if (mirando && !fim) { const Peca &v = pecas["vao"]; Peca c = v; const float x0 = px(a), x1 = px(a + l), desl = std::fmod(tempo * 0.045f, (v.u1 - v.u0) * 0.09f); c.u0 = v.u0 + desl; c.u1 = c.u0 + (v.u1 - v.u0) * (x1 - x0) / 360; Q(c, x0, GY + 6, x1 - x0, GH - 8, 1);
    const float b = 3.5f; Q(cor, x0, GY + 6, b, GH - 8, 4, OURO); Q(cor, x1 - b, GY + 6, b, GH - 8, 4, OURO); Q(cor, x0, GY + 6, x1 - x0, b, 4, OURO); Q(cor, x0, GY + GH - 4, x1 - x0, b, 4, OURO);
    const float p = fase < 1 ? fase : 2 - fase; const Peca &m = pecas["mira"]; Q(m, px(p) - 27, GY + GH * 0.5f - 27, 54, 54, 6); }

  // ---------- batedor e bola ----------
  { const float corre = chutou && desde < 0.75f ? desde : 9; const Peca &b = pecas[fim && pontos > 0 && std::fmod(tempo, 0.7f) < 0.45f ? "bate3" : corre < 0.10f ? "bate1" : corre < 0.36f ? "bate2" : corre < 0.75f && q >= 0.75f ? "bate3" : "bate0"]; const float dy = corre < 0.10f ? -corre * 90 : corre < 0.75f ? -9 : 0, pula = corre > 0.36f && corre < 0.75f && q >= 0.75f ? 16 * std::sin((corre - 0.36f) / 0.39f * 3.14f) : 0;
    Q(pecas["sombra"], 150, 392 + dy, 74, 14, 2); Q(b, 187 - b.w / 2 * 1.08f, 402 - b.h * 1.08f + dy - pula, b.w * 1.08f, b.h * 1.08f, 8);
    const Peca &k = pecas["bola"]; float x = 240, y = 344, g = 34, gira = 0; int camada = 7; const float ax = px(onde), ay = GY + 18 + (1 - alto) * (GH - 40);
    if (noAr) { const float s = std::min(1.0f, std::max(0.0f, t)), r = 1 - (1 - s) * (1 - s) * 0.35f - 0.65f * (1 - s); x += (ax - x) * r; y += (ay - y) * r - 46 * std::sin(s * 3.14f) * (1 - s * 0.4f); g = 34 - 17 * r; gira = s * 11; camada = s > 0.92f && q >= 0.75f ? 1 : 7;
      if (t > 1) { const float z = desde - vai - voo; if (q >= 0.75f) y = std::min(GY + GH - 16.0f, ay + 260 * z * z); else if (q > 0) { x += (onde > 0.5f ? 1 : -1) * 260 * z; y += -70 * z + 420 * z * z; g += 12 * z; } else { x = px(golX); y = GY + GH - 46; } gira = 11 + z * 6; } }
    else if (!mirando && chutou) g = 0;
    if (g > 0) { if (!noAr) Q(pecas["sombra"], x - 19, y + 9, 38, 11, 2); Q(k, x - g / 2, y - g / 2, g, g, camada, Vector3(1), false, gira == 0 ? 0 : gira); } }

  // ---------- resultado do chute, papel picado e fim ----------
  for (size_t i = 0; i < papeis.size();) { Papel &p = papeis[i]; p.vy += 420 * dt; p.vx *= std::exp(-1.5f * dt); p.x += p.vx * dt; p.y += p.vy * dt; p.giro += p.roda * dt; if (p.y > TH || p.x < 0 || p.x > TW) { p = papeis.back(); papeis.pop_back(); continue; } if (p.y > 56) Q(cor, p.x - p.tam / 2, p.y - p.tam / 4, p.tam, p.tam * 0.55f, 10, p.cor, false, p.giro + 0.01f); i++; }
  if (chutou && desde > vai + voo * 0.9f && desde < 1.05f && !fim) { const float e = Suave(0, 0.12f, desde - vai - voo * 0.9f); const char *s = q >= 0.75f ? "GOL!" : q > 0 ? "QUASE!" : "DEFENDEU!"; const float tam = (q >= 0.75f ? 62 : 38) * (0.6f + 0.4f * e); Texto(s, TW / 2 + 3, 300 + 3, tam, 11, Vector3(0.01f, 0.01f, 0.04f), 1); Texto(s, TW / 2, 300, tam, 12, q >= 0.75f ? OURO : CREME, 1); }
  if (fim) { const float e = Suave(0, 0.35f, tempo - fimEm); Q(cor, 0, 204 - 74 * e, TW, 148 * e, 10, Vector3(0.006f, 0.010f, 0.05f)); if (e > 0.95f) { Texto("FIM DE JOGO", TW / 2, 176, 30, 12, OURO, 1); snprintf(n, sizeof(n), "%06d", mostra); Texto(n, TW / 2, 226, 42, 12, CREME, 1); if (novo && std::fmod(tempo, 0.5f) < 0.36f) Texto("NOVO RECORDE!", TW / 2, 262, 22, 12, VERDE, 1); } }

  for (int i = usados * 4; i < nv; i++) { const Vector3 c = Centro(); o[i * 3] = c.coords[0]; o[i * 3 + 1] = c.coords[1]; o[i * 3 + 2] = c.coords[2]; }
  o = 0; d->resourceMutex.unlock(); malha->OnUpdateGeometryData(false);
}
