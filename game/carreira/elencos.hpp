// Vida de Craque: cada clube com o seu elenco. O banco sorteava nome e sobrenome da mesma lista curta, e todo time tinha um Silva e um Nunes. GPL v3.
#pragma once
#include <cstring>
#include <string>

namespace elencos {
// goleiro primeiro; nomes inventados, nenhum aparece em dois clubes
static const int POR_CLUBE = 22;
static const char *NOMES[9][POR_CLUBE] = {
  { "Wanderson", "Renan", "Tiãozinho", "Zé Luís", "Marquinhos", "Nando", "Dudu Serra", "Caíque", "Pingo", "Jeferson", "Tetê", "Dênis", "Claudinho", "Mauricinho", "Birigui", "Leozão", "Juca", "Cadu", "Vaguinho", "Juninho Reis", "Rômulo", "Gaspar" },     // Pinhal Alto
  { "Bernardo", "Valverde", "Aranha", "Lucas Farol", "Thales", "Maré", "Eduardo Porto", "Yan", "Rafinha Sul", "Montanha", "Allan", "Veneno", "Gabriel Costeiro", "Tubarão", "Enzo", "Pierre", "Matias", "Alemão", "Kauan", "Vini Praia", "Salgado", "Romeu" },   // Litoral
  { "Seu Nonato", "Tonhão", "Ferro", "Marretinha", "Jailson", "Operário", "Bigode", "Cícero", "Chicão", "Nildo", "Formiga", "Edmílson Brás", "Pedreira", "Gilmar", "Tijolo", "Adão", "Zuza", "Lindomar", "Carlão", "Biro", "Ednaldo", "Torresmo" },            // Vila Operaria
  { "Murilo Paz", "Escadinha", "Patrick", "Ladeira", "Wesley Alto", "Digão", "Luquinhas", "Morro", "Kevin", "Sabiá", "Fininho", "Maicon", "Djalma", "Jhonatan", "Rato", "Everton Lima", "Piolho", "Talles", "Buiú", "Romário Dias", "Zoinho", "Guga" },         // Bairro Alto
  { "Teodoro", "Geada", "Schneider", "Vacaria", "Fritz", "Lourenço", "Serrano", "Anselmo", "Pinhão", "Rodrigo Campos", "Neblina", "Giovani", "Bento", "Zanella", "Agostinho", "Colono", "Dalmolin", "Ivo", "Cerração", "Matheus Rosso", "Valentim", "Gringo" }, // Uniao da Serra
  { "Maquinista", "Trilho", "Osvaldo", "Vagão", "Amadeu", "Estação", "Hélio Vale", "Damião", "Bitola", "Reginaldo", "Fumaça", "Celso", "Paulo Trem", "Apito", "Ernesto", "Juarez", "Dormente", "Altair", "Moacir", "Expresso", "Waldir", "Pacífico" },          // Ferroviaria
  { "Alan Rios", "Correnteza", "Uélinton", "Cascudo", "Jaú", "Barranco", "Sidnei", "Piaba", "Igor Claro", "Remanso", "Dourado", "Fabrício", "Canoa", "Léo Ponte", "Nascente", "Ulisses", "Pacu", "Ricardinho", "Balsa", "Vítor Hugo", "Lambari", "Ezequiel" }, // Ribeirao Claro
  { "Augusto", "Cavalcanti", "Benício", "Vasconcelos", "Henrique Real", "Lorenzo", "Arthur Lins", "Príncipe", "Monteiro", "Samuel", "Barão", "Otávio Sá", "Conde", "Fernandinho", "Leopoldo", "Miguel Torres", "Nicolas", "Heitor", "Medeiros", "Dom Pepe", "Caetano", "Vicente" }, // Real Capital
  { "Goiaba", "Tuca", "Nenê", "Parafuso", "Binho", "Lelê", "Soneca", "Quico", "Dedé Reserva", "Tampinha", "Cabeça", "Boca", "Beto", "Pipoca", "Guto", "Magrelo", "Nico", "Zóio", "Tico", "Manteiga", "Lipe", "Fubá" } };                                   // reservas do coletivo

inline const char *Nome(int clube, const std::string &time, int i) {
  if (time == "BRASIL") return NOMES[1 + (i * 3) % 7][(i * 5 + 2) % POR_CLUBE]; // selecao: um pouco de cada clube
  int c = time.compare(0, 8, "RESERVAS") == 0 || time == "SEM COLETE" ? 8 : clube >= 1 && clube <= 8 ? clube - 1 : 0;
  return NOMES[c][i % POR_CLUBE];
}
}
