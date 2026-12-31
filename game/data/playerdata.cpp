// written by bastiaan konings schuiling 2008 - 2015
// this work is public domain. the code is undocumented, scruffy, untested, and should generally not be used for anything important.
// i do not offer support, so don't ask. to be used for inspiration :)

#include "playerdata.hpp"

#include "utils/database.hpp"

#include "base/utils.hpp"

#include "base/gamecontext.hpp"

#include "gametask.hpp"
#include "menu/menutask.hpp"
#include "hid/ihidevice.hpp"
#include "hid/gamepad.hpp"
#include "framework/scheduler.hpp"
#include "onthepitch/match.hpp"

#include "gamedefines.hpp"
#include "utils/xmlloader.hpp"
#include "carreira/equipe.hpp"

PlayerData::PlayerData(int playerDatabaseID) : databaseID(playerDatabaseID) {

  //std::string test = "select * from players where id = " + int_to_str(databaseID) + " limit 1";
  //printf("test: %s\n", test.c_str());

  DatabaseResult *result = GetContext()->db->Query("select firstname, lastname, role, base_stat, profile_xml, age, skincolor, hairstyle, haircolor, height from players where id = " + int_to_str(databaseID) + " limit 1");

  std::string roleString;
  std::string profileString;
  float baseStat = 0.0f;
  int age = 15;

  skinColor = int(round(random(1, 4)));
  hairStyle = "short01";
  hairColor = "darkblonde";
  height = 1.8f;
  bootStyle = "classic";
  faceTexture = "";

  for (unsigned int c = 0; c < result->data.at(0).size(); c++) {
    if (result->header.at(c).compare("firstname") == 0) firstName = result->data.at(0).at(c);
    if (result->header.at(c).compare("lastname") == 0) lastName = result->data.at(0).at(c);
    if (result->header.at(c).compare("role") == 0) roleString = result->data.at(0).at(c);
    if (result->header.at(c).compare("base_stat") == 0) baseStat = atof(result->data.at(0).at(c).c_str());
    if (result->header.at(c).compare("profile_xml") == 0) profileString = result->data.at(0).at(c);
    if (result->header.at(c).compare("age") == 0) age = atoi(result->data.at(0).at(c).c_str());
    if (result->header.at(c).compare("skincolor") == 0) skinColor = atoi(result->data.at(0).at(c).c_str());
    if (result->header.at(c).compare("hairstyle") == 0) hairStyle = result->data.at(0).at(c);
    if (result->header.at(c).compare("haircolor") == 0) hairColor = result->data.at(0).at(c);
    if (result->header.at(c).compare("height") == 0) height = atof(result->data.at(0).at(c).c_str());
    if (result->header.at(c).compare("bootstyle") == 0) bootStyle = result->data.at(0).at(c);
    if (result->header.at(c).compare("facetexture") == 0) faceTexture = result->data.at(0).at(c);
  }

  delete result;

  std::vector<std::string> roleStrings;
  tokenize(roleString, roleStrings);

  for (int i = 0; i < (signed int)roleStrings.size(); i++) {
    roles.push_back(GetRoleFromString(roleStrings.at(i)));
  }


  // get average stat for current age

  XMLLoader loader;
  XMLTree tree = loader.Load(profileString);

  //printf("player: %s, %s (age %i)\n", lastName.c_str(), firstName.c_str(), age);
  map_XMLTree::const_iterator iter = tree.children.begin();
  while (iter != tree.children.end()) {
    float profileStat = atof((*iter).second.value.c_str()); // profile value

    float value = CalculateStat(baseStat, profileStat, age, e_DevelopmentCurveType_Normal);
    //printf("base: %f; profile: %f; result: %f\n", baseStat, profileStat, value);

    stats.Set((*iter).first.c_str(), value);
    iter++;
  }

}

PlayerData::PlayerData() {
  // officials, for example, use this constructor
  skinColor = int(round(random(1, 4)));
  hairStyle = "short01";
  hairColor = "darkblonde";
  height = 1.8f;
  bootStyle = "classic";
  faceTexture = "";

  stats.Set("physical_balance", 0.6);
  stats.Set("physical_reaction", 0.6);
  stats.Set("physical_acceleration", 0.6);
  stats.Set("physical_velocity", 0.6);
  stats.Set("physical_stamina", 0.6);
  stats.Set("physical_agility", 0.6);
  stats.Set("physical_shotpower", 0.6);
  stats.Set("technical_standingtackle", 0.6);
  stats.Set("technical_slidingtackle", 0.6);
  stats.Set("technical_ballcontrol", 0.6);
  stats.Set("technical_dribble", 0.6);
  stats.Set("technical_shortpass", 0.6);
  stats.Set("technical_highpass", 0.6);
  stats.Set("technical_header", 0.6);
  stats.Set("technical_shot", 0.6);
  stats.Set("technical_volley", 0.6);
  stats.Set("mental_calmness", 0.6);
  stats.Set("mental_workrate", 0.6);
  stats.Set("mental_resilience", 0.6);
  stats.Set("mental_defensivepositioning", 0.6);
  stats.Set("mental_offensivepositioning", 0.6);
  stats.Set("mental_vision", 0.6);
}

PlayerData::PlayerData(const JogadorDaEquipe &j, const EquipeDaCarreira &e, float fator) : databaseID((int)EquipeDaCarreira::Semente(j.codigo)), lastName(j.nome), skinColor(j.pele), hairStyle(j.cabelo), hairColor(j.cor), height(j.altura), bootStyle("classic"), numero(j.numero), codigo(j.codigo) {
  if (j.papel != "-") roles.push_back(GetRoleFromString(j.papel));
  for (int i = 0; i < EquipeDaCarreira::QUANTOS; i++) stats.Set(EquipeDaCarreira::Conversao(i)[0], EquipeDaCarreira::Limita(e.Valor(j, i) * fator));
}

void PlayerData::Escala(float k) {
  const map_Properties *p = stats.GetProperties();
  std::vector<std::string> n; for (map_Properties::const_iterator i = p->begin(); i != p->end(); i++) n.push_back(i->first);
  for (size_t i = 0; i < n.size(); i++) stats.Set(n[i].c_str(), clamp(stats.GetReal(n[i].c_str(), 0.6f) * k, 0.05f, 1.0f));
}

void PlayerData::Atleta(const std::string &nome, float altura, int pele, const std::string &cabelo, const std::string &corCabelo) {
  firstName = ""; lastName = nome; height = altura; skinColor = pele < 1 ? 1 : pele > 4 ? 4 : pele; hairStyle = cabelo; hairColor = corCabelo;
}

PlayerData::~PlayerData() {
}

const std::vector<e_PlayerRole> &PlayerData::GetRoles() const {
  return roles;
}

float PlayerData::GetStat(const char *name) {
  bool exists = stats.Exists(name);
  if (!exists) printf("Stat named '%s' does not exist!\n", name);
  assert(exists);
  return stats.GetReal(name, 1.0f);
}
