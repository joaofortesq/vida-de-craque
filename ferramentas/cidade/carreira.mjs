// Mapa e peças de aparência usados pela carreira (assets/carreira)
import { createRequire } from 'module'; import fs from 'fs'; const require = createRequire('/opt/npm-tools/node_modules/'); const { chromium } = require('playwright');
const SAI = '/home/claude/vida-de-craque-repo/platform/android/app/src/main/assets/carreira/';
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--allow-file-access-from-files'] });
const p = await b.newPage({ viewport: { width: 640, height: 360 } }); p.on('pageerror', e => console.log('ERRO', e.message));
await p.addInitScript(() => { let g; Object.defineProperty(window, 'VC_GENTE_BIN', { set(v) { g = v; window.COPIA = v || window.COPIA; }, get() { return g; } }); });
await p.goto('file:///home/claude/jogo/index.html'); await p.waitForFunction(() => window.VC && VC.principal && document.querySelector('#titulo'), null, { timeout: 240000 });
const r = await p.evaluate(async () => {
  const lim = (k, v) => typeof v === 'number' ? Math.round(v * 1000) / 1000 : v, I = VC.interiores, W = VC.mundo, areas = {}; for (const k in I.areas) { const { porta, ...a } = I.areas[k]; areas[k] = JSON.parse(JSON.stringify(a, lim)); }
  const D = window.VC_GENTE, u = Uint8Array.from(atob(window.COPIA), k => k.charCodeAt(0)), bin = await new Response(new Blob([u]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer();
  const CAB = { raspado: ['Sports_Male_02'], curto: ['Male_Child_01'], topete: ['Male_Adult_01'], black: ['Male_Adult_04', 'cab_black'], cacheado: ['Male_Adult_06'], moicano: ['Male_Adult_16'], longo: ['Male_Adult_10'], trancas: ['Sports_Male_03', 'cab_dread'] };
  const corpos = ['Male_Adult_01', ...new Set(Object.values(VC.dados.ROUPAS).map(r => r.av).filter(Boolean))], bl = []; let o = 0; const poe = (r, T) => { const a = new Uint8Array(new T(bin, r[0], r[1]).slice().buffer); while (o % 4) { bl.push(new Uint8Array(1)); o++; } const i = o; bl.push(a); o += a.length; return [i, r[1]]; };
  const parte = (av, q) => { const P = D.av[av].parts[q], l = P.lod[0]; return { n: P.n, p: poe(P.p, Int16Array), no: poe(P.no, Int8Array), uv: poe(P.uv, Int16Array), si: poe(P.si, Uint8Array), sw: poe(P.sw, Uint8Array), i: l.map(q => q[1] ? poe(q, Uint16Array) : null) }; };
  const av = {}, tex = {}, G = window.VC_GTEX; const usa = (n, s) => { if (s) tex[n] = s; };
  for (const k of corpos) { const A = D.av[k]; av[k] = { alt: A.alt, loc: A.loc.map(l => l.slice(0, 3)), inv: poe(A.inv, Float32Array), corpo: parte(k, 'corpo') }; usa(k + '_b', G[k].b); }
  for (const h in CAB) { const [k, t] = CAB[h]; av[k] ||= { alt: D.av[k].alt, inv: poe(D.av[k].inv, Float32Array) }; av[k].cabeca = parte(k, 'cabeca'); usa(k + '_c', t ? G[t] : G[k].c); usa(k + '_o', G[k].o); usa(k + '_h', G.hm[k]); }
  const pele = {}, hl = {}; for (const k in av) { pele[k] = window.VC_GPELE[k]; hl[k] = G.hl[k]; }
  const tudo = new Uint8Array(o); let q = 0; for (const x of bl) { tudo.set(x, q); q += x.length; } let s = ''; for (let i = 0; i < tudo.length; i += 32768) s += String.fromCharCode.apply(null, tudo.subarray(i, i + 32768));
  return { mapa: JSON.stringify({ locais: W.locais, areas, postes: W.postes, elenco: VC.elenco }, lim), idx: JSON.stringify({ av, cab: CAB, pele, hl, tex: Object.keys(tex).map(k => [k, /image\/(\w+)/.exec(tex[k])[1]]) }), bin: btoa(s), tex };
});
fs.writeFileSync(SAI + 'js/mapa.js', '// Lugares, salas e gente da cidade. Gerado por ferramentas/cidade/carreira.mjs\nwindow.VC_MAPA = ' + r.mapa + ';\nwindow.VC_CORPO = ' + r.idx + ';\n'); fs.writeFileSync(SAI + 'corpo/corpo.bin', Buffer.from(r.bin, 'base64'));
for (const k in r.tex) { const m = /image\/(\w+);base64,(.*)/s.exec(r.tex[k]); fs.writeFileSync(`${SAI}corpo/${k}.${m[1]}`, Buffer.from(m[2], 'base64')); }
await b.close();
