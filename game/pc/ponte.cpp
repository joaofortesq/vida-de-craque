// Vida de Craque no computador: le pedidos da entrada padrao, uma linha cada, e responde na saida de erro em linhas "@@{json}". GPL v3.
#include "ponte.hpp"

#include <cstdlib>
#include <cstring>

#ifdef __ANDROID__
bool NaPonte() { return true; }
void PonteComeca() {}
void PonteFimDeJogo() {}
#else

#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <SDL2/SDL.h>
#ifdef _WIN32
#include <SDL2/SDL_syswm.h>
#endif

#include "main.hpp"
#include "base/log.hpp"
#include "cidade/cidade.hpp"
#include "carreira/carreira.hpp"
#include "data/teamdata.hpp"
#include "framework/scheduler.hpp"
#include "managers/environmentmanager.hpp"
#include "managers/usereventmanager.hpp"
#include "onthepitch/match.hpp"
#include "onthepitch/team.hpp"

void GestoTela(float x, float y, float forca, float curva, bool chute); // humancontroller.cpp
namespace blunted { std::string MedidaDoCampo(); extern volatile float g_medidorFps; }

bool NaPonte() { static const bool sim = std::getenv("VDC_PONTE") != 0; return sim; }

namespace {

std::atomic<bool> dorme(false), acabou(false), sai(false);
std::mutex fala;

void Diz(const std::string &json) { std::lock_guard<std::mutex> l(fala); const std::string t = "@@" + json + "\n"; fwrite(t.data(), 1, t.size(), stderr); fflush(stderr); }
std::string Aspas(const std::string &s) { std::string r = "\""; for (unsigned char c : s) { if (c == '"' || c == '\\') { r += '\\'; r += c; } else if (c == '\n') r += "\\n"; else if (c < 32) r += ' '; else r += c; } return r + "\""; }
std::string Lista(const std::vector<float> &v) { std::ostringstream o; o.imbue(std::locale::classic()); o << '['; for (size_t i = 0; i < v.size(); i++) { if (i) o << ','; o << (std::isfinite(v[i]) ? std::round(v[i] * 10000) / 10000 : 0); } o << ']'; return o.str(); }

SDL_Window *Janela() { return SDL_GetWindowFromID(1); }
#ifdef _WIN32
HWND Alca() { SDL_SysWMinfo i; SDL_VERSION(&i.version); SDL_Window *w = Janela(); return w && SDL_GetWindowWMInfo(w, &i) ? i.info.win.window : 0; }
#endif

void Atende(const std::string &linha) {
  std::istringstream s(linha); s.imbue(std::locale::classic()); std::string o; s >> o; boost::shared_ptr<GameTask> t = GetGameTask(); Match *m = t ? t->GetMatch() : 0; UserEventManager *u = UserEventManager::GetInstancePtr();
  if (o == "eixo") { int i; float v; if (s >> i >> v && u) u->SetVirtualJoystickAxisDirect(i, clamp(v, -1.0f, 1.0f) * 32767.0f); }
  else if (o == "botao") { int b, v; if (s >> b >> v && u) u->SetVirtualJoystickButtonDirect(b, v != 0); }
  else if (o == "arrasta") { float g, c; if (s >> g >> c) { float a = g_comandoCidade.giro.load(); while (!g_comandoCidade.giro.compare_exchange_weak(a, a + g)) {} float b = g_comandoCidade.sobe.load(); while (!g_comandoCidade.sobe.compare_exchange_weak(b, b + c)) {} } }
  else if (o == "olhar") { float g, c; if (s >> g >> c) { g_comandoCidade.giroVel = g; g_comandoCidade.sobeVel = c; } }
  else if (o == "ordem") { if (t && t->GetCidade() && linha.size() > 6) t->GetCidade()->Ordem(linha.substr(6)); }
  else if (o == "gesto") { float x, y, f, c; int chute; if (s >> x >> y >> f >> c >> chute) GestoTela(x, y, f, c, chute != 0); }
  else if (o == "pausa") { int v; if (s >> v && m) m->Pause(v != 0); }
  else if (o == "camera") Carreira::Get().TrocaCamera();
  else if (o == "visao") { float z, h, f, a; if (s >> z >> h >> f >> a && m) m->SetCameraSettings(z, h, f, a); }
  else if (o == "volume") { float v; if (s >> v && GetConfiguration()) GetConfiguration()->Set("audio_volume", v); }
  else if (o == "dorme") { int v; if (s >> v) { dorme = v != 0; for (const char *n : { "game", "graphics" }) if (v) GetScheduler()->PauseTaskSequence(n); else GetScheduler()->UnpauseTaskSequence(n); } }
  else if (o == "resultado") { std::string r = m && Carreira::Get().Ligada() ? Carreira::Get().Resultado() : ""; Diz("{\"t\":\"resultado\",\"r\":" + (r.empty() ? "null" : r) + ",\"medida\":" + Aspas(MedidaDoCampo()) + "}"); }
  else if (o == "sair") { sai = true; EnvironmentManager::GetInstance().SignalQuit(); std::thread([] { std::this_thread::sleep_for(std::chrono::seconds(3)); std::_Exit(0); }).detach(); }
#ifdef _WIN32
  // a janela do motor fica logo atras da janela da carreira, do mesmo tamanho, e nunca pega o teclado
  else if (o == "janela") { unsigned long long atras; int x, y, w, h, topo = 0; if (s >> atras >> x >> y >> w >> h) if (HWND j = Alca()) { s >> topo; if (atras) SetWindowPos(j, topo ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS); SetWindowPos(j, atras ? (HWND)(uintptr_t)atras : HWND_TOP, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_ASYNCWINDOWPOS); } }
  else if (o == "esconde") { if (HWND j = Alca()) ShowWindowAsync(j, SW_HIDE); }
#endif
}

char ultimoPedido[160] = "";
void Ouve() { std::string l; while (std::getline(std::cin, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) { snprintf(ultimoPedido, sizeof(ultimoPedido), "%s", l.c_str()); Atende(l); } } sai = true; std::_Exit(0); } // o programa que abriu o motor fechou: nao sobra janela orfa

void Conta() {
  bool cidade = false, campo = false; int vez = 0;
  while (!sai) {
    std::this_thread::sleep_for(std::chrono::milliseconds(33)); if (dorme) continue; boost::shared_ptr<GameTask> t = GetGameTask(); if (!t) continue; vez++;
    if (Cidade *c = t->GetCidade()) {
      const std::string e = c->Estado(); if (e.empty()) continue; if (!cidade) { cidade = true; Diz("{\"t\":\"pronto\",\"onde\":\"cidade\"}"); }
      Diz("{\"t\":\"cidade\",\"e\":" + Aspas(e) + ",\"m\":" + Lista(c->Marcas()) + ",\"fps\":" + std::to_string((int)g_medidorFps) + "}");
    } else {
      t->matchLifetimeMutex.lock(); Match *m = t->GetMatch();
      if (m && m->GetMatchData() && m->GetIterations() > 1) {
        MatchData *d = m->GetMatchData(); if (!campo) { campo = true; Diz("{\"t\":\"pronto\",\"onde\":\"campo\",\"nomes\":[" + Aspas(d->GetTeamData(0)->GetShortName()) + "," + Aspas(d->GetTeamData(1)->GetShortName()) + "]}"); }
        std::vector<float> mira; float x1, y1, x2, y2; const float gx = m->GetTeam(1)->GetSide() * pitchHalfW;
        if (m->MiraAtiva() && m->NaTela(Vector3(gx, -goalHalfWidth, goalHeight), x1, y1) && m->NaTela(Vector3(gx, goalHalfWidth, 0), x2, y2)) mira = { std::min(x1, x2), std::min(y1, y2), std::max(x1, x2), std::max(y1, y2) };
        Diz("{\"t\":\"campo\",\"e\":" + Aspas(Carreira::Get().Estado()) + ",\"m\":" + Lista(Carreira::Get().MarcasNaTela()) + ",\"mira\":" + (mira.empty() ? "null" : Lista(mira)) + ",\"gols\":[" + std::to_string(d->GetGoalCount(0)) + "," + std::to_string(d->GetGoalCount(1)) + "],\"tempo\":" + std::to_string(m->GetMatchTime_ms() / 1000) + ",\"parado\":" + (m->GetPause() ? "1" : "0") + ",\"fim\":" + (acabou ? "1" : "0") + ",\"fps\":" + std::to_string((int)g_medidorFps) + "}");
      }
      t->matchLifetimeMutex.unlock();
    }
  }
}

}

void PonteFimDeJogo() { acabou = true; }
#ifdef _WIN32
// Se o motor cair, o endereco de cada chamada vai para o registro da carreira (registro.txt)
static LONG WINAPI Caiu(EXCEPTION_POINTERS *e) {
  static bool ja = false; if (ja) return EXCEPTION_EXECUTE_HANDLER; ja = true; const char *base = (const char*)GetModuleHandleA(0);
  fprintf(stderr, "QUEDA pedido: %s\n", ultimoPedido); fprintf(stderr, "QUEDA %08lx linha %lu acesso %llx\n", (unsigned long)e->ExceptionRecord->ExceptionCode, (unsigned long)GetCurrentThreadId(), e->ExceptionRecord->NumberParameters > 1 ? (unsigned long long)e->ExceptionRecord->ExceptionInformation[1] : 0ull);
  CONTEXT c = *e->ContextRecord;
  for (int k = 0; k < 24 && c.Rip; k++) {
    HMODULE m = 0; char nome[MAX_PATH] = "?"; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)c.Rip, &m); if (m) GetModuleFileNameA(m, nome, MAX_PATH); const char *n = strrchr(nome, '\\');
    fprintf(stderr, "QUEDA %s 0x%llx\n", n ? n + 1 : nome, m && (const char*)m != base ? (unsigned long long)(c.Rip - (DWORD64)m) : (unsigned long long)(c.Rip - (DWORD64)base + 0x140000000ull));
    DWORD64 b = 0; PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &b, 0);
    if (f) { void *h = 0; DWORD64 q = 0; RtlVirtualUnwind(UNW_FLAG_NHANDLER, b, c.Rip, f, &c, &h, &q, 0); } else { if (IsBadReadPtr((void*)c.Rsp, 8)) break; c.Rip = *(DWORD64*)c.Rsp; c.Rsp += 8; }
  }
  fflush(stderr); return EXCEPTION_EXECUTE_HANDLER;
}
#endif

void PonteComeca() {
  if (!NaPonte()) return; static bool ja = false; if (ja) return; ja = true;
#ifdef _WIN32
  SetUnhandledExceptionFilter(Caiu);
#endif
  std::thread(Ouve).detach(); std::thread(Conta).detach();
}
#endif
