// Vida de Craque: embaixadinhas. A bola voa com a gravidade de verdade e so muda de rumo quando o pe ou a coxa chega nela. GPL v3.
// Nao decide nada: a carreira manda quantos toques o jogador ganhou (U.ritmo em ui.js) e aqui eles sao feitos, um por um, e contados.
#ifndef _HPP_VDC_MALABAR
#define _HPP_VDC_MALABAR

#include <cmath>

#include "base/math/vector3.hpp"

using namespace blunted;

struct Malabar {
  enum { NO_PE, NO_AR, ESCAPOU, VOLTA, SOBE, FIM };
  bool ligado = false; int fase = NO_PE, faltam = 0, erro = 0, feitos = 0, perna = 0, tipo = 0, conta = 0; bool pedido = false;
  float t = 0, dura = 0.4f, gira = 0, mole = 0, relogio = 0;
  Vector3 bola, de, v;                            // relativos ao corpo: x para a direita dele, y para a frente, z para cima
  Vector3 toque[2][2];                            // onde a bola encosta: perna (0 esquerda, 1 direita) e tipo (0 pe, 1 coxa)
  float ergue[2] = { 0, 0 }, coxa[2] = { 0, 0 };  // quanto cada perna sobe e quanto disso e joelho dobrado para a coxa

  void Liga() { *this = Malabar(); ligado = true; for (int l = 0; l < 2; l++) { const float s = l ? 1.0f : -1.0f; toque[l][0] = Vector3(s * 0.085f, 0.45f, 0.42f); toque[l][1] = Vector3(s * 0.085f, 0.33f, 1.0f); } perna = 1; bola = Vector3(0.05f, 0.62f, 0.11f); fase = VOLTA; de = bola; }
  void Serie(int n, int erro_) { faltam = n; erro = erro_; pedido = true; }   // erro: 0 limpo, 1 balancou, 2 caiu
  void Acaba() { if (ligado && fase != FIM) { fase = FIM; t = 0; de = bola; v = Vector3(0, 0.25f, 0.2f); } }
  bool Pronto() const { return !pedido && fase == NO_PE; }

  static float S(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }

  void Lanca() { // do pe que esta com a bola para a outra perna; de vez em quando a coxa
    de = bola; perna = 1 - perna; conta++; tipo = faltam > 2 && conta % 5 == 3 ? 1 : 0; const float sobe = toque[perna][tipo].coords[2] - de.coords[2]; dura = tipo ? 0.52f : sobe < -0.3f ? 0.46f : 0.40f; t = 0; fase = NO_AR;
  }

  void Passo(float dt) {
    if (!ligado) return; const float g = 9.8f; t += dt; relogio += dt; const Vector3 antes = bola; float quer[2] = { 0, 0 }, joelho[2] = { coxa[0], coxa[1] };
    if (fase == NO_PE) { // bola parada no peito do pe
      quer[perna] = 0.94f + 0.03f * std::sin(relogio * 3.1f); joelho[perna] = 0; mole *= std::exp(-3.0f * dt); bola = toque[perna][0]; if (mole > 0.01f) bola += Vector3(0.05f * std::sin(relogio * 19), 0.03f * std::sin(relogio * 23), 0.02f * std::fabs(std::sin(relogio * 17))) * mole;
      if (pedido) { if (t > 0.10f) { if (faltam > 0) Lanca(); else { pedido = false; if (erro == 2) { fase = ESCAPOU; t = 0; v = Vector3(perna ? 0.9f : -0.9f, 1.5f, 2.6f); } else if (erro == 1) mole = 1; } } else quer[perna] = 0.86f; }
    } else if (fase == NO_AR) {
      const Vector3 para = toque[perna][tipo]; const float k = t / dura; joelho[perna] = (float)tipo; quer[perna] = S(dura - 0.24f, dura - 0.015f, t); quer[1 - perna] = 1.06f * (1 - S(0.03f, 0.22f, t));
      bola = de + (para - de) * k; bola.coords[2] += 0.5f * g * t * (dura - t);
      if (t >= dura) { feitos++; faltam--; bola = para; if (faltam > 0) { const float resto = t - dura; Lanca(); t = resto; } else { pedido = false; fase = NO_PE; t = 0; if (erro == 2) { fase = ESCAPOU; v = Vector3(perna ? 0.9f : -0.9f, 1.5f, 2.6f); } else if (erro == 1) mole = 1; } }
    } else if (fase == ESCAPOU) { // bateu mal: a bola foge, quica e para longe do pe
      quer[perna] = 0.95f * (1 - S(0.10f, 0.45f, t)); v.coords[2] -= g * dt; bola += v * dt; if (bola.coords[2] < 0.11f) { bola.coords[2] = 0.11f; v.coords[2] = std::fabs(v.coords[2]) > 0.8f ? std::fabs(v.coords[2]) * 0.52f : 0; v.coords[0] *= 0.62f; v.coords[1] *= 0.62f; }
      if (t > 1.15f) { fase = VOLTA; t = 0; de = bola; perna = 1; }
    } else if (fase == VOLTA) { // puxa de volta com a sola
      const float k = S(0, 0.42f, t); const Vector3 chega(0.09f, 0.44f, 0.11f); bola = de + (chega - de) * k; bola.coords[2] = 0.11f; quer[1] = 0.45f * k; joelho[1] = 0; if (t > 0.46f) { fase = SOBE; t = 0; de = bola; }
    } else if (fase == SOBE) { // e levanta com o peito do pe
      const float k = S(0, 0.30f, t); bola = de + (toque[1][0] - de) * k; bola.coords[2] += 0.10f * std::sin(k * 3.1416f); quer[1] = 0.25f + 0.70f * S(0.02f, 0.28f, t); if (t > 0.32f) { fase = NO_PE; perna = 1; t = 0; }
    } else { // fim: mata a bola no chao e pisa nela
      v.coords[2] -= g * dt; bola += v * dt; bola.coords[1] += (0.36f - bola.coords[1]) * dt * 4; bola.coords[0] += (0.09f - bola.coords[0]) * dt * 4; if (bola.coords[2] < 0.11f) { bola.coords[2] = 0.11f; v.coords[2] = std::fabs(v.coords[2]) > 0.8f ? std::fabs(v.coords[2]) * 0.4f : 0; }
      quer[1] = t < 0.35f ? 0.9f * (1 - S(0, 0.3f, t)) : 0.52f * S(0.35f, 0.7f, t); joelho[1] = 0;
    }
    for (int l = 0; l < 2; l++) { ergue[l] += (quer[l] - ergue[l]) * (1 - std::exp(-dt * 38)); coxa[l] += (joelho[l] - coxa[l]) * (1 - std::exp(-dt * 30)); }
    gira += (fase == NO_PE ? 0 : (bola - antes).GetLength() * 5);
  }
};

#endif
