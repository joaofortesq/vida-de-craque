// Vida de Craque: o jogo que aparece na tela da maquina "GOL!" do fliper. GPL v3.
// So desenha: quem sorteia a faixa, conta os pontos e decide o resultado e a carreira (assets/carreira/js/ui.js, U.ritmo).
#ifndef _HPP_VDC_FLIPERAMA
#define _HPP_VDC_FLIPERAMA

#include <map>
#include <string>
#include <vector>

#include "defines.hpp"
#include "scene/scene3d/scene3d.hpp"
#include "scene/objects/geometry.hpp"

using namespace blunted;

class Fliperama {
  public:
    void Liga(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> raiz, int total, int recorde);
    void Desliga();                                  // some a tela, a textura e as contas: nada fica rodando
    bool Ligado() const { return ligado; }
    void Mira(float a, float l, float fase, float vel);                  // lado aberto do gol (0 a 1) e a mira, que vai e volta
    void Chuta(float qualidade, float onde, int pontos);                 // qualidade: 1 e 0,75 entram; 0,3 passa perto; 0 o goleiro pega
    void Acaba(int pontos, bool novo);
    void Quadro(float dt);
    static Vector3 Centro() { return Vector3(875.06f, -396.8f, 1.36f); } // meio da tela da maquina, na sala do fliper

  private:
    struct Peca { float u0, v0, u1, v1, w, h; };
    struct Papel { float x, y, vx, vy, giro, roda, tam; Vector3 cor; };
    void Q(const Peca &p, float x, float y, float w, float h, int camada, const Vector3 &cor = Vector3(1), bool vira = false, float giro = 0);
    void Texto(const std::string &t, float x, float y, float tam, int camada, const Vector3 &cor, int alinha = 0);
    float Sorte() { semente = semente * 1664525u + 1013904223u; return (semente >> 8) / 16777216.0f; }

    bool ligado = false; boost::intrusive_ptr<Node> no; boost::intrusive_ptr<Geometry> malha; std::map<std::string, Peca> pecas;
    float *o = 0; int nv = 0, usados = 0; unsigned int semente = 5;
    int total = 10, recorde = 0, pontos = 0, mostra = 0; std::vector<int> feitos;
    bool mirando = false; float a = 0, l = 0, fase = 0, vel = 0, tempo = 0, desde = 9;
    float q = 0, onde = 0, alto = 0, golX = 0.5f, golDe = 0.5f, golPara = 0.5f; bool chutou = false, fim = false, novo = false; float fimEm = 0;
    std::vector<Papel> papeis;
};

#endif
