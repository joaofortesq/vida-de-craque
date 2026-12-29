# Vida de Craque: partida, treino e cidade

Versão de teste, só para Android: partida de 11 contra 11 e quatro treinos (livre, falta, escanteio e pênalti).
Também dá para andar pela cidade (menu CIDADE), com moradores, carros, bicicleta e interiores. Aceita controle de PS4, Xbox e parecidos.
A carreira ainda não está aqui.

## Baixar

O APK mais recente fica em **Releases**, na versão "Teste: partida e treino". Precisa de Android 8 ou mais novo, 64 bits.
Cada envio para a branch `main` gera um APK novo pelo GitHub Actions.

## De onde veio

Este projeto não foi feito do zero. A base é:

- **Gameplay Football**, de Bastiaan Konings Schuiling (domínio público), com partes do Google Research Football (Apache 2.0);
- **Android Native Football**, a versão para Android de blurz17 e colaboradores (GPL v3).

## O que mudou aqui

- A cidade é do Vida de Craque: ruas com peças do KayKit City Builder Bits (CC0), atleta do Microsoft Rocketbox (MIT) com movimentos do Rocketbox e do CMU Mocap.
- Saíram os modelos, uniformes, escudos, bola e placas que lembravam jogadores, clubes e marcas reais.
- Entraram oito clubes fictícios, com elencos, uniformes e escudos próprios, e a Copa Nova Araçá.
- Menus e telas em português.
- Dificuldade e duração agora valem na partida (antes o motor ignorava a escolha).
- Os times entram com o uniforme titular; o visitante troca só quando as cores se confundem.
- Qualidade gráfica (leve, média, alta), medidor de FPS e aviso com detalhes se o jogo fechar sozinho.
- O jogo roda em processo separado do menu.

## Compilar

Android (JDK 17, SDK 34, NDK 27.2.12479018, CMake 3.22.1):

    git clone --recurse-submodules https://github.com/joaofortesq/vida-de-craque
    cd vida-de-craque/platform/android
    ./gradlew assembleRelease

Linux, para testar no computador (clang, SDL2, OpenAL, SQLite):

    cmake -S . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
    cmake --build build -j

Depois de mexer nos arquivos de `assets`, rode `python3 ferramentas/lista_arquivos.py`.

## Licença

GPL v3 (arquivo `LICENSE`). Quem distribuir o jogo precisa oferecer o código. Os demais componentes estão em `THIRD_PARTY_NOTICES.md`.
A chave `teste.keystore` é pública e serve só para testes.
