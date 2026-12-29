# Corpo dos atletas

Fonte dos modelos: Microsoft Rocketbox (licença MIT). O motor só lê o que está em `media/atleta` e `carreira/corpo`.

- `malhas.mjs`: gera `media/atleta/atleta.bin` (corpo de uniforme e 10 cabeças em 3 níveis, 3 ossos por vértice, tangentes, folha das costas para nome e número) e o par `carreira/corpo/atleta.bin` + `js/atleta.js`, com o mesmo corpo para a cidade.
- `texturas.py`: folha do uniforme em tom neutro, molde das peças, relevo do tecido, letras e cabeças. O alfa diz o que é cada ponto: 1 roupa, 0,8 pele, 0,6 cabelo. As cores entram no jogo como parâmetro.
- `roupas.mjs`: corpos das roupas extras do guarda-roupa.
- `media/atleta/uniformes.txt`: cores e padrão de cada clube. Clube novo só precisa de uma linha.

No motor: `game/onthepitch/player/humanoid/atleta.cpp`. `VDC_CORPO=classico` (Ajustes > Imagem > Corpo dos jogadores) volta ao corpo antigo.
