// Vida de Craque: o corpo novo dos jogadores em campo. GPL v3.
// So a aparencia: as juntas, os movimentos e as decisoes continuam vindo do HumanoidBase.
// VDC_CORPO=classico volta ao corpo antigo; se faltar arquivo, a volta e automatica.
#ifndef _HPP_ATLETA_CORPO
#define _HPP_ATLETA_CORPO

#include <string>
#include <vector>

#include "scene/objects/geometry.hpp"
#include "scene/scene3d/node.hpp"
#include "scene/scene3d/scene3d.hpp"

using namespace blunted;

// Cores lineares, quanto o rosto e o porte fogem do modelo e o que vai escrito nas costas
struct VisualAtleta {
  int cabeca = 0, numero = 0;
  std::string nome, uniforme, pacote;  // pacote: arquivo do seu atleta feito pela carreira (o mesmo da cidade)
  Vector3 pele, cabelo;
  float porte = 1, rosto = 1, queixo = 0;
};

struct PoseAtleta {  // juntas do jogo, na ordem do motor: 0 corpo, 1 tronco, 2 pescoco, 3 e 4 braco esquerdo, 5 e 6 direito, 7 a 9 perna esquerda, 10 a 12 direita
  Vector3 pos[13]; Quaternion giro[13]; Quaternion mao[2]; float dedos[2] = { 0, 0 };
};

class CorpoAtleta {
  public:
    static bool Ligado();
    static Vector3 CorDePele(int tom, unsigned int semente);
    static Vector3 CorDeCabelo(const std::string &nome);
    static std::vector<std::string> Cores(const std::string &uniforme);  // cores do clube, de media/atleta/uniformes.txt
    static void PoeCores(const std::string &nome, const std::string &cores);  // uniforme que vem no texto da partida, no formato de uniformes.txt
    static Vector3 Cor(const std::string &hex);  // "#rrggbb" para cor linear
    static int CabecaPara(const std::string &estilo, int tom, unsigned int vez);
    static boost::intrusive_ptr < Resource<Surface> > Uniforme(const std::string &nome);  // folha pintada com as cores do clube

    CorpoAtleta(const VisualAtleta &visual, boost::intrusive_ptr<Node> no, boost::shared_ptr<Scene3D> cena, int id);
    void Vista(const std::string &uniforme);
    void Move(const PoseAtleta &pose, float altura);
    void Escolhe(float naTela);  // parte da altura da tela que o jogador ocupa: escolhe o nivel de detalhe
    int Nivel() const { return nivel; }

  protected:
    void Costas(boost::shared_ptr<Scene3D> cena, boost::intrusive_ptr<Node> no, int id);
    VisualAtleta v;
    boost::intrusive_ptr<Geometry> niveis[3], sombra, costas;
    int nivel = -1;
};

#endif
