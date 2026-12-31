// So para medir no computador (VDC_HUMANO): um "humano" que segura o direcional e aperta botoes como gente, e a contagem do que cada time faz.
#ifndef _HPP_CARREIRA_TESTE
#define _HPP_CARREIRA_TESTE

#include "hid/ihidevice.hpp"
#include "carreira.hpp"
#include "../onthepitch/match.hpp"
#include "../onthepitch/team.hpp"
#include "../onthepitch/ball.hpp"
#include "../onthepitch/player/player.hpp"
#include "../onthepitch/AIsupport/AIfunctions.hpp"
#include <cstdlib>
#include <cstring>

class HumanoFalso : public IHIDevice {
  public:
    HumanoFalso(Match *m) : m(m), t(0), solta(0), comBola(0), desde(0) { deviceType = e_HIDeviceType_Gamepad; identifier = "teste"; memset(b, 0, sizeof(b)); memset(a, 0, sizeof(a)); const char *e = std::getenv("VDC_HUMANO"); jeito = e ? atoi(e) : 0; }
    void LoadConfig() {} void SaveConfig() {} void Process() {}
    bool GetButton(e_ButtonFunction f) { return b[f]; } float GetButtonValue(e_ButtonFunction f) { return b[f] ? 1 : 0; } void SetButton(e_ButtonFunction f, bool s) { b[f] = s; }
    bool GetPreviousButtonState(e_ButtonFunction f) { return a[f]; } Vector3 GetDirection() { if (!m->CameraAtras()) return dir; Vector3 f = m->GetCamera2DForward(); f.Normalize(); return Vector3(dir.coords[0] * f.coords[1] - dir.coords[1] * f.coords[0], dir.coords[0] * f.coords[0] + dir.coords[1] * f.coords[1], 0); }
    // jeito 0: parado. 1: joga simples. Chamado a cada 10 ms, antes do time.
    void Pensa() {
      memcpy(a, b, sizeof(b)); t += 10; Player *eu = Carreira::Get().Atleta(); if (!eu) return; const std::string modo = Carreira::Get().Modo();
      if (solta && t >= solta) { memset(b, 0, sizeof(b)); if (t >= solta + 200) solta = 0; } b[e_ButtonFunction_Sprint] = false; dir = Vector3(0); if (!jeito) return;
      Vector3 p = eu->GetPosition(), bola = m->GetBall()->Predict(0).Get2D(); Team *nos = m->GetTeam(0), *eles = m->GetTeam(1); float lado = -nos->GetSide(); bool tenho = nos->GetDesignatedTeamPossessionPlayer() == eu && (bola - p).GetLength() < 2.5f;
      if (tenho) comBola += 10; else if ((bola - p).GetLength() > 4) comBola = 0; Vector3 gol(lado * pitchHalfW, 0, 0);
      if (jeito == 3) { // resposta do direcional: gira 90 graus a cada 1,6 s e mede quanto o atleta demora
        int k = (t / 1600) % 4; dir = Vector3(k == 0 ? lado : k == 2 ? -lado : 0, k == 1 ? 1 : k == 3 ? -1 : 0, 0); b[e_ButtonFunction_Sprint] = std::getenv("VDC_CORRE") != 0;
        Vector3 v = eu->GetMovement(); float ang = v.GetLength() > 0.5f ? fabs(v.GetNormalized(0).GetAngle2D(dir)) : pi; if (ang < 0.45f) { if (virou == 0) { virou = t % 1600; } } if (t % 1600 == 0) { if (n3++ > 1) { soma3 += virou ? virou : 1600; vel3 += velM / 160; } velM = 0; virou = 0; if (n3 % 8 == 0) printf("DIRECIONAL vira em %.0f ms, velocidade media %.2f, longe da bola %.1f%%\n", soma3 / (n3 - 2), vel3 / (n3 - 2), 100.0 * fora3 / t * 10); }
        velM += v.GetLength(); if ((bola - p).GetLength() > 3) fora3++; return; }
      if (m->IsInSetPiece() && std::getenv("VDC_GESTO")) { // mira com o dedo e solta CHUTE, sem tocar no direcional
        static int n = 0; float x, y; if (m->MiraAtiva() && t % 3000 == 0 && m->NaTela(Vector3(lado * pitchHalfW, (n++ % 2 ? 1 : -1) * 2.4f, 1.2f), x, y)) { void GestoTela(float, float, float, float, bool); GestoTela(x, y, 0.7f, 0.2f, true); }
        return;
      }
      if (m->IsInSetPiece()) { dir = (gol - p).GetNormalized(0); if (nos->GetController()->GetPieceTaker() == eu && !solta && t % 2500 == 0) Aperta(modo == "penalti" || modo == "falta" ? e_ButtonFunction_Shot : e_ButtonFunction_ShortPass, 250); return; }
      if (modo == "cruzamento") { if (tenho || (bola - p).GetLength() < 4) { dir = Vector3(lado, 0, 0); if (comBola > 700 && !solta) { dir = (Vector3(lado * (pitchHalfW - 9), 0, 0) - p).GetNormalized(0); Aperta(e_ButtonFunction_LongPass, atoi(std::getenv("VDC_APERTA") ? std::getenv("VDC_APERTA") : "120")); } if (solta) dir = (Vector3(lado * (pitchHalfW - 9), 0, 0) - p).GetNormalized(0); } return; }
      { Vector3 marca; if ((modo == "conducao" || modo == "fisico" || modo == "circuito") && Carreira::Get().ProximaMarca(marca)) { dir = (marca - p).GetNormalized(0); b[e_ButtonFunction_Sprint] = modo == "fisico"; return; } }
      if (modo == "passe" || modo == "bobinho") { Player *q = Perto(nos, eu, p, 5); if (q) dir = (q->GetPosition() - p).GetNormalized(0) * (tenho ? 1.0f : 0.0f); if (comBola > 500 && !solta) Aperta(e_ButtonFunction_ShortPass, 120); return; }
      if (tenho || Carreira::Get().ComABola() || nos->GetDesignatedTeamPossessionPlayer() == eu) {
        dir = tenho ? (gol - p).GetNormalized(0) : (m->GetBall()->Predict(300).Get2D() - p).GetNormalized(0); if (solta) return;
        Player *z = modo == "duelo" ? AI_GetClosestPlayer(eles, p, false, eles->GetGoalie()) : 0; const bool encara = z && (z->GetPosition().coords[0] - p.coords[0]) * lado > 0.3f; if (jeito == 4 && encara) dir = (z->GetPosition() - p).GetNormalized(0); if (z && t % 100 == 0) { const float dz = (z->GetPosition() - p).GetLength(); if (dz < 6 && std::getenv("VDC_DIARIO")) printf("CHEGA zagueiro %.1f bola %.2f v %.1f\n", dz, (bola - p).GetLength(), eu->GetMovement().GetLength()); }
        if (jeito == 4 && (encara || (!z && (gol - p).GetLength() > 18))) { b[e_ButtonFunction_Sprint] = true; Player *r = eles->GetDesignatedTeamPossessionPlayer(); std::vector<Player*> l; eles->GetActivePlayers(l); for (Player *x : l) if ((x->GetPosition() - p).GetLength() < (r->GetPosition() - p).GetLength()) r = x; Vector3 d = r->GetPosition() - p; if ((tenho || Carreira::Get().ComABola()) && d.GetLength() < 2.6f && d.GetNormalized(0).GetDotProduct(dir) > 0.3f && t > desde + 1500) { desde = t; Aperta(e_ButtonFunction_Switch, 100); static const char *f = std::getenv("VDC_FINTA"); static int n = 0; n++; const int q = f ? atoi(f) == 9 ? n % 5 : atoi(f) : 0; if (q == 1 || q == 2) giroDir = (q == 1 ? 0.45f : -0.45f) * pi; if (q == 3) giroDir = 0.95f * pi; if (q == 4) dois = t + 200; giraAte = t + 450; } if (t < giraAte && giroDir) dir = dir.GetRotated2D(giroDir); else giroDir = 0; if (dois && t >= dois && !solta) { dois = 0; Aperta(e_ButtonFunction_Switch, 60); } return; }
        if (tenho && Carreira::Get().ZonaDeCruzar() && comBola > 500) { Aperta(e_ButtonFunction_LongPass, 200); return; }
        if (Carreira::Get().PasseParaMim() && (gol - p).GetLength() < 16 && eu->GetTimeNeededToGetToBall_ms() < 1200) { if (t > desde + 1500) { desde = t; Aperta(e_ButtonFunction_Shot, 400); } return; }
        if (tenho && (gol - p).GetLength() < 21 && comBola > 300) Aperta(e_ButtonFunction_Shot, 300);
        else if (tenho && comBola > 1400 && modo == "partida") { Player *q = Perto(nos, eu, p + Vector3(lado * 12, 0, 0), 6); if (q) dir = (q->GetPosition() - p).GetNormalized(0); Aperta(e_ButtonFunction_ShortPass, 150); }
      } else if (jeito == 5 && m->GetBestPossessionTeamID() == 0) { // corre para o ataque pedindo: um pedido no pe, outro na frente
        const float linha = std::max(AI_GetOffsideLine(m, m->GetMentalImage(0), 1) * lado, bola.coords[0] * lado); const bool passou = p.coords[0] * lado > linha - 1.0f; int k = (t / 2600) % 4;
        dir = passou ? Vector3(-lado * 0.6f, p.coords[1] > 0 ? -1 : 1, 0).GetNormalized(0) : Vector3(lado, (k % 2 ? 0.55f : -0.55f) * (p.coords[1] > 22 ? -1 : p.coords[1] < -22 ? 1 : 1), 0).GetNormalized(0); b[e_ButtonFunction_Sprint] = k > 1;
        if (!passou && !solta && t > desde + 1500 && (bola - p).GetLength() < 38 && (bola - p).GetLength() > 6) { desde = t; Aperta(k ? e_ButtonFunction_LongPass : e_ButtonFunction_ShortPass, 100); }
      } else { // acompanha a jogada por perto, sem se meter
        Vector3 alvo = nos->GetController()->GetAdaptedFormationPosition(eu); if ((alvo - p).GetLength() > 3) dir = (alvo - p).GetNormalized(0);
        b[e_ButtonFunction_Pressure] = false; bool deles = m->GetBestPossessionTeamID() == 1; Player *q = eles->GetDesignatedTeamPossessionPlayer();
        if (deles && q && (q->GetPosition() - p).GetLength() < 9) { b[e_ButtonFunction_Pressure] = true; dir = (q->GetPosition() - p).GetNormalized(0); }
        else if (!deles && !solta && t > desde + 2500 && (bola - p).GetLength() < 30 && ((desde = t), true)) Aperta(e_ButtonFunction_ShortPass, 100);
      }
    }
  private:
    void Aperta(e_ButtonFunction f, int ms) { b[f] = true; solta = t + ms; }
    Player *Perto(Team *q, Player *eu, const Vector3 &p, float min) { std::vector<Player*> l; q->GetActivePlayers(l); Player *r = 0; float d = 1e9; for (Player *x : l) { float k = (x->GetPosition() - p).GetLength(); if (x != eu && x != q->GetGoalie() && k > min * 0 && (x->GetPosition() - eu->GetPosition()).GetLength() > min && k < d) { d = k; r = x; } } return r; }
    unsigned long giraAte = 0, dois = 0; float giroDir = 0; Match *m; bool b[e_ButtonFunction_Size], a[e_ButtonFunction_Size]; Vector3 dir; unsigned long t, solta; int comBola, jeito; unsigned long desde; int virou = 0, n3 = 0; double soma3 = 0, vel3 = 0, velM = 0; long fora3 = 0;
};

// Contagem por time (sem o atleta, no time 0)
struct Medida {
  int pedidos = 0, atendidos = 0, posses = 0, perdidas = 0; double espera = 0, conduziu = 0, andou = 0; float pediuEm = -1;
  int passes[2] = {}, certos[2] = {}, chutes[2] = {}, roubadas[2] = {}, gols[2] = {}, seg[2] = {}; long posse[2] = {}, sozinha = 0, preso[2] = {}; long conduz = 0; Player *dono = 0; Player *passou = 0; long ignora = 0; std::string fim;
  void Toque(Player *p, Player *antes) { int t = p->GetTeamID(); if (antes && antes->GetTeamID() != t && p != Carreira::Get().Atleta()) roubadas[t]++; if (passou && p != passou) { if (p->GetTeamID() == passou->GetTeamID()) certos[passou->GetTeamID()]++; passou = 0; } }
  void Passo(Match *m, Player *ultimo) {
    Area(m, ultimo);
    if (!m->IsInPlay() || m->IsInSetPiece()) return; Vector3 b = m->GetBall()->Predict(0); Team *q[2] = { m->GetTeam(0), m->GetTeam(1) };
    if (ultimo) { int t = ultimo->GetTeamID(); if (q[t]->HasPossession() || !q[1 - t]->HasPossession()) posse[t] += 10; if (ultimo == dono) conduz += 10; else { dono = ultimo; conduz = 0; } if (conduz > 4000 && ultimo != Carreira::Get().Atleta() && ultimo->HasPossession()) preso[t] += 10; }
    if (!q[0]->HasPossession() && !q[1]->HasPossession() && b.coords[2] < 1 && !m->GetBallRetainer()) { bool perto = false; for (int t = 0; t < 2; t++) { std::vector<Player*> l; q[t]->GetActivePlayers(l); for (Player *p : l) if (p != Carreira::Get().Atleta() && (p->GetPosition() - b.Get2D()).GetLength() < 2.2f) perto = true; } ignora = perto ? ignora + 10 : 0; if (ignora > 700) sozinha += 10; } else ignora = 0;
  }
  // Chegadas a area: cada vez que um time tem a bola a 20 m do gol, de frente para ele, e no que deu (chute, perdeu, saiu dali sem chutar)
  // (o chute no ar, "voando", nao conta como chegada nova)
  int cheg[2] = {}, fim_[2][3] = {}, faixa[2][4] = {}; float cheEm[2] = { -1, -1 }, cheT[2] = {}; int chutesAntes[2] = {}, quis[2] = {}; Vector3 ini; Player *voando = 0; float iniV = 0, corpo[2] = {};
  void Area(Match *m, Player *u) {
    if (!u) return; const int t = u->GetTeamID(); if (u != voando) voando = 0; const bool joga = m->IsInPlay() && !m->IsInSetPiece(); const Vector3 b = m->GetBall()->Predict(0).Get2D();
    for (int k = 0; k < 2; k++) {
      const float lado = -m->GetTeam(k)->GetSide(), falta = pitchHalfW - b.coords[0] * lado; const bool ali = joga && !voando && t == k && falta < 20 && falta > 0 && std::fabs(b.coords[1]) < 14;
      if (cheEm[k] < 0) { if (ali) { ini = Vector3(falta, b.coords[1], m->GetBall()->Predict(0).coords[2]); iniV = m->GetBall()->GetMovement().GetLength(); quis[k] = 0; corpo[k] = -2; cheEm[k] = m->GetActualTime_ms() / 1000.f; chutesAntes[k] = chutes[k]; cheg[k]++; } continue; }
      int f = chutes[k] > chutesAntes[k] ? 0 : t != k || m->GetBallRetainer() ? 1 : !ali ? 2 : -1; if (f < 0) continue;
      static const bool conta = std::getenv("VDC_DIARIO") != 0; if (conta) printf("AREA %d %s em %.1f s falta %.1f y %.1f altura %.1f vel %.1f quis chutar %d; ultimo %d %d func %d corpo %.2f fim falta %.1f y %.1f\n", k, f == 0 ? "CHUTE" : f == 1 ? "PERDEU" : "SAIU", m->GetActualTime_ms() / 1000.f - cheEm[k], ini.coords[0], ini.coords[1], ini.coords[2], iniV, quis[k], t, (int)u->GetFormationEntry().role, (int)u->GetCurrentFunctionType(), corpo[k], falta, b.coords[1]);
      fim_[k][f]++; cheT[k] += m->GetActualTime_ms() / 1000.f - cheEm[k]; cheEm[k] = -1;
    }
  }
  void Chutou(Player *p) { voando = p; const int k = p->GetTeamID(); const float d = (Vector3(-p->GetTeam()->GetSide() * pitchHalfW, 0, 0) - p->GetPosition()).GetLength(); faixa[k][d < 11 ? 0 : d < 16 ? 1 : d < 22 ? 2 : 3]++; }
  std::string Chegadas() { char x[300]; int n = 0; for (int k = 0; k < 2; k++) n += snprintf(x + n, sizeof(x) - n, "%s chega %d chuta %d perde %d sai %d em %.1f s; chutes %d (ate 11 m %d, 16 m %d, 22 m %d, longe %d) ", k ? "| ELES" : "CHEGADAS NOS", cheg[k], fim_[k][0], fim_[k][1], fim_[k][2], cheg[k] ? cheT[k] / cheg[k] : 0.f, chutes[k], faixa[k][0], faixa[k][1], faixa[k][2], faixa[k][3]); return x; }
  // Passes para o atleta e dribles dele: o que aconteceu com cada um
  struct Vindo { bool vale = false, naFrente = false, pedido = false; float em = 0, v = 0; Vector3 dir, onde; int tipo = 0; Player *de = 0; } vindo; float planoT = 0; Vector3 planoP; int vem[2][2] = {}, chegou[2][2] = {}; double tempoVem = 0, freou = 0; int nFreou = 0;
  struct Drible { bool vale = false; float em = 0; Vector3 dir; Player *r = 0; } dr; int dribles = 0, manteve = 0, passouDele = 0;
  std::string Passes() { char x[400]; snprintf(x, sizeof(x), "PARA MIM parado %d/%d correndo %d/%d (na frente %d/%d) tempo %.2f s, mantem %.0f%% da corrida; DRIBLES %d mantem %d passa %d", chegou[0][0], vem[0][0], chegou[1][0], vem[1][0], chegou[1][1], vem[1][1], (chegou[0][0] + chegou[1][0]) ? tempoVem / (chegou[0][0] + chegou[1][0]) : 0.0, nFreou ? 100 * freou / nFreou : 0.0, dribles, manteve, passouDele); return x; }
  std::string Texto() { char x[700]; snprintf(x, sizeof(x), "posse %ld/%ld s, passes %d/%d (certos %d/%d), chutes %d/%d, roubadas %d/%d, travado com a bola %.1f/%.1f s, bola largada %.1f s; pedidos %d atendidos %d espera %.1f s; conduziu %d vezes %.1f s %.1f m, perdeu %d", posse[0] / 1000, posse[1] / 1000, passes[0], passes[1], certos[0], certos[1], chutes[0], chutes[1], roubadas[0], roubadas[1], preso[0] / 1000.f, preso[1] / 1000.f, sozinha / 1000.f, pedidos, atendidos, atendidos ? espera / atendidos : 0.0, posses, posses ? conduziu / posses : 0.0, posses ? andou / posses : 0.0, perdidas); return x; }
};
extern Medida g_medida;
#endif
