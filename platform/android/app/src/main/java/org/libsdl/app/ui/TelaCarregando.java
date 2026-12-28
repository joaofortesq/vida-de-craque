package org.libsdl.app.ui;

import android.app.Activity;
import android.graphics.Color;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import org.libsdl.app.SDLActivity;

/** Tela de carregamento: mostra a etapa real em que o motor esta e avisa quando demora demais. */
public class TelaCarregando extends LinearLayout {
    private static final String[][] ETAPAS = {
        { "Starting Match", "Abrindo a partida", "10" }, { "Loading player animations", "Movimentos dos jogadores", "18" },
        { "Loading fullbody object", "Jogadores", "28" }, { "Creating teams/players", "Escalando os times", "35" },
        { "Loading stadium", "Estádio", "45" }, { "Generating pitch", "Gramado", "60" },
        { "Loading crowd sounds", "Torcida", "85" }, { "Creating GUI elements", "Placar", "92" }, { "Cidade: ruas e casas", "Ruas e casas", "30" }, { "Cidade: seu atleta", "Seu atleta", "90" }, { "Cidade pronta", "Tudo pronto", "100" },
        { "Done creating match!", "Tudo pronto", "100" } };

    private final Handler relogio = new Handler(Looper.getMainLooper());
    private final ProgressBar barra;
    private final TextView texto, copiar;
    private final long inicio = SystemClock.elapsedRealtime();
    private String etapa = "Preparando o jogo";
    private int parte = 4;

    public TelaCarregando(Activity c) {
        super(c);
        setOrientation(VERTICAL);
        setGravity(Gravity.CENTER);
        setBackgroundColor(Color.rgb(10, 22, 16));
        setClickable(true);
        TextView t = new TextView(c);
        t.setText("Carregando");
        t.setTextColor(Color.WHITE);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, 26);
        t.setTypeface(BlurzTheme.FONT_BOLD);
        t.setGravity(Gravity.CENTER);
        addView(t);
        barra = new ProgressBar(c, null, android.R.attr.progressBarStyleHorizontal);
        barra.setMax(100);
        barra.setProgressTintList(android.content.res.ColorStateList.valueOf(BlurzTheme.ACCENT_GREEN));
        barra.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(Color.rgb(90, 110, 98)));
        LayoutParams p = new LayoutParams(BlurzTheme.dpToPx(c, 300), BlurzTheme.dpToPx(c, 10));
        p.topMargin = p.bottomMargin = BlurzTheme.dpToPx(c, 14);
        addView(barra, p);
        texto = new TextView(c);
        texto.setTextColor(Color.rgb(200, 215, 205));
        texto.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        texto.setGravity(Gravity.CENTER);
        addView(texto);
        copiar = new TextView(c);
        copiar.setText("Copiar detalhes para o Claude");
        copiar.setTextColor(Color.WHITE);
        copiar.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        copiar.setGravity(Gravity.CENTER);
        copiar.setMinHeight(BlurzTheme.dpToPx(c, 48));
        copiar.setPadding(BlurzTheme.dpToPx(c, 24), 0, BlurzTheme.dpToPx(c, 24), 0);
        copiar.setBackground(BlurzTheme.createButtonBackground(BlurzTheme.ACCENT_CYAN));
        copiar.setVisibility(View.GONE);
        copiar.setOnClickListener(v -> {
            Relatorio.copiar(c, "Carregamento parado em \"" + etapa + "\" depois de " + segundos() + " s");
            copiar.setText("Copiado");
        });
        LayoutParams q = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        q.topMargin = BlurzTheme.dpToPx(c, 18);
        addView(copiar, q);
        atualizar();
    }

    private long segundos() { return (SystemClock.elapsedRealtime() - inicio) / 1000; }

    private void atualizar() {
        String e = "";
        try { e = SDLActivity.getEtapa(); } catch (Throwable ignored) {}
        for (String[] x : ETAPAS) if (x[0].equals(e)) { etapa = x[1]; parte = Integer.parseInt(x[2]); }
        barra.setProgress(parte);
        boolean demora = segundos() >= 45;
        texto.setText(etapa + "  •  " + segundos() + " s" + (demora ? "\nEstá demorando mais que o normal." : ""));
        if (demora) copiar.setVisibility(View.VISIBLE);
        relogio.postDelayed(this::atualizar, 250);
    }

    public void terminar() { relogio.removeCallbacksAndMessages(null); }
}
