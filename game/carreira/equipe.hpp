// Vida de Craque: a equipe que a carreira manda para o jogo, com os jogadores do clube. Formato em carreira/js/equipe.js. GPL v3.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <sstream>
#include <string>
#include <vector>

struct JogadorDaEquipe {
  std::string codigo, nome, papel, cabelo, cor;  // papel: GK, LB, CB... ou "-" no banco
  float x = 0, y = 0, altura = 1.8f; int numero = 0, pele = 2; std::vector<float> at;  // na ordem de Atributos()
};

struct EquipeDaCarreira {
  std::vector<JogadorDaEquipe> j; float alvo = 0; std::vector<float> estilo; std::string arquivo;  // arquivo: de quem saem as folhas de uniforme e escudo ("pin")

  static const std::vector<std::string> &Atributos() { static const std::vector<std::string> a = Parte("fin pcu plo dri con cru cab mar des pos vel ace forc res agi equ imp vis cnc dec dis lid men", ' '); return a; }
  // atributo do motor, os dois da carreira que valem para ele (65% e 35%)
  static const int QUANTOS = 22;
  static const char *const *Conversao(int i) {
    static const char *const S[QUANTOS][3] = {
      { "physical_balance", "equ", "forc" }, { "physical_reaction", "cnc", "agi" }, { "physical_acceleration", "ace", "ace" }, { "physical_velocity", "vel", "vel" }, { "physical_stamina", "res", "res" }, { "physical_agility", "agi", "agi" }, { "physical_shotpower", "forc", "fin" },
      { "technical_standingtackle", "des", "des" }, { "technical_slidingtackle", "des", "mar" }, { "technical_ballcontrol", "con", "con" }, { "technical_dribble", "dri", "dri" }, { "technical_shortpass", "pcu", "pcu" }, { "technical_highpass", "plo", "cru" }, { "technical_header", "cab", "imp" }, { "technical_shot", "fin", "fin" }, { "technical_volley", "fin", "con" },
      { "mental_calmness", "cnc", "men" }, { "mental_workrate", "dis", "res" }, { "mental_resilience", "men", "men" }, { "mental_defensivepositioning", "mar", "pos" }, { "mental_offensivepositioning", "pos", "dec" }, { "mental_vision", "vis", "vis" } };
    return S[i];
  }
  static float Mistura(float a, float b) { return (a * 0.65f + b * 0.35f) / 100.0f; }
  float Valor(const JogadorDaEquipe &p, int i) const { const char *const *s = Conversao(i); return Mistura(p.at[Onde(s[1])], p.at[Onde(s[2])]); }

  // Le o texto. Vazio: tudo certo. Senao, o motivo da recusa
  std::string Le(const std::string &t) {
    j.clear(); std::vector<std::string> l = Parte(t, '~'); if (l.size() < 13) return "texto curto"; if (l[0] != "1") return "versao " + l[0];
    alvo = atoi(l[1].c_str()) / 1000.0f; if (l[1] != "0" && !(alvo > 0.1f && alvo <= 1.0f)) return "alvo " + l[1]; int gol = 0, campo = 0; std::set<std::string> vistos;
    for (size_t i = 2; i < l.size(); i++) {
      std::vector<std::string> c = Parte(l[i], ','); if (c.size() != 11) return "jogador com " + std::to_string(c.size()) + " partes"; JogadorDaEquipe p;
      p.codigo = c[0]; p.nome = c[1]; p.papel = c[2]; p.x = atof(c[3].c_str()); p.y = atof(c[4].c_str()); p.numero = atoi(c[5].c_str()); p.altura = std::max(1.5f, std::min(2.05f, atoi(c[6].c_str()) / 100.0f)); p.pele = std::max(1, std::min(4, atoi(c[7].c_str()))); p.cabelo = c[8]; p.cor = c[9];
      if (c[10].size() != Atributos().size() * 2) return p.codigo + ": atributos"; for (size_t k = 0; k < Atributos().size(); k++) p.at.push_back(atoi(c[10].substr(k * 2, 2).c_str()));
      if (p.nome.empty() || !vistos.insert(p.codigo).second) return p.codigo + ": repetido ou sem nome"; if (p.papel != "-") { if ((int)i - 2 != campo) return "titular depois do banco"; campo++; } if (p.papel == "GK") gol++; j.push_back(p);
    }
    return campo != 11 ? "titulares: " + std::to_string(campo) : gol != 1 ? "goleiros: " + std::to_string(gol) : "";
  }
  // Quanto multiplicar para a media dos onze (sem o seu atleta) dar no alvo. Alvo zero: cada um com os seus atributos
  float Fator() const {
    if (alvo <= 0) return 1;  // forca de verdade
    float f = 1; for (int v = 0; v < 12; v++) { float s = 0; int n = 0; for (int i = 0; i < 11; i++) if (j[i].codigo != "eu") for (int k = 0; k < QUANTOS; k++) { s += Limita(Valor(j[i], k) * f); n++; } f *= alvo / std::max(0.01f, s / n); } return f;
  }
  void Estilo(const std::string &t) { estilo.clear(); for (const std::string &x : Parte(t, ',')) estilo.push_back(std::max(0.0f, std::min(1.0f, (float)atof(x.c_str())))); if (estilo.size() != 12) estilo.clear(); }  // na ordem de ESTILO, em teamdata.cpp
  static float Limita(float v) { return std::max(0.05f, std::min(1.0f, v)); }
  static unsigned int Semente(const std::string &s) { unsigned int h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h % 90000000u + 1000u; }

 private:
  static int Onde(const char *a) { static const std::vector<std::string> &l = Atributos(); return (int)(std::find(l.begin(), l.end(), a) - l.begin()); }
  static std::vector<std::string> Parte(const std::string &t, char s) { std::vector<std::string> v; std::istringstream q(t); std::string x; while (std::getline(q, x, s)) v.push_back(x); return v; }
};
