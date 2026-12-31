// Universo do futebol fora do jogo: confere os dados, gera o que o motor lê e entrega tudo em JSON para os outros geradores.
//   node ferramentas/universo.mjs          confere (sai com erro se algo não bater)
//   node ferramentas/universo.mjs --grava  reescreve elencos.hpp e as linhas de clube de uniformes.txt a partir de universo.js
//   node ferramentas/universo.mjs --json   despeja clubes, cidades e estádios (usado por clubes.py e placas.py)
import fs from 'fs'; import vm from 'vm'; import path from 'path'; import { fileURLToPath } from 'url'; import { execFileSync } from 'child_process';
const R = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), A = R + '/platform/android/app/src/main/assets', J = A + '/carreira/js/', le = f => fs.readFileSync(f, 'utf8');
export const abre = () => { const w = { matchMedia: () => ({ matches: false }), VC: {} }; w.window = w; vm.createContext(w); for (const f of ['universo', 'espanha', 'inglaterra', 'uniformes', 'dados']) vm.runInContext(le(J + f + '.js'), w); return w.VC.universo; };
const U = abre(), HPP = R + '/game/carreira/elencos.hpp', KIT = A + '/media/atleta/uniformes.txt', velhos = U.clubes().filter(c => c.antigo).sort((a, b) => a.antigo.num - b.antigo.num);
const nomes = t => t.split(', '), semPos = t => nomes(t).map(x => x.slice(x.indexOf(' ') + 1)), limpo = t => t.normalize('NFD').replace(/[\u0300-\u036f]/g, '');
// ---------- O que o motor lê ----------
const linhasNomes = [...velhos.map(c => [semPos(c.elenco), limpo(c.nome)]), [nomes(U.RESERVAS), 'reservas do coletivo']];
const hpp = () => { const s = le(HPP), i = s.indexOf('NOMES[9][POR_CLUBE] = {'), a = s.indexOf('\n', i) + 1, b = s.indexOf('inline const char *Nome', a); return s.slice(0, a) + linhasNomes.map(([l, quem], k) => `  { ${l.map(n => JSON.stringify(n)).join(', ')} }${k < 8 ? ',' : ' };'} // ${quem}\n`).join('') + '\n' + s.slice(b); };
const kits = () => le(KIT).split('\n').map(l => { const m = /^([a-z]{3})_kit_0([12]) /.exec(l), c = m && velhos.find(c => c.antigo.arquivo === m[1]); return c ? `${m[1]}_kit_0${m[2]} ${m[2] === '1' ? c.uniformes.casa : c.uniformes.fora}` : l; }).join('\n');
// ---------- Conferência ----------
const problemas = () => {
  const e = U.confere(), diz = (ok, t) => { if (!ok) e.push(t); };
  for (const [d, n] of [['br_a', 20], ['br_b', 20], ['es_1', 20], ['en_1', 20]]) diz(U.porDivisao(d).length === n, `${d}: deveria ter ${n} clubes`);
  linhasNomes.forEach(([l, q]) => diz(l.length === 22, `elenco de ${q}: ${l.length} nomes, o motor espera 22`)); const h = le(HPP); for (const [l] of linhasNomes) diz(h.includes(l.map(n => JSON.stringify(n)).join(', ')), 'elencos.hpp diferente do universo: rode com --grava'); diz(kits() === le(KIT), 'uniformes.txt diferente do universo: rode com --grava');
  // banco do motor: nome, sigla e escudo de cada número
  const db = JSON.parse(execFileSync('python3', ['-c', 'import sqlite3,json,sys\nc=sqlite3.connect("file:"+sys.argv[1]+"?mode=ro",uri=True)\nprint(json.dumps(c.execute("select id,name,shortname,kit_url from teams order by id").fetchall()))', A + '/databases/default/database.sqlite']).toString());
  diz(db.length === velhos.length, `banco do motor: ${db.length} times`); for (const [id, nome, sigla, kit] of db) { const c = U.clube(id); diz(c && (c.antigo.banco || c.completo) === nome && c.sigla === sigla && kit === 'clubes/' + c.antigo.arquivo, `banco do motor, time ${id}: ${nome} ${sigla} ${kit}`); }
  for (const s of U.estadios()) diz(fs.existsSync(`${A}/media/estadios/${s.cenario}.bin`), `${s.id}: cenário ${s.cenario} não existe`);
  // elencos: mesmos jogadores numa segunda abertura, sem depender do sorteio do jogo
  const V = abre(), ids = new Set(); for (const c of U.clubes()) { const l = U.elenco(c.id); diz(JSON.stringify(l) === JSON.stringify(V.elenco(c.id)), `${c.id}: elenco mudou entre aberturas`); diz(l.length >= 22 && l.some(j => j.pos === 'GOL'), `${c.id}: elenco incompleto`); for (const j of l) { diz(!ids.has(j.id), 'jogador repetido ' + j.id); ids.add(j.id); diz(j.idade > 16 && j.idade < 37 && j.nome && j.sobrenome && Object.values(j.atributos).every(v => v >= 12 && v <= 97), 'jogador estranho ' + j.id); } }
  return e;
};
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  if (process.argv.includes('--grava')) { fs.writeFileSync(HPP, hpp()); fs.writeFileSync(KIT, kits()); }
  if (process.argv.includes('--json')) console.log(JSON.stringify({ clubes: U.clubes(), cidades: U.cidades(), estadios: U.estadios() }));
  else { const e = problemas(); for (const x of e) console.log('PROBLEMA', x); console.log(`${U.clubes().length} clubes (A ${U.porDivisao('br_a').length}, B ${U.porDivisao('br_b').length}, interior ${U.porDivisao('br_interior').length}, Espanha ${U.porDivisao('es_1').length}, Inglaterra ${U.porDivisao('en_1').length}), ${U.cidades().length} cidades, ${U.estadios().length} estádios, ${U.clubes().reduce((s, c) => s + U.elenco(c.id).length, 0)} jogadores. ${e.length ? e.length + ' problemas' : 'Tudo confere.'}`); process.exitCode = e.length ? 1 : 0; }
}
