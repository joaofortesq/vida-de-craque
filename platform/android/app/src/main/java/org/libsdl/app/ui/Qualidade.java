package org.libsdl.app.ui;

import android.content.Context;

/** Qualidade grafica: quantas linhas o jogo desenha e se calcula a sombra de contato. */
public final class Qualidade {
    private static final String[] NOMES = { "LEVE", "MÉDIA", "ALTA" };
    private static final int[] LINHAS = { 540, 720, 0 }; // 0 = resolucao da tela

    private Qualidade() {}

    static int nivel(Context c) {
        int n = c.getSharedPreferences("blurz_settings", Context.MODE_PRIVATE).getInt("qualidade", 1);
        return Math.max(0, Math.min(NOMES.length - 1, n));
    }
    static void trocar(Context c) {
        c.getSharedPreferences("blurz_settings", Context.MODE_PRIVATE).edit().putInt("qualidade", (nivel(c) + 1) % NOMES.length).commit();
    }
    static String nome(Context c) { return NOMES[nivel(c)]; }
    public static int linhas(Context c) { return LINHAS[nivel(c)]; }
    public static boolean leve(Context c) { return nivel(c) < 2; }
}
