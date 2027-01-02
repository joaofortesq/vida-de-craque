// Vida de Craque: o atleta da carreira dentro do campo (partida e exercicios). GPL v3.

#include "carreira.hpp"
#include "elencos.hpp"
#include "equipe.hpp"
#include "../onthepitch/player/humanoid/atleta.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

#include "../data/teamdata.hpp"
#include "../data/playerdata.hpp"
#include "../onthepitch/match.hpp"
#include "../onthepitch/ball.hpp"
#include "../onthepitch/team.hpp"
#include "../onthepitch/referee.hpp"
#include "../onthepitch/player/player.hpp"
#include "../onthepitch/player/controller/icontroller.hpp"
#include "../gamedefines.hpp"
#include "base/log.hpp"
#include "teste.hpp"
#include "../onthepitch/AIsupport/AIfunctions.hpp"
#include "../onthepitch/AIsupport/mentalimage.hpp"
#include "../onthepitch/teamAIcontroller.hpp"

Medida g_medida; static const bool g_diario = std::getenv("VDC_DIARIO") != 0;

Carreira &Carreira::Get() { static Carreira c; return c; }

Carreira::Carreira() : ligada(false), match(0), atleta(0), vaga(-1), gols(0), assist(0), passes(0), certos(0), desarmes(0), chutes(0), noAlvo(0), perdas(0), seguidos(0), pedidoAte(0), praMimAte(0), foiAte(0), vaiNaBola(true), ultimo(0), recebeu(0), ultimoTime(-1), passeNoAr(false), chuteNoAr(false), passeEm(0), chuteEm(0),
  feitas(0), total(0), etapa(0), soma(0), inicio(0), limite(0), espera(0), fimEm(0), acabou(0), comecou(false), valendo(false), alvo(0), marcado(0), ladoGol(1) {
  const char *e = std::getenv("VDC_CARREIRA");
  if (!e || !e[0]) return;
  std::string t(e);
  for (size_t p = 0; p < t.size();) { size_t q = t.find(';', p); if (q == std::string::npos) q = t.size(); std::string s = t.substr(p, q - p); size_t i = s.find('='); if (i != std::string::npos) v[s.substr(0, i)] = s.substr(i + 1); p = q + 1; }
  moral = clamp(Num("moral", 55), 5.0f, 100.0f); ligada = v.count("modo") > 0; modo = Txt("modo", "partida"); cameraAtras = Exercicio() || Txt("camera", "atras") == "atras";
}

float Carreira::Agora() const { return match ? match->GetActualTime_ms() / 1000.0f : 0; }
bool Carreira::Preso() const { return ligada && atleta && atleta->IsActive() && (Exercicio() || Txt("comando", "atleta") == "atleta"); }
bool Carreira::Atras() const { return Preso() && cameraAtras; }

// ---------- Elenco ----------
bool Carreira::Equipes(EquipeDaCarreira *e) {
  proprias = real = false; if (!ligada || Exercicio() || Txt("eq1").empty()) return false;
  for (int t = 0; t < 2; t++) {
    std::string erro = e[t].Le(Txt(t ? "eq2" : "eq1")); e[t].arquivo = Txt(t ? "arq2" : "arq1"); if (erro.empty() && e[t].arquivo.empty()) erro = "sem folha de uniforme";
    if (erro.empty() && !t) { const int v = (int)Num("vg", -1); if (v < 0 || v > 10 || e[0].j[v].codigo != "eu") erro = "vaga do atleta"; }
    if (!erro.empty()) { Log(e_Warning, "Carreira", "Equipes", std::string(t ? "adversario" : "nosso time") + " recusado (" + erro + "): seguem os times do banco"); return false; }
  }
  real = Txt("forca") == "real"; contraste = clamp(Num("contraste", 1.8f), 1.0f, 4.0f); if (real) { e[0].Estilo(Txt("est1")); e[1].Estilo(Txt("est2")); }
  return proprias = true;
}
void Carreira::Prepara(TeamData *nosso, TeamData *deles) {
  if (!ligada) return;
  // o banco traz profissionais; aqui todos descem (ou sobem) para o nivel do jogo da vez
  float nivel = clamp(Num("nivel", 45) / 58.0f, 0.55f, 1.35f);
  if (!proprias) for (int t = 0; t < 2; t++) { TeamData *d = t ? deles : nosso; for (unsigned int i = 0; i < d->GetPlayerNum(); i++) d->GetPlayerData(i)->Escala(nivel); }
  for (int t = 0; t < 2; t++) { // cada clube com a sua gente: o goleiro fica com o primeiro nome da lista, o resto segue a ordem do elenco
    TeamData *d = t ? deles : nosso; const std::string n = Txt(t ? "time2" : "time1"); int k = 1, gol = -1;
    if (!proprias) {
    for (int i = 0; i < playerNum && gol < 0; i++) if (d->GetFormationEntry(i).role == e_PlayerRole_GK) gol = i;
    std::vector<std::string> gente; { std::istringstream q(Txt(t ? "nomes2" : "nomes1")); std::string x; while (std::getline(q, x, ',')) if (!x.empty()) gente.push_back(x); }  // clube de fora do banco: a carreira manda os nomes
    for (int i = 0; i < (int)d->GetPlayerNum(); i++) { const int vez = i == gol ? 0 : k++; d->GetPlayerData(i)->Batiza(gente.empty() ? std::string(elencos::Nome(d->GetDatabaseID(), n, vez)) : gente[vez % gente.size()]); }
    } else { const std::vector<std::string> c = CorpoAtleta::Cores(d->GetKitBase() + "_kit_01.png"); auto cor = [&](const std::string &h) { unsigned int x = std::strtoul(h.substr(1).c_str(), 0, 16); return Vector3((x >> 16) & 255, (x >> 8) & 255, x & 255); }; d->Veste(cor(c[0]), cor(c[1]), d->GetLogoUrl()); }
    const std::string uni = Txt(t ? "uni2" : "uni1"); if (uni.size() > 30) { // e o uniforme, por cima dos dois do time emprestado
      CorpoAtleta::PoeCores(d->GetKitBase() + "_kit_01.png", uni); CorpoAtleta::PoeCores(d->GetKitBase() + "_kit_02.png", uni);
      auto cor = [&](int p) { unsigned int c = std::strtoul(uni.substr(p, 6).c_str(), 0, 16); return Vector3((c >> 16) & 255, (c >> 8) & 255, c & 255); }; d->Veste(cor(1), cor(9), "databases/default/clubes/neutro_logo.png");
    }
  }
  std::string pos = Txt("vaga", Txt("pos", "CA"));
  static const struct { const char *p; e_PlayerRole r[4]; } P[] = {
    { "ZAG", { e_PlayerRole_CB, e_PlayerRole_CB, e_PlayerRole_CB, e_PlayerRole_CB } }, { "LAT", { e_PlayerRole_RB, e_PlayerRole_LB, e_PlayerRole_CB, e_PlayerRole_CB } }, { "VOL", { e_PlayerRole_DM, e_PlayerRole_CM, e_PlayerRole_AM, e_PlayerRole_CM } },
    { "MEI", { e_PlayerRole_AM, e_PlayerRole_CM, e_PlayerRole_DM, e_PlayerRole_CM } }, { "PON", { e_PlayerRole_RM, e_PlayerRole_LM, e_PlayerRole_AM, e_PlayerRole_CF } }, { "CA", { e_PlayerRole_CF, e_PlayerRole_AM, e_PlayerRole_RM, e_PlayerRole_CM } } };
  vaga = -1;
  for (auto &p : P) if (pos == p.p) for (int k = 0; k < 4 && vaga < 0; k++) for (int i = 0; i < playerNum && vaga < 0; i++) if (nosso->GetFormationEntry(i).role == p.r[k]) vaga = i;
  if (proprias) vaga = (int)Num("vg", -1);
  if (vaga < 0) vaga = playerNum - 1;
  PlayerData *d = nosso->GetPlayerData(vaga);
  d->Atleta(Txt("nome", "Atleta"), clamp(Num("altura", 172) / 100.0f, 1.5f, 2.05f), (int)Num("pele", 2), Txt("cabelo", "short01"), Txt("corcabelo", "black"));
  d->SetAparencia(Txt("eu"), CorpoAtleta::Cor(Txt("tomdepele")));
  if (Txt("chuteira").size() == 7) d->SetBootStyle(Txt("chuteira"));
  const int camisa = pos == "GOL" ? 1 : 10; d->SetNumero(camisa); if (!proprias && camisa != vaga + 1 && camisa <= (int)nosso->GetPlayerNum()) nosso->GetPlayerData(camisa - 1)->SetNumero(vaga + 1);  // a 10 e sua; quem usava fica com o numero da sua vaga
  for (int i = 0; i < EquipeDaCarreira::QUANTOS; i++) { const char *const *s = EquipeDaCarreira::Conversao(i); d->SetStat(s[0], clamp(EquipeDaCarreira::Mistura(Num(s[1], 45), Num(s[2], 45)), 0.12f, 0.98f)); }
  std::string a = Txt("time1"), b = Txt("time2"); if (!a.empty()) nosso->Renomeia(a, Txt("sigla1")); if (!b.empty()) deles->Renomeia(b, Txt("sigla2"));
}

void Carreira::Comeca(Match *m) {
  if (!ligada) return;
  fimAvisado = false; match = m; atleta = m->GetTeam(0)->GetPlayerPorVaga(vaga);
  saidaAvisada = missaoDita = 0;
  if (!Exercicio()) for (int t = 0; t < 2; t++) m->GetMatchData()->SetGoalCount(t, (int)Num(t ? "placar2" : "placar1", 0));
  if (Exercicio()) { ladoGol = m->GetTeam(1)->GetSide(); total = (int)Num("total", 6); limite = Num("tempo", 45); }
}

// ---------- O que o atleta fez ----------
void Carreira::Pede(bool naFrente) { if (g_medida.pediuEm < 0 || Agora() - g_medida.pediuEm > 5) { g_medida.pedidos++; g_medida.pediuEm = Agora(); } pedidoNaFrente = naFrente; if (!Preso() || Agora() < pedidoPode) return; pedidoDura = 5.2f - moral * 0.028f; pedidoPode = Agora() + pedidoDura; pedidoAte = Agora() + std::min(4.0f, pedidoDura); pediuEm = Agora(); if (Agora() > sorteEm + 2.5f) { sorteEm = Agora(); sorte = random(0, 1); recusa = 0; } }
bool Carreira::Pedido(Player *quem) {
  if (!Preso() || !quem || quem == atleta || quem->GetTeamID() != 0) return false;
  if (Exercicio()) return modo == "passe" || modo == "bobinho" || modo == "cabeceio";
  if (Agora() >= pedidoAte) return false;
  const float lado = -match->GetTeam(0)->GetSide(); Vector3 eu = atleta->GetPosition(), ele = quem->GetPosition(); float longe = (ele - eu).GetLength(); if (longe > 45 || longe < 3) return false;
  float linha = std::max(AI_GetOffsideLine(match, match->GetMentalImage(0), 1, 0) * lado, ele.coords[0] * lado);
  if (eu.coords[0] * lado > 0 && eu.coords[0] * lado > linha + 0.3f) { recusa = 25; pedidoPode = std::min(pedidoPode, pediuEm + 2.0f); return false; }
  Player *r = AI_GetClosestPlayer(match->GetTeam(1), eu + atleta->GetMovement() * 0.3f, false); float solto = r ? (r->GetPosition() - eu).GetLength() : 99;
  if (solto > 2.4f) return true;                                   // livre: tem que vir
  if (pedidoNaFrente && atleta->GetMovement().GetLength() > 2.5f) { const Vector3 q = Vai(atleta, 1.2f, true); Player *z = AI_GetClosestPlayer(match->GetTeam(1), q, false, match->GetTeam(1)->GetGoalie()); if (z && (z->GetPosition() + z->GetMovement() * 0.5f - q).GetLength() > 3.0f) return true; } // marcado de perto, mas com campo na frente
  if (sorte < (moral - 15) / 85.0f * (0.45f + solto * 0.25f)) return true; // marcado: so se confiam nele
  recusa = moral < 45 ? 26 : 27; pedidoPode = std::min(pedidoPode, pediuEm + 2.0f); return false;
}

bool Carreira::Enganado(PlayerBase *p) const { std::map<const void*, float>::const_iterator i = enganados.find(static_cast<Player*>(p)); return i != enganados.end() && Agora() < i->second; }

bool Carreira::Respeita(Player *rival) const {
  if (!comBola || !rival || rival->GetTeamID() != 1 || !Preso()) return false;
  if (Enganado(rival)) return true;
  if ((match->GetBall()->Predict(0).Get2D() - atleta->GetPosition()).GetLength() > (Agora() < querAte || Agora() < dribleAte ? 2.6f : 1.8f)) return false; // adiantou demais: o bote e dele
  const float da = clamp(0.88f - match->GetMatchDifficulty() * 0.9f, 0.12f, 0.8f) * (0.75f + 0.5f * atleta->GetStat("technical_dribble"));
  if (Agora() - ganhouEm < da) return true;
  std::map<const void*, float>::const_iterator i = pertoDesde.find(rival); return i == pertoDesde.end() || Agora() - i->second < da;
}

// ---------- Fintas ----------
void Carreira::Dribla() { // guarda o pedido: a finta sai assim que a bola estiver no pe
  if (g_diario) printf("BOTAO comBola %d falta %.2f bola a %.2f\n", comBola, driblePode - Agora(), (match->GetBall()->Predict(0).Get2D() - atleta->GetPosition()).GetLength());
  if (!Preso() || !comBola || match->IsInSetPiece()) return;
  const bool dois = Agora() - botaoEm < 0.38f; botaoEm = Agora(); if (!dois && Agora() < driblePode) return;
  IController *c = atleta->GetExternalController(); Vector3 frente = atleta->GetMovement().GetLength() > 1.5f ? atleta->GetMovement().GetNormalized(0) : atleta->GetDirectionVec();
  const bool solto = !c || c->GetFloatVelocity() <= idleDribbleSwitch * 0.6f; querDir = solto ? frente : c->GetDirection().Get2D().GetNormalized(frente);
  const float ang = std::fabs(querDir.GetAngle2D(frente)) / pi;
  querFinta = dois ? CHAPEU : solto ? PEDALADA : ang > 0.62f ? PUXADA : CORTE; querAte = Agora() + 0.30f; Finge();
}

void Carreira::Finge() {
  if (!querFinta) return; if (Agora() > querAte || !comBola) { if (g_diario) printf("FINTA perdida comBola %d\n", comBola); querFinta = 0; return; }
  Vector3 eu = atleta->GetPosition(), b = match->GetBall()->Predict(0), v = atleta->GetMovement(), frente = v.GetLength() > 1.5f ? v.GetNormalized(0) : atleta->GetDirectionVec(); const float corre = v.GetLength();
  if (querFinta != PEDALADA && ((b.Get2D() - eu).GetLength() > (Agora() > querAte - 0.12f ? 1.7f : 1.15f) || b.coords[2] > 0.55f)) return; // espera a bola chegar no pe
  int f = querFinta; querFinta = 0; Vector3 dir = querDir;
  std::vector<Player*> l; match->GetTeam(1)->GetActivePlayers(l); Player *r = 0; float perto = 4.0f;
  for (Player *p : l) { Vector3 q = p->GetPosition() - eu; float k = q.GetLength(); if (k < perto && q.GetNormalized(0).GetDotProduct(frente) > -0.3f && p->GetFormationEntry().role != e_PlayerRole_GK) { perto = k; r = p; } }
  float lado = dir.GetAngle2D(frente) >= 0 ? 1 : -1; const float ang = std::fabs(dir.GetAngle2D(frente)) / pi;
  if (f == CHAPEU && !(r && perto < 3.6f)) f = ARRANCA; else if (f == CHAPEU && perto < 1.0f) f = CANETA;
  if (f == CORTE && ang < 0.17f) { // para a frente: escolhe o lado em que ha campo
    if (!r || perto > 3.6f) f = ARRANCA;
    else {
      Vector3 q = r->GetPosition() + r->GetMovement() * 0.15f - eu; const float cruz = dir.coords[0] * q.coords[1] - dir.coords[1] * q.coords[0];
      if (std::fabs(cruz) < 0.35f && perto > 0.9f && perto < 2.6f && random(0, 1) < 0.10f + 0.25f * atleta->GetStat("technical_dribble")) f = CANETA; // de frente, bem alinhado: as vezes sai por entre as pernas
      if (std::fabs(cruz) > 0.25f) lado = cruz > 0 ? -1 : 1;
      else { float vaga[2] = { 9, 9 }; for (int k = 0; k < 2; k++) for (Player *p : l) if (p != r) vaga[k] = std::min(vaga[k], (p->GetPosition() - (eu + dir.GetRotated2D((k ? 1 : -1) * 0.27f * pi) * 3.5f)).GetLength()); lado = vaga[1] > vaga[0] ? 1 : -1; }
      dir = dir.GetRotated2D(lado * (perto < 1.4f ? 0.33f : perto < 2.4f ? 0.27f : 0.2f) * pi).GetNormalized(dir);
    }
  }
  if (f == ARRANCA) dir = ang < 0.35f ? querDir : frente;

  // o marcador cai? conta a hora certa, a tecnica dos dois e se ele ja viu essa
  bool passou = false;
  if (r && f != ARRANCA) {
    const bool abriu = Agora() - abriuEm < 1.2f; float chance = 0.60f + 0.5f * atleta->GetStat("technical_dribble") - 0.25f * r->GetStat("technical_standingtackle") - 0.25f * match->GetMatchDifficulty() + (perto > 0.8f && perto < 2.8f ? 0.15f : -0.15f) + (abriu ? 0.2f : 0.0f) - (ultimoR == r && ultimaFinta == f && f != PEDALADA ? 0.18f : 0.0f) - (f == CANETA ? 0.12f : f == CHAPEU ? 0.08f : 0.0f);
    passou = random(0, 1) < clamp(chance, 0.2f, 0.95f); const float tonto = f == PEDALADA ? 0.45f : f == CHAPEU ? 1.25f : 1.0f;
    enganados[r] = Agora() + (passou ? tonto : 0.05f); if (!passou) pertoDesde[r] = -99; /* leu a finta: o bote dele esta liberado */ if (passou && f != PEDALADA) { MudaMoral(0.6f); for (Player *p : l) if (p != r && (p->GetPosition() - eu).GetLength() < 1.8f) enganados[p] = Agora() + 0.45f; }
    if (f == PEDALADA && passou) abriuEm = Agora();
    ultimoR = r; ultimaFinta = f;
    g_medida.dribles++; Medida::Drible &q = g_medida.dr; q.vale = true; q.em = Agora(); q.dir = (r->GetPosition() - eu).GetNormalized(0); q.r = r;
  }

  if (g_diario) printf("FINTA %d perto %.2f passou %d corre %.1f\n", f, r ? perto : 99.0f, passou, corre);
  // o toque sai na hora, sem esperar a passada terminar
  finta = f; fintaEm = Agora(); fintaLado = lado; quemFinta = atleta; driblePode = Agora() + (f == PEDALADA ? 0.35f : 0.55f);
  if (f == PEDALADA) return;
  float forca = 0, sobe = 0; Vector3 vai = dir;
  if (f == CORTE) forca = clamp(corre * 0.55f + 2.6f, 3.6f, 6.4f);
  else if (f == PUXADA) forca = 3.4f;
  else if (f == CANETA) { vai = (r->GetPosition() + r->GetMovement() * 0.2f - b.Get2D()).GetNormalized(dir); forca = std::max(corre, 3.0f) + 3.4f; dir = vai.GetRotated2D(lado * 0.15f * pi).GetNormalized(vai); }
  else if (f == CHAPEU) { vai = r ? (dir + (r->GetPosition() - eu).GetNormalized(dir)).GetNormalized(dir) : dir; dir = vai; forca = std::max(corre, 4.0f) * 0.78f + 0.5f; sobe = 4.9f; }
  else forca = std::max(corre, 3.5f) + 3.0f;
  if (f == CORTE || f == PUXADA) vai = (eu + dir * (f == PUXADA ? 1.0f : 1.2f) + v * 0.12f - b.Get2D()).GetNormalized(dir) * 0.45f + dir * 0.55f; // a bola volta para a linha do corpo
  match->GetBall()->Touch(vai.GetNormalized(dir) * forca + Vector3(0, 0, sobe)); match->GetBall()->SetRotation(0, 0, 0, 0.8f);
  match->GetTeam(0)->SetLastTouchPlayer(atleta, e_TouchType_Intentional_Kicked); atleta->RefazPasso();
  dribleDir = dir; dribleAte = Agora() + (f == PUXADA ? 0.50f : f == CHAPEU ? 0.65f : 0.42f);
}
float Carreira::Embalo(const PlayerBase *p) const {
  if (!Preso() || p != static_cast<const PlayerBase*>(atleta)) return 0; if (Agora() < dribleAte + 0.1f) return 1; return comBola ? 0.28f : 0;
}

// ---------- Passe que encontra quem corre ----------
namespace {
// Bola rolando na grama: quanto anda e a que velocidade chega, para cada forca. Mesmas contas de ball.cpp (ar 0,015, grama 0,04 e 1,6)
struct Rolada {
  enum { N = 57, T = 60 }; float anda[N][T], vel[N][T];
  Rolada() { for (int i = 0; i < N; i++) { float v = 4 + i * 0.5f, d = 0; for (int k = 0; k < T; k++) { for (int j = 0; j < 5; j++) { v = std::max(0.0f, v - 0.055f * v * v * 0.01f - 1.6f * 0.01f); d += v * 0.01f; } anda[i][k] = d; vel[i][k] = v; } } }
};
const Rolada &Rola() { static Rolada r; return r; }
}
Vector3 Carreira::Vai(Player *p, float t, bool naFrente) const {
  Vector3 v = p->GetMovement(), quer = v; const float max = std::min((float)p->GetMaxVelocity(), sprintVelocity) * 0.94f;
  if (p == atleta && p->GetExternalController()) quer = p->GetExternalController()->GetDirection().Get2D() * p->GetExternalController()->GetFloatVelocity();
  if (naFrente) { Vector3 d = quer.GetLength() > idleDribbleSwitch ? quer.GetNormalized(0) : v.GetLength() > idleDribbleSwitch ? v.GetNormalized(0) : Vector3(-match->GetTeam(p->GetTeamID())->GetSide(), 0, 0); quer = d * max; }
  if (quer.GetLength() > max) quer = quer.GetNormalized(0) * max;
  const float m = 0.5f, a = std::min(t, m); Vector3 q = p->GetPosition() + v * (a - a * a / (2 * m)) + quer * (a * a / (2 * m)); if (t > m) q += quer * (t - m);
  return Vector3(clamp(q.coords[0], -pitchHalfW + 2, pitchHalfW - 2), clamp(q.coords[1], -pitchHalfH + 1.5f, pitchHalfH - 1.5f), 0);
}
bool Carreira::Encontro(Player *de, Player *para, bool longo, Vector3 &ponto, float &quando, float &forca, float *risco) const {
  if (!Preso() || !match || !de || !para || de == para || de->GetTeamID() != 0 || para->GetTeamID() != 0 || (para != atleta && de != atleta) || match->GetBallRetainer() || match->GetBall()->Predict(0).coords[2] > 0.6f) return false;
  const bool naFrente = para == atleta ? PediuNaFrente(para) : longo; const Vector3 b = match->GetBall()->Predict(0).Get2D(); const Rolada &r = Rola(); float melhor = 1e9;
  std::vector<Player*> l; match->GetTeam(1)->GetActivePlayers(l); std::vector<Vector3> onde; for (Player *p : l) if ((p->GetPosition() - b).GetLength() < 45) onde.push_back(p->GetPosition() + p->GetMovement() * 0.2f);
  for (int k = 5; k < Rolada::T; k++) {
    const float t = (k + 1) * 0.05f; Vector3 q = Vai(para, t, naFrente); if (naFrente) { Vector3 d = (q - para->GetPosition()); if (d.GetLength() > 0.5f) q += d.GetNormalized(0) * 0.8f; }
    const float d = (q - b).GetLength(); if (d < 1.2f || d > r.anda[Rolada::N - 1][k]) continue; int i = 0; while (i < Rolada::N - 1 && r.anda[i][k] < d) i++;
    float f = 4 + i * 0.5f, chega = r.vel[i][k]; if (i > 0) { const float x = (d - r.anda[i - 1][k]) / std::max(0.01f, r.anda[i][k] - r.anda[i - 1][k]); f -= 0.5f * (1 - x); chega = r.vel[i - 1][k] * (1 - x) + r.vel[i][k] * x; } else if (r.anda[0][k] > d * 1.15f) continue;
    if (f > 27) continue;
    float corta = 0; for (const Vector3 &o : onde) for (int u = 1; u <= 6; u++) { // quem alcanca a bola no caminho?
      const float x = u / 6.0f, quandoLa = t * (x * 0.85f + x * x * 0.15f), falta = (o - (b + (q - b) * x)).GetLength() - 0.60f - 6.2f * std::max(0.0f, quandoLa - 0.20f); if (falta < 0.8f) corta = std::max(corta, clamp((0.8f - falta) * 0.55f, 0.0f, 1.4f)); }
    const float bom = naFrente ? 6.5f : 7.5f, nota = 1.5f * corta + t + 0.09f * std::fabs(chega - bom) + (chega > 13 ? 1 : 0) + (chega < 2.5f ? 0.6f : 0);
    if (nota < melhor) { melhor = nota; ponto = q; quando = t; forca = f; if (risco) *risco = corta; }
  }
  return melhor < 1e8;
}
void Carreira::AcertaPasse(Player *para, const Vector3 &ponto, float quando) {
  if (para == atleta) { praMimOnde = ponto; praMimEm = Agora() + quando; }
  g_medida.planoT = quando; g_medida.planoP = ponto; Ball *b = match->GetBall(); const Vector3 o = b->Predict(0).Get2D(), d = (ponto - o).Get2D(); const float quer = d.GetLength(); const int ms = clamp((int)(quando * 100), 5, 290) * 10; Vector3 v = b->GetMovement(); const float f0 = v.Get2D().GetLength();
  for (int i = 0; i < 4; i++) { const float foi = (b->Predict(ms).Get2D() - o).GetLength(); if (foi < 0.5f) break; const float f = clamp(v.Get2D().GetLength() * std::pow(quer / foi, 0.9f), f0 * 0.6f, std::min(29.0f, f0 * 1.6f)); v = v.Get2D().GetNormalized(d.GetNormalized(0)) * f + Vector3(0, 0, v.coords[2]); b->SetMomentum(v); }
}

void Carreira::PasseVai(Player *de, Player *para) { if (g_diario && de) Log(e_Notice, "Carreira", "PasseVai", std::string(de == atleta ? "EU" : de->GetTeamID() ? "rival" : "amigo") + " para " + (para ? (para == atleta ? "EU" : "x " + real_to_str(para->GetPosition().coords[0] * ladoGol) + " y " + real_to_str(para->GetPosition().coords[1])) : std::string("ninguem")) + " tipo " + int_to_str((int)de->GetCurrentFunctionType())); if (Preso()) if (para == atleta && g_medida.pediuEm > 0 && Agora() - g_medida.pediuEm < 6) { g_medida.atendidos++; g_medida.espera += Agora() - g_medida.pediuEm; g_medida.pediuEm = -1; } praMimAte = para == atleta && de && de->GetTeamID() == 0 ? Agora() + 3.5f : 0; praMimEm = -99;
  if (Preso() && para == atleta && de && de->GetTeamID() == 0) { Medida::Vindo &q = g_medida.vindo; q.vale = true; q.em = Agora(); q.v = atleta->GetMovement().GetLength(); q.dir = atleta->GetMovement().GetNormalized(0); q.de = de; q.onde = de->GetPosition(); q.tipo = (int)de->GetCurrentFunctionType(); q.pedido = Agora() < pedidoAte; q.naFrente = q.pedido && pedidoNaFrente; const int c = q.v > 2.5f; g_medida.vem[c][0]++; if (q.naFrente) g_medida.vem[c][1]++; } }
bool Carreira::PasseParaMim() const { return Preso() && Agora() < praMimAte; }

// O atleta so conta como "o homem da bola" quando vai nela. Parado ou correndo para outro lado, a bola e do companheiro mais perto.
void Carreira::Decide() {
  vaiNaBola = true; if (!Preso() || !atleta->GetExternalController()) return;
  const float agora = Agora(); const int tempo = atleta->GetTimeNeededToGetToBall_ms();
  bool vai = atleta->HasPossession() || PasseParaMim() || (match->GetLastTouchPlayer() == atleta && match->GetActualTime_ms() - atleta->GetLastTouchTime_ms() < 1200 && !passeNoAr && !chuteNoAr);
  if (!vai) {
    Vector3 falta = (match->GetBall()->Predict(std::min(tempo, 1500)).Get2D() - atleta->GetPosition()); float corre = atleta->GetExternalController()->GetFloatVelocity();
    vai = corre > idleDribbleSwitch ? falta.GetLength() < 1.0f || atleta->GetExternalController()->GetDirection().GetDotProduct(falta.GetNormalized(0)) > 0.35f : falta.GetLength() < 1.5f;
  }
  if (vai) foiAte = agora + 0.25f;
  vaiNaBola = vai || agora < foiAte;
}

Player *Carreira::Cobrador(Team *t, int tipo, const Vector3 &bola) const {
  if (!Preso() || t->GetID() != 0) return 0;
  if (Exercicio()) return atleta;
  std::string pos = Txt("vaga", Txt("pos")); if (pos != "MEI" && pos != "PON" && pos != "CA") return 0;
  if (tipo == e_SetPiece_Penalty) return atleta;
  return tipo == e_SetPiece_FreeKick && (Vector3(match->GetTeam(1)->GetSide() * pitchHalfW, 0, 0) - bola).GetLength() < 34 ? atleta : 0;
}

void Carreira::Passe(Player *p) { if (!atleta) return; if (p != atleta) { g_medida.passes[p->GetTeamID()]++; g_medida.passou = p; } passeNoAr = p == atleta; if (p == atleta) { passes++; passeEm = Agora(); } }
void Carreira::Chute(Player *p) { if (!atleta) return; g_medida.Chutou(p); if (p != atleta) g_medida.chutes[p->GetTeamID()]++; chuteNoAr = p == atleta; passeNoAr = false; if (p == atleta) { chutes++; chuteEm = Agora(); } }

void Carreira::Toque(Player *p, int tipo) {
  if (!ligada || !atleta || !p) return;
  int time = p->GetTeamID(); if (p == atleta || time == 1) praMimAte = 0;
  { Medida::Vindo &q = g_medida.vindo; if (q.vale && p != q.de) { q.vale = false; if (g_diario) printf("VINDO %s %s correndo %.1f frente %d pediu %d em %.2f plano %.2f dist %.1f sobra %.1f tipo %d\n", p == atleta ? "CHEGOU" : "PERDEU", p == atleta ? "" : p->GetTeamID() ? "rival" : "amigo", q.v, q.naFrente, q.pedido, Agora() - q.em, g_medida.planoT, (g_medida.planoP - q.onde).GetLength(), (atleta->GetPosition() - g_medida.planoP).GetLength(), q.tipo); if (p == atleta && Agora() - q.em < 5) { const int c = q.v > 2.5f; g_medida.chegou[c][0]++; if (q.naFrente) g_medida.chegou[c][1]++; g_medida.tempoVem += Agora() - q.em; if (c) { g_medida.nFreou++; g_medida.freou += clamp(atleta->GetMovement().GetDotProduct(q.dir) / q.v, 0.0f, 1.3f); } } } }
  if (p == atleta && p == ultimo && Agora() > std::max(passeEm, chuteEm) + 0.12f) passeNoAr = chuteNoAr = false; // a propria bola voltou para ele: esta com ela, e nao com o passe no ar
  if (p != ultimo) {
    g_medida.Toque(p, ultimo); if (g_diario) Log(e_Notice, "Carreira", "Toque", int_to_str((int)(Agora() * 10)) + (p == atleta ? " EU" : p->GetTeamID() ? " rival" : " amigo") + " x " + real_to_str(p->GetPosition().coords[0] * ladoGol) + " y " + real_to_str(p->GetPosition().coords[1]) + " altura " + real_to_str(match->GetBall()->Predict(0).coords[2]) + " tipo " + int_to_str((int)p->GetCurrentFunctionType()));
    if (ultimo == atleta) {
      if (passeNoAr) { if (time == 0) { MudaMoral(1.2f); certos++; seguidos++; recebeu = p; } else { MudaMoral(-1.6f); perdas++; seguidos = 0; recebeu = 0; } }
      else if (chuteNoAr) { if (time == 1 && p->GetFormationEntry().role == e_PlayerRole_GK && Agora() - chuteEm < 3) noAlvo++; }
      else if (time == 1) { MudaMoral(-1.2f); perdas++; seguidos = 0; }
    } else if (p != recebeu) recebeu = 0;
    if (p == atleta) { if (ultimoTime == 1) { desarmes++; MudaMoral(1.0f); } passeNoAr = chuteNoAr = false; }
    if (p != atleta) { passeNoAr = false; if (time == 1) chuteNoAr = false; }
    if (p != atleta && p != recebeu) recebeu = 0;
    ultimo = p; ultimoTime = time;
  }
}

void Carreira::Gol(int time, Player *autor, bool contra) {
  if (!ligada || contra || time != 0 || (Exercicio() && !valendo)) return;
  if (autor == atleta) MudaMoral(12); else if (autor && autor == recebeu) MudaMoral(8);
  if (autor == atleta) { gols++; if (chuteNoAr) noAlvo++; }
  else if (autor && autor == recebeu) assist++;
}

// O que o tecnico pediu. "gol": participar de um gol; "passe": acertar passes; "rouba": tomar bolas; "segura": nao sofrer gol; "vence": sair na frente
int Carreira::Missao(int &feito, int &alvo) const {
  const std::string m = Txt("missao"); feito = 0; alvo = std::max(1, (int)Num("missaon", 1)); if (m.empty() || !match || Exercicio()) return -1;
  const int a = match->GetMatchData()->GetGoalCount(0), b = match->GetMatchData()->GetGoalCount(1);
  if (m == "segura") { alvo = 0; return b > (int)Num("placar2", 0) ? 2 : fimAvisado ? 1 : 0; }
  if (m == "vence") { alvo = 0; return fimAvisado ? a > b ? 1 : 2 : 0; }
  feito = std::min(alvo, m == "gol" ? gols + assist : m == "passe" ? certos : desarmes); return feito >= alvo ? 1 : 0;
}

std::string Carreira::Resultado() {
  char t[512];
  if (Exercicio()) {
    float n = total > 0 ? clamp(soma / total * 100.0f, 0.0f, 100.0f) : 0;
    snprintf(t, sizeof(t), "{\"nota\":%.0f,\"gols\":%d,\"feitas\":%d,\"total\":%d}", n, gols, feitas, total);
    return t;
  }
  int a = match ? match->GetMatchData()->GetGoalCount(0) : 0, b = match ? match->GetMatchData()->GetGoalCount(1) : 0;
  std::string pos = Txt("vaga", Txt("pos")); bool defesa = pos == "ZAG" || pos == "LAT" || pos == "VOL";
  float n = 6.0f + gols * 1.1f + assist * 0.8f + certos * 0.05f - (passes - certos) * 0.06f + desarmes * (defesa ? 0.18f : 0.12f) + std::max(0, noAlvo - gols) * 0.18f - perdas * 0.05f + (a > b ? 0.3f : a < b ? -0.3f : 0) - std::max(0, b - (int)Num("placar2", 0)) * (defesa ? 0.18f : 0.05f) + (defesa && b == 0 ? 0.4f : 0);
  snprintf(t, sizeof(t), "{\"nota\":%.1f,\"gols\":%d,\"assist\":%d,\"defesas\":0,\"desarmes\":%d,\"passes\":[%d,%d],\"placar\":[%d,%d],\"faltas\":0,\"dribles\":0,\"chutes\":%d,\"camera\":\"%s\",\"moral\":%.0f}", clamp(n, 3.0f, 10.0f), gols, assist, desarmes, certos, passes, a, b, chutes, cameraAtras ? "atras" : "lado", moral);
  std::string r(t); r.erase(r.size() - 1);
  { int f, n2, m = Missao(f, n2); if (m >= 0) r += std::string(",\"missao\":") + (m == 1 || (m == 0 && (Txt("missao") == "segura" || (Txt("missao") == "vence" && a > b))) ? "1" : "0"); }
  r += std::string(",\"equipes\":\"") + (proprias ? "proprias" : "banco") + "\"";
  if (proprias && match) { r += ",\"quem\":["; for (int k = 0; k < 2; k++) { TeamData *d = match->GetTeam(k)->GetTeamData(); r += k ? "],[" : "["; for (int i = 0; i < playerNum; i++) r += std::string(i ? "," : "") + "\"" + GetRoleName(d->GetFormationEntry(i).role) + ":" + d->GetPlayerData(i)->GetCodigo() + "\""; } r += "]]"; }
  return r + "}";
}

static const char *DICAS[] = { "",
  "Leve a bola para perto da área", "Segure CHUTE até o meio da barra e solte", "Chegue perto do zagueiro e toque DRIBLE", "Passou! Agora CHUTE", // 1-4
  "Fique entre ele e o gol", "Encostou: segure MARCAR para tomar a bola", "Aponte para a marca e toque PASSE", "A bola vem em você: fique parado que ele domina", // 5-8
  "Aponte para a área e toque CRUZAR", "Boa! Ataque a sobra na área", "Espere o cruzamento na marca do pênalti", "Aperte CHUTE agora, de primeira!", // 9-12
  "Leve a bola até a marca, com toques curtos", "Vá até a marca. Segure CORRER", "Livre na área: CHUTE!", "Companheiro livre na marca: PASSE", // 13-16
  "Aponte para a área e toque CRUZAR", "O passe vem em você: espere a bola", "Segure MARCAR para apertar quem está com a bola", "Você está livre: toque PEDIR", // 17-20
  "Espaço à frente: segure CORRER", "Marcado! Solte a bola no PASSE", "Sua cobrança: aponte e toque PASSE", "Bola na área: aperte CHUTE antes de ela chegar", // 21-24
  "Você está impedido: volte um pouco", // 25
  "Não confiaram: marcado e com pouca moral. Abra espaço", "Marcado: saia do adversário e peça de novo", "Rival chegando: toque DRIBLE", "Pediu! A bola já vem",
  "DRIBLE com o direcional: lado corta, trás puxa", "DRIBLE duas vezes: chapéu", "Direcional solto e DRIBLE: pedalada" }; // 30-32

std::string Carreira::Estado() {
  if (!ligada) return "";
  char t[420]; float seg = Exercicio() && valendo ? std::max(0.0f, limite - (Agora() - inicio)) : -1;
  int d = dica; if (d < 0 || d >= (int)(sizeof(DICAS) / sizeof(DICAS[0]))) d = 0;
  snprintf(t, sizeof(t), "%s|%d|%d|%.0f|%.1f|%d|%.1f|%d|%d|%s|%d|%d|%d|%d|%.0f", Txt("titulo", "Partida").c_str(), !alvos.empty() && modo != "circuito" && Exercicio() ? (int)alvo : feitas, !alvos.empty() && modo != "circuito" && Exercicio() ? (int)alvos.size() : total, total > 0 ? clamp(soma / total * 100, 0.0f, 100.0f) : 0, seg, acabou > 0 && Agora() > acabou ? 1 : 0, 0.0f, gols, assist, DICAS[d], botao, Preso() ? situacao : -1, zonaCruzar ? 1 : 0, Exercicio() ? -1 : (int)moral, Exercicio() ? 100.0f : clamp(1.0f - (pedidoPode - Agora()) / pedidoDura, 0.0f, 1.0f) * 100);
  int f, n, m = Missao(f, n); std::string r(t); if (m < 0) return r + "||-1";
  return r + "|" + Txt("missaot") + (n > 1 ? " (" + int_to_str(f) + " de " + int_to_str(n) + ")" : "") + "|" + int_to_str(m);
}

std::vector<float> Carreira::MarcasNaTela() {
  std::vector<float> r; if (!match || !atleta) return r;
  for (int i = 0; i < 2; i++) if (marcaTipo[i]) { Vector3 p = marcaPos[i]; float x, y; if (!match->NaTela(p, x, y)) continue; r.push_back(x); r.push_back(y); r.push_back((p - atleta->GetPosition()).Get2D().GetLength()); r.push_back(marcaTipo[i]); }
  return r;
}

// ---------- Ajuda durante o lance ----------


void Carreira::Dica(int d, int b, float dura) {
  if (d != dica && Agora() < dicaAte && dica) return; // nao pisca
  if (d) { if (d != dica) dicaAte = Agora() + 1.2f; else dicaAte = std::max(dicaAte, Agora() + dura); dica = d; botao = b; } else if (Agora() >= dicaAte) { dica = 0; botao = 0; }
}

Player *Carreira::AlvoCruzamento(const Vector3 &direcao, float forca) const {
  if (!match || !atleta) return 0;
  const float lado = -match->GetTeam(0)->GetSide(), perto = signSide(atleta->GetPosition().coords[1]); std::vector<Player*> todos; match->GetTeam(0)->GetActivePlayers(todos); Player *m = 0; float nota = -1e9;
  for (Player *p : todos) { // toque curto: primeiro pau; segurando: segundo pau
    Vector3 q = p->GetPosition() + p->GetMovement() * 0.4f; float falta = pitchHalfW - q.coords[0] * lado; if (p == atleta || falta > 21 || std::fabs(q.coords[1]) > 16) continue;
    float quer = perto * (4.5f - 11.0f * clamp(forca, 0.0f, 1.0f)), n = -std::fabs(q.coords[1] - quer) * 0.5f - std::max(0.0f, falta - 13) * 0.5f;
    if (direcao.GetLength() > 0.1f) n += (q - atleta->GetPosition()).GetNormalized(0).GetDotProduct(direcao) * 3; Player *r = AI_GetClosestPlayer(match->GetTeam(1), q, false, match->GetTeam(1)->GetGoalie()); if (r) n += std::min((r->GetPosition() - q).GetLength(), 4.0f) * 0.6f;
    if (n > nota) { nota = n; m = p; }
  }
  return m;
}

void Carreira::Ensina() {
  if (Agora() < ensinaEm) return; ensinaEm = Agora() + 0.1f;
  Team *nos = match->GetTeam(0), *eles = match->GetTeam(1); const float lado = -nos->GetSide(); Vector3 b = match->GetBall()->Predict(0), eu = atleta->GetPosition(), gol(lado * pitchHalfW, 0, 0);
  const bool tenho = nos->GetDesignatedTeamPossessionPlayer() == atleta && (b.Get2D() - eu).GetLength() < 2.6f && b.coords[2] < 1.5f && match->GetBestPossessionTeamID() == 0, meuTime = match->GetBestPossessionTeamID() == 0;
  zonaCruzar = Preso() && eu.coords[0] * lado > pitchHalfW - 34 && std::fabs(eu.coords[1]) > 13 && eu.coords[0] * lado < pitchHalfW;
  situacao = tenho || (match->IsInSetPiece() && nos->GetController()->GetPieceTaker() == atleta) ? 0 : meuTime ? 1 : 2;
  int t[2] = { 0, 0 }; Vector3 p[2]; auto marca = [&](int i, int tipo, Vector3 onde) { t[i] = tipo; p[i] = onde; };
  const std::string quando = Txt("ajuda", "sempre"); int d = 0, bt = 0; const bool ex = Exercicio();
  Player *rival = AI_GetClosestPlayer(eles, eu, false, eles->GetGoalie()); const float dr = rival ? (rival->GetPosition() - eu).GetLength() : 99, dg = (gol - eu).GetLength();
  const int chega = atleta->GetTimeNeededToGetToBall_ms();
  auto passe = [&]() -> Player* { std::vector<Player*> l; nos->GetActivePlayers(l); Player *m = 0; float n = -1e9; Vector3 dir = atleta->GetExternalController() ? atleta->GetExternalController()->GetDirection() : atleta->GetDirectionVec();
    for (Player *q : l) { if (q == atleta || q == nos->GetGoalie()) continue; Vector3 r = q->GetPosition() - eu; float k = r.GetLength(); if (k < 4 || k > 34) continue; Player *a = AI_GetClosestPlayer(eles, q->GetPosition(), false); float livre = a ? std::min((a->GetPosition() - q->GetPosition()).GetLength(), 8.0f) : 8; float x = dir.GetDotProduct(r.GetNormalized(0)) * 5 + livre * 0.5f - k * 0.05f + r.coords[0] * lado * 0.05f; if (x > n) { n = x; m = q; } } return m; };
  auto pe = [](Player *q) { return q->GetPosition() + Vector3(0, 0, 0.05f); };

  if (ex && valendo) {
    if (alvo < alvos.size()) marca(0, 1, alvos[alvo]); else if (marcado) marca(0, 2, pe(marcado));
    if (modo == "finalizacao") { if (tenho) { if (dg > 19) d = 1; else d = 2, bt = 2; } }
    else if (modo == "duelo") { if (tenho) { bool passou = !rival || (rival->GetPosition().coords[0] - eu.coords[0]) * lado < 0; if (passou || dg < 14) d = 4, bt = 2; else { d = 3; bt = 4; marca(0, 3, pe(rival)); } } }
    else if (modo == "desarme") { if (rival && !tenho) { marca(0, 3, pe(rival)); if (dr > 4.5f) d = 5; else d = 6, bt = 1; } }
    else if (modo == "passe" || modo == "bobinho") { if (tenho) { d = 7; bt = 1; if (!marcado) { Player *q = passe(); if (q) marca(0, 2, pe(q)); } } else if (PasseParaMim()) d = 8; }
    else if (modo == "cruzamento") { if (etapa) d = 10; else if (tenho) { d = 9; bt = 3; } if (tenho) { Player *q = AlvoCruzamento(atleta->GetExternalController() ? atleta->GetExternalController()->GetDirection() : Vector3(0), 0.25f); if (q) marca(0, 2, pe(q)); } }
    else if (modo == "cabeceio") { if (PasseParaMim() && chega < 1500) d = 12, bt = 2; else if (ultimo != atleta) { d = 11; if (!PasseParaMim()) marca(0, 1, Vector3(ladoGol * (pitchHalfW - 11), 0, 0.05f)); } }
    else if (modo == "conducao" || modo == "circuito") { if (alvo < alvos.size()) d = 13; else d = 2, bt = 2; }
    else if (modo == "fisico") d = 14, bt = 5;
    if (PasseParaMim() && !tenho && chega > 250 && chega < 4000) marca(1, 4, match->GetBall()->Predict(std::min(chega, 2500)).Get2D() + Vector3(0, 0, 0.05f));
  } else if (!ex && Preso() && match->IsInPlay()) {
    if (match->IsInSetPiece()) { if (nos->GetController()->GetPieceTaker() == atleta) { int tp = match->GetReferee()->GetBuffer().desiredSetPiece; if (tp != e_SetPiece_Penalty && tp != e_SetPiece_FreeKick) d = 23, bt = 1; } }
    else if (tenho) {
      Player *q = 0; if (zonaCruzar && (q = AlvoCruzamento(Vector3(0), 0.25f))) { marca(0, 2, pe(q)); d = 17; bt = 3; }
      else { q = passe(); if (q) marca(0, 2, pe(q)); if (dg < 20 && std::fabs(eu.coords[1]) < 14) d = 15, bt = 2; else if (dr < 3.0f && Agora() > driblePode) d = ((int)(ganhouEm * 10) % 5 < 2) ? 28 : 30 + (int)(ganhouEm * 10) % 3, bt = 4; else if (dr < 1.6f) d = 22, bt = 1; else if (dr > 8) d = 21, bt = 5; }
    } else if (PasseParaMim()) { bool area = dg < 17; d = area ? 24 : 18; bt = area ? 2 : 0; if (chega > 250 && chega < 4000) marca(1, 4, match->GetBall()->Predict(std::min(chega, 2500)).Get2D() + Vector3(0, 0, 0.05f)); }
    else if (meuTime) { float linha = AI_GetOffsideLine(match, match->GetMentalImage(0), 1) * lado; if (eu.coords[0] * lado > std::max(linha, b.coords[0] * lado) + 0.4f && eu.coords[0] * lado > 0) d = 25; else if (Agora() - pediuEm < 1.6f) d = recusa ? recusa : 29; else if (Agora() > pedidoPode && dr > 3.5f && (b.Get2D() - eu).GetLength() < 30) d = 20, bt = 1; }
    else { Player *o = eles->GetDesignatedTeamPossessionPlayer(); if (o && (o->GetPosition() - eu).GetLength() < 14) { marca(0, 3, pe(o)); d = 19; bt = 1; } }
  }
  if (quando == "nunca" || (quando == "treino" && !ex)) { d = bt = 0; if (!ex) t[0] = t[1] = 0; }
  Dica(d, bt);
  for (int i = 0; i < 2; i++) { marcaPos[i] = p[i]; marcaTipo[i] = t[i]; }
}

// ---------- Exercicios ----------
void Carreira::Poe(Player *p, float x, float y, float ox, float oy) { Vector3 d(x, y, 0), o(ox, oy, 0); if ((o - d).GetLength() < 0.1f) o = d + Vector3(1, 0, 0); p->ResetPosition(d, o); }
void Carreira::Guarda(Player *p, int i) { float x = -ladoGol * (12.0f + i * 1.6f), y = (p->GetTeamID() ? -1 : 1) * (pitchHalfH + 4.0f); Poe(p, x, y, x, 0); papeis[p] = std::make_pair(1, Vector3(x, y, 0)); }
void Carreira::Bola(float x, float y) { match->GetBall()->SetPosition(Vector3(x, y, 0.11f)); match->GetBall()->SetMomentum(Vector3(0)); }

int Carreira::Papel(PlayerBase *p, Vector3 &onde, float &vel) const {
  std::map<const void*, std::pair<int, Vector3> >::const_iterator i = papeis.find(static_cast<Player*>(p));
  if (i == papeis.end()) return 0;
  if (i->second.first == 3) { // roda de passe: vai na bola quando ela e dele, senao guarda o lugar
    if (match->GetTeam(0)->GetDesignatedTeamPossessionPlayer() == p && ultimo != p) return 0;
    if (ultimo == p && (match->GetBall()->Predict(0) - p->GetPosition()).Get2D().GetLength() < 2.5f) return 0;
    onde = i->second.second; vel = 3.2f; return 2;
  }
  onde = i->second.second; return i->second.first;
}

void Carreira::Fecha(float pontos, const std::string &aviso) {
  if (!valendo) return;
  if (g_diario) Log(e_Notice, "Carreira", "Fecha", int_to_str((int)(pontos * 100)) + " " + aviso);
  valendo = false; soma += pontos; feitas++; match->SpamMessage(aviso, 1300); espera = Agora() + 1.3f;
  if (feitas >= total) acabou = Agora() + 1.6f;
}

void Carreira::Anota(bool nova) {
  boost::mutex::scoped_lock l(travaPlano); if (nova) { plano.vez++; plano.alvos = alvos; plano.inicio = (modo == "falta" || modo == "penalti") ? match->GetReferee()->GetBuffer().restartPos : atleta->GetPosition(); plano.lado = ladoGol; plano.nv = (int)Num("nv", 1); }
  plano.alvo = alvo; plano.valendo = valendo; plano.temMarcado = marcado != 0; if (marcado) plano.marcado = marcado->GetPosition().Get2D();
}

// Monta a proxima tentativa: quem joga, quem fica de fora e onde a bola comeca
void Carreira::Tentativa() {
  Team *nos = match->GetTeam(0), *eles = match->GetTeam(1); std::vector<Player*> A, B; nos->GetActivePlayers(A); eles->GetActivePlayers(B);
  const float s = ladoGol, L = pitchHalfW; const int n = feitas, nv = (int)Num("nv", 1);
  papeis.clear(); alvos.clear(); alvo = 0; marcado = 0; etapa = 0; chuteEm = 0; ultimo = 0; ultimoTime = -1; recebeu = 0; passeNoAr = chuteNoAr = false;
  Player *ga = nos->GetGoalie(), *gb = eles->GetGoalie(); std::vector<Player*> am, op; for (Player *p : A) if (p != atleta && p != ga) am.push_back(p); for (Player *p : B) if (p != gb) op.push_back(p);

  if (modo == "falta" || modo == "penalti") {
    static const float F[][2] = { { 24, 0 }, { 24, 11 }, { 24, -11 }, { 27, 5 }, { 22, -6 }, { 30, 2 } };
    Vector3 onde = modo == "penalti" ? Vector3(s * (L - 11), 0, 0) : Vector3(s * (L - F[n % 6][0]), F[n % 6][1], 0);
    match->GetReferee()->TriggerSetPiece(modo == "penalti" ? e_SetPiece_Penalty : e_SetPiece_FreeKick, 0, onde, 50); Anota(true);
    return;
  }
  match->ResetSituation(Vector3(0, 0, 0.11f));
  size_t ua = 0, ub = 0; auto amigo = [&](int papel, float x, float y) { if (ua >= am.size()) return (Player*)0; Player *p = am[ua++]; Poe(p, x, y, atleta->GetPosition().coords[0], atleta->GetPosition().coords[1]); if (papel) papeis[p] = std::make_pair(papel, Vector3(x, y, 0)); return p; };
  auto rival = [&](float x, float y) { if (ub >= op.size()) return (Player*)0; Player *p = op[ub++]; Poe(p, x, y, 0, 0); return p; };
  auto eu = [&](float x, float y, float ox, float oy, bool bola) { Poe(atleta, x, y, ox, oy); nos->SelectPlayer(atleta); if (bola) { Vector3 d = (Vector3(ox, oy, 0) - Vector3(x, y, 0)).GetNormalized(Vector3(s, 0, 0)); Bola(x + d.coords[0] * 0.8f, y + d.coords[1] * 0.8f); } };
  Poe(gb, s * (L - 0.6f), 0, 0, 0); Poe(ga, -s * (L - 1.5f), 0, 0, 0); papeis[ga] = std::make_pair(1, ga->GetPosition());

  if (modo == "finalizacao") { static const float Y[] = { 0, -9, 9, 4, -14, 14 }; float x = L - 20 - (n % 3) * 1.5f - nv * 0.5f; eu(s * x, Y[n % 6], s * L, 0, true); }
  else if (modo == "duelo") { float y = n % 2 ? 7.0f : -7.0f; eu(s * (L - 32), y, s * L, 0, true); rival(s * (L - 17), y * 0.5f); if (nv > 3) rival(s * (L - 11), -y * 0.6f); }
  else if (modo == "desarme") {
    float y = (n % 3 - 1) * 9.0f; Poe(ga, -s * (L - 0.6f), 0, 0, 0); papeis.erase(ga);
    eu(-s * (L - 22), y * 0.6f, 0, y, false); Player *r = rival(-s * (L - 36), y); Bola(-s * (L - 35.2f), y); if (nv > 2) rival(-s * (L - 38), -y - 8); eles->SelectPlayer(r); papeis[gb] = std::make_pair(1, gb->GetPosition());
  }
  else if (modo == "passe" || modo == "bobinho") {
    float R = modo == "passe" ? 13.0f : 8.5f; int k = modo == "passe" ? 5 : 4; eu(0, 0, s, 0, true); papeis[gb] = std::make_pair(1, gb->GetPosition());
    for (int i = 0; i < k; i++) { float a = pi * 2 * i / k + 0.3f; Player *p = amigo(3, std::cos(a) * R, std::sin(a) * R); if (i == 1) marcado = p; }
    if (modo == "bobinho") { marcado = 0; rival(3.5f, 2); if (nv > 1) rival(-3.0f, -3.5f); if (nv > 3) rival(0, 5); }
  }
  else if (modo == "conducao" || modo == "circuito" || modo == "fisico") {
    int k = modo == "circuito" ? 4 : 8; float x0 = modo == "circuito" ? L - 46 : -22, passo = modo == "fisico" ? 8.5f : 7.0f; eu(s * (x0 - 7), 0, s * L, 0, modo != "fisico"); if (modo == "fisico") Bola(-s * (L - 3), pitchHalfH - 3);
    for (int i = 0; i < k; i++) alvos.push_back(Vector3(s * (x0 + i * passo * 0.8f), (i % 2 ? 1 : -1) * (modo == "fisico" ? 6.0f : 3.5f + nv * 0.3f), 0.2f));
    if (modo != "circuito") papeis[gb] = std::make_pair(1, gb->GetPosition());
  }
  else if (modo == "cruzamento") {
    float y = n % 2 ? 27.0f : -27.0f; eu(s * (L - 15), y, s * (L - 5), 0, true);
    amigo(0, s * (L - 11), -signSide(y) * 3); amigo(0, s * (L - 9), signSide(y) * 5); if (nv < 4) amigo(0, s * (L - 17), 0); rival(s * (L - 8), 0); if (nv > 1) rival(s * (L - 9), -signSide(y) * 5);
  }
  else { // cabeceio: o ponta cruza para voce na area
    float y = n % 2 ? 26.0f : -26.0f; eu(s * (L - 13), -signSide(y) * 1.5f, s * L, 0, false); nos->GetActivePlayers(A);
    Player *p = amigo(0, s * (L - 13), y); marcado = 0; Bola(s * (L - 12.2f), y * 0.97f); if (p) nos->SetDesignado(p); if (nv > 1) rival(s * (L - 8), 3);
  }
  int g = 0; for (; ua < am.size(); ua++) Guarda(am[ua], g++); g = 0; for (; ub < op.size(); ub++) Guarda(op[ub], g++);
  match->StartPlay(); match->StopSetPiece(); Anota(true);
}

void Carreira::Passo() {
  if (!match || !atleta) return;
  {
    bool tem = Preso() && match->GetLastTouchPlayer() == atleta && !passeNoAr && !chuteNoAr && match->GetBallRetainer() == 0 && (match->GetBall()->Predict(0).Get2D() - atleta->GetPosition()).GetLength() < 2.6f;
    if (tem && !comBola) { ganhouEm = Agora(); pertoDesde.clear(); pedidoPode = Agora() + 0.8f; pedidoAte = 0; } comBola = tem;
    if (tem) { std::vector<Player*> l; match->GetTeam(1)->GetActivePlayers(l); for (Player *p : l) { float k = (p->GetPosition() - atleta->GetPosition()).GetLength(); if (k > 2.6f) pertoDesde.erase(p); else if (k < 1.9f && !pertoDesde.count(p)) pertoDesde[p] = Agora(); } }
  }
  { Medida::Drible &q = g_medida.dr; if (q.vale && Agora() > q.em + 1.3f) { q.vale = false; if (match->GetLastTouchPlayer() == atleta) { g_medida.manteve++; if (q.r && (q.r->GetPosition() - atleta->GetPosition()).GetDotProduct(q.dir) < 0) g_medida.passouDele++; } } }
  Finge(); Decide(); Ensina(); if (Exercicio()) Anota(false);
  if (!Exercicio() && match->IsInPlay() && !match->IsInSetPiece()) { // medida: posse do atleta
    static bool tinha = false; bool tem = comBola;
    if (tem) { g_medida.conduziu += 0.01; g_medida.andou += atleta->GetMovement().GetLength() * 0.01; } if (tem && !tinha) g_medida.posses++; if (!tem && tinha && !passeNoAr && !chuteNoAr && match->GetLastTouchPlayer() && match->GetLastTouchPlayer()->GetTeamID() == 1) g_medida.perdidas++; if (g_diario) { static float des = 0; static float maior = 0; float db = (match->GetBall()->Predict(0).Get2D() - atleta->GetPosition()).GetLength(); if (tem && !tinha) { des = Agora(); maior = 0; } if (tem) maior = std::max(maior, db); if (!tem && tinha) { Player *u = match->GetLastTouchPlayer(); Player *r = AI_GetClosestPlayer(match->GetTeam(1), atleta->GetPosition(), false); printf("PERDA durou %.1f maiorbola %.1f agorabola %.1f eufunc %d euvel %.1f ultimo %s ultfunc %d rival %.1f rfunc %d melhor %d\n", Agora() - des, maior, db, (int)atleta->GetCurrentFunctionType(), atleta->GetFloatVelocity(), u == atleta ? "EU" : u && u->GetTeamID() ? "rival" : "amigo", u ? (int)u->GetCurrentFunctionType() : -1, r ? (r->GetPosition() - atleta->GetPosition()).GetLength() : 99, r ? (int)r->GetCurrentFunctionType() : -1, match->GetBestPossessionTeamID()); } }
    tinha = tem;
  }
  static const bool robo = std::getenv("VDC_ROBO") || std::getenv("VDC_HUMANO"); if (robo) g_medida.Passo(match, ultimo); static float disse = 0; if (robo && Agora() > disse) { disse = Agora() + 2; Log(e_Notice, "Carreira", "Passo", "min " + int_to_str(match->GetMatchTime_ms() / 1000) + "s fase " + int_to_str((int)match->GetMatchPhase()) + (match->IsInPlay() ? " jogando" : " parado") + (match->IsInSetPiece() ? " cobranca " : " ") + int_to_str(match->GetReferee()->GetBuffer().desiredSetPiece) + " time " + int_to_str(match->GetReferee()->GetBuffer().teamID) + " " + Estado() + " " + g_medida.Passes() + " " + g_medida.Chegadas() + " " + Resultado() + " | " + g_medida.Texto()); }  // so para teste
  if (!Exercicio()) {
    int f, n; if (Missao(f, n) == 1 && !missaoDita) { missaoDita = 1; match->SpamMessage("Missão cumprida!", 2600); }
    const float min = match->GetMatchTime_ms() / 60000.0f; // substituido: o aviso vem um pouco antes, e a saida com a bola rolando no meio ou parada
    if (Saida() > 0 && min >= Saida() && !saidaAvisada) { saidaAvisada = 1; espera = Agora() + 5; match->SpamMessage("A placa subiu: é o seu número", 4000); }
    if (saidaAvisada == 1 && Agora() > espera && (Agora() > espera + 12 || match->IsInSetPiece() || !match->IsInPlay() || (!comBola && std::fabs(match->GetBall()->Predict(0).coords[0]) < 25))) { saidaAvisada = 2; match->GameOver(); }
  }
  if (acabou > 0 || !Exercicio()) return;
  const float agora = Agora(); const float L = pitchHalfW;
  if (!comecou) { comecou = true; espera = agora + 0.05f; }
  if (!valendo) {
    if (agora < espera) return;
    Tentativa(); valendo = true; inicio = agora;
    if (feitas == 0) match->SpamMessage(Txt("dica", "Valendo!"), 3200);
    bool continuo = modo == "passe" || modo == "bobinho" || modo == "conducao" || modo == "fisico"; if (!continuo) limite = modo == "duelo" || modo == "circuito" ? 16 : modo == "falta" || modo == "penalti" ? 40 : 11; else if (feitas == 0) limite = Num("tempo", 45);
    seguidos = certos = desarmes = 0; return;
  }
  const float t = agora - inicio; Vector3 b = match->GetBall()->Predict(0), eu = atleta->GetPosition();
  const bool fora = std::fabs(b.coords[0]) > L + 0.2f || std::fabs(b.coords[1]) > pitchHalfH + 0.2f, gol = match->IsGoalScored(), goleiro = match->GetBallRetainer() == match->GetTeam(1)->GetGoalie();
  const float vb = match->GetBall()->GetMovement().GetLength();

  if (modo == "finalizacao" || modo == "falta" || modo == "penalti" || modo == "duelo" || modo == "circuito") {
    bool parada = modo == "falta" || modo == "penalti";
    if (parada && etapa == 0) { if (match->IsInPlay() && !match->IsInSetPiece()) { etapa = 1; chuteEm = agora; } else { if (t > limite) Fecha(0, "Tempo esgotado."); return; } }
    if (modo == "circuito" && alvo < alvos.size() && (alvos[alvo] - eu).Get2D().GetLength() < 1.9f && (b - eu).Get2D().GetLength() < 3.5f) alvo++;
    float base = modo == "circuito" ? 0.12f * alvo : 0;
    if (gol) return Fecha(modo == "circuito" ? 0.3f + base + 0.22f : 1, "GOL!");
    if (goleiro) return Fecha(base + 0.35f, "O goleiro pegou.");
    if (fora) return Fecha(base + (chutes > 0 && parada ? 0.15f : 0.1f), "Para fora.");
    if (modo == "duelo" && ultimoTime == 1 && t > 0.5f && !(ultimo && ultimo->GetFormationEntry().role == e_PlayerRole_GK)) return Fecha(0.15f, "O zagueiro levou a melhor.");
    // defendeu ou bloquearam: espera o rebote so se ele estiver perto da bola
    if (!parada && chuteEm > inicio && agora > chuteEm + 1.8f && ((b - eu).Get2D().GetLength() > 5 || agora > chuteEm + 5) && vb < 25) return Fecha(base + 0.35f, "O goleiro defendeu.");
    if (parada && etapa == 1 && agora > chuteEm + 5) return Fecha(0.2f, "Rebatida. Vamos para a próxima.");
    if (t > limite) return Fecha(base + 0.05f, "Tempo esgotado.");
  } else if (modo == "desarme") {
    if (desarmes > 0 && (ultimo == atleta)) return Fecha(1, "Bola roubada!");
    if (gol) return Fecha(0, "Gol deles.");
    if (fora) return Fecha(0.6f, "Afastou o perigo.");
    if (match->GetBallRetainer() == match->GetTeam(0)->GetGoalie()) return Fecha(0.4f, "Seu goleiro defendeu.");
    if (t > limite) return Fecha(0.5f, "Você segurou o ataque.");
  } else if (modo == "cruzamento") {
    if (gol) return Fecha(1, "Gol no seu cruzamento!");
    if (certos > 0 && ultimo && ultimo->GetTeamID() == 0 && b.coords[0] * ladoGol > L - 18 && std::fabs(b.coords[1]) < 16 && etapa == 0) { etapa = 1; espera = agora + 2.2f; }
    if (etapa == 1 && agora > espera) return Fecha(0.65f, "Chegou no companheiro!");
    if (goleiro) return Fecha(etapa ? 0.65f : 0.2f, etapa ? "Boa bola! O goleiro salvou." : "Direto na mão do goleiro.");
    if (fora) return Fecha(etapa ? 0.65f : 0.1f, etapa ? "Passou perto!" : "Cruzamento para fora.");
    if (t > limite) return Fecha(etapa ? 0.65f : 0.15f, "A defesa afastou.");
  } else if (modo == "cabeceio") {
    if (gol) return Fecha(1, "GOL!");
    if (goleiro) return Fecha(chutes > 0 || ultimo == atleta ? 0.6f : 0.15f, "O goleiro ficou com ela.");
    if (fora) return Fecha(ultimo == atleta ? 0.4f : 0.1f, ultimo == atleta ? "Para fora!" : "A bola passou.");
    if (etapa == 0 && t > 0.5f && ultimo && ultimo != atleta && PasseParaMim()) { etapa = 1; espera = eu.coords[1] > b.coords[1] ? 1.0f : -1.0f; }   // o cruzamento saiu, para este lado
    if (etapa == 1 && ultimo != atleta && (b.coords[1] - eu.coords[1]) * espera > 7) return Fecha(0.1f, "A bola passou.");
    if (t > limite) return Fecha(0.1f, "Tempo esgotado.");
  } else if (modo == "passe" || modo == "bobinho") {
    static int feito = 0; if (t < 0.05f) feito = 0;
    while (feito < certos) { feito++; bool bom = !marcado || recebeu == marcado; soma += (bom ? 1.0f : 0.5f); match->SpamMessage(bom ? "Boa!" : "Chegou, mas não era ele.", 700); if (marcado) { std::vector<Player*> r; for (auto &p : papeis) if (p.second.first == 3 && p.first != marcado) r.push_back((Player*)p.first); if (!r.empty()) marcado = r[(int)random(0, r.size() - 0.01f)]; } }
    if (ultimoTime == 1 || gol) { soma = std::max(0.0f, soma - 0.5f); match->SpamMessage(gol ? "Aqui é passe, não chute." : "Perdeu! Recomeça.", 900); float ini = inicio, lim = limite; Tentativa(); inicio = ini; limite = lim; certos = 0; feito = 0; return; }
    if (fora || (vb < 0.2f && (b - eu).Get2D().GetLength() > 6 && t > 2 && match->GetTeam(0)->GetTimeNeededToGetToBall_ms() > 2500)) Bola(eu.coords[0] + atleta->GetDirectionVec().coords[0] * 0.8f, eu.coords[1] + atleta->GetDirectionVec().coords[1] * 0.8f);
    if (t > limite || soma >= total) { feitas = total; valendo = false; acabou = agora + 1.4f; match->SpamMessage(soma >= total ? "Perfeito! Exercício completo." : "Tempo! Fim do exercício.", 1400); }
  } else { // conducao e tiros: cones em sequencia
    bool bola = modo == "conducao";
    if (alvo < alvos.size() && (alvos[alvo] - eu).Get2D().GetLength() < 1.8f && (!bola || (b - eu).Get2D().GetLength() < 3.5f)) { alvo++; soma += (float)total / alvos.size() * 0.75f; }
    if (gol) { size_t a = alvo; float ini = inicio, lim = limite, so = soma; Tentativa(); alvo = a; inicio = ini; limite = lim; soma = so; Poe(atleta, eu.coords[0], eu.coords[1], alvos[alvo].coords[0], alvos[alvo].coords[1]); return; }
    if (bola && (fora || (b - eu).Get2D().GetLength() > 14)) Bola(eu.coords[0] + atleta->GetDirectionVec().coords[0] * 0.8f, eu.coords[1] + atleta->GetDirectionVec().coords[1] * 0.8f);
    if (alvo >= alvos.size() || t > limite) { if (alvo >= alvos.size()) soma += total * 0.25f * clamp((limite - t) / (limite * 0.45f), 0.0f, 1.0f); feitas = total; valendo = false; acabou = agora + 1.4f; match->SpamMessage(alvo >= alvos.size() ? "Percurso completo!" : "Tempo! Fim do exercício.", 1400); }
  }
}
