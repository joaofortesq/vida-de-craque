// Vida de Craque: onde o jogo acontece. Campo de bairro, estadio municipal, grande estadio ou centro de treinamento, com a torcida de cada um. GPL v3.
// So aparencia: gramado, linhas, traves, fisica e lances continuam os mesmos. Os cenarios saem de ferramentas/estadios.
#ifndef _HPP_CENARIO
#define _HPP_CENARIO

#include <string>
#include <vector>

#include "scene/objects/geometry.hpp"
#include "scene/scene3d/node.hpp"
#include "scene/scene3d/scene3d.hpp"

using namespace blunted;

class Cenario {
  public:
    // que cenario este jogo pede: "bairro", "municipal", "grande", "ct" ou "classico"
    static std::string Escolha();
    static bool Terra() { return Escolha() == "bairro"; }  // o gramado do bairro e ralo, com terra

    // monta tudo debaixo de um no; falso se faltar arquivo ou se o aparelho nao abrir os programas (segue o estadio classico)
    bool Carrega(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, const std::string &uniformeCasa, const std::string &uniformeFora);
    void Olha(const Vector3 &camera);  // torcedores perto da camera usam a malha completa

    // o som ja descobre o gol e a bola perigosa; a torcida so acompanha
    static void Tempo(float segundos, float agito);
    static void Gol(bool casa);
    static void Quase(bool casa);
    int Pessoas() const { return pessoas; }

  private:
    struct Bloco { Vector3 meio; boost::intrusive_ptr<Geometry> perto, longe; bool deTao = false; };
    std::vector<Bloco> blocos;
    float alcance = 0;
    int pessoas = 0;
};

#endif
