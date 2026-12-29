// Vida de Craque: o atleta da carreira dentro do campo (partida e exercicios). GPL v3.

#include "carreira.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../data/teamdata.hpp"
#include "../data/playerdata.hpp"
#include "../onthepitch/match.hpp"
#include "../onthepitch/ball.hpp"
#include "../onthepitch/team.hpp"
#include "../onthepitch/referee.hpp"
#include "../onthepitch/player/player.hpp"
#include "../gamedefines.hpp"
#include "base/log.hpp"

Carreira &Carreira::Get() { static Carreira c; return c; }

Carreira::Carreira() : ligada(false), match(0), atleta(0), vaga(-1), gols(0), assist(0), passes(0), certos(0), desarmes(0), chutes(0), noAlvo(0), perdas(0), seguidos(0), pedidoAte(0), ultimo(0), recebeu(0), ultimoTime(-1), passeNoAr(false), chuteNoAr(false), passeEm(0), chuteEm(0),
  feitas(0), total(0), etapa(0), soma(0), inicio(0), limite(0), espera(0), fimEm(0), acabou(0), comecou(false), valendo(false), alvo(0), marcado(0), ladoGol(1) {
  const char *e = std::getenv("VDC_CARREIRA");
  if (!e || !e[0]) return;
  std::string t(e);
  for (size_t p = 0; p < t.size();) { size_t q = t.find(';', p); if (q == std::string::npos) q = t.size(); std::string s = t.substr(p, q - p); size_t i = s.find('='); if (i != std::string::npos) v[s.substr(0, i)] = s.substr(i + 1); p = q + 1; }
  ligada = v.count("modo") > 0; modo = Txt("modo", "partida");
}

float Carreira::Agora() const { return match ? match->GetActualTime_ms() / 1000.0f : 0; }
bool Carreira::Preso() const { return ligada && atleta && atleta->IsActive() && (Exercicio() || Txt("comando", "atleta") == "atleta"); }
bool Carreira::Atras() const { return Preso() && (Exercicio() || Txt("camera") == "atras"); }

// ---------- Elenco ----------
void Carreira::Prepara(TeamData *nosso, TeamData *deles) {
  if (!ligada) return;
  static const char *S[][3] = { // atributo do motor, os dois da carreira que valem para ele
    { "physical_balance", "equ", "forc" }, { "physical_reaction", "cnc", "agi" }, { "physical_acceleration", "ace", "ace" }, { "physical_velocity", "vel", "vel" }, { "physical_stamina", "res", "res" }, { "physical_agility", "agi", "agi" }, { "physical_shotpower", "forc", "fin" },
    { "technical_standingtackle", "des", "des" }, { "technical_slidingtackle", "des", "mar" }, { "technical_ballcontrol", "con", "con" }, { "technical_dribble", "dri", "dri" }, { "technical_shortpass", "pcu", "pcu" }, { "technical_highpass", "plo", "cru" }, { "technical_header", "cab", "imp" }, { "technical_shot", "fin", "fin" }, { "technical_volley", "fin", "con" },
    { "mental_calmness", "cnc", "men" }, { "mental_workrate", "dis", "res" }, { "mental_resilience", "men", "men" }, { "mental_defensivepositioning", "mar", "pos" }, { "mental_offensivepositioning", "pos", "dec" }, { "mental_vision", "vis", "vis" } };
  // o banco traz profissionais; aqui todos descem (ou sobem) para o nivel do jogo da vez
  float nivel = clamp(Num("nivel", 45) / 58.0f, 0.55f, 1.35f);
  for (int t = 0; t < 2; t++) { TeamData *d = t ? deles : nosso; for (unsigned int i = 0; i < d->GetPlayerNum(); i++) d->GetPlayerData(i)->Escala(nivel); }
  std::string pos = Txt("pos", "CA");
  static const struct { const char *p; e_PlayerRole r[4]; } P[] = {
    { "ZAG", { e_PlayerRole_CB, e_PlayerRole_CB, e_PlayerRole_CB, e_PlayerRole_CB } }, { "LAT", { e_PlayerRole_RB, e_PlayerRole_LB, e_PlayerRole_CB, e_PlayerRole_CB } }, { "VOL", { e_PlayerRole_DM, e_PlayerRole_CM, e_PlayerRole_AM, e_PlayerRole_CM } },
    { "MEI", { e_PlayerRole_AM, e_PlayerRole_CM, e_PlayerRole_DM, e_PlayerRole_CM } }, { "PON", { e_PlayerRole_RM, e_PlayerRole_LM, e_PlayerRole_AM, e_PlayerRole_CF } }, { "CA", { e_PlayerRole_CF, e_PlayerRole_AM, e_PlayerRole_RM, e_PlayerRole_CM } } };
  vaga = -1;
  for (auto &p : P) if (pos == p.p) for (int k = 0; k < 4 && vaga < 0; k++) for (int i = 0; i < playerNum && vaga < 0; i++) if (nosso->GetFormationEntry(i).role == p.r[k]) vaga = i;
  if (vaga < 0) vaga = playerNum - 1;
  PlayerData *d = nosso->GetPlayerData(vaga);
  d->Atleta(Txt("nome", "Atleta"), clamp(Num("altura", 172) / 100.0f, 1.5f, 2.05f), (int)Num("pele", 2), Txt("cabelo", "short01"), Txt("corcabelo", "black"));
  for (auto &s : S) d->SetStat(s[0], clamp((Num(s[1], 45) * 0.65f + Num(s[2], 45) * 0.35f) / 100.0f, 0.12f, 0.98f));
  std::string a = Txt("time1"), b = Txt("time2"); if (!a.empty()) nosso->Renomeia(a, Txt("sigla1")); if (!b.empty()) deles->Renomeia(b, Txt("sigla2"));
}

void Carreira::Comeca(Match *m) {
  if (!ligada) return;
  fimAvisado = false; match = m; atleta = m->GetTeam(0)->GetPlayerPorVaga(vaga);
  if (Exercicio()) { ladoGol = m->GetTeam(1)->GetSide(); total = (int)Num("total", 6); limite = Num("tempo", 45); }
}

// ---------- O que o atleta fez ----------
void Carreira::Pede() { if (Preso()) pedidoAte = Agora() + 2.2f; }
bool Carreira::Pedido(Player *quem) const {
  if (!Preso() || !quem || quem == atleta || quem->GetTeamID() != 0) return false;
  if (Exercicio()) return modo == "passe" || modo == "bobinho" || modo == "cabeceio";
  return Agora() < pedidoAte && (quem->GetPosition() - atleta->GetPosition()).GetLength() < 48;
}

Player *Carreira::Cobrador(Team *t, int tipo, const Vector3 &bola) const {
  if (!Preso() || t->GetID() != 0) return 0;
  if (Exercicio()) return atleta;
  std::string pos = Txt("pos"); if (pos != "MEI" && pos != "PON" && pos != "CA") return 0;
  if (tipo == e_SetPiece_Penalty) return atleta;
  return tipo == e_SetPiece_FreeKick && (Vector3(match->GetTeam(1)->GetSide() * pitchHalfW, 0, 0) - bola).GetLength() < 34 ? atleta : 0;
}

void Carreira::Passe(Player *p) { if (!atleta) return; passeNoAr = p == atleta; if (p == atleta) { passes++; passeEm = Agora(); } }
void Carreira::Chute(Player *p) { if (!atleta) return; chuteNoAr = p == atleta; passeNoAr = false; if (p == atleta) { chutes++; chuteEm = Agora(); } }

void Carreira::Toque(Player *p, int tipo) {
  if (!ligada || !atleta || !p) return;
  int time = p->GetTeamID();
  if (p != ultimo) {
    if (ultimo == atleta) {
      if (passeNoAr) { if (time == 0) { certos++; seguidos++; recebeu = p; } else { perdas++; seguidos = 0; recebeu = 0; } }
      else if (chuteNoAr) { if (time == 1 && p->GetFormationEntry().role == e_PlayerRole_GK && Agora() - chuteEm < 3) noAlvo++; }
      else if (time == 1) { perdas++; seguidos = 0; }
    } else if (p != recebeu) recebeu = 0;
    if (p == atleta) { if (ultimoTime == 1) desarmes++; passeNoAr = chuteNoAr = false; }
    if (p != atleta) { passeNoAr = false; if (time == 1) chuteNoAr = false; }
    if (p != atleta && p != recebeu) recebeu = 0;
    ultimo = p; ultimoTime = time;
  }
}

void Carreira::Gol(int time, Player *autor, bool contra) {
  if (!ligada || contra || time != 0 || (Exercicio() && !valendo)) return;
  if (autor == atleta) { gols++; if (chuteNoAr) noAlvo++; }
  else if (autor && autor == recebeu) assist++;
}

std::string Carreira::Resultado() {
  char t[512];
  if (Exercicio()) {
    float n = total > 0 ? clamp(soma / total * 100.0f, 0.0f, 100.0f) : 0;
    snprintf(t, sizeof(t), "{\"nota\":%.0f,\"gols\":%d,\"feitas\":%d,\"total\":%d}", n, gols, feitas, total);
    return t;
  }
  int a = match ? match->GetMatchData()->GetGoalCount(0) : 0, b = match ? match->GetMatchData()->GetGoalCount(1) : 0;
  std::string pos = Txt("pos"); bool defesa = pos == "ZAG" || pos == "LAT" || pos == "VOL";
  float n = 6.0f + gols * 1.1f + assist * 0.8f + certos * 0.05f - (passes - certos) * 0.06f + desarmes * (defesa ? 0.18f : 0.12f) + std::max(0, noAlvo - gols) * 0.18f - perdas * 0.05f + (a > b ? 0.3f : a < b ? -0.3f : 0) - b * (defesa ? 0.18f : 0.05f) + (defesa && b == 0 ? 0.4f : 0);
  snprintf(t, sizeof(t), "{\"nota\":%.1f,\"gols\":%d,\"assist\":%d,\"defesas\":0,\"desarmes\":%d,\"passes\":[%d,%d],\"placar\":[%d,%d],\"faltas\":0,\"dribles\":0,\"chutes\":%d}", clamp(n, 3.0f, 10.0f), gols, assist, desarmes, certos, passes, a, b, chutes);
  return t;
}

std::string Carreira::Estado() {
  if (!ligada) return "";
  char t[256]; float seg = Exercicio() && valendo ? std::max(0.0f, limite - (Agora() - inicio)) : -1;
  snprintf(t, sizeof(t), "%s|%d|%d|%.0f|%.1f|%d|%.1f|%d|%d", Txt("titulo", "Partida").c_str(), feitas, total, total > 0 ? clamp(soma / total * 100, 0.0f, 100.0f) : 0, seg, acabou > 0 && Agora() > acabou ? 1 : 0, 0.0f, gols, assist);
  return t;
}

bool Carreira::MarcaNaTela(float &x, float &y, float &dist) {
  if (!match || !atleta || !Exercicio() || !valendo) return false;
  Vector3 p; if (alvo < alvos.size()) p = alvos[alvo]; else if (marcado) p = marcado->GetPosition() + Vector3(0, 0, 2.2f); else return false;
  dist = (p - atleta->GetPosition()).Get2D().GetLength();
  return match->NaTela(p, x, y);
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
  valendo = false; soma += pontos; feitas++; match->SpamMessage(aviso, 1300); espera = Agora() + 1.3f;
  if (feitas >= total) acabou = Agora() + 1.6f;
}

// Monta a proxima tentativa: quem joga, quem fica de fora e onde a bola comeca
void Carreira::Tentativa() {
  Team *nos = match->GetTeam(0), *eles = match->GetTeam(1); std::vector<Player*> A, B; nos->GetActivePlayers(A); eles->GetActivePlayers(B);
  const float s = ladoGol, L = pitchHalfW; const int n = feitas, nv = (int)Num("nv", 1);
  papeis.clear(); alvos.clear(); alvo = 0; marcado = 0; etapa = 0; ultimo = 0; ultimoTime = -1; recebeu = 0; passeNoAr = chuteNoAr = false;
  Player *ga = nos->GetGoalie(), *gb = eles->GetGoalie(); std::vector<Player*> am, op; for (Player *p : A) if (p != atleta && p != ga) am.push_back(p); for (Player *p : B) if (p != gb) op.push_back(p);

  if (modo == "falta" || modo == "penalti") {
    static const float F[][2] = { { 24, 0 }, { 24, 11 }, { 24, -11 }, { 27, 5 }, { 22, -6 }, { 30, 2 } };
    Vector3 onde = modo == "penalti" ? Vector3(s * (L - 11), 0, 0) : Vector3(s * (L - F[n % 6][0]), F[n % 6][1], 0);
    match->GetReferee()->TriggerSetPiece(modo == "penalti" ? e_SetPiece_Penalty : e_SetPiece_FreeKick, 0, onde, 50);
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
  match->StartPlay(); match->StopSetPiece();
}

void Carreira::Passo() {
  if (!match || !atleta) return;
  static const bool robo = std::getenv("VDC_ROBO") != 0; static float disse = 0; if (robo && Agora() > disse) { disse = Agora() + 2; Log(e_Notice, "Carreira", "Passo", "min " + int_to_str(match->GetMatchTime_ms() / 1000) + "s fase " + int_to_str((int)match->GetMatchPhase()) + (match->IsInPlay() ? " jogando" : " parado") + (match->IsInSetPiece() ? " cobranca " : " ") + int_to_str(match->GetReferee()->GetBuffer().desiredSetPiece) + " time " + int_to_str(match->GetReferee()->GetBuffer().teamID) + " " + Estado() + " " + Resultado()); }  // so para teste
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
    if (modo == "duelo" && ultimoTime == 1 && t > 0.5f) return Fecha(0.15f, "O zagueiro levou a melhor.");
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
