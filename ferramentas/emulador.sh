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
abre() { adb shell am start -n $P/org.libsdl.app.SDLActivity --ez startQuickMatch true --ez cidade true "$@"; }
adb shell am start -n $P/org.libsdl.app.ui.SplashActivity; sleep 60; foto 00_titulo
# O Google Play Services reinicia sozinho nos primeiros minutos e o Android derruba junto quem o usa: espera passar
sleep 150
falhas=0
so=$(cat ferramentas/rodadas.txt 2>/dev/null)  # vazio: todas
rodada() { # nome, args
  [ -n "$so" ] && ! echo " $so " | grep -q " $1 " && return
  n=$1; shift; adb logcat -c; adb shell am force-stop $P; abre --es teste64 "$(base64 -w0 ferramentas/roteiros/$n.js)" "$@"
  set -- $(adb shell wm size | grep -oE "[0-9]+x[0-9]+" | tr x ' '); L=$2; A=$1; [ "$L" -lt "$A" ] && { L=$1; A=$2; }
  toca() { adb shell "input swipe $((L*$1/1000)) $((A*$2/1000)) $((L*$3/1000)) $((A*$4/1000)) $5"; }
  case $n in
    criador) sleep 45; foto criador_1; sleep 8; foto criador_2; sleep 8; foto criador_3; sleep 10; foto criador_4; sleep 10; foto criador_5 ;;
    vida) sleep 50; foto vida_1; sleep 12; foto vida_2; sleep 12; foto vida_3; sleep 12; foto vida_4; sleep 12; foto vida_5; toca 160 720 160 560 3000; foto vida_6_anda; sleep 12; foto vida_7; sleep 12; foto vida_8 ;;
    tarefa) sleep 62; for i in 1 2 3 4 5 6; do foto tarefa_$i; sleep 11; done ;;
    preso) sleep 62; for i in 1 2 3 4; do foto preso_$i; sleep 5; done; for i in 1 2 3 4 5 6 7 8; do toca 160 720 160 560 2500; foto preso_anda_$i; sleep 3; done ;;
    roupas) sleep 58; for i in 1 2 3 4 5 6 7 8; do foto roupas_$i; sleep 8; done ;;
    bike) sleep 62; for i in 1 2 3 4 5; do foto bike_$i; sleep 9; done ;;
    fliper) sleep 30; for i in $(seq 24); do foto fliper_$i; sleep 3; done ;;
    bola) sleep 34; for i in $(seq 26); do foto bola_$i; sleep 5; done ;;
    corrida) sleep 72; for i in 1 2 3 4 5 6; do foto corrida_$i; sleep 8; done; sleep 40; foto corrida_volta ;;
    exercicio) sleep 75; foto exercicio_1; sleep 15; foto exercicio_2; sleep 60; foto exercicio_3; sleep 40; foto exercicio_4_volta ;;
    cruzar) sleep 72; for i in 1 2 3; do foto cruzar_${i}a; toca 840 673 840 673 250; sleep 1; foto cruzar_${i}b; sleep 3; foto cruzar_${i}c; done; sleep 40; foto cruzar_fim ;;
    voltas) sleep 60; for i in $(seq 45); do sleep 8; toca 500 885 500 885 60; if adb logcat -d | grep -q 'ANR in br.com' && [ ! -f saida/anr_jogo.txt ]; then foto voltas_travou; for q in jogo campo; do adb shell "su 0 debuggerd -b \$(pidof $P:$q)" > saida/anr_$q.txt 2>&1; done; toca 500 630 500 630 60; fi; adb logcat -d | grep -q 'fim das voltas' && break; done; foto voltas_fim; adb shell input keyevent 3; sleep 6; adb shell monkey -p $P -c android.intent.category.LAUNCHER 1; sleep 12; foto voltas_minimizou ;;
    universo) sleep 38; foto universo_1; sleep 9; foto universo_2; sleep 70; foto universo_3; sleep 40; foto universo_4; sleep 60; foto universo_5; for i in 1 2 3 4 5 6; do toca 500 885 500 885 60; sleep 15; done; foto universo_6 ;;
    clube) for i in $(seq 50); do sleep 12; [ $((i % 3)) = 0 ] && foto clube_$i; [ $i -gt 14 ] && toca 500 885 500 885 60; adb logcat -d | grep -q 'ROTEIRO clube fim' && break; done; sleep 4; foto clube_fim ;;
    liga) for i in $(seq 85); do sleep 12; [ $((i % 3)) = 0 ] && foto liga_$i; adb shell dumpsys window | grep -q 'Application Not Responding' && { toca 500 630 500 630 60; sleep 3; }; [ $i -gt 8 ] && toca 500 885 500 885 60; adb logcat -d | grep -q 'ROTEIRO liga fim' && break; done; sleep 4; foto liga_fim ;;
    historia) sleep 25; for i in $(seq 52); do foto historia_$i; sleep 10; [ $i -gt 24 ] && toca 500 885 500 885 60; adb logcat -d | grep -q 'ROTEIRO historia fim' && break; done ;;
    controle) sleep 45; foto controle_1; pad 96; sleep 3; foto controle_2; tecl 96; sleep 100; foto controle_3; pad 99; sleep 2; tecl 99; sleep 2; tecl 97; sleep 2; pad 103; sleep 2; pad 102; sleep 1; pad 102; pad 102; sleep 2; pad 108; sleep 4; foto controle_4_pausa; tecl 97; sleep 3; foto controle_5; adb logcat -d | grep JNI_BTN | cut -c1-160 | tail -20 ;;
    nacional) sleep 50; for i in $(seq 14); do foto nacional_$i; sleep 8; done ;;
    peneira) for i in $(seq 40); do sleep 25; adb shell dumpsys window | grep -q 'Application Not Responding' && { toca 500 630 500 630 60; sleep 3; }; [ $i -gt 12 ] && toca 500 885 500 885 60; [ $((i % 4)) = 0 ] && foto peneira_$i; adb logcat -d | grep -q 'ROTEIRO peneira fase' && break; done; sleep 6; foto peneira_fim ;;
    fim) sleep 170; foto fim_1; sleep 90; foto fim_2; sleep 70; foto fim_3; toca 500 885 500 885 60; sleep 20; foto fim_4 ;;
    bairro|municipal|grande|chuva) sleep 95; for i in 1 2 3; do foto ${n}_$i; toca 160 720 160 560 3500; done; foto ${n}_4 ;;
    falta) sleep 80; for i in 1 2 3 4 5 6; do foto falta_${i}_mira; toca 915 605 915 605 900; sleep 5; foto falta_${i}_bola; sleep 9; done ;;
    partida) sleep 85; foto partida_1; toca 820 890 820 890 1200; sleep 10; foto partida_2; toca 160 720 240 720 6000; foto partida_3; pad 108; sleep 4; foto partida_4_pausa; toca 741 440 741 440 60; sleep 4; foto partida_5; toca 716 801 716 801 60; sleep 3; toca 610 615 610 615 60; sleep 15; foto partida_6_volta ;;
  esac
  adb logcat -d > "saida/$n.txt"
  if grep -E "Fatal signal|FATAL EXCEPTION" "saida/$n.txt" | grep -q .; then echo "$n: DERRUBOU"; falhas=1
  elif grep -q "Cidade pronta" "saida/$n.txt" && adb shell pidof $P:jogo > /dev/null; then echo "$n: carregou e segue rodando"; else echo "$n: FALHOU"; falhas=1; adb shell "su 0 debuggerd -b \$(pidof $P:jogo)" > "saida/${n}_pilha.txt" 2>&1; fi
  grep -E "ROTEIRO" "saida/$n.txt" | cut -c1-420 | tail -20
  grep -E "CARREIRA|CENARIO|Cenario|CONSOLE" "saida/$n.txt" | grep -v ROTEIRO | cut -c1-260 | tail -14
  echo "--- vida do processo $n"; grep -E "ActivityManager|ActivityTaskManager|lowmemorykiller|PackageManager|WebViewUpdate|WebViewFactory" "saida/$n.txt" | grep -E "$P|lowmemory|com.google.android.webview|ANR|died" | grep -vE "Start proc .*(gms|vending)" | cut -c1-260 | tail -25
  grep -oE "FPS: [0-9.]+" "saida/$n.txt" | tail -1
  echo "--- registro $n"; grep -E "Match::Match|GameplayFootball.*(ERROR|FATAL|Warning)|LIBGL|FATAL|SIG|backtrace|AndroidRuntime" "saida/$n.txt" | grep -v PlayerBase | cut -c1-230 | tail -60
  [ -f "saida/${n}_pilha.txt" ] && head -80 "saida/${n}_pilha.txt"
  adb shell am force-stop $P; sleep 3
}
pad() { adb shell input gamepad keyevent "$@"; }
tecl() { adb shell input keyboard keyevent "$@"; } # botao de controle que chega marcado como teclado
rodada controle
rodada historia
rodada criador
rodada vida
rodada tarefa
rodada bike
rodada roupas
rodada preso
rodada exercicio --es robo 1
rodada fliper
rodada corrida --es robo 1
rodada cruzar
rodada falta
rodada bairro
rodada municipal
rodada grande
rodada chuva
rodada partida
rodada fim --es robo 1
rodada universo --es robo 1
rodada peneira --es robo 1
rodada nacional --es robo 1
rodada clube --es robo 1
rodada liga --es robo 1
rodada voltas --es robo 1
rodada bola
adb get-state > /dev/null 2>&1 || { echo 'o Android virtual caiu:'; sudo dmesg | tail -15; tail -5 saida/emulador.log; free -m; }
exit $falhas
