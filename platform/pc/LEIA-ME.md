# Vida de Craque no computador (Windows 10 ou 11, 64 bits)

## Jogar
1. Extraia o zip inteiro numa pasta (Documentos ou Área de Trabalho). Não abra de dentro do zip.
2. Abra `Vida de Craque.exe`. O programa não tem assinatura digital, então o Windows pode mostrar um aviso azul: "Mais informações" e depois "Executar assim mesmo".
3. As carreiras ficam em `%APPDATA%\Vida de Craque\carreiras`, separadas das do celular. Trocar a pasta do jogo não apaga nada.

| Na cidade | |
|---|---|
| WASD ou setas | andar |
| Shift | correr |
| Mouse | girar a câmera (um clique prende o mouse, Esc solta) |
| E ou Enter | interagir |
| B | bicicleta |
| Tab ou C | celular |
| M | mapa |
| F1 | todos os comandos |

| Na partida | Com a bola | Sem a bola |
|---|---|---|
| J | passe | pedir, apertar a marcação |
| K (segure) | chute | carrinho |
| L | enfiada, cruzamento | pedir na frente |
| I | lançamento | |
| Espaço | drible | |
| Shift | correr | correr |
| T | trocar a câmera | |
| Esc | pausa | |

Falta e pênalti: mire com o mouse (ou WASD) e segure o botão do mouse ou K para dar força. Controle de Xbox, PlayStation ou compatível funciona se for ligado antes ou durante o jogo.

Se travar, o arquivo `%APPDATA%\Vida de Craque\registro.txt` mostra o motivo.

## Compilar
`bash platform/pc/monta.sh saida-pc` num Linux com MinGW. O GitHub faz o mesmo em `.github/workflows/pc.yml`.

- `app/`: Electron. Uma janela transparente mostra a carreira (os mesmos arquivos do Android) por cima da janela do motor.
- `game/pc/ponte.cpp`: conversa por texto entre as duas. O motor roda num processo para a cidade e outro para cada partida.
- Bibliotecas: SDL2, SDL2_image, SDL2_ttf (zlib), OpenAL Soft (LGPL, em DLL à parte) e Electron (MIT).
