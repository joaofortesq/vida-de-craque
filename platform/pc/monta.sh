#!/usr/bin/env bash
# Monta a versao de Windows num Linux: baixa as bibliotecas prontas, compila o motor com MinGW e junta tudo numa pasta e num zip.
# bash platform/pc/monta.sh <pasta de trabalho>      precisa de g++-mingw-w64-x86-64-posix, cmake, curl, unzip e zip
set -euo pipefail
R=$(cd "$(dirname "$0")/../.." && pwd); T=$(mkdir -p "$1" && cd "$1" && pwd); D=$T/deps; B=$T/motor; S="$T/Vida de Craque"; ELECTRON=33.4.11
pega() { [ -s "$T/$2" ] || curl -fsSL --retry 5 -o "$T/$2" "$1"; }
if [ ! -d "$D/bin" ]; then
  mkdir -p "$D/bin" "$D/lib" "$D/include" "$T/x"
  pega https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-devel-2.30.9-mingw.tar.gz sdl.tgz
  pega https://github.com/libsdl-org/SDL_image/releases/download/release-2.8.2/SDL2_image-devel-2.8.2-mingw.tar.gz img.tgz
  pega https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-devel-2.22.0-mingw.tar.gz ttf.tgz
  pega https://github.com/kcat/openal-soft/releases/download/1.23.1/openal-soft-1.23.1-bin.zip oal.zip || pega https://openal-soft.org/openal-binaries/openal-soft-1.23.1-bin.zip oal.zip
  for f in sdl img ttf; do tar xzf "$T/$f.tgz" -C "$T/x"; done; unzip -qo "$T/oal.zip" -d "$T/x"
  for p in "$T"/x/SDL2*/x86_64-w64-mingw32; do cp -r "$p/include/." "$D/include/"; cp "$p"/lib/*.a "$D/lib/"; cp "$p"/bin/*.dll "$D/bin/"; done
  O=$T/x/openal-soft-1.23.1-bin; cp -r "$O/include/." "$D/include/"; cp "$O/libs/Win64/libOpenAL32.dll.a" "$D/lib/"; cp "$O/bin/Win64/soft_oal.dll" "$D/bin/OpenAL32.dll"
fi
cmake -S "$R" -B "$B" -DCMAKE_TOOLCHAIN_FILE="$R/platform/pc/mingw.cmake" -DDEPS_PC="$D" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 > /dev/null; cmake --build "$B" -j"$(nproc)"
pega https://github.com/electron/electron/releases/download/v$ELECTRON/electron-v$ELECTRON-win32-x64.zip electron.zip
rm -rf "$S"; mkdir -p "$S"; unzip -qo "$T/electron.zip" -d "$S"; mv "$S/electron.exe" "$S/Vida de Craque.exe"; mv "$S/LICENSE" "$S/LICENSE.electron.txt"; rm -f "$S/resources/default_app.asar"
# icone e nome do programa no Windows
mkdir -p "$T/icone"; (cd "$T/icone"; [ -d node_modules/resedit ] || npm install --silent --no-audit --no-fund --prefix . resedit@2.0.3 >/dev/null); cp "$R/platform/pc/icone.mjs" "$T/icone/"; node "$T/icone/icone.mjs" "$S/Vida de Craque.exe" "$R/platform/pc/app/icone.ico"
find "$S/locales" -type f ! -name pt-BR.pak ! -name en-US.pak -delete
cp -r "$R/platform/pc/app" "$S/resources/app"; cp -r "$R/platform/android/app/src/main/assets" "$S/jogo"; cp "$D"/bin/*.dll "$S/jogo/"; cp "$B/gameplayfootball.exe" "$S/jogo/motor.exe"; cp "$B/gameplayfootball.exe" "$T/motor-simbolos.exe"; x86_64-w64-mingw32-strip "$S/jogo/motor.exe"
cp "$R/LICENSE" "$S/LICENSE.txt"; cp "$R/THIRD_PARTY_NOTICES.md" "$S/"; cp "$R/platform/pc/LEIA-ME.md" "$S/LEIA-ME.txt"
rm -f "$T/vida-de-craque-pc.zip"; (cd "$T" && zip -qr vida-de-craque-pc.zip "Vida de Craque"); ls -la "$T/vida-de-craque-pc.zip"
