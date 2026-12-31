package org.libsdl.app.ui;

import android.view.InputDevice;
import android.view.InputEvent;
import android.view.KeyEvent;
import android.view.MotionEvent;

/** Controle de PS4, Xbox e parecidos: traduz os botoes do Android para os do jogo. */
public final class Controle {
    /** Numeracao do motor. No PS4: X, bolinha, quadrado, triangulo, L1, R1, share, options. */
    public static final int A = 0, B = 1, X = 2, Y = 3, L1 = 4, R1 = 5, SELECT = 6, START = 7;

    public interface Alvo {
        void padBotao(int botao, boolean apertou);
        void padEixos(float ex, float ey, float dx, float dy);
    }

    private static boolean cima, baixo, esq, dir, gatilho;
    private static float lx, ly, rx, ry;

    private Controle() {}

    public static boolean veioDoControle(InputEvent e) {
        if (deControle(e.getSource())) return true;
        if (!(e instanceof KeyEvent)) return false; // o painel de toque do PS4 chega como mouse e nao e analogico
        // Ha controles que mandam os botoes como teclado: vale o codigo do botao ou o aparelho de onde ele veio
        int k = ((KeyEvent) e).getKeyCode();
        return KeyEvent.isGamepadButton(k) || (deJogo(e.getDevice()) && (traduz(k) >= 0 || (k >= KeyEvent.KEYCODE_DPAD_UP && k <= KeyEvent.KEYCODE_DPAD_RIGHT)));
    }

    private static boolean deControle(int s) {
        return (s & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD || (s & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
    }

    private static boolean deJogo(InputDevice d) { return d != null && !d.isVirtual() && deControle(d.getSources()); }

    /** Nome do controle que o Android esta vendo agora, ou vazio. */
    public static String nome() {
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice d = InputDevice.getDevice(id);
            if (deJogo(d) && d.getMotionRange(MotionEvent.AXIS_X, InputDevice.SOURCE_JOYSTICK) != null) return d.getName();
        }
        return "";
    }

    private static int traduz(int k) {
        switch (k) {
            case KeyEvent.KEYCODE_BUTTON_A: case KeyEvent.KEYCODE_DPAD_CENTER: case KeyEvent.KEYCODE_BUTTON_2: return A;
            case KeyEvent.KEYCODE_BUTTON_B: case KeyEvent.KEYCODE_BACK: case KeyEvent.KEYCODE_BUTTON_3: return B;
            case KeyEvent.KEYCODE_BUTTON_X: case KeyEvent.KEYCODE_BUTTON_1: return X;
            case KeyEvent.KEYCODE_BUTTON_Y: case KeyEvent.KEYCODE_BUTTON_4: return Y;
            case KeyEvent.KEYCODE_BUTTON_L1: case KeyEvent.KEYCODE_BUTTON_L2: case KeyEvent.KEYCODE_BUTTON_5: case KeyEvent.KEYCODE_BUTTON_7: return L1;
            case KeyEvent.KEYCODE_BUTTON_R1: case KeyEvent.KEYCODE_BUTTON_R2: case KeyEvent.KEYCODE_BUTTON_6: case KeyEvent.KEYCODE_BUTTON_8: return R1;
            case KeyEvent.KEYCODE_BUTTON_SELECT: case KeyEvent.KEYCODE_BUTTON_9: return SELECT;
            case KeyEvent.KEYCODE_BUTTON_START: case KeyEvent.KEYCODE_MENU: case KeyEvent.KEYCODE_BUTTON_10: return START;
            default: return -1;
        }
    }

    public static boolean tecla(KeyEvent e, Alvo alvo) {
        boolean desce = e.getAction() == KeyEvent.ACTION_DOWN;
        switch (e.getKeyCode()) {
            case KeyEvent.KEYCODE_DPAD_UP: cima = desce; manda(alvo); return true;
            case KeyEvent.KEYCODE_DPAD_DOWN: baixo = desce; manda(alvo); return true;
            case KeyEvent.KEYCODE_DPAD_LEFT: esq = desce; manda(alvo); return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT: dir = desce; manda(alvo); return true;
        }
        int b = traduz(e.getKeyCode());
        if (b < 0) return false;
        if (e.getRepeatCount() == 0) alvo.padBotao(b, desce);
        return true;
    }

    public static boolean movimento(MotionEvent e, Alvo alvo) {
        if (e.getActionMasked() != MotionEvent.ACTION_MOVE) return false;
        float hx = e.getAxisValue(MotionEvent.AXIS_HAT_X), hy = e.getAxisValue(MotionEvent.AXIS_HAT_Y);
        esq = hx < -0.5f; dir = hx > 0.5f; cima = hy < -0.5f; baixo = hy > 0.5f;
        lx = e.getAxisValue(MotionEvent.AXIS_X); ly = e.getAxisValue(MotionEvent.AXIS_Y);
        rx = e.getAxisValue(MotionEvent.AXIS_Z); ry = e.getAxisValue(MotionEvent.AXIS_RZ);
        float g = Math.max(e.getAxisValue(MotionEvent.AXIS_RTRIGGER), e.getAxisValue(MotionEvent.AXIS_GAS));
        boolean aperta = g > (gatilho ? 0.3f : 0.5f);
        if (aperta != gatilho) { gatilho = aperta; alvo.padBotao(R1, aperta); }
        manda(alvo);
        return true;
    }

    private static void manda(Alvo alvo) {
        float x = esq ? -1 : dir ? 1 : 0, y = cima ? -1 : baixo ? 1 : 0;
        if (x != 0 && y != 0) { x *= 0.7071f; y *= 0.7071f; }
        float[] l = folga(lx, ly, 0.16f), r = folga(rx, ry, 0.14f);
        if (x == 0 && y == 0) { x = l[0]; y = l[1]; }
        alvo.padEixos(x, y, r[0], r[1]);
    }

    /** Zona morta redonda, para o analogico gasto nao andar sozinho. */
    private static float[] folga(float x, float y, float z) {
        float m = (float) Math.hypot(x, y);
        if (m < z) return new float[] { 0, 0 };
        float k = Math.min(1f, (m - z) / (0.95f - z)) / m;
        return new float[] { x * k, y * k };
    }
}
