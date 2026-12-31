package org.libsdl.app.ui;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.util.Base64;
import android.view.MotionEvent;
import android.view.View;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import org.json.JSONObject;
import org.libsdl.app.CampoActivity;
import org.libsdl.app.SDLActivity;

/**
 * A carreira: regras, historia, conversas e menus vivem numa pagina local (assets/carreira) por cima da cidade.
 * Ela so fica visivel quando ha algo para mostrar. A pagina manda pedidos ao motor e recebe o estado do atleta.
 */
public class CarreiraView extends WebView {
    private static final String CASA = "https://jogo.local/";
    private static final int CAMPO = 77, FOTO = 78;
    private final Activity tela;
    private final CidadeView cidade;
    private final Handler relogio = new Handler(Looper.getMainLooper());
    private final File pasta, saves;
    private volatile boolean toque = true, jogando;
    private boolean pronta, parada;
    private ValueCallback<Uri[]> foto;

    public CarreiraView(Activity a, CidadeView c) {
        super(a);
        tela = a;
        cidade = c;
        pasta = new File(a.getCacheDir(), "eu");
        saves = new File(a.getFilesDir(), "carreiras");
        pasta.mkdirs();
        saves.mkdirs();
        File[] velhos = pasta.listFiles();
        if (velhos != null) for (File f : velhos) f.delete();
        setBackgroundColor(Color.TRANSPARENT);
        if (android.os.Build.VERSION.SDK_INT >= 26) setDefaultFocusHighlightEnabled(false);
        setForeground(null);
        setOverScrollMode(OVER_SCROLL_NEVER);
        setVerticalScrollBarEnabled(false);
        setHorizontalScrollBarEnabled(false);
        WebSettings s = getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setTextZoom(100);
        s.setAllowFileAccess(false);
        s.setBlockNetworkLoads(true);
        addJavascriptInterface(new Nativo(), "Nativo");
        setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) {
                String u = r.getUrl().toString();
                if (!u.startsWith(CASA)) return null;
                String n = r.getUrl().getPath().substring(1);
                try {
                    return new WebResourceResponse(tipo(n), n.endsWith(".js") || n.endsWith(".css") || n.endsWith(".html") ? "utf-8" : null, getContext().getAssets().open("carreira/" + n));
                } catch (Exception e) {
                    return new WebResourceResponse("text/plain", "utf-8", 404, "Nao achei", null, new ByteArrayInputStream(new byte[0]));
                }
            }
            @Override
            public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return !r.getUrl().toString().startsWith(CASA); }
            @Override
            public void onPageFinished(WebView v, String u) {
                pronta = true;
                String t = tela.getIntent().getStringExtra("teste64"); // roteiro do teste automatico; so vale no Android virtual
                if (t != null && android.os.Build.HARDWARE.contains("ranchu")) relogio.postDelayed(() -> js(new String(Base64.decode(t, Base64.DEFAULT))), 2500);
            }
            @Override
            public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) { // sem memoria: volta a tela inicial, com a carreira salva
                android.util.Log.e("CARREIRA", "a pagina da carreira caiu");
                tela.recreate();
                return true;
            }
        });
        setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> volta, FileChooserParams p) {
                if (foto != null) foto.onReceiveValue(null);
                foto = volta;
                try {
                    tela.startActivityForResult(new Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*"), FOTO);
                } catch (Exception e) { foto = null; return false; }
                return true;
            }
        });
        cidade.ligar(this);
        loadUrl(CASA + "index.html");
        relogio.post(batida);
    }

    private static String tipo(String n) {
        return n.endsWith(".html") ? "text/html" : n.endsWith(".js") ? "text/javascript" : n.endsWith(".css") ? "text/css" : n.endsWith(".webp") ? "image/webp" : n.endsWith(".png") ? "image/png" : "application/octet-stream";
    }

    /** Dez vezes por segundo a carreira fica sabendo onde o atleta esta e faz o relogio do jogo andar. */
    private final Runnable batida = new Runnable() {
        @Override public void run() {
            relogio.postDelayed(this, 100);
            if (!pronta || parada || jogando) return;
            String e = SDLActivity.cidadeEstado();
            if (!e.isEmpty()) js("window.VC&&VC.ponte&&VC.ponte.passo('" + e + "')");
        }
    };

    void js(String c) { evaluateJavascript(c, null); }
    void pedir(String nome) { js("VC.ponte." + nome + "()"); }
    /** true enquanto um menu ou conversa da pagina esta aberto. */
    public boolean recebeToque() { return toque && getVisibility() == VISIBLE; }
    public void voltar() { pedir("voltar"); }

    @Override public boolean onTouchEvent(MotionEvent e) { return toque && super.onTouchEvent(e); }

    // Controle fisico nos menus, na numeracao padrao dos navegadores
    private int botoes;
    private float ex, ey, dx, dy;
    void pad(int b, boolean apertou) {
        int k = b == Controle.SELECT ? 8 : b == Controle.START ? 9 : b;
        botoes = apertou ? botoes | 1 << k : botoes & ~(1 << k);
        manda();
    }
    void eixos(float a, float b, float c, float d) { ex = a; ey = b; dx = c; dy = d; manda(); }
    private void manda() { js("VC.ponte.pad('controle'," + botoes + "," + ex + "," + ey + "," + dx + "," + dy + ")"); }
    void soltaPad() { botoes = 0; ex = ey = dx = dy = 0; manda(); }

    public void pausa() { parada = true; if (pronta) js("window.VC&&VC.ponte&&(VC.ponte.guarda(),VC.ponte.dorme(true))"); }
    public void retoma() { parada = false; if (pronta) js("window.VC&&VC.ponte&&VC.ponte.dorme(false)"); }

    public void resultado(int pedido, int codigo, Intent dados) {
        if (pedido == FOTO) {
            if (foto != null) foto.onReceiveValue(codigo == Activity.RESULT_OK && dados != null && dados.getData() != null ? new Uri[] { dados.getData() } : null);
            foto = null;
        } else if (pedido == CAMPO) {
            jogando = false; soltaPad(); // o botao que abriu o jogo foi solto la no campo
            String r = dados != null ? dados.getStringExtra("resultado") : null;
            if (dados != null) Qualidade.mede(tela, dados.getStringExtra("medida"), campoModo);
            js("VC.ponte.resultado(" + (r == null || r.isEmpty() ? "{falhou:true}" : r) + ")");
        }
    }

    private String campoModo = "";

    /** O que a pagina pode pedir ao aplicativo. */
    private class Nativo {
        @JavascriptInterface public void ordem(String o) { SDLActivity.cidadeOrdem(o); }
        @JavascriptInterface public void hud(String j) { post(() -> cidade.painel(j)); }
        @JavascriptInterface public void tela(boolean aparece, boolean prende) {
            toque = prende;
            post(() -> {
                setVisibility(aparece ? VISIBLE : INVISIBLE);
                cidade.prender(prende);
                if (prende) requestFocus();
                BlurzTheme.applyImmersive(tela);
            });
        }
        @JavascriptInterface public void joga(String j) {
            jogando = true;
            post(() -> {
                try {
                    JSONObject o = new JSONObject(j);
                    Intent i = new Intent(tela, CampoActivity.class);
                    campoModo = o.getString("modo");
                    i.putExtra("nivel", Qualidade.nivel(tela));
                    boolean partida = "partida".equals(campoModo);
                    i.putExtra("startQuickMatch", true).putExtra("isTrainingMode", !partida).putExtra("trainingType", "1")
                        .putExtra("homeTeamId", o.getString("time1")).putExtra("awayTeamId", o.getString("time2"))
                        .putExtra("matchDifficulty", o.getString("dificuldade")).putExtra("carreira", o.getString("conf"))
                        .addFlags(Intent.FLAG_ACTIVITY_NO_ANIMATION);
                    String robo = tela.getIntent().getStringExtra("robo");
                    if (robo != null) i.putExtra("robo", robo);
                    tela.startActivityForResult(i, CAMPO);
                } catch (Exception e) { jogando = false; js("VC.ponte.resultado({falhou:true})"); }
            });
        }
        @JavascriptInterface public String controle() { return Controle.nome(); }
        @JavascriptInterface public String pasta() { return pasta.getAbsolutePath() + "/"; }
        @JavascriptInterface public void arquivo(String n, String d) { try (FileOutputStream o = new FileOutputStream(new File(pasta, new File(n).getName()))) { o.write(Base64.decode(d, Base64.DEFAULT)); } catch (Exception e) { android.util.Log.e("CARREIRA", "arquivo " + n, e); } }
        @JavascriptInterface public void limpa(int ate) { // aparencias antigas: o motor ja soltou as de duas trocas atras
            File[] l = pasta.listFiles();
            if (l != null) for (File f : l) { String[] p = f.getName().split("[_.]"); try { if (Integer.parseInt(p[1]) < ate - 1) f.delete(); } catch (Exception ignored) {} }
        }
        @JavascriptInterface public String le(String k) {
            File f = new File(saves, k + ".json");
            if (!f.exists()) return "";
            try (InputStream i = new FileInputStream(f)) { byte[] b = new byte[(int) f.length()]; int n = 0; while (n < b.length) { int q = i.read(b, n, b.length - n); if (q < 0) break; n += q; } return new String(b, "UTF-8"); } catch (Exception e) { return ""; }
        }
        @JavascriptInterface public boolean grava(String k, String t) { // escreve ao lado e troca: um corte no meio nao estraga a carreira
            File f = new File(saves, k + ".json"), n = new File(saves, k + ".novo");
            try (FileOutputStream o = new FileOutputStream(n)) { o.write(t.getBytes("UTF-8")); o.getFD().sync(); } catch (Exception e) { return false; }
            return n.renameTo(f);
        }
        @JavascriptInterface public void apaga(String k) { new File(saves, k + ".json").delete(); }
        @JavascriptInterface public int qualidade() { return Qualidade.nivel(tela); }
        @JavascriptInterface public boolean qualidadeAuto() { return Qualidade.automatica(tela); }
        @JavascriptInterface public String medidas() {
            String m = Qualidade.medidas(tela);
            post(() -> ((android.content.ClipboardManager) tela.getSystemService(android.content.Context.CLIPBOARD_SERVICE)).setPrimaryClip(android.content.ClipData.newPlainText("Vida de Craque", m)));
            return m;
        }
        @JavascriptInterface public void poeQualidade(int n) { Qualidade.poe(tela, n); reabre(); }
        private void reabre() { post(() -> { tela.startActivity(new Intent(tela, SplashActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK)); }); }
        @JavascriptInterface public boolean cidadeAntiga() { return Qualidade.cidadeAntiga(tela); }
        @JavascriptInterface public void poeCidadeAntiga(boolean v) { Qualidade.poeCidadeAntiga(tela, v); reabre(); }
        @JavascriptInterface public void sair() { post(() -> { tela.finishAffinity(); }); }
        @JavascriptInterface public void creditos() { post(() -> tela.startActivity(new Intent(tela, CreditsActivity.class))); }
        @JavascriptInterface public void anota(String t) { android.util.Log.e("CARREIRA", t); }
    }
}
