package org.libsdl.app.ui;

import android.content.Context;
import android.content.SharedPreferences;

/**
 * Qualidade grafica: quantas linhas o jogo desenha e se calcula a sombra de contato.
 * Em "Automatica" a escolha entre Leve, Media e Alta sai do que foi medido neste aparelho nas partidas e treinos, nunca do nome dele.
 * Escolha feita a mao fica como esta.
 */
public final class Qualidade {
    private static final String[] NOMES = { "LEVE", "MÉDIA", "ALTA" };
    private static final int[] LINHAS = { 540, 720, 0 }; // 0 = resolucao da tela
    /** O campo roda em outro processo: recebe o nivel pronto de quem o abriu. */
    public static int recebido = -1;

    private Qualidade() {}

    private static SharedPreferences p(Context c) { return c.getSharedPreferences("blurz_settings", Context.MODE_PRIVATE); }
    static boolean automatica(Context c) { return p(c).getBoolean("qualidade_auto", !p(c).contains("qualidade")); }
    public static int nivel(Context c) {
        int n = recebido >= 0 ? recebido : automatica(c) ? p(c).getInt("qualidade_medida", 1) : p(c).getInt("qualidade", 1);
        return Math.max(0, Math.min(NOMES.length - 1, n));
    }
    /** n menor que zero: automatica. */
    static void poe(Context c, int n) {
        SharedPreferences.Editor e = p(c).edit().putBoolean("qualidade_auto", n < 0);
        if (n >= 0) e.putInt("qualidade", n);
        e.commit();
    }
    public static boolean cidadeAntiga(Context c) { return p(c).getBoolean("cidade_antiga", false); }
    static void poeCidadeAntiga(Context c, boolean v) { p(c).edit().putBoolean("cidade_antiga", v).commit(); }
    static String nome(Context c) { return NOMES[nivel(c)]; }
    public static int linhas(Context c) { return LINHAS[nivel(c)]; }
    public static boolean leve(Context c) { return nivel(c) < 2; }

    /**
     * Fim de uma partida ou treino. m vem do motor: fps medio|fps dos piores quadros|quedas|imagem em %|economia 0 a 3|quadros|largura|altura|ms para abrir|placa de video|memoria em MB.
     * Guarda as ultimas medidas e, em Automatica, decide a qualidade da proxima vez. Um degrau por vez, e o que ja nao serviu so e tentado de novo depois de oito jogos.
     */
    static void mede(Context c, String m, String modo) {
        String[] q = m == null ? new String[0] : m.split("\\|");
        if (q.length < 11) return;
        try {
            float fps = Float.parseFloat(q[0]), pior = Float.parseFloat(q[1]);
            int imagem = Integer.parseInt(q[3]), economia = Integer.parseInt(q[4]), quadros = Integer.parseInt(q[5]), n = nivel(c);
            if (quadros < 600) return; // menos de uns vinte segundos nao diz nada
            String linha = new java.text.SimpleDateFormat("dd/MM HH:mm", java.util.Locale.ROOT).format(new java.util.Date()) + " " + modo + ", " + NOMES[n] + (automatica(c) ? " (auto)" : "") + ": " + q[0] + " fps, piores " + q[1]
                + ", " + q[2] + " quedas em " + q[5] + " quadros, " + q[6] + "x" + q[7] + " a " + q[3] + "%, economia " + q[4] + ", memoria " + q[10] + " MB, abriu em " + q[8] + " ms, " + q[9];
            String[] l = (linha + "\n" + p(c).getString("medidas", "")).split("\n");
            StringBuilder s = new StringBuilder();
            for (int i = 0; i < Math.min(12, l.length); i++) s.append(l[i]).append('\n');
            SharedPreferences.Editor e = p(c).edit().putString("medidas", s.toString());
            if (automatica(c)) {
                int novo = n, espera = Math.max(0, p(c).getInt("qualidade_espera", 0) - 1), boas = p(c).getInt("qualidade_boas", 0);
                boolean ruim = n == 2 ? fps < 34 : n == 1 && (fps < 29 || fps < 33 && imagem <= 80 && economia >= 2), sobra = fps > 56 && pior > 40 && imagem >= 99 && economia == 0;
                if (ruim) { novo = n - 1; boas = 0; espera = 8; } // um degrau abaixo ja na proxima
                else if (sobra) { if (++boas >= 2 && espera == 0 && n < 2) { novo = n + 1; boas = 0; } } else boas = 0;
                e.putInt("qualidade_medida", novo).putInt("qualidade_espera", espera).putInt("qualidade_boas", boas);
            }
            e.commit();
        } catch (NumberFormatException ignored) {}
    }

    /** O que copiar para comparar aparelhos. */
    static String medidas(Context c) {
        android.app.ActivityManager.MemoryInfo i = new android.app.ActivityManager.MemoryInfo();
        ((android.app.ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE)).getMemoryInfo(i);
        android.util.DisplayMetrics d = c.getResources().getDisplayMetrics();
        android.view.Display t = ((android.view.WindowManager) c.getSystemService(Context.WINDOW_SERVICE)).getDefaultDisplay();
        String s = p(c).getString("medidas", "");
        return "Vida de Craque, " + Relatorio.VERSAO + "\n" + android.os.Build.MANUFACTURER + " " + android.os.Build.MODEL + ", Android " + android.os.Build.VERSION.RELEASE + ", " + android.os.Build.HARDWARE + ", " + Runtime.getRuntime().availableProcessors() + " nucleos, "
            + i.totalMem / 1048576 + " MB, tela " + d.widthPixels + "x" + d.heightPixels + " a " + Math.round(t.getRefreshRate()) + " Hz\n" + (s.isEmpty() ? "Nenhuma partida medida ainda." : s);
    }
}
