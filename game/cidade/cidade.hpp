// Vida de Craque: a cidade dentro do motor do campo. GPL v3.
#ifndef _HPP_VDC_CIDADE
#define _HPP_VDC_CIDADE

#include <atomic>
#include <map>
#include <string>
#include <vector>
#include "fliperama.hpp"
#include "malabar.hpp"

#include <boost/thread/mutex.hpp>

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

    void Put();                     // um passo por quadro desenhado
    std::string GetLugar();
    std::string Estado();           // onde o atleta esta, para a carreira: "x|z|ang|vel|bike|sala|giro|rota|dia_claro"
    std::vector<float> Marcas();    // na tela: x, y (0 a 1), distancia e tipo (1 novidade, 2 compromisso); fora da tela, x e y sao a direcao
    void Ordem(const std::string &o) { boost::mutex::scoped_lock l(travaOrdens); ordens.push_back(o); }  // pedidos da carreira, ver Cumpre

  private:
    struct Leitor;
    typedef boost::intrusive_ptr < Resource<GeometryData> > Dados;
    struct Osso { Vector3 loc; Matrix4 inv; };
    struct Clipe { int n; std::vector<float> v; };     // por quadro: 24 quaternions e a posicao da pelve
    struct Corpo { bool mulher; float quadril; Vector3 escala; std::vector<Osso> ossos; Dados dados, simples; };  // simples: malha para quem esta longe
    struct Gente {
      std::string id, sala;
      const Corpo *corpo; boost::intrusive_ptr<Geometry> malha, simples;
      Vector3 pos, casa; float escala, larg, rumo, rumoCasa, vel, v, fase, relogio, falando; int modo; bool fixo, ativo, novo; int anda;   // anda: 1 vai ate a casa a pe, 2 segue o atleta
      Vector3 mao[2]; bool leva; float perna; const Malabar *malabar; Vector3 toque[2];          // onde estao as maos, se leva algo com as duas, e a perna da embaixadinha
      float rota[4]; int sentido;                      // so para quem passeia na calcada
    };
    struct Sala { std::string id, nome; float x, y, w, d, ex, ey, sx, sy, lx, ly, lado; };
    struct Carro { Carro() : i(0), x(0), y(0), ang(0), v(0), vm(0), preso(0) {} std::vector< boost::intrusive_ptr<Geometry> > malhas; float rota[4][2]; int i; float x, y, ang, v, vm, preso; };
    enum { PARADO, ANDA, TROTA, CORRE, DISPARA, BIKE, SENTADO, FALA, M_PARADO, M_ANDA, M_FALA, SUPINO };
    enum { DE_PE, SENTA, DEITA, EMPURRA, DANCA };          // modos de pose

    void CarregaMapa();
    void CarregaGente();
    void CarregaLugares();
    boost::intrusive_ptr<Geometry> Cria(const std::string &nome, Dados dados);
    Gente NovaPessoa(const std::string &avatar, float altura);
    void Robo(float &dx, float &dy, bool &corre);
    bool Livre(float x, float y, float r) const;
    void Desprende(Vector3 &p) const;        // caiu dentro de carro, muro ou banco: vai para o ponto livre mais perto
    void Move(Vector3 &p, float dx, float dy) const;
    float Altura(float x, float y) const;
    float LivraCamera(const Vector3 &de, const Vector3 &ate, float folga) const;
    void Anima(Gente &g, float dt, float v, bool bike);
    void AndaCarros(float dt);
    void AndaGente(float dt);
    void MostraLugar();
    void LeCorpo(Leitor &f, Corpo &c, const std::string &nome);
    void CarregaSimples(const std::vector<std::string> &ordem);
    void Cumpre(const std::string &ordem);
    void Elenco(const std::vector<std::string> &c);
    void Foca(const std::string &id, const std::string &avatar, float altura);
    void NovoCorpo(const std::string &arquivo, float largura, float altura);
    void Hora(float minuto);
    void Rota(float x, float y);
    std::vector<float> MarcasNaTela();
    void Leva(const std::string &o);
    void MostraCarga(float dt);
    void Olha(const Vector3 &de, const Vector3 &para, float dt, float rapidez);

    boost::shared_ptr<Scene3D> scene3D;
    boost::intrusive_ptr<Node> raiz;
    boost::intrusive_ptr<Camera> camera;
    boost::intrusive_ptr<Light> sol;

    std::vector<float> solidos;       // x0 y0 x1 y1 altura
    std::vector<int> pai;
    std::vector<Clipe> clipes;
    std::map<std::string, Corpo> corpos;
    std::vector< boost::intrusive_ptr<Geometry> > rua, bike;
    std::map<int, std::vector< boost::intrusive_ptr<Geometry> > > cargas;   // sacola, caixa, bandeja, bola... (duas pecas de cada, uma por mao)
    int carga, cargaLado; bool naGarupa;
    float bolaT, bolaDura, bolaAlta, bolaZ, bolaV; bool embaixa;
    Malabar malabar;                  // embaixadinhas: toques de verdade, contados um a um
    Fliperama fliper;                 // o jogo na tela da maquina do fliper
    Vector3 perto, pertoAlvo; bool pertoOk; float volta;   // camera de perto numa atividade e a volta suave para a normal
    Vector3 voltaPos; Quaternion voltaGiro;
    bool CameraDaAtividade(float dt);
    std::vector<Vector3> trilha;      // por onde o atleta passou, para quem o segue
    std::vector< std::pair<int, boost::intrusive_ptr<Geometry> > > moveis;   // numero da sala e a peca
    std::vector<Sala> salas;
    std::vector<Gente> gente;
    std::vector<Carro> carros;
    Gente eu;
    boost::mutex travaOrdens; std::string ultEstado; std::vector<float> ultMarcas; float aspecto;   // com o jogo pausado a trava pode estar presa: a tela nunca espera por ela
    boost::mutex trava;               // o botao da tela vem de outra linha de execucao

    int sala;                         // -1 = rua
    std::vector<std::string> ordens;
    Corpo *meuCorpo;
    int foco;                         // com quem conversa, -1 = ninguem
    int cena;                         // 0 joga, 1 tela inicial, 2 criacao do atleta
    bool preso, naBike, rosto, pose, comBike;
    float poseZ, poseGiro, lento, minuto, chegou;
    std::vector<Vector3> rota; size_t passoRota;
    std::vector<Vector3> postes, marcas;    // marcas: x, y e tipo
    Vector3 camPos, camAlvo; bool camSolta;
    float vel, camGiro, camSobe, camDist, semMao, tempo, dtMedio;
    unsigned long long ultimo;

};

#endif
