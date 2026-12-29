// Núcleo: utilitários, entrada (teclado, mouse, toque), som e salvamento.
window.VC = window.VC || {};
(() => {
const VC = window.VC;
VC.VERSAO_SAVE = 1;
VC.clamp = (v, a, b) => Math.max(a, Math.min(b, v));
VC.lerp = (a, b, t) => a + (b - a) * t;
VC.rnd = (a = 1, b) => b === undefined ? Math.random() * a : a + Math.random() * (b - a);
VC.gauss = () => (Math.random() + Math.random() + Math.random() - 1.5) / 1.5;
VC.embaralha = a => { a = a.slice(); for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [a[i], a[j]] = [a[j], a[i]]; } return a; };
VC.um = a => a[Math.floor(Math.random() * a.length)];
VC.dist = (x1, z1, x2, z2) => Math.hypot(x1 - x2, z1 - z2);
VC.esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
VC.$ = s => document.querySelector(s);
VC.angulo = (a, b, t) => { let d = ((b - a + Math.PI) % (Math.PI * 2) + Math.PI * 2) % (Math.PI * 2) - Math.PI; return a + d * t; };
VC.hora = m => { m = Math.floor(m) % 1440; return String(Math.floor(m / 60)).padStart(2, '0') + ':' + String(m % 60).padStart(2, '0'); };
VC.reais = v => 'R$ ' + Math.round(v).toLocaleString('pt-BR');
VC.toque = matchMedia('(pointer:coarse)').matches || 'ontouchstart' in window;

// ---------- Entrada ----------
const inp = VC.input = { x: 0, z: 0, correr: false, teclas: {}, apertou: {}, soltou: {}, gira: 0, zoom: 0, joy: null, travado: false, clique: null };
const MAPA = { KeyW: 'cima', ArrowUp: 'cima', KeyS: 'baixo', ArrowDown: 'baixo', KeyA: 'esq', ArrowLeft: 'esq', KeyD: 'dir', ArrowRight: 'dir',
  ShiftLeft: 'correr', ShiftRight: 'correr', KeyE: 'agir', Enter: 'agir', KeyF: 'bike', Tab: 'celular', KeyC: 'celular', KeyJ: 'passe', KeyK: 'chute', KeyL: 'lanca', KeyI: 'enfia', KeyQ: 'troca', Space: 'finta',  KeyR: 'giraD', Escape: 'esc', KeyM: 'mapa' };
const digitando = e => /INPUT|TEXTAREA|SELECT/.test(e.target.tagName);
addEventListener('keydown', e => {
  const k = e.code === 'KeyQ' && VC.modo !== 'jogo' ? 'giraE' : MAPA[e.code]; if (!k || digitando(e)) return;
  if (e.target.tagName === 'BUTTON' && (e.code === 'Enter' || e.code === 'Space' || e.code === 'Tab')) return;
  if (VC.ui && VC.ui.bloqueado() && k !== 'esc' && k !== 'celular') return;
  if (VC.modo === 'mundo' || VC.modo === 'jogo') e.preventDefault();
  if (!inp.teclas[k]) inp.apertou[k] = true; inp.teclas[k] = true;
});
addEventListener('keyup', e => { const k = e.code === 'KeyQ' && VC.modo !== 'jogo' ? 'giraE' : MAPA[e.code]; if (!k) return; if (inp.teclas[k]) inp.soltou[k] = true; inp.teclas[k] = false; });
addEventListener('blur', () => { inp.teclas = {}; inp.joy = null; });
inp.botao = (k, on) => { if (on) { if (!inp.teclas[k]) inp.apertou[k] = true; inp.teclas[k] = true; } else { if (inp.teclas[k]) inp.soltou[k] = true; inp.teclas[k] = false; } };
inp.ler = () => {
  const t = inp.teclas; let x = (t.dir ? 1 : 0) - (t.esq ? 1 : 0), z = (t.baixo ? 1 : 0) - (t.cima ? 1 : 0);
  const q = inp.joy || inp.pad; if (q) { x = q.x; z = q.y; }
  const m = Math.hypot(x, z); if (m > 1) { x /= m; z /= m; }
  inp.x = x; inp.z = z; inp.forca = Math.min(1, m); inp.correr = !!t.correr || !!(inp.joy && inp.joy.f > .82);
};
inp.gestos = [];
inp.fimQuadro = () => { inp.apertou = {}; inp.soltou = {}; inp.gira = 0; inp.zoom = 0; inp.clique = null; };

// ---------- Som: gravações curtas de verdade (js/dados/sons.js), com volume, tom e lado variando a cada toque ----------
let ac = null, mestre = null, fundo = null; const buf = {}, ult = {};
const abre = () => { const S = window.VC_SONS || {}; for (const k in S) { const b = Uint8Array.from(atob(S[k]), c => c.charCodeAt(0)).buffer; try { const p = ac.decodeAudioData(b, r => { buf[k] = r; if (k === 'campo') VC.som.ambiente(); }, () => {}); p && p.catch && p.catch(() => {}); } catch (e) {} } window.VC_SONS = null; };
const toca = (k, n, v = 1, o = {}) => { if (!ac || ac.state !== 'running' || !VC.som.ligado) return; const t = ac.currentTime; if (o.min && t - (ult[k] || -9) < o.min) return; ult[k] = t; let i = n > 1 ? Math.floor(Math.random() * n) : ''; if (n > 1 && i === ult[k + 'i']) i = (i + 1) % n; ult[k + 'i'] = i; const b = buf[k + i]; if (!b) return; const s = ac.createBufferSource(), g = ac.createGain(); s.buffer = b; s.playbackRate.value = (o.tom || 1) * (1 + (Math.random() - .5) * (o.var ?? .1)); g.gain.value = v; s.connect(g); let f = g; if (ac.createStereoPanner && VC.som.lado) { const p = ac.createStereoPanner(); p.pan.value = VC.clamp(VC.som.lado(), -.7, .7); g.connect(p); f = p; } f.connect(mestre); s.start(t + (o.atraso || 0)); };
VC.anota = (e, onde) => { console.warn(onde, e && e.stack || e); if (window.Nativo) Nativo.anota(String(onde) + ': ' + String(e && e.stack || e).slice(0, 400)); };
addEventListener('error', e => VC.anota(e.error || e.message, 'jogo')); addEventListener('unhandledrejection', e => VC.anota(e.reason, 'jogo'));
VC.som = {
  ligado: true, lado: null,
  iniciar() { if (ac) { if (ac.state !== 'running' && ac.resume) ac.resume(); return; } try { ac = new (window.AudioContext || window.webkitAudioContext)(); const k = ac.createDynamicsCompressor(); k.threshold.value = -14; k.ratio.value = 4; k.attack.value = .003; k.release.value = .12; mestre = ac.createGain(); mestre.gain.value = this.ligado ? .95 : 0; mestre.connect(k).connect(ac.destination); abre(); ac.resume && ac.resume(); } catch (e) { ac = null; } },
  liga(on) { this.ligado = on; if (mestre) mestre.gain.value = on ? .95 : 0; },
  ambiente() { if (!ac || fundo || !buf.campo) return; fundo = ac.createBufferSource(); fundo.buffer = buf.campo; fundo.loop = true; const g = ac.createGain(); g.gain.value = .2; fundo.connect(g).connect(mestre); fundo.start(); },
  chute(f = 1) { toca('chute', 4, .45 + f * .55, { tom: 1.08 - f * .14 }); }, passe(f = 1) { toca('passe', 4, .35 + f * .4, { tom: 1.1 - f * .12 }); }, toque(f = 1) { toca('toque', 3, .55 * f, { min: .07, var: .22 }); }, quica(v) { toca('quica', 2, Math.min(.8, v * .11), { min: .08 }); },
  passo(f = 1) { toca('passo', 5, .3 * f, { var: .24, min: .1 }); }, luva() { toca('luva', 2, .9); }, trave() { toca('trave', 2, .9, { var: .04 }); }, rede() { toca('rede', 2, .85); }, grama() { toca('grama', 1, .8); },
  apito(longo) { toca(longo ? 'apitoFim' : 'apito', 1, .42, { var: .02 }); }, gol(deles) { if (!deles) toca('gol', 1, .75, { var: .04, atraso: .12 }); }, bom() { toca('palmas', 1, .5, { min: 2.2, var: .08 }); }, ruim() {}, uh() {}, clique() { toca('toque', 3, .5, { tom: 1.5 }); }, torcida() {},
  alternar() { this.liga(!this.ligado); try { localStorage.setItem('vidadecraque.som', this.ligado ? '1' : '0'); } catch (e) {} return this.ligado; },
  pisa(f = 1) { toca('calcada', 4, .34 * f, { var: .2, min: .12 }); }, buzina() { for (const [f, a] of [[392, 0], [494, 0]]) this.tom(f, .42, .07, 'sawtooth', f, a); },
  tom(f, d = .1, v = .15, tipo = 'sine', f2, atraso = 0) { if (!ac || !this.ligado) return; const t = ac.currentTime + atraso, o = ac.createOscillator(), g = ac.createGain(); o.type = tipo; o.frequency.setValueAtTime(f, t); if (f2) o.frequency.exponentialRampToValueAtTime(f2, t + d); g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.001, t + d); o.connect(g).connect(mestre); o.start(t); o.stop(t + d + .02); },
  chuva(v) { if (!ac) return; if (!this._ch) { if (v < .02) return; const n = ac.sampleRate * 2, b = ac.createBuffer(1, n, ac.sampleRate), c = b.getChannelData(0); for (let i = 0; i < n; i++) c[i] = Math.random() * 2 - 1; const s = ac.createBufferSource(), f = ac.createBiquadFilter(), g = ac.createGain(); s.buffer = b; s.loop = true; f.type = 'lowpass'; f.frequency.value = 2400; g.gain.value = 0; s.connect(f).connect(g).connect(mestre); s.start(); this._ch = g; } this._ch.gain.value = v * .07; }
};
try { if (localStorage.getItem('vidadecraque.som') === '0') VC.som.ligado = false; } catch (e) {}

// ---------- Salvamento: 3 vagas, no navegador, com versão ----------
const CH = i => 'vidadecraque.carreira.' + i;
const memoria = {}, disco = window.Nativo ? { getItem: k => Nativo.le(k) || null, setItem: (k, t) => { if (!Nativo.grava(k, t)) throw 0; }, removeItem: k => Nativo.apaga(k) } : localStorage;
VC.save = {
  ler(i) { let t = memoria[i]; try { t = disco.getItem(CH(i)) || t; } catch (e) {} if (!t) return null; try { return VC.save.migrar(JSON.parse(t)); } catch (e) { return null; } },
  gravar(S) { if (!S) return false; S.salvoEm = Date.now(); const t = JSON.stringify(S); memoria[S.vaga] = t; try { disco.setItem(CH(S.vaga), t); return true; } catch (e) { return false; } },
  apagar(i) { delete memoria[i]; try { disco.removeItem(CH(i)); } catch (e) {} },
  // Cada versão nova do save acrescenta um passo aqui; carreiras antigas continuam abrindo.
  migrar(S) { if (!S || !S.v || S.v > VC.VERSAO_SAVE || !S.at || !S.attrs) return null; return S; },
  codigo(S) { const c = JSON.parse(JSON.stringify(S)); c.at.foto = null; return 'VC1.' + btoa(unescape(encodeURIComponent(JSON.stringify(c)))); },
  deCodigo(t) { try { t = t.trim(); if (!t.startsWith('VC1.')) return null; const S = VC.save.migrar(JSON.parse(decodeURIComponent(escape(atob(t.slice(4)))))); return S && VC.dados.valida(S) ? S : null; } catch (e) { return null; } }
};
})();
