// Cada lugar tem o seu som: fundos contínuos que se misturam pela posição e pela hora, e toques avulsos de vez em quando.
// Gravações CC0 em sons/, montadas por ferramentas/sons/faz_sons.py. Só carrega o que o lugar pede.
(() => {
const VC = window.VC, bufs = {}, pedindo = {}, fundos = {}, prox = {}; let ultima = '';
// fundo: [nome, volume]. toque: [nome, quantas gravações, volume, de quantos em quantos segundos (de, até)]
const SALAS = {
  casa: { f: { motor: .28 }, t: [['relogio', 1, .13, 4, 7], ['cao', 2, .09, 25, 60], ['louca', 4, .12, 14, 30]] },
  padaria: { f: { motor: .7, vozes: .16 }, t: [['louca', 4, .3, 3, 8], ['caixa', 1, .22, 14, 28], ['tesoura', 3, .1, 9, 18]] },
  restaurante: { f: { fritura: .7, vozes: .42 }, t: [['louca', 4, .34, 2, 6], ['riso', 2, .14, 14, 30], ['gole', 1, .12, 12, 26]] },
  loja: { f: { ar: .55, vozes: .12 }, t: [['caixa', 1, .24, 14, 30], ['porta', 1, .16, 22, 45]] },
  academia: { f: { ar: .75, vozes: .14 }, t: [['ferro', 3, .34, 2.5, 7]] },
  clinica: { f: { ar: .6 }, t: [['telefone', 1, .16, 16, 32], ['teclado', 1, .5, 8, 16], ['pagina', 2, .2, 10, 22]] },
  escola: { f: { vozes: .5 }, t: [['pagina', 2, .3, 4, 10], ['riso', 2, .16, 12, 26], ['sino', 2, .2, 45, 90]] },
  vestiario: { f: { ar: .4, vozes: .18, agua: .22 }, t: [['pingo', 2, .4, 6, 12], ['ferro', 3, .1, 9, 20], ['riso', 2, .13, 14, 30]] },
  tunel: { f: { vozes: .55, ar: .35 }, t: [['pingo', 2, .3, 8, 16]], abafa: 700 },
  barbearia: { f: { ar: .5, vozes: .16 }, t: [['tesoura', 3, .4, .7, 2.6], ['riso', 2, .13, 16, 34]] },
  fliper: { f: { vozes: .4, motor: .4 }, t: [['louca', 4, .16, 8, 18], ['riso', 2, .22, 9, 20]], maquinas: 1 },
  shopping: { f: { vozes: .8, ar: .35 }, t: [['aviso', 2, .24, 20, 42], ['riso', 2, .14, 12, 28], ['caixa', 1, .14, 10, 24]] },
  mercado: { f: { motor: .95, vozes: .26 }, t: [['caixa', 1, .24, 9, 20]], bipes: 1 },
  rodoviaria: { f: { diesel: .7, vozes: .45 }, t: [['aviso', 2, .34, 18, 38], ['buzina', 1, .1, 25, 50]] },
  agencia: { f: { ar: .55 }, t: [['teclado', 1, .8, 6, 13], ['telefone', 1, .2, 16, 34], ['pagina', 2, .2, 10, 22]] },
  sede: { f: { ar: .5 }, t: [['relogio', 1, .2, 4, 8], ['teclado', 1, .6, 9, 18], ['telefone', 1, .16, 22, 44]] }
};
const COM_SINETA = ['padaria', 'loja', 'barbearia', 'clinica', 'agencia', 'mercado'];
const pega = n => { if (bufs[n] || pedindo[n]) return bufs[n]; const s = VC.som.saida(); if (!s) return null; pedindo[n] = 1; fetch('sons/' + n + '.ogg').then(r => { if (!r.ok) throw Error('sem o som ' + n); return r.arrayBuffer(); }).then(b => s.ac.decodeAudioData(b)).then(b => { bufs[n] = b; }).catch(e => VC.anota(e, 'som')); return null; };
const perto = (x, z, l, r) => { const a = VC.mundo.locais[l]; return a ? VC.clamp(1 - VC.dist(x, z, a.x, a.z) / r, 0, 1) : 0; };

/** O que se ouve agora: { f: fundos, t: toques }. */
const cena = o => {
  if (o.modo === 'titulo' || o.modo === 'criador') return { f: { rua: .4, passaros: .3 }, t: [] };
  if (o.modo !== 'mundo') return { f: {}, t: [] };          // campo aberto: quem faz som é o motor
  const s = SALAS[o.area]; if (s) return s;
  const noite = o.min > 1110 || o.min < 330, tarde = o.min > 1320 || o.min < 330, pr = perto(o.x, o.z, 'praca', 26), va = perto(o.x, o.z, 'varzea', 34), ct = perto(o.x, o.z, 'ct', 26), bus = perto(o.x, o.z, 'rodoviaria', 26), com = Math.max(perto(o.x, o.z, 'shopping', 22), perto(o.x, o.z, 'restaurante', 20), perto(o.x, o.z, 'fliper', 16), perto(o.x, o.z, 'padaria', 14)), verde = Math.max(pr, va, ct);
  const jogo = !noite && Math.max(va, ct) > .25;
  return {
    f: { rua: (tarde ? .3 : noite ? .55 : .9) * (1 - verde * .6), agua: pr * .95, passaros: noite ? 0 : pr * .5 + Math.max(va, ct) * .15, grilos: noite ? .5 + verde * .4 : 0, vento: Math.max(va, ct) * .8, vozes: tarde ? 0 : com * .4 + pr * .14 + va * .28, diesel: bus * .75 },
    t: [...(noite ? [['cao', 2, .16, 9, 24]] : [['passaro', 3, .12, 8, 20], ['cao', 2, .13, 18, 45], ['campainha', 1, .1, 26, 60]]), ...(tarde ? [] : [['buzina', 1, .08, 16, 40]]), ...(pr > .3 && !tarde ? [['riso', 2, .14 * pr, 9, 22]] : []), ...(bus > .3 ? [['aviso', 2, .16 * bus, 18, 36]] : [])],
    bola: jogo ? Math.max(va, ct) : 0
  };
};
const solta = (n, v, t, a) => { const s = VC.som.saida(), b = pega(n); if (!s || !b || !s.toca) return false; const q = s.ac.createBufferSource(), g = s.ac.createGain(); q.buffer = b; q.playbackRate.value = .94 + Math.random() * .12; g.gain.value = v * (.75 + Math.random() * .5); let f = g; if (s.ac.createStereoPanner) { f = s.ac.createStereoPanner(); f.pan.value = Math.random() * 1.2 - .6; g.connect(f); } q.connect(g); f.connect(s.mestre); q.start(); return true; };
const vez = (k, de, ate, t) => { if (prox[k] === undefined) prox[k] = t + Math.random() * de; if (t < prox[k]) return false; prox[k] = t + de + Math.random() * (ate - de); return true; };
const passo = () => {
  const s = VC.som.saida(), o = VC.ponte && VC.ponte.onde && VC.ponte.onde(); if (!s || !o) return; const c = cena(o), t = s.ac.currentTime, ch = o.modo + o.area; if (ch !== ultima) { ultima = ch; for (const k in prox) delete prox[k]; }
  for (const n in c.f) if (c.f[n] > .01 && !fundos[n] && pega(n) && s.toca) { const q = s.ac.createBufferSource(), g = s.ac.createGain(), l = s.ac.createBiquadFilter(); q.buffer = bufs[n]; q.loop = true; g.gain.value = 0; l.type = 'lowpass'; l.frequency.value = c.abafa || 16000; q.connect(l).connect(g).connect(s.mestre); q.start(0, Math.random() * bufs[n].duration); fundos[n] = { q, g, l, v: 0, zero: 0 }; }
  for (const n in fundos) { const f = fundos[n], v = c.f[n] || 0; if (Math.abs(v - f.v) > .01 || (!v && f.v)) { f.v = v; f.g.gain.cancelScheduledValues(t); f.g.gain.setTargetAtTime(v, t, .35); f.l.frequency.setTargetAtTime(c.abafa || 16000, t, .2); } if (v) f.zero = t; else if (t - f.zero > 3) { f.q.stop(); f.q.disconnect(); delete fundos[n]; } }
  if (!s.toca) return; for (const [n, q, v, de, ate] of c.t) if (vez(n, de, ate, t)) { const i = n + Math.floor(Math.random() * q); if (!solta(i, v)) prox[n] = t + 1; }
  if (c.bola && vez('bola', 1.2, 4, t)) VC.som.toca('passe', 4, .16 * c.bola); if (c.bola > .4 && vez('juiz', 25, 60, t)) VC.som.toca('apitoCurto', 1, .08);
  if (c.maquinas && vez('maq', .5, 2.2, t)) { const b = [262, 330, 392, 523, 659][Math.floor(Math.random() * 5)]; for (let i = 0; i < 3; i++) VC.som.tom(b * [1, 1.25, 1.5][i], .09, .018, 'square', 0, i * .09); }
  if (c.bipes && vez('bipe', .8, 3.5, t)) VC.som.tom(1240, .07, .022, 'square');
};
VC.ambiente = { passo, cena, SALAS, tocando: () => Object.fromEntries(Object.entries(fundos).map(([n, f]) => [n, f.v])), entra(k) { if (!COM_SINETA.includes(k) || !solta('porta0', .3)) VC.som.tom(620, .12, .06, 'sine', 300); }, caixa() { solta('caixa0', .35); }, sineta() { solta('campainha0', .2); } };
setInterval(passo, 400);
})();
