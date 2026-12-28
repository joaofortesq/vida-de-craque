import { createRequire } from 'module'; import fs from 'fs'; const require = createRequire('/opt/npm-tools/node_modules/'); const { chromium } = require('playwright');
const SAI = '/home/claude/conv4/saida/'; fs.mkdirSync(SAI, { recursive: true });
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--allow-file-access-from-files'] });
const p = await b.newPage({ viewport: { width: 640, height: 360 } }); p.on('pageerror', e => console.log('ERRO', e.message)); p.on('console', m => console.log('C', m.text().slice(0, 1500)));
await p.goto('file:///home/claude/jogo/index.html'); await p.waitForFunction(() => window.VC && VC.principal && document.querySelector('#titulo'), null, { timeout: 240000 });
await p.exposeFunction('grava', (n, s) => { fs.writeFileSync(SAI + n, Buffer.from(s, 'base64')); });
await p.evaluate(async () => {
  const b64 = u8 => { let s = ''; for (let i = 0; i < u8.length; i += 32768) s += String.fromCharCode.apply(null, u8.subarray(i, i + 32768)); return btoa(s); }; window.b64 = b64;
  const T = THREE, W = VC.mundo, cena = W.cena, SP = VC.texturas.S; cena.updateMatrixWorld(true);
  const tri = []; // P[9] N[9] C[9] S
  const grupos = {}; const nm = new T.Matrix3(), v = new T.Vector3(), info = {};
  const poe = (k, m, mw, cor) => { const g = m.geometry, p = g.attributes.position, n = g.attributes.normal, u = g.attributes.uv, c = g.attributes.color, a = g.attributes.aS, ix = g.index; const q = grupos[k] = grupos[k] || { P: [], N: [], C: [], S: [], U: [], I: [], tex: null }; const b0 = q.P.length / 3; nm.getNormalMatrix(mw);
    for (let i = 0; i < p.count; i++) { v.fromBufferAttribute(p, i).applyMatrix4(mw); q.P.push(v.x, v.y, v.z); v.fromBufferAttribute(n, i).applyMatrix3(nm).normalize(); q.N.push(v.x, v.y, v.z); if (cor) q.C.push(cor.r, cor.g, cor.b); else if (c) q.C.push(c.getX(i), c.getY(i), c.getZ(i)); else q.C.push(1, 1, 1); q.S.push(a ? a.getX(i) : 0); q.U.push(u ? u.getX(i) : 0, u ? u.getY(i) : 0); }
    if (ix) for (let i = 0; i < ix.count; i++) q.I.push(b0 + ix.getX(i)); else for (let i = 0; i < p.count; i++) q.I.push(b0 + i); };
  const texs = new Map(); let nt = 0; const nomeTex = t => { if (!texs.has(t)) texs.set(t, 't' + nt++); return texs.get(t); };
  cena.traverse(m => { if (!m.geometry || m.isSkinnedMesh) return; const g = m.geometry; g.computeBoundingBox(); const bx = g.boundingBox.clone().applyMatrix4(m.matrixWorld); const fora = m.isInstancedMesh || bx.min.x < 300; if (!fora) return;
    const mt = m.material.type; const d = [m.type, mt, m.isInstancedMesh ? m.count : 1, g.attributes.position.count, [bx.min.x, bx.min.y, bx.min.z, bx.max.x, bx.max.y, bx.max.z].map(x => x.toFixed(0)).join(' ')].join('|');
    if (m.isLine) { if (!m.isLineSegments) return; const p = g.attributes.position, q = grupos.fio = grupos.fio || { P: [], N: [], C: [], S: [], U: [], I: [] }; for (let i = 0; i < p.count; i += 2) { const A = new T.Vector3().fromBufferAttribute(p, i).applyMatrix4(m.matrixWorld), B = new T.Vector3().fromBufferAttribute(p, i + 1).applyMatrix4(m.matrixWorld); const e = .012, n0 = q.P.length / 3; for (const [o, s] of [[A, -1], [B, -1], [B, 1], [A, 1]]) { q.P.push(o.x, o.y + s * e, o.z); q.N.push(0, 1, 0); q.C.push(.03, .03, .03); q.S.push(38); q.U.push(0, 0); } q.I.push(n0, n0 + 1, n0 + 2, n0, n0 + 2, n0 + 3); } console.log('fio ' + d); return; }
    if (m.isInstancedMesh) { if (!m.material.map || mt !== 'MeshStandardMaterial') { console.log('pula ' + d); return; } const k = 'x' + nomeTex(m.material.map), M = new T.Matrix4(), co = new T.Color(1, 1, 1); for (let i = 0; i < m.count; i++) { m.getMatrixAt(i, M); if (m.instanceColor) m.getColorAt(i, co); poe(k, m, M, co.clone()); } return; }
    if (mt === 'MeshLambertMaterial' && g.attributes.aS && !m.material.map) { if (bx.max.x - bx.min.x > 0) poe('cor', m, m.matrixWorld); return; }
    if (m.material.map && g.attributes.uv) { poe((g.attributes.aS ? 's' : 'p') + nomeTex(m.material.map), m, m.matrixWorld); if (!g.attributes.aS) console.log('placa ' + d); return; }
    console.log('pula ' + d); });
  for (const [t, n] of texs) { const i = t.image; if (!i) { console.log('sem imagem ' + n); continue; } const c = document.createElement('canvas'); c.width = i.width; c.height = i.height; const g = c.getContext('2d'); g.drawImage(i, 0, 0); console.log(n + ' ' + i.width + 'x' + i.height + ' flip ' + t.flipY); await grava(n + '.png', c.toDataURL('image/png').split(',')[1]); }
  for (const k in grupos) { const q = grupos[k]; const f = (a, T0) => new Uint8Array(new T0(a).buffer); await grava(k + '.P', b64(f(q.P, Float32Array))); await grava(k + '.N', b64(f(q.N, Float32Array))); await grava(k + '.C', b64(f(q.C, Float32Array))); await grava(k + '.S', b64(f(q.S, Float32Array))); await grava(k + '.U', b64(f(q.U, Float32Array))); await grava(k + '.I', b64(f(q.I, Uint32Array))); console.log(k, q.P.length / 3, q.I.length / 3); }
  const s = {}; grupos.cor.S.forEach(x => s[x] = (s[x] || 0) + 1); console.log(JSON.stringify(s)); await grava('solidos.json', btoa(JSON.stringify(W.solidos.filter(s => s[0] < 300).map(s => s.map(x => +x.toFixed(3)))))); console.log(JSON.stringify(W.locais).slice(0, 1500));
  { const im = VC.texturas.uniformes.uAO.value.image; await grava('ao.r', b64(im.data)); console.log('ao', im.width, im.height); }
});
await b.close();
