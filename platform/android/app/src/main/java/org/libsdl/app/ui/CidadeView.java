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
    private final RectF pausa = new RectF(), fica = new RectF(), sai = new RectF();
    private float baseX, baseY, dedoX, dedoY, raio, corX, corY, corR, camX, camY, folgaE, folgaD;
    private int idAnda = -1, idCam = -1, idCorre = -1;
    private final RectF balao = new RectF();
    private float acaoX, acaoY, acaoR, biX, biY, biR;
    private String acao = "", quem = "", papel = "", fala = "";
    private long falaAte, escureceu;     // escureceu: comeco da passagem pela porta
    private boolean passou = true, naBike, dentro;
    private boolean pausado, controle, corre;
    private int escolha;               // na pausa pelo controle: 0 continua, 1 sai
    private boolean eixoSolto = true;
    private String lugar = "";
    private long mostra;

    public CidadeView(Context c) {
        super(c);
        t.setTypeface(BlurzTheme.FONT_BOLD);
        mostra = System.currentTimeMillis();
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
        balao.set(w * 0.24f, h * 0.70f, w * 0.70f, h * 0.95f);
        float q = Math.max(h * 0.11f, 48 * getResources().getDisplayMetrics().density);
        pausa.set(w - folgaD - h * 0.03f - q, h * 0.03f, w - folgaD - h * 0.03f, h * 0.03f + q);
        float bw = w * 0.24f, bh = h * 0.14f;
        fica.set(w * 0.5f - bw - h * 0.02f, h * 0.55f, w * 0.5f - h * 0.02f, h * 0.55f + bh);
        sai.set(w * 0.5f + h * 0.02f, h * 0.55f, w * 0.5f + h * 0.02f + bw, h * 0.55f + bh);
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

    private void agir() {
        if (pausado || !passou || acao.isEmpty()) return;
        if (acao.startsWith("fala|")) {
            String[] r = SDLActivity.cidadeAgir().split("\\|", 3);
            if (r.length == 3) { quem = r[0]; papel = r[1]; fala = r[2]; falaAte = System.currentTimeMillis() + 2600 + fala.length() * 55L; }
        } else { // porta: a tela escurece, a troca acontece no escuro
            solta();
            falaAte = 0;
            passou = false;
            dentro = acao.startsWith("entra|");
            escureceu = System.currentTimeMillis();
        }
        invalidate();
    }

    private void bicicleta() {
        if (pausado || !passou || dentro) return;
        naBike = SDLActivity.cidadeBicicleta(true);
        invalidate();
    }

    private void pausar(boolean sim) { pausado = sim; escolha = 0; solta(); invalidate(); }
    public void voltar() { pausar(!pausado); }
    private void sair() { pausado = false; try { SDLActivity.quitMatchToMainMenu(); } catch (Throwable ignored) {} }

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
        float fps = 0;
        try { fps = SDLActivity.getFps(); lugar = SDLActivity.cidadeLugar(); acao = SDLActivity.cidadeAcao(); naBike = SDLActivity.cidadeBicicleta(false); } catch (Throwable ignored) {}
        texto(c, lugar, folgaE + h * 0.05f, h * 0.10f, h * 0.058f, Color.WHITE, Paint.Align.LEFT);
        texto(c, Math.round(fps) + " FPS", folgaE + h * 0.05f, h * 0.155f, h * 0.036f, Color.argb(220, 255, 255, 255), Paint.Align.LEFT);

        p.setStyle(Paint.Style.FILL);
        p.setColor(Color.argb(120, 10, 14, 20));
        c.drawRoundRect(pausa, h * 0.02f, h * 0.02f, p);
        p.setColor(Color.WHITE);
        float bx = pausa.centerX(), by = pausa.centerY(), k = pausa.width() * 0.2f;
        c.drawRect(bx - k, by - k, bx - k * 0.35f, by + k, p);
        c.drawRect(bx + k * 0.35f, by - k, bx + k, by + k, p);

        if (!controle && !pausado) {
            p.setColor(Color.argb(60, 255, 255, 255));
            c.drawCircle(baseX, baseY, raio, p);
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(h * 0.005f);
            p.setColor(Color.argb(150, 255, 255, 255));
            c.drawCircle(baseX, baseY, raio, p);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Color.argb(200, 255, 255, 255));
            c.drawCircle(dedoX, dedoY, raio * 0.42f, p);
            p.setColor(corre ? Color.argb(230, 255, 210, 31) : Color.argb(120, 10, 14, 20));
            c.drawCircle(corX, corY, corR, p);
            t.clearShadowLayer();
            t.setTextAlign(Paint.Align.CENTER);
            t.setTextSize(h * 0.034f);
            t.setColor(corre ? Color.rgb(20, 24, 30) : Color.WHITE);
            c.drawText("CORRER", corX, corY + h * 0.012f, t);
            if (!dentro) { // na sala nao ha bicicleta
                p.setColor(naBike ? Color.argb(230, 255, 210, 31) : Color.argb(120, 10, 14, 20));
                c.drawCircle(biX, biY, biR, p);
                desenhaBicicleta(c, biX, biY, biR * 0.95f, naBike ? Color.rgb(20, 24, 30) : Color.WHITE);
            }
        }
        boolean falando = System.currentTimeMillis() < falaAte;
        if (!pausado && !acao.isEmpty()) {
            String rotulo = acao.startsWith("entra|") ? "ENTRAR" : acao.startsWith("sai|") ? "SAIR" : "FALAR";
            p.setStyle(Paint.Style.FILL);
            p.setColor(Color.argb(235, 0, 168, 107));
            c.drawCircle(acaoX, acaoY, acaoR, p);
            t.clearShadowLayer();
            t.setTextAlign(Paint.Align.CENTER);
            t.setTextSize(h * 0.030f);
            t.setColor(Color.WHITE);
            c.drawText(controle ? "✕ / A" : rotulo, acaoX, acaoY + h * 0.011f, t);
            if (!acao.startsWith("sai|") && !falando) texto(c, (acao.startsWith("entra|") ? "Entrar: " : "Falar com ") + acao.substring(acao.indexOf('|') + 1), acaoX, acaoY - acaoR - h * 0.025f, h * 0.034f, Color.WHITE, Paint.Align.CENTER);
        }
        if (!pausado && falando) balaoDaFala(c, h);
        if (!pausado && System.currentTimeMillis() - mostra < 7000)
            texto(c, controle ? "Analógico anda, o direito gira a câmera. R1 corre, ✕ / A entra e fala, ▢ / X pega a bicicleta." : "Arraste na esquerda para andar e na direita para girar a câmera",
                w * 0.5f, h * 0.24f, h * 0.036f, Color.WHITE, Paint.Align.CENTER);

        if (pausado) {
            c.drawColor(Color.argb(170, 6, 10, 16));
            texto(c, "Pausa", w * 0.5f, h * 0.42f, h * 0.10f, Color.WHITE, Paint.Align.CENTER);
            botao(c, fica, "Continuar", Color.rgb(0, 168, 107), escolha == 0);
            botao(c, sai, "Voltar ao menu", Color.rgb(58, 70, 88), escolha == 1);
        }
        if (!passou || System.currentTimeMillis() - escureceu < 620) {
            long d = System.currentTimeMillis() - escureceu;
            float a = d < 260 ? d / 260f : Math.max(0f, 1f - (d - 320) / 300f);
            if (!passou && d >= 260) { try { SDLActivity.cidadeAgir(); } catch (Throwable ignored) {} passou = true; a = 1f; escureceu = System.currentTimeMillis() - 260; }
            c.drawColor(Color.argb((int) (255 * Math.min(1f, a)), 0, 0, 0));
            postInvalidateOnAnimation();
        }
        postInvalidateDelayed(idAnda != -1 || idCorre != -1 ? 16 : 120);
    }

    private void balaoDaFala(Canvas c, int h) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(Color.argb(225, 14, 20, 30));
        c.drawRoundRect(balao, h * 0.03f, h * 0.03f, p);
        float x = balao.left + h * 0.035f, y = balao.top + h * 0.055f, larg = balao.width() - h * 0.07f;
        t.clearShadowLayer();
        t.setTextAlign(Paint.Align.LEFT);
        t.setTextSize(h * 0.040f);
        t.setColor(Color.rgb(255, 210, 31));
        c.drawText(quem, x, y, t);
        float depois = x + t.measureText(quem) + h * 0.025f;
        t.setTextSize(h * 0.028f);
        t.setColor(Color.rgb(165, 178, 196));
        c.drawText(android.text.TextUtils.ellipsize(papel, new android.text.TextPaint(t), balao.right - depois - h * 0.03f, android.text.TextUtils.TruncateAt.END).toString(), depois, y, t);
        t.setTextSize(h * 0.038f);
        t.setColor(Color.WHITE);
        StringBuilder linha = new StringBuilder();
        y += h * 0.055f;
        for (String s : fala.split(" ")) {
            if (linha.length() > 0 && t.measureText(linha + " " + s) > larg) { c.drawText(linha.toString(), x, y, t); y += h * 0.046f; linha.setLength(0); }
            if (linha.length() > 0) linha.append(' ');
            linha.append(s);
        }
        c.drawText(linha.toString(), x, y, t);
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

    private void botao(Canvas c, RectF r, String s, int cor, boolean marcado) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(cor);
        c.drawRoundRect(r, r.height() * 0.25f, r.height() * 0.25f, p);
        if (controle && marcado) {
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(r.height() * 0.08f);
            p.setColor(Color.rgb(255, 210, 31));
            c.drawRoundRect(r, r.height() * 0.25f, r.height() * 0.25f, p);
        }
        t.clearShadowLayer();
        t.setTextAlign(Paint.Align.CENTER);
        t.setTextSize(r.height() * 0.36f);
        t.setColor(Color.WHITE);
        c.drawText(s, r.centerX(), r.centerY() + r.height() * 0.13f, t);
    }

    // ── Toque ──
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int a = e.getActionMasked(), i = e.getActionIndex(), id = e.getPointerId(i);
        float x = e.getX(i), y = e.getY(i);
        if (controle) { controle = false; mostra = 0; }
        if (pausado) {
            if (a == MotionEvent.ACTION_UP) { if (fica.contains(x, y)) pausar(false); else if (sai.contains(x, y)) sair(); }
            return true;
        }
        switch (a) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN:
                if (pausa.contains(x, y)) { pausar(true); return true; }
                if (!acao.isEmpty() && Math.hypot(x - acaoX, y - acaoY) < acaoR * 1.3f) { agir(); return true; }
                if (!dentro && Math.hypot(x - biX, y - biY) < biR * 1.25f) { bicicleta(); return true; }
                if (System.currentTimeMillis() < falaAte && balao.contains(x, y)) { falaAte = 0; invalidate(); return true; }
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
                        SDLActivity.cidadeArrasta((qx - camX) * g * 0.75f, (qy - camY) * g * 0.45f);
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
    private void ligaControle() { if (!controle) { controle = true; mostra = System.currentTimeMillis(); invalidate(); } }

    @Override
    public void padBotao(int b, boolean apertou) {
        ligaControle();
        if (pausado) {
            if (!apertou) return;
            if (b == Controle.START || b == Controle.B) pausar(false);
            else if (b == Controle.A) { if (escolha == 0) pausar(false); else sair(); }
            return;
        }
        if (b == Controle.START) { if (apertou) pausar(true); }
        else if (b == Controle.R1) correr(apertou);
        else if (b == Controle.A) { if (apertou) agir(); }
        else if (b == Controle.X) { if (apertou) bicicleta(); }
        else if (b == Controle.B && apertou) { falaAte = 0; invalidate(); }
    }

    @Override
    public void padEixos(float ex, float ey, float dx, float dy) {
        if (ex != 0 || ey != 0 || dx != 0 || dy != 0) ligaControle();
        if (!controle) return;
        if (pausado) {
            if (Math.abs(ex) < 0.3f) eixoSolto = true;
            else if (eixoSolto) { eixoSolto = false; escolha = ex > 0 ? 1 : 0; invalidate(); }
            return;
        }
        anda(ex, ey);
        SDLActivity.cidadeOlhar(dx, dy);
    }
}
