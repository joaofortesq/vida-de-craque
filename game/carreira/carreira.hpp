// Vida de Craque: o atleta da carreira dentro do campo (partida e exercicios). GPL v3.
#ifndef _HPP_VDC_CARREIRA
#define _HPP_VDC_CARREIRA

#include <map>
#include <string>
#include <vector>

#include <boost/thread/mutex.hpp>

#include "base/math/vector3.hpp"

class Match;
class Player;
class PlayerBase;
class PlayerData;
class TeamData;
class Team;

using namespace blunted;

// Tudo vem do pedido da carreira (VDC_CARREIRA, "chave=valor;..."), montado em assets/carreira/js/ponte.js
struct EquipeDaCarreira;

class Carreira {
  public:
    static Carreira &Get();

    bool Ligada() const { return ligada; }
    const std::string &Modo() const { return modo; }
    bool Exercicio() const { return ligada && modo != "partida"; }
    bool fimAvisado = false;
    std::string Som() const { return Txt("som", Exercicio() ? "treino" : "estadio"); }  // que campo e este, para o ouvido
    float Hora() const { return Num("hora", 960); }      // minutos do dia em que o jogo acontece, para a luz do campo
    std::string Cena() const { return Txt("cena", Exercicio() ? "ct" : "municipal"); }  // bairro, municipal, grande, ct ou classico
    std::string Placas() const { const std::string p = Txt("placas"); return p == "br" || p == "es" || p == "en" ? "_" + p : ""; }  // anuncios do pais, quando o jogo nao e na regiao do Pinhal
    float Publico() const { return Num("publico", 60) / 100.0f; }  // parte dos lugares ocupados
    bool EmCasa() const { return Num("casa", 1) > 0; }   // a maioria da arquibancada e nossa
    float Minutos() const { return Num("minutos", 4); }

    bool Equipes(EquipeDaCarreira *e);                   // le as duas equipes do texto da partida. false: seguem os times do banco
    // Forca de verdade, nas ligas: ninguem perde atributo por causa da dificuldade, e a diferenca entre os jogadores pesa mais
    bool ForcaReal() const { return real; }
    float Pesa(float v) const { return clamp(0.70f + (v - 0.70f) * contraste, 0.08f, 1.0f); }
    void Prepara(TeamData *nosso, TeamData *deles);      // poe o atleta no time e acerta o nivel dos outros
    void Comeca(Match *m);
    Player *Atleta() const { return atleta; }
    bool Preso() const;                                  // so o atleta e controlado
    void TrocaCamera() { cameraAtras = !cameraAtras; }
    bool Atras() const;                                  // camera atras do atleta

    void Toque(Player *p, int tipo);                     // qualquer toque na bola
    void Passe(Player *p);
    void Chute(Player *p);
    void Gol(int time, Player *autor, bool contra);
    Player *Cobrador(Team *t, int tipo, const Vector3 &bola) const;   // falta perto do gol e penalti: do atleta, se ele joga na frente
    bool pedidoNaFrente = false;
    void Pede(bool naFrente = false);                                         // "toca em mim"
    bool Pedido(Player *quemTem);                        // livre: a bola vem sempre. Marcado: depende da moral com o time
    float Moral() const { return moral; }
    bool ComABola() const { return comBola; }
    float TempoComABola() const { return comBola ? Agora() - ganhouEm : 0; }
    bool PediuAgora() const { return Agora() - pediuEm < 4.0f; }

    void Dribla();                                       // botao de drible: sai para o lado livre e deixa o marcador no lugar
    bool Driblando(Vector3 &direcao) const { if (Agora() > dribleAte) return false; direcao = dribleDir; return true; }
    bool Enganado(PlayerBase *p) const;
    bool Respeita(Player *rival) const;                  // o marcador chega, mas da um tempo antes do bote
    void PasseVai(Player *de, Player *para);             // saiu um passe com destino
    bool PasseParaMim() const;                           // a bola esta vindo para o atleta
    bool VaiNaBola() const { return vaiNaBola; }         // o atleta esta indo buscar a bola? senao, um companheiro vai

    void Passo();                                        // exercicios: um passo de 10 ms
    int Papel(PlayerBase *p, Vector3 &onde, float &vel) const;  // 0 livre, 1 parado, 2 vai para onde
    std::vector<float> MarcasNaTela();                   // para a tela: x, y, distancia, tipo (1 va ate ali, 2 passe para ele, 3 adversario, 4 a bola cai ali)
    bool ProximaMarca(Vector3 &p) const { if (alvo >= alvos.size()) return false; p = alvos[alvo].Get2D(); return true; }
    bool ZonaDeCruzar() const { return zonaCruzar; }     // na ponta, perto da area: o botao de enfiar vira cruzamento
    Player *AlvoCruzamento(const Vector3 &direcao, float forca) const;
    struct Plano { int vez = 0; std::vector<Vector3> alvos; size_t alvo = 0; Vector3 inicio, marcado; bool temMarcado = false, valendo = false; float lado = 1; int nv = 1; };
    Plano OPlano() { boost::mutex::scoped_lock l(travaPlano); return plano; }   // o exercicio como esta agora, para o material no gramado (TreinoCampo). So leitura
    float Chuva() const { return clamp(Num("chuva", 0), 0.0f, 1.0f); }
    std::string Bordas() const { return Txt("bordas", "auto"); }
    bool Cinema() const { return Txt("cinema", "novo") != "classico"; }
    bool Replay() const { return Txt("replay", "auto") != "nao"; }
    bool Material() const { return Txt("material", "novo") != "classico"; }
    std::string Estado();                                // para a tela: titulo|feitas|total|nota|segundos|fim
    std::string Resultado();                             // JSON que volta para a carreira

  private:
    bool cameraAtras = true;
    Carreira();
    std::string Txt(const std::string &c, const std::string &d = "") const { std::map<std::string, std::string>::const_iterator i = v.find(c); return i == v.end() ? d : i->second; }
    float Num(const std::string &c, float d = 0) const { std::map<std::string, std::string>::const_iterator i = v.find(c); return i == v.end() || i->second.empty() ? d : (float)atof(i->second.c_str()); }
    void Tentativa();
    void Fecha(float pontos, const std::string &aviso);
    void Poe(Player *p, float x, float y, float olhaX, float olhaY);
    void Guarda(Player *p, int i);
    void Bola(float x, float y);
    float Agora() const;

    std::map<std::string, std::string> v;
    bool ligada, proprias = false, real = false; float contraste = 1; std::string modo;  // proprias: os dois times vieram da carreira
    Match *match; Player *atleta; int vaga;

    int gols, assist, passes, certos, desarmes, chutes, noAlvo, perdas, seguidos;
    float moral = 55, pediuEm = -99, pedidoPode = 0, pedidoDura = 1, sorte = 0, sorteEm = -99, ganhouEm = 0, dribleAte = 0, driblePode = 0; bool comBola = false; int recusa = 0; Vector3 dribleDir;
    std::map<const void*, float> enganados, pertoDesde;
    void MudaMoral(float q) { moral = clamp(moral + q, 5.0f, 100.0f); }
    float pedidoAte, praMimAte, foiAte; bool vaiNaBola; void Decide();
    Player *ultimo, *recebeu; int ultimoTime; bool passeNoAr, chuteNoAr; float passeEm, chuteEm;

    void Ensina(); void Dica(int d, int botao, float dura = 0.7f);
    int dica = 0, botao = 0, situacao = 0; float dicaAte = 0, ensinaEm = 0; bool zonaCruzar = false; int marcaTipo[2] = { 0, 0 }; Vector3 marcaPos[2];

    int feitas, total, etapa; float soma, inicio, limite, espera, fimEm, acabou; bool comecou, valendo;
    std::map<const void*, std::pair<int, Vector3> > papeis;
    std::vector<Vector3> alvos; size_t alvo;
    Player *marcado; float ladoGol;
    Plano plano; boost::mutex travaPlano; void Anota(bool nova);
};

#endif
