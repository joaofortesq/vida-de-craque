// written by bastiaan konings schuiling 2008 - 2015
// this work is public domain. the code is undocumented, scruffy, untested, and should generally not be used for anything important.
// i do not offer support, so don't ask. to be used for inspiration :)

#ifndef _HPP_PLAYERDATA
#define _HPP_PLAYERDATA

#include "defines.hpp"

#include "../gamedefines.hpp"
#include "utils.hpp"

#include "base/properties.hpp"

struct JogadorDaEquipe; struct EquipeDaCarreira;

class PlayerData {

  public:
    PlayerData(int playerDatabaseID);
    PlayerData();
    PlayerData(const JogadorDaEquipe &j, const EquipeDaCarreira &e, float fator);  // jogador que a carreira mandou, sem banco
    virtual ~PlayerData();

    std::string GetFirstName() const { return firstName; }
    std::string GetLastName() const { return lastName; }
    void Batiza(const std::string &nome) { firstName = ""; lastName = nome; }
    int GetDatabaseID() const { return databaseID; }
    const std::vector<e_PlayerRole> &GetRoles() const;

    float GetStat(const char *name);

    int GetSkinColor() { return skinColor; }
    std::string GetHairStyle() { return hairStyle; }
    std::string GetHairColor() { return hairColor; }
    float GetHeight() { return height; }
    std::string GetBootStyle() { return bootStyle; }
    std::string GetFaceTexture() { return faceTexture; }
    // corpo novo: numero nas costas, e no seu atleta o pacote de aparencia feito pela carreira
    std::string GetCodigo() const { return codigo; }  // identificador no universo; vazio: veio do banco
    int GetNumero() const { return numero; }
    void SetNumero(int n) { numero = n; }
    std::string GetUniforme() const { return uniforme; }  // vazio = o do time
    void SetUniforme(const std::string &u) { uniforme = u; }
    std::string GetPacote() const { return pacote; }
    Vector3 GetCorDePele() const { return corDePele; }
    void SetAparencia(const std::string &arquivo, const Vector3 &pele) { pacote = arquivo; corDePele = pele; }

    void SetStat(const char *name, float value) { stats.Set(name, value); }
    void Escala(float k);           // carreira: leva o jogador ao nivel do jogo da vez
    void Atleta(const std::string &nome, float altura, int pele, const std::string &cabelo, const std::string &corCabelo);

    void SetBootStyle(const std::string &style) { bootStyle = style; }
    void SetFaceTexture(const std::string &face) { faceTexture = face; }

  protected:
    int databaseID;
    std::string firstName;
    std::string lastName;
    std::vector<e_PlayerRole> roles;

    Properties stats;

    int skinColor;
    std::string hairStyle;
    std::string hairColor;
    float height;
    std::string bootStyle;
    std::string faceTexture;
    int numero = 0;
    std::string pacote, uniforme, codigo;
    Vector3 corDePele;

};

#endif
