# Da versão de navegador para o motor

Estes roteiros abrem o jogo de navegador (pasta `/home/claude/jogo`, fora deste repositório) num Chromium sem tela e geram `assets/media/cidade`.

1. `node exporta.mjs` tira a geometria, as cores, as placas e as colisões da cidade.
2. `node assa.mjs` desenha cada superfície (asfalto, reboco, telha, pedra portuguesa) como azulejo: cor e relevo.
3. `python3 empacota.py` divide a cidade em blocos de 40 m e grava `cidade.bin` com as texturas.
4. `node pessoas.mjs` e `python3 pessoas.py` gravam o atleta, os moradores e os movimentos em `gente.bin`. Salas, falas, carros e calçadas ficam em `lugares.txt`.
5. `python3 ferramentas/lista_arquivos.py` atualiza a lista de arquivos do aplicativo.

Os caminhos no começo de cada arquivo precisam apontar para as suas pastas.

Outros arquivos desta pasta:

- `salas-novas.js`: cantina, shopping, mercado, rodoviária, agência, sede do clube, vestiário do estádio e os objetos que o atleta carrega.
- `carreira.mjs` e `mapa.mjs`: lugares, salas e gente que a carreira usa (`assets/carreira/js/mapa.js`) e o desenho do mapa.
- `robo-da-carreira.mjs <semente> <dias>`: joga a carreira inteira sozinho e avisa se algo travar.
- `robo-do-universo.mjs`: abre a carreira e confere clubes, divisões, códigos antigos, elencos, estádios e os salvamentos de `salvamentos-teste18.json`. Fora do navegador, `node ferramentas/universo.mjs` confere os dados e compara com o que o motor lê (`--grava` reescreve, `--json` exporta).
- `robo-do-nacional.mjs`: Séries A e B dentro da carreira: dias, férias, salvar, abrir, migrar e telas. As regras e centenas de temporadas são conferidas por `node ferramentas/nacional.mjs [carreiras] [anos]`.
- `robo-do-clube.mjs`: clube atual do atleta: migração dos salvamentos antigos, propostas guardadas, passagens e a temporada inteira por cada um dos oito clubes do motor.
