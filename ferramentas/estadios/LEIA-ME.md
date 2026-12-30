# Cenários de futebol e torcida

Rode na raiz do repositório, nesta ordem. O jogo só lê o que fica em `assets/media/estadios`.

- `placas.py`: placas, faixas, letreiros, cadeiras e alambrado. Só nomes inventados.
- `estadios.py [bairro municipal grande ct]`: monta cada cenário. As casas, árvores e prédios ao longe saem do pacote da cidade (`cidade_pecas.py`). O arquivo guarda também os lugares da arquibancada: posição, lado, claridade, setor e se a pessoa fica em pé.
- `publico.py [pasta com meshoptimizer]`: 16 pessoas em 8 poses fotografadas numa folha (torcedor de longe, 2 triângulos) e 10 malhas de 400 triângulos com as poses de festa e palmas (torcedor de perto).

No motor: `game/onthepitch/cenario.cpp` monta tudo e `media/shaders/torcida.vert` anima, sem conta por pessoa no processador. O cenário e o público vêm da carreira (`cena`, `publico`, `casa`). Em Ajustes > Imagem > Estádio das partidas dá para fixar um ou voltar ao antigo. Se faltar arquivo, volta sozinho ao antigo.
