#!/bin/bash
# Abre o jogo num Android virtual (GitHub Actions), passa pelo menu, por um treino e por uma partida,
# e guarda fotos e registro em saida/.
export PATH="$ANDROID_HOME/emulator:$ANDROID_HOME/platform-tools:$PATH"
P=br.com.vidadecraque.campo; mkdir -p saida
export ANDROID_AVD_HOME="$HOME/.android/avd"; mkdir -p "$ANDROID_AVD_HOME"
adb() { timeout 60 "$ANDROID_HOME/platform-tools/adb" "$@"; }
echo no | "$ANDROID_HOME/cmdline-tools/latest/bin/avdmanager" create avd -n t -k "system-images;android-34;google_apis;x86_64" -d pixel_5 --force
emulator -avd t -no-window -no-audio -no-boot-anim -no-snapshot -gpu swiftshader_indirect -memory 4096 -cores 4 > saida/emulador.log 2>&1 &
for i in $(seq 80); do [ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ] && break; sleep 3; done
[ "$i" = 80 ] && { echo "emulador nao ligou"; tail -30 saida/emulador.log; exit 1; }
echo "ligou em $((i*3)) s"
adb shell settings put global window_animation_scale 0; adb shell settings put secure immersive_mode_confirmations confirmed
adb logcat -G 8M; adb install -r platform/android/app/build/outputs/apk/release/app-release.apk || exit 1
foto() { adb exec-out screencap -p > "saida/$1.png"; }
abre() { adb shell am start -n $P/org.libsdl.app.SDLActivity --ez startQuickMatch true --es homeTeamId 1 --es awayTeamId 2 "$@"; }
adb shell am start -n $P/org.libsdl.app.ui.SplashActivity; sleep 12; foto 00_menu
falhas=0
rodada() { # nome, args
  n=$1; shift; adb logcat -c; abre "$@"
  sleep 25; foto "${n}_1"
  set -- $(adb shell wm size | grep -oE "[0-9]+x[0-9]+" | tr x ' '); L=$2; A=$1; [ "$L" -lt "$A" ] && { L=$1; A=$2; }
  toca() { adb shell "input swipe $((L*$1/1000)) $((A*$2/1000)) $((L*$3/1000)) $((A*$4/1000)) $5"; }
  case $n in
    cidade) sleep 12; foto cidade_2; sleep 14; foto cidade_3; toca 800 400 600 400 500; sleep 1; foto cidade_4_giro ;;
    porta) foto porta_1_fora; pad 96; sleep 6; foto porta_2_dentro; pad 108; sleep 3; foto porta_3_pausa; pad 108; sleep 2 ;;
    conversa) pad 96; sleep 3; foto conversa_2; toca 950 500 950 500 60; sleep 1; pad 97; sleep 8; foto conversa_3 ;;
    bicicleta) sleep 12; foto bicicleta_2; sleep 14; foto bicicleta_3 ;;
    falta|penalti) toca 500 600 640 520 700; sleep 2; foto "${n}_2_mira"
      toca 920 620 920 620 1500 & sleep 1.1; foto "${n}_3_forca"; wait $!; sleep 5; foto "${n}_4_chute"; sleep 15; foto "${n}_5"
      pad 99; sleep 1; foto "${n}_6_controle"; pad --longpress 99 & sleep 0.6; foto "${n}_7_controle_forca"; wait $!; sleep 4; foto "${n}_8_controle_chute"
      pad 108; sleep 8; foto "${n}_9_controle_pausa"; pad 108; sleep 1 ;;
    treino) toca 600 700 510 340 350 & sleep 0.45; foto "${n}_2_risco"; wait $!; sleep 4; foto "${n}_3" ;;
    partida) toca 820 890 820 890 1200; sleep 6; foto "${n}_2_saida"; toca 600 600 480 300 300; sleep 4; foto "${n}_3_risco"
      toca 160 720 240 720 6000; foto "${n}_4"
      # sair pela pausa: nao pode derrubar o app
      toca 945 80 945 80 60; sleep 4; foto "${n}_5_pausa"
      toca 741 466 741 466 60; sleep 2; toca 716 800 716 800 60; sleep 2; foto "${n}_6_desistir"
      toca 609 614 609 614 60; sleep 10; foto "${n}_7_menu" ;;
  esac
  adb logcat -d > "saida/$n.txt"
  if [ $n = partida ]; then
    if adb logcat -d | grep -E "Fatal signal|FATAL EXCEPTION" | grep -q SDL; then echo "saida da partida: DERRUBOU"; falhas=1; else echo "saida da partida: sem erro"; fi
  elif grep -qE "Done creating match|Cidade pronta" "saida/$n.txt" && adb shell pidof $P:jogo > /dev/null; then echo "$n: carregou e segue rodando"; else echo "$n: FALHOU"; falhas=1; adb shell "su 0 debuggerd -b \$(pidof $P:jogo)" > "saida/${n}_pilha.txt" 2>&1; fi
  grep -oE "FPS: [0-9.]+" "saida/$n.txt" | tail -1
  echo "--- registro $n"; grep -E "Match::Match|GameplayFootball.*(ERROR|FATAL|Warning)|LIBGL|FATAL|SIG|backtrace|AndroidRuntime" "saida/$n.txt" | grep -v PlayerBase | cut -c1-230 | tail -60
  [ -f "saida/${n}_pilha.txt" ] && head -80 "saida/${n}_pilha.txt"
  adb shell am force-stop $P; sleep 3
}
# menu pelo controle: desce duas vezes e abre a cidade
pad() { adb shell input gamepad keyevent "$@"; }
adb logcat -c; pad 20; sleep 1; pad 20; sleep 1; pad 20; sleep 1; foto 01_menu_controle
rodada cidade --ez cidade true --es robo 1
rodada porta --ez cidade true --es onde -28,32.6,90
rodada conversa --ez cidade true --es onde 461.1,-399.2,90
rodada bicicleta --ez cidade true --es robo 2
rodada treino --ez isTrainingMode true --es trainingType 1
rodada falta --ez isTrainingMode true --es trainingType 2
rodada penalti --ez isTrainingMode true --es trainingType 4
rodada partida --es matchDifficulty 0.5 --es matchDuration 0
adb logcat -d -b crash > saida/quedas.txt
exit $falhas
