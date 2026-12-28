// Vida de Craque: a cidade dentro do motor do campo. GPL v3.
#ifndef _HPP_VDC_CIDADE
#define _HPP_VDC_CIDADE

#include <atomic>
#include <string>
#include <vector>

#include "scene/scene3d/node.hpp"
#include "scene/scene3d/scene3d.hpp"
#include "scene/objects/camera.hpp"
#include "scene/objects/geometry.hpp"
#include "scene/objects/light.hpp"
#include "base/math/matrix4.hpp"

using namespace blunted;

// Comandos da camera vindos da tela ou do analogico direito
struct ComandoCidade {
  std::atomic<float> giro{0}, sobe{0};         // arrasto acumulado, em radianos
  std::atomic<float> giroVel{0}, sobeVel{0};   // analogico, -1 a 1
};
extern ComandoCidade g_comandoCidade;

class Cidade {

  public:
    Cidade();
    ~Cidade();

    void Put();   // um passo por quadro desenhado
    Vector3 GetPosicao() const { return pos; }
    std::string GetLugar() const;

  private:
    struct Osso { int pai; Vector3 loc; Matrix4 inv; };
    struct Clipe { int n; std::vector<float> v; };   // por quadro: 24 quaternions e a posicao da pelve

    void CarregaMapa();
    void CarregaPessoa();
    boost::intrusive_ptr<Geometry> Cria(const std::string &nome, boost::intrusive_ptr < Resource<GeometryData> > dados);
    void Robo(float &dx, float &dy, bool &corre);
    bool Livre(float x, float y, float r) const;
    void Move(float dx, float dy);
    float Altura(float x, float y) const;
    float LivraCamera(const Vector3 &de, const Vector3 &ate) const;
    void Anima(float dt, float v);

    boost::shared_ptr<Scene3D> scene3D;
    boost::intrusive_ptr<Node> raiz;
    boost::intrusive_ptr<Camera> camera;
    boost::intrusive_ptr<Light> sol;
    boost::intrusive_ptr<Geometry> pessoa;

    std::vector<float> solidos;       // x0 y0 x1 y1 altura
    std::vector<Osso> ossos;
    std::vector<Clipe> clipes;        // parado, anda, trota, corre, dispara
    Vector3 escala;

    Vector3 pos;
    float chao, rumo, vel, fase, tParado;
    float camGiro, camSobe, camDist, semMao;
    unsigned long long ultimo;
    float dtMedio;
    float tempo;

};

#endif
