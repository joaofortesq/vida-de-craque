// Confere as equipes que a carreira monta para o motor: os 87 clubes, as seis posições do atleta, a aparência e o texto.
// node ferramentas/equipes.mjs            confere
// node ferramentas/equipes.mjs --texto br_enseada br_maestro 70 CA    escreve o texto de uma partida (para o motor no computador)
import fs from 'fs'; import vm from 'vm'; import path from 'path'; import { fileURLToPath } from 'url';
const R = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), J = R + '/platform/android/app/src/main/assets/carreira/js/';
export const abre = () => { const w = { matchMedia: () => ({ matches: false }), VC: {} }; w.window = w; vm.createContext(w); for (const f of ['universo', 'espanha', 'inglaterra', 'uniformes', 'dados', 'equipe']) vm.runInContext(fs.readFileSync(J + f + '.js', 'utf8'), w); return w.VC; };
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const VC = abre(), U = VC.universo, E = VC.equipe, D = VC.dados, mal = []; let ok = 0; const v = (t, a) => a ? ok++ : mal.push(t);
  if (process.argv[2] === '--texto') { const [a, b, nivel, pos] = process.argv.slice(3), p = E.partida([a, b], { nivel: +nivel, pos, emprestado: [1, 5] }), c = U.camisas(a, b); console.log(Object.entries({ ...p.conf, uni1: c[0], uni2: c[1], sigla1: U.clube(a).sigla, sigla2: U.clube(b).sigla }).map(([k, x]) => k + '=' + x).join(';')); process.exit(); }
  const hpp = fs.readFileSync(R + '/game/carreira/equipe.hpp', 'utf8'); v('a ordem dos atributos é a mesma no motor', hpp.includes(`Parte("${E.ORDEM.join(' ')}", ' ')`)); v('a versão do texto é a mesma no motor', hpp.includes(`l[0] != "${E.VERSAO}"`));
  const f = {}, foras = [], maior = [0, '']; let improviso = 0, caras = new Set(), jeitos = new Set(), n = 0;
  for (const c of U.clubes()) {
    const el = U.elenco(c.id), dele = new Set(el.map(j => j.id)); for (const p of ['GOL', 'ZAG', 'LAT', 'VOL', 'MEI', 'PON', 'CA']) v(`${c.id}: elenco com gente para ${p}`, el.filter(j => j.pos === p).length >= (['GOL', 'VOL', 'CA'].includes(p) ? 2 : 3)); v(`${c.id}: onze titulares no cadastro`, el.filter(j => j.titular).length === 11);
    for (const pos of [undefined, 'ZAG', 'LAT', 'VOL', 'MEI', 'PON', 'CA']) {
      const e = E.monta(c.id, { atleta: pos }), t = `${c.id}, atleta ${pos || 'fora'}`, js = [...e.titulares, ...e.banco].map(x => x.j).filter(Boolean), ids = js.map(j => j.id);
      v(t + ': onze e sete', e.titulares.length === 11 && e.banco.length === 7); v(t + ': um goleiro em campo e um no banco', e.titulares.filter(x => x.papel === 'GK').length === 1 && e.titulares[0].j.pos === 'GOL' && e.banco.filter(x => x.pos === 'GOL').length === 1); v(t + ': ninguém repetido', new Set(ids).size === ids.length); v(t + ': todos do clube', ids.every(i => dele.has(i))); v(t + ': ninguém some', js.length + e.resto.length === el.length);
      v(t + ': números diferentes', new Set([...e.titulares, ...e.banco].map(x => x.num)).size === 18); if (pos) { v(t + ': vaga da posição dele', e.titulares[e.vaga].pos === pos && !e.titulares[e.vaga].j && e.titulares[e.vaga].num === 10); } else { f[e.forma] = (f[e.forma] || 0) + 1; for (const x of e.titulares) if (x.fora) { improviso++; foras.push(`${c.id} ${x.j.chama} (${x.j.pos}) de ${x.pos}`); } }
      v(t + ': sempre igual', JSON.stringify(E.monta(c.id, { atleta: pos })) === JSON.stringify(e)); const tx = E.texto(e, .6), l = tx.split('~'); v(t + ': texto', l.length === 20 && l.slice(2).every(q => q.split(',').length === 11 && q.split(',')[10].length === 46) && !/[;=|]|undefined|NaN/.test(tx)); if (tx.length > maior[0]) { maior[0] = Buffer.byteLength(tx); maior[1] = c.id; }
    }
    const est = E.estilo(c).split(',').map(Number); v(`${c.id}: jeito de jogar`, est.length === 12 && est.every(x => x >= 0 && x <= 1)); jeitos.add(est.join());
    for (const j of el) { const k = E.cara(j); n++; caras.add([k.altura, k.pele, k.cabelo, k.cor].join()); v(j.id + ': aparência', k.altura >= 160 && k.altura <= 200 && k.pele >= 1 && k.pele <= 4); }
    for (const num of [1, 5]) v(`${c.id}: nomes para o time ${num} do banco`, E.nomes(c.id, num).length === 22);
  }
  let rnd = 0; const mr = Math.random; Math.random = () => { rnd++; return mr(); }; E.partida(['br_enseada', 'en_borough'], { nivel: 80, pos: 'CA', emprestado: [1, 2] }); v('não gasta sorteio', rnd === 0);
  const p = E.partida(['br_enseada', 'br_maestro'], { nivel: 70, pos: 'MEI', emprestado: [1, 5] }), quem = [p.eu, p.eles].map((t, k) => t.titulares.map((x, i) => `${x.papel}:${i === t.vaga ? 'eu' : x.j.id}`)); v('conferência aceita quem jogou', !E.confere(p, { equipes: 'proprias', quem }).length); v('conferência acusa o banco', E.confere(p, { equipes: 'banco' }).length === 1); quem[1][3] = 'CB:br_enseada_j04'; v('conferência acusa intruso', E.confere(p, { equipes: 'proprias', quem }).length === 1);
  for (const m of mal.slice(0, 30)) console.log('FALHA', m); console.log(`${ok} conferências certas, ${mal.length} falhas. Desenhos ${JSON.stringify(f)}. Improvisados em 87 times: ${improviso} ${foras.slice(0, 6)}. ${caras.size} aparências para ${n} jogadores. ${jeitos.size} jeitos de jogar. Maior texto: ${maior}`); process.exitCode = mal.length ? 1 : 0;
}
