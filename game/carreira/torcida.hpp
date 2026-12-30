// Vida de Craque: o som de cada campo. Estadio cheio, campo de bairro com pouca gente ou treino so com o vento. GPL v3.
#ifndef _HPP_CARREIRA_TORCIDA
#define _HPP_CARREIRA_TORCIDA

#ifndef GPFB_HEADLESS
#include "carreira.hpp"
#include "main.hpp"
#include "../onthepitch/match.hpp"
#include "../onthepitch/cenario.hpp"
#include "../onthepitch/ball.hpp"
#include "../onthepitch/team.hpp"
#include "managers/resourcemanagerpool.hpp"
#include "scene/objectfactory.hpp"
#include "scene/objects/sound.hpp"

class Torcida {
  public:
    Torcida() : onde(CHEIO), foiGol(false), perigo(0), ultimoUuh(-9000), ultimasPalmas(-9000), agora(0), ladoPerigo(0) {}

    void Carrega(boost::shared_ptr<Scene3D> c) {
      cena = c; std::string s = Carreira::Get().Som(); onde = s == "treino" ? VAZIO : s == "varzea" ? BAIRRO : CHEIO;
      fundo = Cria("sound_fundo", onde == VAZIO ? "treino" : onde == BAIRRO ? "varzea" : "estadio", true);
      grito = Cria("sound_grito", "grito", false); uuh = Cria("sound_uuh", "uuh", false); palmas = Cria("sound_palmas", "palmas", false);
      printf("SOM do campo: %s\n", onde == VAZIO ? "treino" : onde == BAIRRO ? "varzea" : "estadio");
    }
    void Solta() { if (!cena) return; for (auto *s : { &fundo, &grito, &uuh, &palmas }) { if (*s) cena->DeleteObject(*s); s->reset(); } cena.reset(); }

    /** Quanto o coro do estadio original aparece: so no estadio de verdade. */
    float Coro() const { return onde == CHEIO ? 1.0f : onde == BAIRRO ? 0.12f : 0.0f; }

    // a cada 10 ms
    void Passo(Match *m, float animo) {
      if (!cena) return;
      agora += 10; vol = GetContext()->config->GetReal("audio_volume", 0.5f);
      if (agora % 20 == 0) Cenario::Tempo(agora * 0.001f, animo);
      if (agora % 100 == 10) fundo->SetGain(vol * (onde == CHEIO ? 0.75f + 0.45f * animo : onde == BAIRRO ? 0.9f + 0.3f * animo : 0.8f));

      if (m->IsGoalScored() && !foiGol) {
        bool nosso = m->GetLastGoalTeamID() == m->GetTeam(0)->GetID(); perigo = 0; Cenario::Gol(nosso);
        if (onde == CHEIO) { if (nosso) Toca(grito, 1.0f); else { Toca(uuh, 0.9f, 0.86f); Toca(grito, 0.22f, 0.94f); } }
        else if (onde == BAIRRO) { if (nosso) { Toca(grito, 0.34f, 1.08f); Toca(palmas, 0.8f); } else Toca(uuh, 0.3f); }
        else if (nosso) Toca(palmas, 0.35f);
      }
      foiGol = m->IsGoalScored();

      // bola que ia para o gol e nao entrou
      Vector3 b = m->GetBall()->Predict(0), v = m->GetBall()->GetMovement(); float lado = b.coords[0] > 0 ? 1.0f : -1.0f, falta = pitchHalfW - fabs(b.coords[0]), indo = v.coords[0] * lado;
      if (!foiGol && indo > 11.0f && falta > 0 && falta < 22.0f) {
        float t = falta / indo, y = b.coords[1] + v.coords[1] * t, z = b.coords[2] + v.coords[2] * t - 4.9f * t * t;
        if (fabs(y) < 6.2f && z < 4.2f) { perigo = agora; ladoPerigo = lado; }
      }
      if (perigo && agora - perigo > 260) {
        if (!foiGol && agora - perigo < 900 && agora - ultimoUuh > 5000 && onde != VAZIO) {
          bool ataqueNosso = ladoPerigo == -m->GetTeam(0)->GetSide();
          Cenario::Quase(ataqueNosso);
          Toca(uuh, (onde == CHEIO ? 0.85f : 0.3f) * (ataqueNosso ? 1.0f : 0.6f), ataqueNosso ? 1.0f : 1.07f); ultimoUuh = agora;
          if (!ataqueNosso && agora - ultimasPalmas > 15000) { Toca(palmas, onde == CHEIO ? 0.5f : 0.35f); ultimasPalmas = agora; }  // o goleiro ou a zaga salvou
        }
        perigo = 0;
      }
    }

  private:
    enum { CHEIO, BAIRRO, VAZIO } onde;
    boost::shared_ptr<Scene3D> cena;
    boost::intrusive_ptr<Sound> fundo, grito, uuh, palmas;
    bool foiGol; int perigo, ultimoUuh, ultimasPalmas, agora; float ladoPerigo, vol = 0.5f;

    boost::intrusive_ptr<Sound> Cria(const std::string &nome, const std::string &arq, bool laco) {
      boost::intrusive_ptr < Resource<SoundBuffer> > r = ResourceManagerPool::GetInstance().GetManager<SoundBuffer>(e_ResourceType_SoundBuffer)->Fetch("media/sounds/" + arq + ".wav", true, true);
      boost::intrusive_ptr<Sound> s = boost::static_pointer_cast<Sound>(ObjectFactory::GetInstance().CreateObject(nome, e_ObjectType_Sound));
      cena->CreateSystemObjects(s); s->SetSoundBuffer(r); s->SetGain(0.0f); s->SetLoop(laco); if (laco) s->Poke(e_SystemType_Audio); cena->AddObject(s); return s;
    }
    void Toca(boost::intrusive_ptr<Sound> &s, float g, float tom = 1.0f) {
      static const bool diario = std::getenv("VDC_DIARIO") != 0; if (diario) printf("SOM %s %.2f em %.1f s\n", &s == &grito ? "grito" : &s == &uuh ? "uuh" : "palmas", g, agora / 1000.0f);
      s->SetPitch(tom * random(0.96f, 1.04f)); s->SetGain(g * vol); s->Poke(e_SystemType_Audio);
    }
};
#endif
#endif
