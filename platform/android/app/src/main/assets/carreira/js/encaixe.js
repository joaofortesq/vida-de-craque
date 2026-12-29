// Encaixe: um palco só, medido pela área que o navegador realmente dá. Com o celular em pé, o palco gira e o jogo segue deitado.
// A interface inteira é desenhada num tamanho confortável e reduzida para caber; o 3D não passa por essa redução.
(() => {
const VC = window.VC, $ = VC.$, D = VC.tela = { w: 1, h: 1, s: 1, rot: false, W: 1 };
D.encaixa = () => {
  const e = document.documentElement, W = e.clientWidth || innerWidth, H = e.clientHeight || innerHeight, r = H > W * 1.05, p = $('#palco'), w = r ? H : W, h = r ? W : H, s = Math.max(.6, Math.min(1.35, h < 620 ? Math.max(h / 490, .6) : h / 860 < 1 ? 1 : h / 860));
  D.W = W; D.rot = r; D.s = s; D.w = w / s; D.h = h / s; p.style.width = D.w + 'px'; p.style.height = D.h + 'px'; p.style.transform = (r ? `translateX(${W}px) rotate(90deg) ` : '') + `scale(${s})`; p.classList.toggle('rot', r); p.style.setProperty('--u', Math.max(.8, Math.min(1.7, D.h / 390, D.w / 700)) + 'px'); p.style.setProperty('--k', 1 / s); if (VC.principal && VC.principal.tamanho) VC.principal.tamanho();
};
// Do dedo na tela para o ponto no palco, e a caixa de um elemento já nas medidas do palco
VC.pt = e => D.rot ? [e.clientY / D.s, (D.W - e.clientX) / D.s] : [e.clientX / D.s, e.clientY / D.s];
VC.caixa = el => { const r = el.getBoundingClientRect(), s = D.s; return D.rot ? { left: r.top / s, top: (D.W - r.right) / s, width: r.height / s, height: r.width / s, right: r.bottom / s, bottom: (D.W - r.left) / s } : { left: r.left / s, top: r.top / s, width: r.width / s, height: r.height / s, right: r.right / s, bottom: r.bottom / s }; };
let tz = 0; const de = () => { D.encaixa(); clearTimeout(tz); tz = setTimeout(D.encaixa, 260); }; addEventListener('resize', de); addEventListener('orientationchange', de); document.addEventListener('fullscreenchange', de); if (window.visualViewport) visualViewport.addEventListener('resize', de);
D.cheia = async () => { try { const d = document.documentElement; if (!document.fullscreenElement && d.requestFullscreen) await d.requestFullscreen({ navigationUI: 'hide' }); if (screen.orientation && screen.orientation.lock) await screen.orientation.lock('landscape'); } catch (e) {} };
for (const t of ['touchmove', 'gesturestart']) document.addEventListener(t, e => { if (!e.target.closest || !e.target.closest('.painel,.celular,.lado,.dialogo,#titulo,input,textarea')) e.preventDefault(); }, { passive: false });
D.encaixa();
})();
