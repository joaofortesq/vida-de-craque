#!/bin/bash
# Abre o jogo num Android virtual (GitHub Actions), passa pelo menu, por um treino e por uma partida,
# e guarda fotos e registro em saida/.
export PATH="$ANDROID_HOME/emulator:$ANDROID_HOME/platform-tools:$PATH"
P=br.com.vidadecraque.campo; mkdir -p saida
echo no | "$ANDROID_HOME/cmdline-tools/latest/bin/avdmanager" create avd -n t -k "system-images;android-34;google_apis;x86_64" -d pixel_5 --force
emulator -avd t -no-window -no-audio -no-boot-anim -no-snapshot -gpu swiftshader_indirect -memory 4096 -cores 4 > saida/emulador.log 2>&1 &
timeout 300 adb wait-for-device; for i in $(seq 100); do [ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ] && break; sleep 3; done
adb shell settings put global window_animation_scale 0; adb shell settings put secure immersive_mode_confirmations confirmed
adb logcat -G 8M; adb install -r platform/android/app/build/outputs/apk/release/app-release.apk || exit 1
foto() { adb exec-out screencap -p > "saida/$1.png"; }
abre() { adb shell am start -n $P/org.libsdl.app.SDLActivity --ez startQuickMatch true --es homeTeamId 1 --es awayTeamId 2 "$@"; }
adb shell am start -n $P/org.libsdl.app.ui.SplashActivity; sleep 12; foto 00_menu
falhas=0
rodada() { # nome, args
  n=$1; shift; adb logcat -c; abre "$@"
  for t in 05 15 30 50 75 100; do sleep $((10#$t - ${ant:-0})); ant=$((10#$t)); foto "${n}_$t"; done; ant=0
  adb logcat -d > "saida/$n.txt"
  if grep -q "Done creating match" "saida/$n.txt" && adb shell pidof $P:jogo > /dev/null; then echo "$n: carregou e segue rodando"; else echo "$n: FALHOU"; falhas=1; adb shell "su 0 debuggerd -b \$(pidof $P:jogo)" > "saida/${n}_pilha.txt" 2>&1; fi
  grep -oE "FPS: [0-9.]+" "saida/$n.txt" | tail -1
  adb shell am force-stop $P; sleep 3
}
rodada treino --ez isTrainingMode true --es trainingType 1
rodada partida --es matchDifficulty 0.5 --es matchDuration 0
adb logcat -d -b crash > saida/quedas.txt
exit $falhas
