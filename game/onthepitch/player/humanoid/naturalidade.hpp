// Vida de Craque: acabamento dos movimentos em campo. GPL v3.
// Entra depois de tudo: recebe a pose pronta do motor e devolve so a que vai ser desenhada. Nao toca nas juntas que a fisica,
// as colisoes e as decisoes usam, por isso a partida e a mesma com ele ligado ou desligado. VDC_MOVIMENTO=classico desliga.
#ifndef _HPP_NATURALIDADE
#define _HPP_NATURALIDADE

#include "atleta.hpp"

struct Lance {              // o que o jogador esta fazendo neste quadro
  float dt = 0;             // segundos desde o quadro anterior deste jogador
  Vector3 base;             // onde ele esta no campo; as juntas vem em volta deste ponto
  const void *movimento = 0; int quadro = 0;
  int funcao = 0;           // e_FunctionType
  float ateToque = -1;      // segundos ate tocar na bola; -1 = nao vai tocar
  Vector3 bola; bool goleiro = false, longe = false, emJogo = true, dono = false;
  int finta = 0; float haFinta = 9, ladoFinta = 1; // carreira: Carreira::Finta, ha quantos segundos e para que lado
};

class Naturalidade {
  public:
    explicit Naturalidade(unsigned int semente);
    static bool Ligada();
    void Aplica(PoseAtleta &p, const Lance &l);
    static void Mede(const PoseAtleta &p, const Lance &l, int quem);  // so para teste: VDC_MEDEMOV=1 conta pe deslizando e trancos

  protected:
    struct Pe { bool preso = false; Vector3 onde, folga; float solta = 0; };
    bool comecou = false; const void *antes = 0; int quadroAntes = 0, funcaoAntes = 0; float troca = 9, relogio = 0;
    Vector3 baseAntes, vel, acel, posAntes[13], fora0, foraV0; Quaternion alvoAntes[13]; Vector3 giro[13], fora[13], foraV[13];
    Vector3 osso[13]; Pe pe[2]; Vector3 cabeca;
    float inclina = 0, guarda = 0, espera = 0, descanso = 0, mao[2] = { 0, 0 };
    // jeito de cada um, sempre o mesmo
    float braco, cotovelo, tronco, fase, balanco, passo;
};

#endif
