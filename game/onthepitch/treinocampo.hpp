// Vida de Craque: o material dos treinos no gramado: cones, estacas, bandeiras, aros no gol, areas marcadas e o caminho. GPL v3.
// So aparencia. As posicoes vem do exercicio (Carreira::OPlano); nada daqui segura a bola, desvia jogador ou da ponto.
#ifndef _HPP_VDC_TREINOCAMPO
#define _HPP_VDC_TREINOCAMPO

#ifndef GPFB_HEADLESS

#include <string>
#include <vector>

#include "../carreira/carreira.hpp"
#include "scene/scene3d/scene3d.hpp"
#include "scene/objects/geometry.hpp"

using namespace blunted;

class TreinoCampo {
  public:
    void Comeca(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no);
    void Quadro(const Vector3 &bola, const Vector3 &eu, unsigned long agora);

  private:
    struct Peca { int tipo, cor; Vector3 p, u; float tomba, vai; };   // tipo: 0 cone, 1 estaca, 2 bandeira, 3 prato. u: para onde olha, ou para onde caiu
    void Monta(const Carreira::Plano &p);
    void Malha(const Carreira::Plano &p);
    unsigned int Ponto(const Vector3 &p, const Vector3 &n, int cor);
    void Tubo(const Vector3 &pe, const Vector3 &eixo, const Vector3 &lado, float h0, float h1, float r0, float r1, int cor, int lados);
    void Faixa(const Vector3 &a, const Vector3 &b, float largura, int cor);
    void Anel(const Vector3 &c, float r0, float r1, int cor, int lados = 32);
    void Aro(const Vector3 &c, float r, int cor);
    void Seta(const Vector3 &p, const Vector3 &dir, float tam, int cor);

    bool ligado = false; std::string modo; boost::intrusive_ptr<Geometry> geral, aponta; std::vector<Peca> pecas;
    std::vector<Vector3> v, n, t; std::vector<unsigned int> id; int vez = -1; size_t alvo = 999; bool caindo = false; unsigned long antes = 0; Vector3 marcado;
};

#endif
#endif
