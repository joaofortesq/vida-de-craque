// Aparência do atleta: junta corpo, cabeça, pele, cabelo, roupa e caricatura num pacote que o motor desenha.
// As contas de cor são as mesmas da versão de navegador, só que feitas uma vez na textura, e não a cada quadro.
(() => {
const VC = window.VC, C = window.VC_CORPO, N = window.VC_ATLETA, RN = window.VC_ROUPAS, A = VC.aparencia = {}; const c = VC.clamp; let bin = null, binA = null, binR = null; Object.assign(C.av, RN.av); Object.assign(C.pele, RN.pele); C.tex.push(...RN.tex); const imgs = {};
const LIN = new Float32Array(256); for (let i = 0; i < 256; i++) { const v = i / 255; LIN[i] = v <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4; }
const hex = h => [1, 3, 5].map(i => LIN[parseInt(h.slice(i, i + 2), 16)]), passo = (a, x) => x >= a ? 1 : 0, S = (a, b, x) => { x = c((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const ext = Object.fromEntries(C.tex), img = n => imgs[n] ||= new Promise((r, x) => { if (!ext[n]) return r(null); const i = new Image(); i.onload = () => r(i); i.onerror = () => x(new Error('imagem ' + n)); i.src = `corpo/${n}.${ext[n]}`; });
const tela = (w, h) => { const e = document.createElement('canvas'); e.width = w; e.height = h; return e; };
const pontos = (i, w, h) => { const e = tela(w, h), g = e.getContext('2d', { willReadFrequently: true }); g.drawImage(i, 0, 0, w, h); return [e, g, g.getImageData(0, 0, w, h)]; };
// tipo: 0 roupa pronta, 2 polo e bermuda, 3 cabeça, 4 fios. Guarda a raiz da cor linear, como as outras texturas da cidade
const pinta = (im, tipo, o, masc) => {
  const w = im.width, h = im.height, [e, g, D] = pontos(im, w, h), d = D.data, M = masc && pontos(masc, w, h)[2].data, P = o.tom, R = o.ref, rl = R[0] * .3 + R[1] * .6 + R[2] * .1, K = o.cabelo, temK = K && K[0] + K[1] + K[2] > .0005, HL = o.hl;
  for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < w; x++, i += 4) {
    if (tipo === 4 && d[i + 3] < 8) continue; const tx = (x + .5) / w, ty = (y + .5) / h; let r = LIN[d[i]], v = LIN[d[i + 1]], b = LIN[d[i + 2]]; const l = r * .3 + v * .6 + b * .1;
    if (tipo === 0) { const a1 = r / Math.max(R[0], .004), a2 = v / Math.max(R[1], .004), a3 = b / Math.max(R[2], .004), p = S(.42, .72, Math.min(a1, a2, a3) / Math.max(a1, a2, a3, .001)) * S(.12, .3, l / rl); r *= 1 + (P[0] - 1) * p; v *= 1 + (P[1] - 1) * p; b *= 1 + (P[2] - 1) * p; }
    else if (tipo === 2) {
      const cx = Math.min(tx, 1 - tx), ca = Math.max(passo(.32, cx) * passo(.02, ty) * passo(ty, .87), passo(cx, .305) * passo(.425, ty) * passo(ty, .625)), sh = passo(cx, .305) * passo(ty, .245), pe = (1 - ca) * (1 - sh) * (1 - passo(.86, ty) * passo(.2, cx)) * passo(cx, .31);
      if (ca) { const q = Math.pow(l / .5, .8); r = o.camisa[0] * q; v = o.camisa[1] * q; b = o.camisa[2] * q; } if (sh) { const q = l / .3; r = o.calcao[0] * q; v = o.calcao[1] * q; b = o.calcao[2] * q; } if (pe) { r *= P[0]; v *= P[1]; b *= P[2]; }
    } else if (tipo === 3) {
      const olho = Math.max(passo(.64, ty) * passo(tx, .16), passo(.83, ty) * passo(tx, .37)), hm = M ? M[i] / 255 * (1 - olho) : 0;
      if (!olho) { r *= P[0]; v *= P[1]; b *= P[2]; if (temK && hm) { const q = c(l / HL, .2, 2.6) * .95; r += (K[0] * q + l * .03 - r) * hm; v += (K[1] * q + l * .03 - v) * hm; b += (K[2] * q + l * .03 - b) * hm; } } else { r *= .68; v *= .68; b *= .68; }
    } else if (temK) { const q = c(l / HL, .25, 2.6) * .95; r = K[0] * q + l * .03; v = K[1] * q + l * .03; b = K[2] * q + l * .03; }
    d[i] = Math.sqrt(c(r, 0, 1)) * 255 + .5; d[i + 1] = Math.sqrt(c(v, 0, 1)) * 255 + .5; d[i + 2] = Math.sqrt(c(b, 0, 1)) * 255 + .5;
  }
  g.putImageData(D, 0, 0); return e;
};
const inv4 = m => { // só rotação, escala e posição; colunas, como no three
  const a = m[0], b = m[4], d = m[8], e = m[1], f = m[5], g = m[9], h = m[2], i = m[6], j = m[10], D = a * (f * j - g * i) - b * (e * j - g * h) + d * (e * i - f * h), k = 1 / D, o = [(f * j - g * i) * k, (g * h - e * j) * k, (e * i - f * h) * k, 0, (d * i - b * j) * k, (a * j - d * h) * k, (b * h - a * i) * k, 0, (b * g - d * f) * k, (d * e - a * g) * k, (a * f - b * e) * k, 0, 0, 0, 0, 1];
  o[12] = -(o[0] * m[12] + o[4] * m[13] + o[8] * m[14]); o[13] = -(o[1] * m[12] + o[5] * m[13] + o[9] * m[14]); o[14] = -(o[2] * m[12] + o[6] * m[13] + o[10] * m[14]); return o; };
const mul = (a, b) => { const o = new Array(16).fill(0); for (let q = 0; q < 4; q++) for (let r = 0; r < 4; r++) for (let k = 0; k < 4; k++) o[q * 4 + r] += a[k * 4 + r] * b[q * 4 + k]; return o; };
const ossos = av => { const u = av === 'uniforme', [i, n] = u ? N.inv : C.av[av].inv, f = new Float32Array((u ? binA : C.av[av].novo ? binR : bin).slice(i, i + n * 4)), l = []; for (let k = 0; k < n / 16; k++) l.push(Array.from(f.subarray(k * 16, k * 16 + 16))); return l; };
// Geometria crua de uma peça: posição, normal, uv, ossos e pesos
// Com 'uniforme' as peças vêm do corpo de jogo, o mesmo que o campo usa
const peca = (av, q, un) => { const p = !un ? C.av[av][q] : q === 'corpo' ? N.corpo : N.cab[av], bn = un ? binA : C.av[av].novo ? binR : bin, t = (r, T, b) => new T(bn.slice(r[0], r[0] + r[1] * b)); return { n: p.n, p: Float32Array.from(t(p.p, Int16Array, 2), x => x / 12000), no: Float32Array.from(t(p.no, Int8Array, 1), x => x / 127), uv: Float32Array.from(t(p.uv, Int16Array, 2), x => x / 8000), si: t(p.si, Uint8Array, 1), sw: t(p.sw, Uint8Array, 1), i: p.i.map(r => r ? t(r, Uint16Array, 2) : null) }; };
const malha = (g, idx, corr) => { // só os vértices usados, com três ossos por vértice, no sistema do motor
  const novo = new Map(), id = new Uint32Array(idx.length), v = []; for (let k = 0; k < idx.length; k++) { const a = idx[k]; let j = novo.get(a); if (j === undefined) { j = novo.size; novo.set(a, j); const w = [0, 1, 2, 3].map(z => [g.si[a * 4 + z], g.sw[a * 4 + z] / 255]).sort((x, y) => y[1] - x[1]).slice(0, 3), s = w[0][1] + w[1][1] + w[2][1] || 1; let P = [g.p[a * 3], g.p[a * 3 + 1], g.p[a * 3 + 2]], N = [g.no[a * 3], g.no[a * 3 + 1], g.no[a * 3 + 2]];
      if (corr) { const o = [0, 0, 0], n = [0, 0, 0]; for (const [b, q] of w) { const m = corr[b], z = q / s; for (let r = 0; r < 3; r++) { o[r] += (m[r] * P[0] + m[4 + r] * P[1] + m[8 + r] * P[2] + m[12 + r]) * z; n[r] += (m[r] * N[0] + m[4 + r] * N[1] + m[8 + r] * N[2]) * z; } } P = o; N = n; } const nl = Math.hypot(...N) || 1;
      v.push(P[0], -P[2], P[1], N[0] / nl, -N[2] / nl, N[1] / nl, g.uv[a * 2], 1 - g.uv[a * 2 + 1], w[0][0], w[1][0], w[2][0], w[0][1] / s, w[1][1] / s, w[2][1] / s); } id[k] = j; } return { v: new Float32Array(v), id }; };
let vez = 0, fila = Promise.resolve();
A.prepara = async () => { if (!bin) bin = await (await fetch('corpo/corpo.bin')).arrayBuffer(); if (!binA) binA = await (await fetch('corpo/atleta.bin')).arrayBuffer(); if (!binR) binR = await (await fetch('corpo/roupas.bin')).arrayBuffer(); };
A.pacote = async (at, look) => {
  at = { ...at, camisa: at.camisa || '#ffc928', bermuda: at.bermuda || '#22345f', chuteira: at.chuteira || '#f4f1e6' };
  await A.prepara(); const D = VC.dados, roupa = D.ROUPAS[look] || {}, un = !!roupa.uniforme, corpo = un ? 'uniforme' : roupa.av || 'Male_Adult_01', cab = (C.cab[at.cabelo] || C.cab.curto)[0], B = un ? N : C.av[corpo], pele = hex(at.pele), tom = av => pele.map((x, i) => c(x / C.pele[av][i], .1, 10)), kc = hex(at.corCabelo || '#17110d');
  const alt = (at.altura || 172) / 100, esc = alt / Math.min(B.alt, 1.81), larg = c(Math.sqrt((at.peso || 64) / (alt * alt) / 22), .9, 1.13);
  const ic = ossos(corpo), ih = ossos('uniforme'), corr = un ? null : ih.map((m, i) => mul(inv4(ic[i]), m)), gc = peca(corpo, 'corpo', un), gh = VC.caricatura.moldaP(peca(cab, 'cabeca', 1), at.forma); // estas cabeças têm a base do pescoço inteira: nenhuma gola fica com vão
  const kx = 1.02 + (at.exagero || 0) * .2, J = inv4(ih[6]); for (let i = 0; i < gh.n; i++) { let w = 0; for (let z = 0; z < 4; z++) if (gh.si[i * 4 + z] === 6 || gh.si[i * 4 + z] === 7) w += gh.sw[i * 4 + z] / 255; if (w) for (let z = 0; z < 3; z++) gh.p[i * 3 + z] += (gh.p[i * 3 + z] - J[12 + z]) * (kx - 1) * w; }
  const [tb, tc, to, th] = await Promise.all([un ? null : img(corpo + '_b'), img(cab + '_c'), img(cab + '_o'), img(cab + '_h')]), l = [], base = VC.fotoImg && at.foto ? VC.rostoCaricatura(tc, VC.fotoImg, C.pele[cab]) : tc;
  if (un) l.push([malha(gc, gc.i[0]), `@uniforme:${roupa.uniforme(at)}:${at.pele}`]); // o motor pinta a folha com as cores do clube
  else l.push([malha(gc, gc.i[0]), pinta(tb, roupa.av ? 0 : 2, { tom: tom(corpo), ref: C.pele[corpo], camisa: hex(at.camisa), calcao: hex(at.bermuda) }).toDataURL('image/jpeg', .93), 'jpg']);
  const ti = pinta(base, 3, { tom: tom(cab), ref: C.pele[cab], cabelo: kc, hl: C.hl[cab] || .04 }, th).toDataURL('image/jpeg', .93); l.push([malha(gh, gh.i[0], corr), ti, 'jpg']);
  if (gh.i[1]) { const f = new Uint16Array(gh.i[1].length * 2); f.set(gh.i[1]); for (let k = 0; k < gh.i[1].length; k += 3) { f[gh.i[1].length + k] = gh.i[1][k]; f[gh.i[1].length + k + 1] = gh.i[1][k + 2]; f[gh.i[1].length + k + 2] = gh.i[1][k + 1]; } l.push(to ? [malha(gh, f, corr), pinta(to, 4, { tom: [1, 1, 1], ref: [1, 1, 1], cabelo: kc, hl: C.hl[cab] || .04 }).toDataURL('image/png'), 'png'] : [malha(gh, gh.i[1], corr), ti, 'jpg']); }
  return { l, ic, loc: B.loc, esc: [esc * larg, esc * larg, esc] };
};
// Grava no formato VDP6 (o mesmo de media/cidade/gente.bin, com um corpo só). pasta: onde o motor acha as texturas
A.arquivo = (p, pasta, n) => {
  const pt = [], u = new TextEncoder(), i32 = (...a) => pt.push(new Uint8Array(new Int32Array(a).buffer)), f32 = a => pt.push(new Uint8Array(Float32Array.from(a).buffer)); pt.push(u.encode('VDP6')); i32(0); f32([p.loc[1][1], ...p.esc]); for (const q of p.loc) f32([q[0], -q[2], q[1]]);
  for (const e of p.ic) { const m = r => k => e[k * 4 + r], L = [m(0), k => -e[k * 4 + 2], m(1), m(3)]; const o = []; for (let r = 0; r < 4; r++) o.push(L[r](0), -L[r](2), L[r](1), L[r](3)); f32(o); }
  i32(p.l.length); const tex = []; p.l.forEach(([m, d, x], k) => { const nome = `eu_${n}_${k}.${x}`, q = new Uint8Array(160); q.set(u.encode(x ? pasta + nome : d)); pt.push(q); i32(m.v.length / 14, m.id.length); pt.push(new Uint8Array(m.v.buffer), new Uint8Array(m.id.buffer)); if (x) tex.push([nome, d.slice(d.indexOf(',') + 1)]); });
  const t = new Uint8Array(pt.reduce((s, q) => s + q.length, 0)); let o = 0; for (const q of pt) { t.set(q, o); o += q.length; } return { bin: t, tex };
};
const grava = a => { for (const [n, d] of a.tex) VC.ponte.nat.arquivo(n, d); let s = ''; for (let i = 0; i < a.bin.length; i += 32766) s += btoa(String.fromCharCode.apply(null, a.bin.subarray(i, i + 32766))); return s; };
// O seu atleta para o campo: o mesmo rosto, cabelo, caricatura e tom de pele, no corpo de uniforme. Só refaz se algo mudou
let chaveC = ''; A.campo = at => { const cp = JSON.parse(JSON.stringify(at)), k = JSON.stringify([cp, !!VC.fotoImg]); return fila = fila.then(async () => { const pasta = VC.ponte.nat.pasta(); if (k !== chaveC) { const a = A.arquivo(await A.pacote(cp, 'uniforme'), pasta, 'campo'); VC.ponte.nat.arquivo('eu_campo.bin', grava(a)); chaveC = k; } return pasta + 'eu_campo.bin'; }).catch(e => { VC.anota(e, 'aparência no campo'); return ''; }); };
// Pedidos em sequência rápida (arrastando um controle deslizante): só o último é montado
A.veste = (at, look) => { const eu = ++vez, cp = JSON.parse(JSON.stringify(at)); return fila = fila.then(async () => { if (eu !== vez) return; const p = await A.pacote(cp, look); if (eu !== vez) return; const pasta = VC.ponte.nat.pasta(), a = A.arquivo(p, pasta, eu); VC.ponte.nat.arquivo(`eu_${eu}.bin`, grava(a)); VC.ponte.ordem('corpo', `${pasta}eu_${eu}.bin`, 1, 1); VC.ponte.nat.limpa(eu - 1); }).catch(e => VC.anota(e, 'aparência')); };
})();
