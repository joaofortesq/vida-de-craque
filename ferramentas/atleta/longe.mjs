// Malha simples dos moradores da cidade para quando estao longe: indices sobre os mesmos vertices de gente.bin
// uso: node longe.mjs <pasta com meshoptimizer>
import { createRequire } from 'module'; import fs from 'fs';
const req = createRequire(process.argv[2]), { MeshoptSimplifier: MS } = await import(req.resolve('meshoptimizer')); await MS.ready;
const P = new URL('../../platform/android/app/src/main/assets/media/cidade/', import.meta.url).pathname, f = fs.readFileSync(P + 'gente.bin'); let o = 4; const I = () => (o += 4, f.readInt32LE(o - 4));
const no = I(), nc = I(); o += no * 4; for (let c = 0; c < nc; c++) { const n = I(); o += n * (no * 4 + 3) * 4; } const ng = I(), pt = [Buffer.from('VDL1')]; let a = 0, b = 0;
for (let g = 0; g < ng; g++) { const nome = f.slice(o, o + 24).toString().replace(/\0.*/s, ''); o += 24 + 4 + (4 + no * 3) * 4 + no * 64; const nm = I(); let x = 0, y = 0;
  for (let m = 0; m < nm; m++) { const tex = f.slice(o, o + 160).toString().replace(/\0.*/s, ''); o += 160; const nv = I(), ni = I(), v = new Float32Array(f.buffer.slice(f.byteOffset + o, f.byteOffset + o + nv * 56)); o += nv * 56; let id = new Uint32Array(f.buffer.slice(f.byteOffset + o, f.byteOffset + o + ni * 4)); o += ni * 4; x += ni / 3;
    const fio = tex.includes('_fio'); if (fio) { const u = []; for (let t = 0; t < ni / 2; t += 3) u.push(id[t], id[t + 1], id[t + 2]); id = Uint32Array.from(u); }  // so a face de fora
    const p = new Float32Array(nv * 3), at = new Float32Array(nv * 5); for (let i = 0; i < nv; i++) { p.set(v.subarray(i * 14, i * 14 + 3), i * 3); at.set(v.subarray(i * 14 + 3, i * 14 + 8), i * 5); }
    const r = MS.simplifyWithAttributes(id, p, 3, at, 5, [.2, .2, .2, .4, .4], null, Math.floor(id.length / 3 * (fio ? .6 : .3)) * 3, .08, [])[0]; y += r.length / 3; const h = Buffer.alloc(4); h.writeInt32LE(r.length); pt.push(h, Buffer.from(Uint32Array.from(r).buffer)); }
  a += x; b += y; if (g < 6) console.log(nome, x, '->', y); }
fs.writeFileSync(P + 'gente_longe.bin', Buffer.concat(pt)); console.log('media', Math.round(a / ng), '->', Math.round(b / ng), 'bytes', fs.statSync(P + 'gente_longe.bin').size);
