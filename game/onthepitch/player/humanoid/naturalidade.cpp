// Vida de Craque: acabamento dos movimentos em campo. GPL v3.

#include "naturalidade.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include "../../../gamedefines.hpp"

namespace {

const int MAE[13] = { -1, 0, 1, 1, 3, 1, 5, 0, 7, 8, 0, 10, 11 };
const Vector3 PLANTA(0, -0.13f, -0.055f);  // do tornozelo ate a frente da sola

float Sobe(float a, float b, float x) { x = clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
unsigned int Mexe(unsigned int x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); }

// giro como vetor: direcao do eixo, tamanho em radianos
Vector3 Vetor(Quaternion q) {
  if (q.elements[3] < 0) q = -q;
  const float s = std::sqrt(q.elements[0] * q.elements[0] + q.elements[1] * q.elements[1] + q.elements[2] * q.elements[2]);
  if (s < 1e-6f) return Vector3(0);
  return Vector3(q.elements[0], q.elements[1], q.elements[2]) * (2 * std::atan2(s, (float)q.elements[3]) / s);
}
Quaternion Giro(const Vector3 &v) { const float a = v.GetLength(); Quaternion q(0, 0, 0, 1); if (a > 1e-6f) q.SetAngleAxis(a, v * (1 / a)); return q; }
Quaternion Leva(const Vector3 &a, const Vector3 &b) {  // menor giro que leva uma direcao ate a outra
  const Vector3 e = a.GetCrossProduct(b); const float s = e.GetLength(), c = a.GetDotProduct(b); Quaternion q(0, 0, 0, 1);
  if (s > 1e-6f) q.SetAngleAxis(std::atan2(s, c), e * (1 / s)); return q;
}
Quaternion Junta(const Quaternion &a, const Quaternion &b) { Quaternion q = a * b; q.Normalize(); return q; }
Vector3 Limita(const Vector3 &v, float m) { const float l = v.GetLength(); return l > m ? v * (m / l) : v; }

}

bool Naturalidade::Ligada() { const char *c = std::getenv("VDC_MOVIMENTO"); return !(c && std::string(c) == "classico"); }

Naturalidade::Naturalidade(unsigned int s) {
  auto sorte = [&](int k) { return (Mexe(s * 31 + k * 977 + 5) % 1000) / 999.0f; };
  braco = 0.86f + 0.30f * sorte(1); cotovelo = (sorte(2) - 0.5f) * 0.26f; tronco = (sorte(3) - 0.5f) * 0.09f; fase = sorte(4) * 40; balanco = 0.7f + 0.6f * sorte(5); passo = 0.8f + 0.4f * sorte(6);
  for (int i = 0; i < 13; i++) { alvoAntes[i] = Quaternion(0, 0, 0, 1); giro[i] = Vector3(0); fora[i] = Vector3(0); foraV[i] = Vector3(0); }
}

void Naturalidade::Aplica(PoseAtleta &p, const Lance &l) {
  const bool salto = !comecou || (l.base - baseAntes).GetLength() > 1.2f || l.dt <= 0 || l.dt > 0.25f; const float dt = clamp(l.dt, 0.001f, 0.25f);
  relogio += dt;
  if (salto) {
    if (l.dt <= 0 && comecou && (l.base - baseAntes).GetLength() < 0.01f) { return; }  // pausa ou replay parado
    for (int i = 0; i < 13; i++) { alvoAntes[i] = p.giro[i]; giro[i] = Vector3(0); fora[i] = Vector3(0); foraV[i] = Vector3(0); posAntes[i] = p.pos[i]; }
    vel = Vector3(0); acel = Vector3(0); fora0 = Vector3(0); foraV0 = Vector3(0); cabeca = Vector3(0); pe[0] = Pe(); pe[1] = Pe(); troca = 9; inclina = guarda = espera = descanso = 0; mao[0] = mao[1] = 0; comecou = true; baseAntes = l.base; antes = l.movimento; quadroAntes = l.quadro; funcaoAntes = l.funcao; return;
  }

  // ---------- 1. Trocas de movimento: o corpo continua o que vinha fazendo e chega ao novo sem tranco ----------
  if (l.movimento != antes || l.quadro + 3 < quadroAntes) troca = 0; else troca += dt;
  antes = l.movimento; quadroAntes = l.quadro; funcaoAntes = l.funcao;
  const bool queda = l.funcao == e_FunctionType_Trip || l.funcao == e_FunctionType_Sliding || l.funcao == e_FunctionType_Deflect || l.funcao == e_FunctionType_Catch;
  const float solta = 1 - Sobe(0.03f, queda ? 0.09f : 0.13f, troca);        // enquanto o motor corre para a pose nova
  float mola = queda ? 26.0f : 17.0f; if (l.ateToque >= 0) mola = std::max(mola, std::min(60.0f, 4.5f / std::max(0.05f, l.ateToque)));  // quem vai tocar na bola chega na pose antes do toque
  const float freio = std::exp(-dt * 5.0f);
  Quaternion pronto[13];
  for (int i = 0; i < 13; i++) {
    const Vector3 andou = Vetor(Junta(p.giro[i], alvoAntes[i].GetInverse())); const float grande = andou.GetLength();
    if (solta > 0 && grande < 1.6f) fora[i] = Limita(fora[i] + (giro[i] * dt - andou) * solta, 1.1f);
    // volta como mola sem balanco, na mesma conta qualquer que seja o FPS
    const Vector3 j = foraV[i] + fora[i] * mola; const float e = std::exp(-mola * dt); fora[i] = (fora[i] + j * dt) * e; foraV[i] = (foraV[i] - j * (mola * dt)) * e;
    giro[i] = solta > 0.02f ? giro[i] * freio : Limita(andou * (1 / dt), 25);
    alvoAntes[i] = p.giro[i]; pronto[i] = Junta(Giro(fora[i]), p.giro[i]);
  }
  { // altura do quadril: some o degrau entre em pe e agachado
    const float andou = p.pos[0].coords[2] - posAntes[0].coords[2]; float &f = fora0.coords[2], &v = foraV0.coords[2]; if (solta > 0 && std::fabs(andou) < 0.5f && !queda) f = clamp(f + (0 - andou) * solta, -0.25f, 0.25f);
    const float j = v + f * mola, e = std::exp(-mola * dt); f = (f + j * dt) * e; v = (v - j * mola * dt) * e; for (int i = 0; i < 13; i++) posAntes[i] = p.pos[i];
  }

  // comprimentos e encaixes do proprio esqueleto
  for (int i = 1; i < 13; i++) osso[i] = p.giro[MAE[i]].GetInverse() * (p.pos[i] - p.pos[MAE[i]]);
  const Vector3 frente = (p.giro[0] * Vector3(0, -1, 0)).Get2D().GetNormalized(Vector3(0, -1, 0)); const float ereto = Sobe(0.72f, 0.92f, (p.giro[0] * Vector3(0, 0, 1)).coords[2]) * Sobe(0.62f, 0.78f, p.pos[0].coords[2]);
  const Vector3 v = (l.base - baseAntes) * (1 / dt); baseAntes = l.base; const Vector3 velNova = vel + (v - vel) * (1 - std::exp(-dt * 14)), a = (velNova - vel) * (1 / dt); vel = velNova; acel = acel + (a - acel) * (1 - std::exp(-dt * 7));
  const float rapidez = vel.GetLength(); const bool livre = l.funcao == e_FunctionType_Movement || l.funcao == e_FunctionType_BallControl; Vector3 bola = l.bola - l.base; const float longeBola = bola.Get2D().GetLength();

  // ---------- 2. Peso do corpo ----------
  const float quer = livre && ereto > 0.5f ? ereto : 0; inclina += (quer - inclina) * (1 - std::exp(-dt * 6));
  // finta: o ombro engana para um lado e o corpo cai para o outro. 1 corte, 2 puxada, 3 pedalada, 4 caneta, 5 chapeu, 6 arrancada
  const float ff = l.finta ? 1 - Sobe(0.34f, 0.58f, l.haFinta) : 0, sino = l.finta ? std::sin(clamp(l.haFinta / 0.42f, 0.0f, 1.0f) * pi) : 0; const Vector3 ladoF = frente.GetRotated2D(0.5f * pi * l.ladoFinta);
  Vector3 tomba = Limita(acel.Get2D() * 0.024f, 0.15f + 0.17f * ff) * inclina;                                   // cai para dentro da curva, para frente na arrancada, para tras na freada
  if (l.finta == 3) tomba += ladoF * (0.22f * std::sin(clamp(l.haFinta / 0.46f, 0.0f, 1.0f) * 2 * pi)) * inclina; else if (l.finta == 1 || l.finta == 4) tomba += ladoF * (l.haFinta < 0.10f ? -0.16f * Sobe(0, 0.10f, l.haFinta) : 0.20f * sino) * inclina; else if (l.finta == 2) tomba += frente * (-0.16f * sino) * inclina; else if (l.finta == 6) tomba += frente * (0.12f * sino) * inclina;
  Quaternion corpo = Giro(Vector3(-tomba.coords[1], tomba.coords[0], 0));
  const bool parado = rapidez < 0.9f && livre; espera += ((parado ? 1.0f : 0.0f) - espera) * (1 - std::exp(-dt * 3)); const float t = relogio + fase;
  const float vento = std::sin(t * 0.83f * passo) + 0.5f * std::sin(t * 1.71f + 1.3f); Vector3 lado = frente.GetRotated2D(0.5f * pi);
  Vector3 quadril = p.pos[0]; quadril.coords[2] += fora0.coords[2]; quadril += lado * ((vento * 0.016f * balanco + descanso * 0.045f * std::sin(t * 0.21f * passo)) * espera);
  // guarda baixa: goleiro com a bola perto e marcador de frente para o dono da bola
  { float g = 0; if (livre && ereto > 0.5f && l.emJogo) { if (l.goleiro) g = 1 - Sobe(18, 34, longeBola); else if (!l.dono && rapidez < 3.6f) g = 0.75f * (1 - Sobe(3.0f, 7.5f, longeBola)); } guarda += (g - guarda) * (1 - std::exp(-dt * 4)); }
  quadril.coords[2] -= guarda * 0.055f + (l.finta && l.finta != 6 ? 0.050f * sino : 0);
  if (l.goleiro) quadril.coords[2] += guarda * espera * 0.012f * std::sin(t * 7.0f);
  Quaternion q0 = Junta(corpo, pronto[0]);
  Quaternion q1 = Junta(Junta(corpo, pronto[1]), Giro(Vector3((tronco * 0.6f + guarda * 0.13f + 0.012f * std::sin(t * 1.9f) * espera) * ereto, (0.020f * vento * balanco * espera) * ereto, 0.012f * std::sin(t * 0.61f + 2) * espera)));

  { const float g = l.emJogo && !l.goleiro && parado && ereto > 0.5f && guarda < 0.2f ? Sobe(11, 19, longeBola) : 0; descanso += (g - descanso) * (1 - std::exp(-dt * (g < descanso ? 9.0f : 1.6f))); }
  // ---------- 3. Bracos: a passada de cada um ----------
  Quaternion b[4]; const float solto = livre && ereto > 0.5f ? 1.0f : 0.0f;
  for (int k = 0; k < 2; k++) {
    const int s = k ? 5 : 3; const float sinal = k ? 1.0f : -1.0f; Vector3 om = Vetor(Junta(pronto[1].GetInverse(), pronto[s])), cot = Vetor(Junta(pronto[s].GetInverse(), pronto[s + 1]));
    const float amp = 1 + (braco - 1) * solto; om = om * amp; cot.coords[0] += cotovelo * solto * Sobe(0.5f, 2.5f, rapidez);
    if (l.goleiro) { om = om + (Vector3(-0.50f, sinal * 0.30f, 0) - om) * (0.75f * guarda * solto); cot = cot + (Vector3(-0.95f, 0, 0) - cot) * (0.70f * guarda * solto); }
    else om.coords[1] += sinal * 0.16f * guarda * solto;
    if (descanso > 0.01f) { // esperando longe da bola: mao na cintura, bracos soltos ou uma mao so, conforme a pessoa e a hora
      const int modo = ((int)(t / 14) + (int)(fase * 7)) % 5; const bool cintura = modo == 1 || (modo == 2 && k == 0);
      mao[k] += ((cintura ? 1.0f : 0.0f) - mao[k]) * (1 - std::exp(-dt * 3));
    } else mao[k] = 0;
    om.coords[0] += 0.02f * std::sin(t * 1.9f + 0.5f) * espera;
    b[k * 2] = Junta(q1, Giro(om)); b[k * 2 + 1] = Junta(b[k * 2], Giro(cot));
  }

  // ---------- 4. Cabeca: procura a bola com atraso de gente, sem torcer o pescoco ----------
  Quaternion q2 = Junta(corpo, pronto[2]);
  {
    Vector3 quer3(0); const bool podeOlhar = ereto > 0.4f && !queda && l.emJogo;
    if (podeOlhar) {
      const Vector3 olho = p.pos[2] + Vector3(0, 0, 0.12f), f = q2 * Vector3(0, -1, 0); Vector3 d = bola - olho; d = d.GetNormalized(f);
      const float w = l.dono ? 0.42f * (0.6f + 0.4f * std::sin(t * 2.3f)) : 0.62f; const Vector3 g = Vetor(Leva(f, d)); const float virado = f.Get2D().GetNormalized(frente).GetDotProduct(d.Get2D().GetNormalized(frente));
      quer3 = Limita(g * w, 0.62f) * Sobe(-0.75f, -0.15f, virado);
    }
    cabeca = cabeca + (quer3 - cabeca) * (1 - std::exp(-dt * 7)); q2 = Junta(Giro(cabeca), q2);
  }

  // ---------- 5. Pernas: o pe que pisou fica onde pisou ----------
  p.giro[0] = q0; p.giro[1] = q1; p.giro[2] = q2; p.giro[3] = b[0]; p.giro[4] = b[1]; p.giro[5] = b[2]; p.giro[6] = b[3];
  // onde os pes estariam sem a inclinacao do corpo
  Vector3 tornozelo[2]; Quaternion coxa[2], canela[2], sola[2];
  for (int k = 0; k < 2; k++) {
    const int s = k ? 10 : 7; coxa[k] = pronto[s]; canela[k] = pronto[s + 1]; sola[k] = pronto[s + 2];
    Vector3 anca = p.pos[0] + Vector3(0, 0, fora0.coords[2]) + pronto[0] * osso[s]; tornozelo[k] = anca + coxa[k] * osso[s + 1] + canela[k] * osso[s + 2];
  }
  p.pos[0] = quadril; const Vector3 eixo(0, 0, 0.05f); p.pos[0] = eixo + corpo * (p.pos[0] - eixo);
  for (int i = 1; i <= 6; i++) p.pos[i] = p.pos[MAE[i]] + p.giro[MAE[i]] * osso[i];
  for (int k = 0; k < 2; k++) { const float m = Sobe(0, 1, mao[k] * descanso); if (m < 0.01f) continue;   // mao na cintura: ombro e cotovelo resolvidos ate o quadril
    const int s = k ? 5 : 3; const float fora = osso[s].coords[0] > 0 ? 1.0f : -1.0f, c1 = osso[s + 1].GetLength(), c2 = 0.25f; const Vector3 eixoB = osso[s + 1] * (1 / std::max(0.01f, c1));
    const Vector3 d = p.pos[0] + p.giro[0] * Vector3(fora * 0.185f, 0.0f, 0.10f) - p.pos[s]; const float r = clamp(d.GetLength(), std::fabs(c1 - c2) + 0.03f, (c1 + c2) * 0.99f); const Vector3 u = d.GetNormalized(Vector3(0, 0, -1));
    Vector3 polo = q1 * Vector3(fora, 0.55f, 0); polo = (polo - u * polo.GetDotProduct(u)).GetNormalized(lado); const float x = (r * r + c1 * c1 - c2 * c2) / (2 * r), y = std::sqrt(std::max(0.0f, c1 * c1 - x * x));
    const Vector3 cotv = u * x + polo * y; const Quaternion g1 = Junta(Leva(p.giro[s] * eixoB, cotv.GetNormalized(u)), p.giro[s]), g2 = Junta(Leva(p.giro[s + 1] * eixoB, (u * r - cotv).GetNormalized(u)), p.giro[s + 1]);
    p.giro[s] = p.giro[s].GetSlerped(m, g1).GetNormalized(); p.giro[s + 1] = p.giro[s + 1].GetSlerped(m, g2).GetNormalized(); p.pos[s + 1] = p.pos[s] + p.giro[s] * osso[s + 1];
  }
  for (int k = 0; k < 2; k++) {
    Pe &q = pe[k]; const int s = k ? 10 : 7; Vector3 alvo = tornozelo[k];
    if (!l.longe) {
      const Vector3 planta = alvo + sola[k] * PLANTA, mundo = planta + l.base; const float alto = std::min(planta.coords[2], alvo.coords[2] - 0.05f);
      const bool chuta = l.ateToque >= 0 && l.ateToque < 0.22f && k == (tornozelo[0].coords[2] > tornozelo[1].coords[2] ? 0 : 1);  // a perna do toque vai aonde a bola esta
      const float andou = (mundo - q.folga).Get2D().GetLength() / dt; q.folga = mundo;                                        // velocidade desta sola no chao
      const bool pisa = alto < (q.preso ? 0.060f : 0.040f) && andou < std::max(1.3f, rapidez * 0.62f) + 0.4f && !chuta && ereto > 0.3f && !queda;
      if (pisa && !q.preso) { q.preso = true; q.onde = mundo; }
      if (q.preso) {
        Vector3 d = (q.onde - mundo).Get2D(); const float m = 0.10f + 0.030f * std::min(7.0f, rapidez); if (!pisa || d.GetLength() > m) { q.preso = false; q.solta = 1; q.onde = Limita(d, m); d = q.onde; } alvo += d;
      } else if (q.solta > 0.01f) { q.solta *= std::exp(-dt * 13); alvo += q.onde * q.solta; } else q.solta = 0;
      const float fundo = std::min(0.0f, std::min((alvo + sola[k] * PLANTA).coords[2], alvo.coords[2] - 0.075f)); alvo.coords[2] -= fundo;                          // ninguem afunda na grama
    }
    if (l.finta && l.haFinta < 0.5f && ereto > 0.4f && !queda) { // o pe da finta
      const int qual = l.finta == 3 ? (l.haFinta < 0.24f ? 0 : 1) : (l.ladoFinta > 0 ? 0 : 1); if (k == qual) {
        const float fase = l.finta == 3 ? std::fmod(l.haFinta, 0.24f) / 0.24f : clamp(l.haFinta / 0.26f, 0.0f, 1.0f), s0 = std::sin(fase * pi), sk = k ? 1.0f : -1.0f; Vector3 dl = q0 * osso[s]; const float paraFora = dl.Get2D().GetDotProduct(lado) >= 0 ? 1.0f : -1.0f; (void)sk;
        if (l.finta == 3) alvo += (frente * (0.34f * s0) + lado * (paraFora * 0.24f * std::sin(fase * 2 * pi - 0.6f)) + Vector3(0, 0, 0.20f * s0)); // passa por cima da bola, de dentro para fora
        else if (longeBola < 1.3f) { Vector3 vai = bola + Vector3(0, 0, l.finta == 2 ? 0.16f : 0.02f) - alvo; alvo += Limita(vai, 0.42f) * (s0 * (l.finta == 5 ? 0.9f : 0.75f)) + Vector3(0, 0, l.finta == 5 ? 0.16f * s0 : 0); }
        q.preso = false; q.solta = 0;
      }
    }
    // duas barras: coxa e canela alcancam o alvo sem mudar o lado do joelho
    const Vector3 anca = p.pos[0] + q0 * osso[s]; const float c1 = osso[s + 1].GetLength(), c2 = osso[s + 2].GetLength(); Vector3 d = alvo - anca; float r = d.GetLength(); const float max = (c1 + c2) * 0.997f, min = std::fabs(c1 - c2) + 0.05f;
    if (r > max) { alvo = anca + d * (max / r); d = alvo - anca; r = max; } if (r < min) { r = min; } const Vector3 u = d * (1 / std::max(0.001f, d.GetLength()));
    const Vector3 j0 = coxa[k] * osso[s + 1]; Vector3 polo = j0 - u * j0.GetDotProduct(u); if (polo.GetLength() < 0.02f) polo = coxa[k] * Vector3(0, -1, 0) - u * (coxa[k] * Vector3(0, -1, 0)).GetDotProduct(u); polo = polo.GetNormalized(frente);
    const float x = (r * r + c1 * c1 - c2 * c2) / (2 * r), y = std::sqrt(std::max(0.0f, c1 * c1 - x * x)); const Vector3 joelho = u * x + polo * y;
    coxa[k] = Junta(Leva(j0.GetNormalized(u), joelho.GetNormalized(u)), coxa[k]); const Vector3 k2 = canela[k] * osso[s + 2]; canela[k] = Junta(Leva(k2.GetNormalized(u), (d - joelho).GetNormalized(u)), canela[k]);
    p.giro[s] = coxa[k]; p.giro[s + 1] = canela[k]; p.giro[s + 2] = sola[k]; p.pos[s] = anca; p.pos[s + 1] = anca + coxa[k] * osso[s + 1]; p.pos[s + 2] = p.pos[s + 1] + canela[k] * osso[s + 2];
  }
}

// ---------- So para teste ----------
void Naturalidade::Mede(const PoseAtleta &p, const Lance &l, int quem) {
  struct S { bool ok = false; Vector3 base, planta[2]; Quaternion g[13]; Vector3 w[13]; const void *m = 0; float desde = 9; }; static std::map<int, S> mapa; static double anda[4][4], tranco[16][4]; static int afunda = 0, quadros = 0; static double tempo = 0; S &s = mapa[quem];
  const float dt = l.dt; const bool bom = s.ok && dt > 0.004f && dt < 0.08f && (l.base - s.base).GetLength() < 1; if (l.movimento != s.m) s.desde = 0; else s.desde += dt; s.m = l.movimento;
  const float v = bom ? (l.base - s.base).GetLength() / dt : 0; const int f = v < 0.6f ? 0 : v < 3.6f ? 1 : v < 6 ? 2 : 3;
  for (int k = 0; k < 2; k++) {
    const int t = k ? 12 : 9; const Vector3 q = p.pos[t] + p.giro[t] * PLANTA + l.base; const float h = std::min(q.coords[2], p.pos[t].coords[2] - 0.05f), h0 = s.planta[k].coords[2];
    if (bom && q.coords[2] < 0.045f && h0 < 0.045f && (l.funcao <= e_FunctionType_Shot)) { const float d = (q - s.planta[k]).Get2D().GetLength(); if (d / dt < std::max(2.0f, v * 0.75f)) { anda[f][0] += d; anda[f][1] += dt; } } if (h < -0.02f) afunda++; s.planta[k] = q;
  }
  for (int i = 0; i < 13; i++) { const Vector3 w = bom ? Vetor(Junta(p.giro[i], s.g[i].GetInverse())) * (1 / dt) : Vector3(0); if (bom && l.funcao < 16) { const float a = (w - s.w[i]).GetLength(); double *q = tranco[l.funcao]; if (s.desde < 0.15f) { q[0] += a; q[1]++; if (a > 14) q[2]++; } } s.w[i] = w; s.g[i] = p.giro[i]; }
  s.base = l.base; s.ok = true; quadros++; tempo += dt;
  if (quadros % 20000 == 0) { printf("MEDEMOV jogador-segundos %.0f quadro medio %.0f ms\n  sola no chao, cm/s: parado %.1f, andando %.1f, trote %.1f, corrida %.1f\n  afundou %d vezes\n", tempo, 1000 * tempo / quadros, 100 * anda[0][0] / std::max(1e-6, anda[0][1]), 100 * anda[1][0] / std::max(1e-6, anda[1][1]), 100 * anda[2][0] / std::max(1e-6, anda[2][1]), 100 * anda[3][0] / std::max(1e-6, anda[3][1]), afunda);
    static const char *n[16] = { "-", "movimento", "dominio", "matada", "passe", "enfiada", "lancamento", "cabeceio", "chute", "espalma", "agarra", "bloqueio", "tropeco", "carrinho", "especial", "" }; for (int i = 1; i < 15; i++) if (tranco[i][1] > 50) printf("  troca para %s: tranco medio %.1f rad/s, fortes %.1f%%, amostras %.0f\n", n[i], tranco[i][0] / tranco[i][1], 100 * tranco[i][2] / tranco[i][1], tranco[i][1]); fflush(stdout); }
}
