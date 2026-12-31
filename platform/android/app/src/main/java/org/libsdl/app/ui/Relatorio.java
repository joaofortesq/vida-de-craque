package org.libsdl.app.ui;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.util.List;

/** Se o jogo fechou sozinho, mostra o motivo que o Android registrou e deixa copiar os detalhes. */
final class Relatorio {
    static final String VERSAO = "teste 19";

    private Relatorio() {}

    /** Devolve true quando abriu o aviso; nesse caso, depois segue com o jogo. */
    static boolean conferir(Activity a, Runnable depois) {
        if (Build.VERSION.SDK_INT < 30) return false;
        try {
            ActivityManager am = (ActivityManager) a.getSystemService(Context.ACTIVITY_SERVICE);
            List<ApplicationExitInfo> l = am.getHistoricalProcessExitReasons(null, 0, 6);
            ApplicationExitInfo e = null;
            for (ApplicationExitInfo x : l) if (grave(x.getReason())) { e = x; break; }
            if (e == null) return false;
            SharedPreferences p = a.getSharedPreferences("blurz_settings", Context.MODE_PRIVATE);
            if (p.getLong("ultimo_fechamento", 0) == e.getTimestamp()) return false;
            p.edit().putLong("ultimo_fechamento", e.getTimestamp()).apply();
            String motivo;
            switch (e.getReason()) {
                case ApplicationExitInfo.REASON_CRASH: motivo = "Erro na interface"; break;
                case ApplicationExitInfo.REASON_CRASH_NATIVE: motivo = "Erro no motor do jogo"; break;
                case ApplicationExitInfo.REASON_ANR: motivo = "O jogo parou de responder"; break;
                case ApplicationExitInfo.REASON_LOW_MEMORY: motivo = "Faltou memória no celular"; break;
                case ApplicationExitInfo.REASON_INITIALIZATION_FAILURE: motivo = "O jogo não conseguiu abrir"; break;
                default: return false;
            }
            final String texto = "Vida de Craque, " + VERSAO + "\n" + Build.MANUFACTURER + " " + Build.MODEL + ", Android " + Build.VERSION.RELEASE
                + ", qualidade " + Qualidade.nome(a) + "\n" + motivo + ": " + e.getDescription() + "\n\n" + rastro(e) + "\n\n" + registro();
            new AlertDialog.Builder(a)
                .setTitle("O jogo fechou sozinho")
                .setMessage(motivo + ".\n\nCopie os detalhes e cole na conversa com o Claude para ele achar a causa.")
                .setPositiveButton("Copiar detalhes", (d, w) -> ((ClipboardManager) a.getSystemService(Context.CLIPBOARD_SERVICE))
                    .setPrimaryClip(ClipData.newPlainText("Vida de Craque", texto)))
                .setNegativeButton("Agora não", null)
                .setOnDismissListener(d -> depois.run())
                .show();
            return true;
        } catch (Throwable ignored) { return false; }
    }

    private static boolean grave(int r) {
        return r == ApplicationExitInfo.REASON_CRASH || r == ApplicationExitInfo.REASON_CRASH_NATIVE || r == ApplicationExitInfo.REASON_ANR
            || r == ApplicationExitInfo.REASON_LOW_MEMORY || r == ApplicationExitInfo.REASON_INITIALIZATION_FAILURE;
    }

    /** Trechos legiveis do rastro que o Android guarda. */
    private static String rastro(ApplicationExitInfo e) {
        try (InputStream in = e.getTraceInputStream()) {
            if (in == null) return "(sem rastro)";
            ByteArrayOutputStream o = new ByteArrayOutputStream();
            byte[] b = new byte[8192];
            for (int n; (n = in.read(b)) > 0 && o.size() < 400000; ) o.write(b, 0, n);
            StringBuilder s = new StringBuilder(), t = new StringBuilder();
            for (byte c : o.toByteArray()) {
                if (c >= 32 && c < 127) { t.append((char) c); continue; }
                if (t.length() >= 6 && s.length() < 9000) s.append(t).append('\n');
                t.setLength(0);
            }
            return s.toString();
        } catch (Throwable x) { return "(rastro indisponível: " + x + ")"; }
    }

    static void copiar(Context a, String motivo) {
        String texto = "Vida de Craque, " + VERSAO + "\n" + Build.MANUFACTURER + " " + Build.MODEL + ", Android " + Build.VERSION.RELEASE
            + ", qualidade " + Qualidade.nome(a) + "\n" + motivo + "\n\n" + linhas() + "\n" + registro();
        ((ClipboardManager) a.getSystemService(Context.CLIPBOARD_SERVICE)).setPrimaryClip(ClipData.newPlainText("Vida de Craque", texto));
    }

    /** O que cada thread do jogo esta fazendo: estado e tempo de processador gasto. */
    private static String linhas() {
        StringBuilder s = new StringBuilder();
        java.io.File[] fs = new java.io.File("/proc/self/task").listFiles();
        if (fs != null) for (java.io.File f : fs) {
            try (BufferedReader r = new BufferedReader(new java.io.FileReader(new java.io.File(f, "stat")))) {
                String l = r.readLine();
                String[] c = l.substring(l.lastIndexOf(')') + 2).split(" ");
                s.append(f.getName()).append(' ').append(l.substring(l.indexOf('('), l.lastIndexOf(')') + 1)).append(' ').append(c[0]).append(" cpu=").append(c[11]).append('\n');
            } catch (Throwable ignored) {}
        }
        return s.toString();
    }

    private static String registro() {
        try {
            Process p = new ProcessBuilder("logcat", "-d", "-t", "900", "-v", "time").redirectErrorStream(true).start();
            StringBuilder s = new StringBuilder();
            try (BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()))) {
                for (String l; (l = r.readLine()) != null; ) {
                    if (l.contains("PlayerBase") || l.contains("RandomizeAdboards") || l.contains("MIUIInput") || l.contains("PERF_SPIKE")) continue;
                    s.append(l).append('\n');
                }
            }
            return s.length() > 14000 ? s.substring(s.length() - 14000) : s.toString();
        } catch (Throwable x) { return ""; }
    }
}
