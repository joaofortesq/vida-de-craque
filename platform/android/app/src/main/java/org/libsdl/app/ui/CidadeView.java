package org.libsdl.app.ui;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;

import org.libsdl.app.SDLActivity;

/** Comandos do passeio pela cidade: anda na esquerda, gira a camera na direita. */
public class CidadeView extends View implements Controle.Alvo {
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG), t = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF cel = new RectF(), mapa = new RectF();
    private CarreiraView carreira;
    private String capitulo = "";
    private boolean ligado, preso, novo, dentro, tarde, verFps = true;
    private String hora = "", dia = "", dinheiro = "", alvoNome = "", alvoQuando = "", lesao = "", rota = "";
    private final int[] nivel = new int[4];
    private int sentidoY = 1;
    private float baseX, baseY, dedoX, dedoY, raio, corX, corY, corR, camX, camY, folgaE, folgaD;
    private int idAnda = -1, idCam = -1, idCorre = -1;
    private float acaoX, acaoY, acaoR, biX, biY, biR;
    private String acao = "";
    // mapa pequeno: gira com a camera, o atleta fica no meio
    private static final float ALCANCE = 46;   // metros do centro ate a borda
    private android.graphics.Bitmap planta;
    private android.graphics.BitmapShader chao;
    private final android.graphics.Matrix giro = new android.graphics.Matrix();
    private final android.graphics.Path seta = new android.graphics.Path();
    private float[] lugares = {}, novidades = {}, destino = {}, aqui = {};
    private float mapaX, mapaY, mapaR;
    private boolean naBike, controle, corre;

    public CidadeView(Context c) {
        super(c);
        t.setTypeface(BlurzTheme.FONT_BOLD);
    }

    @Override
    public WindowInsets onApplyWindowInsets(WindowInsets i) {
        folgaE = i.getSystemWindowInsetLeft();
        folgaD = i.getSystemWindowInsetRight();
        if (android.os.Build.VERSION.SDK_INT >= 28 && i.getDisplayCutout() != null) {
            folgaE = Math.max(folgaE, i.getDisplayCutout().getSafeInsetLeft());
            folgaD = Math.max(folgaD, i.getDisplayCutout().getSafeInsetRight());
        }
        monta(getWidth(), getHeight());
        return super.onApplyWindowInsets(i);
    }

    @Override protected void onSizeChanged(int w, int h, int a, int b) { monta(w, h); }

    private void monta(int w, int h) {
        raio = h * 0.17f;
        if (idAnda == -1) { baseX = dedoX = Math.max(w * 0.13f, folgaE + raio * 1.25f); baseY = dedoY = h * 0.72f; }
        corR = h * 0.10f;
        corX = w - Math.max(w * 0.10f, folgaD + corR * 1.5f);
        corY = h * 0.76f;
        acaoR = h * 0.085f;
        acaoX = corX - corR * 1.05f - acaoR * 1.45f;
        acaoY = h * 0.80f;
        biR = h * 0.075f;
        biX = corX + corR * 0.15f;
        biY = corY - corR - biR * 1.45f;
        float q = Math.max(h * 0.11f, 46 * getResources().getDisplayMetrics().density);
        cel.set(w - folgaD - h * 0.03f - q, h * 0.03f, w - folgaD - h * 0.03f, h * 0.03f + q);
        mapaR = Math.max(h * 0.155f, 58 * getResources().getDisplayMetrics().density);
        mapaX = w - folgaD - h * 0.03f - mapaR;
        mapaY = h * 0.03f + mapaR;
        mapa.set(mapaX - mapaR, mapaY - mapaR, mapaX + mapaR, mapaY + mapaR);
        cel.offset(mapa.left - h * 0.025f - cel.right, 0);
    }

    private void anda(float x, float y) {
        SDLActivity.setVirtualJoystickAxis(0, x);
        SDLActivity.setVirtualJoystickAxis(1, y);
    }

    private void correr(boolean sim) {
        if (corre == sim) return;
        corre = sim;
        SDLActivity.setVirtualJoystickButton(Controle.R1, sim);
    }

    private void solta() {
        idAnda = idCam = idCorre = -1;
        anda(0, 0);
        correr(false);
        SDLActivity.cidadeOlhar(0, 0);
        monta(getWidth(), getHeight());
    }

    private int barra = -1;       // tempo da tarefa em andamento, de 0 a 100
    private boolean tarefa;
    private boolean semMapa;      // morando em outra cidade: o mapa de Nova Araca nao serve

    void ligar(CarreiraView c) { carreira = c; }

    /** Numeros e avisos que a carreira manda sempre que algo muda. */
    void painel(String j) {
        try {
            org.json.JSONObject o = new org.json.JSONObject(j);
            ligado = o.optInt("on") == 1;
            if (ligado) {
                hora = o.optString("h"); dia = o.optString("d"); dinheiro = o.optString("din"); alvoNome = o.optString("ob"); alvoQuando = o.optString("os"); capitulo = o.optString("cap"); tarde = o.optInt("tarde") == 1;
                for (int i = 0; i < 4; i++) nivel[i] = o.getJSONArray("n").getInt(i);
                lesao = o.optString("les"); acao = o.optString("acao"); dentro = o.optInt("dentro") == 1; novo = o.optInt("novo") == 1; semMapa = o.optInt("semmapa") == 1; verFps = o.optInt("fps") == 1; sentidoY = o.optInt("inv") == 1 ? -1 : 1; rota = o.optString("rota"); barra = o.optInt("tp", -1); tarefa = o.optInt("ta") == 1;
                lugares = numeros(o.optString("pts")); novidades = numeros(o.optString("nov")); destino = numeros(o.optString("alvo")); aqui = numeros(o.optString("aqui"));
            }
        } catch (org.json.JSONException ignored) {}
        invalidate();
    }

    /** "x;z;x;z" vira a lista de pontos. */
    private static float[] numeros(String t) {
        if (t.isEmpty()) return new float[0];
        String[] p = t.split(";");
        float[] r = new float[p.length];
        try { for (int i = 0; i < p.length; i++) r[i] = Float.parseFloat(p[i]); } catch (NumberFormatException e) { return new float[0]; }
        return r;
    }

    /** Menu ou conversa aberta: os comandos da rua param. */
    void prender(boolean sim) {
        if (preso == sim) return;
        preso = sim;
        solta();
        if (carreira != null) carreira.soltaPad();
        invalidate();
    }

    private void agir() { if (!preso && !acao.isEmpty() && carreira != null) { solta(); carreira.pedir("agir"); } }
    private void bicicleta() { if (!preso && !dentro && carreira != null) carreira.pedir("bike"); }

    // ── Desenho ──
    private void texto(Canvas c, String s, float x, float y, float tam, int cor, Paint.Align al) {
        t.setTextAlign(al);
        t.setTextSize(tam);
        t.setColor(cor);
        t.setShadowLayer(tam * 0.18f, 0, tam * 0.06f, Color.argb(190, 0, 0, 0));
        c.drawText(s, x, y, t);
    }

    @Override
    protected void onDraw(Canvas c) {
        int w = getWidth(), h = getHeight();
        if (!ligado) return;
        float fps = 0;
        float[] marcas = null;
        String[] e = {};
        try { fps = SDLActivity.getFps(); e = SDLActivity.cidadeEstado().split("\\|"); naBike = e.length > 4 && e[4].equals("1"); if (!preso) marcas = SDLActivity.cidadeMarcas(); } catch (Throwable ignored) {}
        if (marcas != null) marcas(c, w, h, marcas);

        // relogio e dinheiro
        float x = folgaE + h * 0.035f, y = h * 0.03f, a = h * 0.105f;
        t.clearShadowLayer();
        t.setTextSize(h * 0.082f);
        float lh = t.measureText(hora);
        t.setTextSize(h * 0.034f);
        float ld = Math.max(t.measureText(dia), t.measureText(dinheiro));
        caixa(c, x, y, x + lh + ld + h * 0.075f, y + a, AZUL);
        escreve(c, hora, x + h * 0.022f, y + a * 0.74f, h * 0.082f, CAL);
        escreve(c, dia, x + lh + h * 0.048f, y + a * 0.42f, h * 0.034f, CAL);
        escreve(c, dinheiro, x + lh + h * 0.048f, y + a * 0.82f, h * 0.038f, OURO);
        // proximo compromisso
        t.setTextSize(h * 0.040f);
        float la = t.measureText(alvoNome);
        t.setTextSize(h * 0.034f);
        la = Math.max(la, t.measureText(alvoQuando));
        float y2 = y + a + h * 0.012f;
        if (!capitulo.isEmpty()) { // a meta do capitulo, sempre a vista
            t.setTextSize(h * 0.030f);
            la = Math.max(la, t.measureText(capitulo));
            caixa(c, x, y2, x + la + h * 0.05f, y2 + h * 0.046f, AZUL);
            escreve(c, capitulo, x + h * 0.022f, y2 + h * 0.033f, h * 0.030f, OURO);
            y2 += h * 0.046f;
        }
        caixa(c, x, y2, x + la + h * 0.05f, y2 + h * 0.098f, OURO);
        escreve(c, alvoNome, x + h * 0.022f, y2 + h * 0.044f, h * 0.040f, AZUL);
        escreve(c, alvoQuando, x + h * 0.022f, y2 + h * 0.083f, h * 0.034f, tarde ? Color.rgb(179, 32, 26) : AZUL);
        if (barra >= 0) {
            caixa(c, x, y2 + h * 0.098f, x + la + h * 0.05f, y2 + h * 0.113f, AZUL);
            caixa(c, x, y2 + h * 0.098f, x + (la + h * 0.05f) * barra / 100f, y2 + h * 0.113f, barra < 25 ? VERM : CAL);
        }
        // energia, alimentacao, musculos e moral
        float y3 = y2 + h * (barra >= 0 ? 0.125f : 0.110f), lb = h * 0.082f;
        String[] nomes = { "Energia", "Comida", "Corpo", "Moral" };
        caixa(c, x, y3, x + lb * 4 + h * 0.075f, y3 + h * 0.066f, Color.argb(210, 15, 42, 110));
        for (int i = 0; i < 4; i++) {
            float bx = x + h * 0.017f + i * (lb + h * 0.015f), by = y3 + h * 0.044f;
            escreve(c, nomes[i], bx, y3 + h * 0.031f, h * 0.024f, nivel[i] < 28 ? VERM : CAL);
            p.setColor(Color.argb(150, 8, 20, 60));
            c.drawRect(bx, by, bx + lb, by + h * 0.011f, p);
            p.setColor(nivel[i] < 28 ? VERM : CAL);
            c.drawRect(bx, by, bx + lb * nivel[i] / 100f, by + h * 0.011f, p);
        }
        if (!lesao.isEmpty()) texto(c, lesao, x, y3 + h * 0.108f, h * 0.034f, VERM, Paint.Align.LEFT);

        // celular e mapa
        caixa(c, cel.left, cel.top, cel.right, cel.bottom, novo ? Color.rgb(226, 50, 43) : AZUL);
        float k = cel.width();
        if (tarefa) { t.setTextAlign(Paint.Align.CENTER); t.setTextSize(k * 0.25f); t.setColor(CAL); c.drawText("PARAR", cel.centerX(), cel.centerY() + k * 0.09f, t); }
        else {
        p.setColor(CAL);
        c.drawRoundRect(cel.centerX() - k * 0.17f, cel.centerY() - k * 0.30f, cel.centerX() + k * 0.17f, cel.centerY() + k * 0.30f, k * 0.05f, k * 0.05f, p);
        p.setColor(novo ? Color.rgb(226, 50, 43) : AZUL);
        c.drawRect(cel.centerX() - k * 0.12f, cel.centerY() - k * 0.22f, cel.centerX() + k * 0.12f, cel.centerY() + k * 0.18f, p);
        }
        if (!semMapa) mapinha(c, h, e);
        if (verFps) texto(c, Math.round(fps) + " FPS", cel.left - h * 0.02f, h * 0.075f, h * 0.034f, Color.argb(220, 255, 255, 255), Paint.Align.RIGHT);
        if (!rota.isEmpty() && !preso) texto(c, "Indo para: " + rota, w * 0.5f, h * 0.07f, h * 0.036f, CAL, Paint.Align.CENTER);

        if (preso) return;
        if (!controle) {
            p.setColor(Color.argb(60, 255, 255, 255));
            c.drawCircle(baseX, baseY, raio, p);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(h * 0.005f);
            p.setColor(Color.argb(150, 255, 255, 255));
            c.drawCircle(baseX, baseY, raio, p);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Color.argb(200, 255, 255, 255));
            c.drawCircle(dedoX, dedoY, raio * 0.42f, p);
            p.setColor(corre ? OURO : Color.argb(170, 15, 42, 110));
            c.drawCircle(corX, corY, corR, p);
            t.setTextAlign(Paint.Align.CENTER);
            t.setTextSize(h * 0.034f);
            t.setColor(corre ? AZUL : CAL);
            c.drawText("CORRER", corX, corY + h * 0.012f, t);
            if (!dentro) {
                p.setColor(naBike ? OURO : Color.argb(170, 15, 42, 110));
                c.drawCircle(biX, biY, biR, p);
                desenhaBicicleta(c, biX, biY, biR * 0.95f, naBike ? AZUL : CAL);
            }
        }
        if (!acao.isEmpty()) {
            p.setStyle(Paint.Style.FILL);
            p.setColor(OURO);
            c.drawCircle(acaoX, acaoY, acaoR, p);
            t.clearShadowLayer();
            t.setTextAlign(Paint.Align.CENTER);
            t.setTextSize(h * 0.034f);
            t.setColor(AZUL);
            c.drawText(controle ? "✕ / A" : "AÇÃO", acaoX, acaoY + h * 0.012f, t);
            texto(c, acao, acaoX, acaoY - acaoR - h * 0.022f, h * 0.038f, Color.WHITE, Paint.Align.CENTER);
        }
        postInvalidateDelayed(idAnda != -1 || idCorre != -1 || idCam != -1 ? 33 : 66);
    }

    private static final int AZUL = Color.rgb(15, 42, 110), OURO = Color.rgb(255, 201, 40), CAL = Color.rgb(255, 248, 228), VERM = Color.rgb(255, 122, 92);

    private void caixa(Canvas c, float x1, float y1, float x2, float y2, int cor) { p.setStyle(Paint.Style.FILL); p.setColor(cor); c.drawRect(x1, y1, x2, y2, p); }
    private void escreve(Canvas c, String s, float x, float y, float tam, int cor) { t.clearShadowLayer(); t.setTextAlign(Paint.Align.LEFT); t.setTextSize(tam); t.setColor(cor); c.drawText(s, x, y, t); }

    /** O mapa que fica sempre na tela. Tocar nele abre o grande. */
    private void mapinha(Canvas c, int h, String[] e) {
        if (planta == null) {
            try (java.io.InputStream i = getContext().getAssets().open("carreira/mapa.webp")) { planta = android.graphics.BitmapFactory.decodeStream(i); } catch (java.io.IOException x) { return; }
            if (planta == null) return;
            chao = new android.graphics.BitmapShader(planta, android.graphics.Shader.TileMode.CLAMP, android.graphics.Shader.TileMode.CLAMP);
        }
        float x = 0, z = 0, ang = 0, olha = 0;
        try { if (e.length > 6) { x = Float.parseFloat(e[0]); z = Float.parseFloat(e[1]); ang = Float.parseFloat(e[2]); olha = Float.parseFloat(e[6]); } } catch (NumberFormatException ignored) {}
        if (dentro) { if (aqui.length < 2) return; x = aqui[0]; z = aqui[1]; olha = (float) Math.PI; }   // dentro de um lugar: norte para cima, na porta
        float m = mapaR / ALCANCE, pix = planta.getWidth() / 238f, g = (float) Math.toDegrees(olha) - 180;
        giro.setScale(m / pix, m / pix);
        giro.preTranslate(-(x + 119) * pix, -(z + 91) * pix);
        giro.postRotate(g);
        giro.postTranslate(mapaX, mapaY);
        chao.setLocalMatrix(giro);
        p.setStyle(Paint.Style.FILL);
        p.setColor(Color.WHITE);
        p.setShader(chao);
        c.drawCircle(mapaX, mapaY, mapaR, p);
        p.setShader(null);
        float co = (float) Math.cos(Math.toRadians(g)), se = (float) Math.sin(Math.toRadians(g)), d = h * 0.0085f;
        for (int i = 0; i + 1 < lugares.length; i += 2) ponto(c, lugares[i] - x, lugares[i + 1] - z, m, co, se, d, AZUL, false);
        for (int i = 0; i + 1 < novidades.length; i += 2) ponto(c, novidades[i] - x, novidades[i + 1] - z, m, co, se, d * 1.35f, OURO, false);
        if (destino.length > 1) ponto(c, destino[0] - x, destino[1] - z, m, co, se, d * 1.7f, Color.rgb(226, 50, 43), true);
        p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(h * 0.008f); p.setColor(AZUL); c.drawCircle(mapaX, mapaY, mapaR, p); p.setStyle(Paint.Style.FILL);
        // o atleta
        float r = h * 0.021f;
        c.save(); c.translate(mapaX, mapaY); if (!dentro) c.rotate((float) Math.toDegrees(olha - ang));
        seta.rewind(); seta.moveTo(0, -r * 1.2f); seta.lineTo(r * 0.85f, r); seta.lineTo(0, r * 0.45f); seta.lineTo(-r * 0.85f, r); seta.close();
        p.setColor(OURO); c.drawPath(seta, p); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(h * 0.004f); p.setColor(AZUL); c.drawPath(seta, p); p.setStyle(Paint.Style.FILL);
        c.restore();
        // norte
        float nx = mapaX + se * mapaR, ny = mapaY - co * mapaR; p.setColor(AZUL); c.drawCircle(nx, ny, h * 0.019f, p);
        t.clearShadowLayer(); t.setTextAlign(Paint.Align.CENTER); t.setTextSize(h * 0.026f); t.setColor(CAL); c.drawText("N", nx, ny + h * 0.009f, t);
        if (tarefa) { caixa(c, mapaX - h * 0.055f, mapa.bottom - h * 0.02f, mapaX + h * 0.055f, mapa.bottom + h * 0.022f, OURO); t.setTextSize(h * 0.03f); t.setColor(AZUL); c.drawText("GUIA", mapaX, mapa.bottom + h * 0.012f, t); }
    }

    /** Um lugar no mapa pequeno. naBorda: se estiver longe, fica preso na beirada para mostrar a direcao. */
    private void ponto(Canvas c, float dx, float dz, float m, float co, float se, float r, int cor, boolean naBorda) {
        float x = (dx * co - dz * se) * m, y = (dx * se + dz * co) * m, d = (float) Math.hypot(x, y), lim = mapaR - r * 1.6f;
        if (d > lim) { if (!naBorda) return; x *= lim / d; y *= lim / d; }
        p.setColor(Color.WHITE); c.drawCircle(mapaX + x, mapaY + y, r * 1.45f, p);
        p.setColor(cor); c.drawCircle(mapaX + x, mapaY + y, r, p);
    }

    /** Exclamacao em cima de quem tem novidade e a direcao do proximo compromisso. */
    private void marcas(Canvas c, int w, int h, float[] m) {
        for (int i = 0; i + 4 < m.length; i += 5) {
            boolean novidade = m[i + 3] < 1.5f, passo = m[i + 3] > 2.5f, ve = m[i + 4] > 0.5f;
            if (novidade && !ve) continue;
            if (!novidade && !passo && m[i + 2] < 3.5f) continue;
            float x = m[i] * w, y = m[i + 1] * h, r = h * (novidade ? 0.030f : 0.026f);
            if (!ve) { // fora da tela: seta na borda de cima
                float a = (float) Math.atan2(m[i], m[i + 1]);
                x = w * 0.5f + (float) Math.sin(a) * w * 0.26f; y = h * 0.20f - (float) Math.cos(a) * h * 0.06f;
                c.save(); c.translate(x, y); c.rotate((float) Math.toDegrees(a));
                android.graphics.Path q = new android.graphics.Path();
                q.moveTo(0, -r * 1.3f); q.lineTo(r, r * 0.8f); q.lineTo(0, r * 0.3f); q.lineTo(-r, r * 0.8f); q.close();
                p.setStyle(Paint.Style.FILL); p.setColor(OURO); c.drawPath(q, p); c.restore();
            } else {
                p.setStyle(Paint.Style.FILL); p.setColor(OURO); c.drawCircle(x, y, r, p);
                t.clearShadowLayer(); t.setTextAlign(Paint.Align.CENTER); t.setTextSize(r * 1.5f); t.setColor(AZUL);
                c.drawText(novidade ? "!" : "▼", x, y + r * 0.55f, t);
            }
            if (!novidade && !(passo && m[i + 2] < 8)) texto(c, Math.round(m[i + 2]) + " m", x, y + r * 2.5f, h * 0.032f, Color.WHITE, Paint.Align.CENTER);
        }
    }

    private void desenhaBicicleta(Canvas c, float x, float y, float r, int cor) {
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(r * 0.09f);
        p.setColor(cor);
        float a = x - r * 0.42f, b = x + r * 0.42f, k = y + r * 0.2f, u = r * 0.28f;
        c.drawCircle(a, k, u, p);
        c.drawCircle(b, k, u, p);
        c.drawLine(a, k, x - r * 0.14f, y - r * 0.2f, p);
        c.drawLine(x - r * 0.14f, y - r * 0.2f, x + r * 0.28f, y - r * 0.2f, p);
        c.drawLine(x + r * 0.28f, y - r * 0.2f, x, k, p);
        c.drawLine(x, k, a, k, p);
        c.drawLine(x, k, x - r * 0.18f, y - r * 0.34f, p);
        c.drawLine(b, k, x + r * 0.24f, y - r * 0.42f, p);
        c.drawLine(x + r * 0.24f, y - r * 0.42f, x + r * 0.42f, y - r * 0.44f, p);
        c.drawLine(x - r * 0.3f, y - r * 0.34f, x - r * 0.08f, y - r * 0.34f, p);
        p.setStyle(Paint.Style.FILL);
    }

    // ── Toque ──
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int a = e.getActionMasked(), i = e.getActionIndex(), id = e.getPointerId(i);
        float x = e.getX(i), y = e.getY(i);
        if (controle) controle = false;
        if (preso || !ligado) return true;
        switch (a) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN:
                if (cel.contains(x, y)) { solta(); carreira.pedir("celular"); return true; }
                if (mapa.contains(x, y)) { solta(); carreira.pedir("mapa"); return true; }
                if (!acao.isEmpty() && Math.hypot(x - acaoX, y - acaoY) < acaoR * 1.3f) { agir(); return true; }
                if (!dentro && Math.hypot(x - biX, y - biY) < biR * 1.25f) { bicicleta(); return true; }
                if (idCorre == -1 && Math.hypot(x - corX, y - corY) < corR * 1.35f) { idCorre = id; correr(true); }
                else if (idAnda == -1 && x < getWidth() * 0.45f) { idAnda = id; baseX = dedoX = x; baseY = dedoY = y; }
                else if (idCam == -1) { idCam = id; camX = x; camY = y; }
                break;
            case MotionEvent.ACTION_MOVE:
                for (int k = 0; k < e.getPointerCount(); k++) {
                    int q = e.getPointerId(k);
                    float qx = e.getX(k), qy = e.getY(k);
                    if (q == idAnda) {
                        float dx = qx - baseX, dy = qy - baseY, d = (float) Math.hypot(dx, dy);
                        if (d > raio) { baseX = qx - dx / d * raio; baseY = qy - dy / d * raio; dx = dx / d * raio; dy = dy / d * raio; }
                        dedoX = baseX + dx; dedoY = baseY + dy;
                        anda(dx / raio, dy / raio);
                    } else if (q == idCam) {
                        float g = 4.2f / getHeight();
                        SDLActivity.cidadeArrasta((qx - camX) * g * 0.75f, (qy - camY) * g * 0.45f * sentidoY);
                        camX = qx; camY = qy;
                    }
                }
                break;
            case MotionEvent.ACTION_CANCEL: solta(); break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
                if (id == idAnda) { idAnda = -1; anda(0, 0); monta(getWidth(), getHeight()); }
                if (id == idCam) idCam = -1;
                if (id == idCorre) { idCorre = -1; correr(false); }
                if (a == MotionEvent.ACTION_UP) solta();
                break;
        }
        invalidate();
        return true;
    }

    // ── Controle ──
    private void ligaControle() { if (!controle) { controle = true; invalidate(); } }

    @Override
    public void padBotao(int b, boolean apertou) {
        ligaControle();
        if (carreira == null) return;
        if (preso || !ligado) { carreira.pad(b, apertou); return; }
        if (b == Controle.R1) { correr(apertou); return; }
        if (!apertou) return;
        if (b == Controle.A) agir();
        else if (b == Controle.X) bicicleta();
        else if (b == Controle.Y || b == Controle.START) carreira.pedir("celular");
        else if (b == Controle.SELECT) carreira.pedir("mapa");
    }

    @Override
    public void padEixos(float ex, float ey, float dx, float dy) {
        if (ex != 0 || ey != 0 || dx != 0 || dy != 0) ligaControle();
        if (!controle || carreira == null) return;
        if (preso || !ligado) { carreira.eixos(ex, ey, dx, dy); SDLActivity.cidadeOlhar(dx, 0); return; }
        anda(ex, ey);
        SDLActivity.cidadeOlhar(dx, dy * sentidoY);
    }
}
