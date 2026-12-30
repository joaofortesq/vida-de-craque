// Vida de Craque: acabamento do campo. Gramado de perto, bola, traves, rede, sombra de contato e pedacos de grama. GPL v3.
// So aparencia: le a posicao da bola e dos corpos ja prontos para o desenho e nao devolve nada para a partida.
// VDC_GRAMADO=classico, ou aparelho que nao abra os programas, volta ao gramado, a bola e a rede de antes.
#ifndef _HPP_ACABAMENTO
#define _HPP_ACABAMENTO

#include <deque>
#include <map>
#include <string>
#include <vector>

#include "scene/objects/geometry.hpp"
#include "scene/scene3d/node.hpp"
#include "scene/scene3d/scene3d.hpp"

using namespace blunted;

class Acabamento {
  public:
    // liga o conjunto novo nesta partida; falso segue tudo como antes
    bool Comeca(const std::string &cenario);
    bool Ligado() const { return ligado; }
    void Gramado(boost::intrusive_ptr<Node> campo);                                  // antes de repartir o campo em blocos
    boost::intrusive_ptr<Node> Traves(boost::shared_ptr<Scene3D> cena);              // no novo no lugar de goals.object
    boost::intrusive_ptr<Geometry> Bola(boost::shared_ptr<Scene3D> cena);

    // um corpo pronto para o desenho: tornozelos e pontas dos pes no campo, altura do quadril e o que esta fazendo
    static void Corpo(int quem, const Vector3 *tornozelo, const Vector3 *ponta, const Vector3 &quadril, int funcao);
    void Quadro(const Vector3 &bola, const Vector3 &sol, const Vector3 &olho, unsigned long agora_ms);  // uma vez por quadro, depois dos corpos

  private:
    struct Gente { Vector3 pe[2], ponta[2], quadril; int funcao = 0; };
    struct Antes { Vector3 quadril; bool deitado = false; float espera = 0, desde = 9; bool ok = false; };
    struct Risco { Vector3 a, b; float largura, forca, idade; };
    struct Pedaco { Vector3 p, v; float giro, roda, tam, vida; bool terra; };
    struct Ponto { Vector3 base, normal, d, v; float solto; int viz[4]; };
    struct Pano { std::vector<Ponto> pontos; boost::intrusive_ptr<Geometry> malha; bool mexe = false; };

    void Rede(const Vector3 &bola, float dt);
    void Solta(const Vector3 &onde, const Vector3 &rumo, int quantos, float forca);
    void Risca(const Vector3 &a, const Vector3 &b, float largura, float forca);
    void Marca(std::vector<float> &o, const Vector3 &c, const Vector3 &u, const Vector3 &v, float tipo, float forca, const Vector3 &tom);

    bool ligado = false, terra = false; int teto = 0, tetoRisco = 0;
    std::map<int, Antes> antes; std::deque<Risco> riscos; std::vector<Pedaco> pedacos; Pano pano[2];
    Vector3 bolaAntes, bolaVel; bool bolaOk = false; unsigned long ultimo = 0; unsigned int semente = 88172645u;
    float Sorte() { semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5; return (semente & 0xffffff) / 16777216.0f; }  // proprio: o do motor decide lances
};

#endif
