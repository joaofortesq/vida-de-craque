// A equipe que entra em campo: quem joga, em que posição, com que número e com que cara. Vai pronta para o motor, no texto da partida.
//  - Os jogadores saem do universo (U.elenco). O motor não consulta mais o banco de oito times para montar estes jogos.
//  - Nada aqui gasta o sorteio do jogo: o mesmo clube, com o mesmo atleta, dá sempre a mesma equipe.
//  - Nas ligas vale a força de verdade: cada jogador entra com os atributos dele, mais ou menos a fase do clube no ano, e o time joga do jeito cadastrado.
//  - No Interior, "alvo" é a média dos titulares em campo, a mesma que os times do banco tinham: o começo da carreira não ficou mais difícil.
(() => {
const VC = window.VC, UN = VC.universo, D = VC.dados, E = VC.equipe = { VERSAO: 1 };
// Vaga: papel no motor, posição da carreira, x (-1 defesa, 1 ataque), y (1 esquerda, -1 direita), camisa
const ZAGA = [['GK', 'GOL', -1, 0, 1], ['LB', 'LAT', -.7, .75, 6], ['CB', 'ZAG', -1, .25, 4], ['CB', 'ZAG', -1, -.25, 3], ['RB', 'LAT', -.7, -.75, 2]];
E.FORMACOES = {
  '4-2-3-1': [...ZAGA, ['CM', 'VOL', -.2, .3, 5], ['CM', 'MEI', -.2, -.3, 8], ['LM', 'PON', .7, .9, 11], ['AM', 'MEI', .2, 0, 10], ['RM', 'PON', .7, -.9, 7], ['CF', 'CA', 1, 0, 9]],
  '4-3-3': [...ZAGA, ['CM', 'MEI', 0, .5, 8], ['CM', 'VOL', -.2, 0, 5], ['CM', 'MEI', 0, -.5, 10], ['LM', 'PON', .6, .75, 11], ['CF', 'CA', 1, 0, 9], ['RM', 'PON', .6, -.75, 7]],
  '4-4-2': [...ZAGA, ['LM', 'PON', .2, .9, 11], ['CM', 'VOL', -.25, .25, 5], ['CM', 'MEI', -.1, -.25, 8], ['RM', 'PON', .2, -.9, 7], ['CF', 'CA', 1, .3, 9], ['CF', 'CA', .85, -.3, 10]]
};
// Jogar fora da posição custa pontos em tudo. Goleiro é goleiro
const CUSTO = { ZAG: { LAT: 6, VOL: 5 }, LAT: { ZAG: 5, PON: 7, VOL: 7, MEI: 9 }, VOL: { MEI: 3, ZAG: 6, LAT: 7 }, MEI: { VOL: 4, PON: 4, CA: 7 }, PON: { MEI: 4, CA: 4, LAT: 7 }, CA: { PON: 4, MEI: 7 } };
E.custo = (vaga, pos) => vaga === pos ? 0 : (vaga === 'GOL' || pos === 'GOL') ? 1000 : (CUSTO[vaga] || {})[pos] || 14;
// O jeito de jogar cadastrado escolhe o desenho, a não ser que o elenco renda bem mais em outro
E.preferida = c => /posse|curto|toque|passe|técnic|chão|meias|pressão|intens/i.test(c.estilo) ? '4-3-3' : /centroavante|cruzamento|direto|aére|longa|físic|força|lados|raça/i.test(c.estilo) ? '4-4-2' : '4-2-3-1';
const vale = (j, v) => j.geral + (j.titular ? 1.5 : 0) - E.custo(v[1], j.pos);
// Preenche as vagas: cada uma com o melhor disponível, depois trocas enquanto alguma melhorar o time
const preenche = (vagas, lista) => {
  const usa = new Array(vagas.length).fill(null), livre = [...lista]; for (const i of vagas.keys()) { if (!vagas[i]) continue; let m = 0; for (let k = 1; k < livre.length; k++) if (vale(livre[k], vagas[i]) > vale(livre[m], vagas[i])) m = k; usa[i] = livre.splice(m, 1)[0]; }
  for (let muda = true, g = 0; muda && g < 30; g++) { muda = false; for (let i = 0; i < vagas.length; i++) { if (!usa[i]) continue; for (let k = i + 1; k < vagas.length; k++) if (usa[k] && vale(usa[k], vagas[i]) + vale(usa[i], vagas[k]) > vale(usa[i], vagas[i]) + vale(usa[k], vagas[k]) + .001) { [usa[i], usa[k]] = [usa[k], usa[i]]; muda = true; } for (let k = 0; k < livre.length; k++) if (vale(livre[k], vagas[i]) > vale(usa[i], vagas[i]) + .001) { [usa[i], livre[k]] = [livre[k], usa[i]]; muda = true; } } }
  return { usa, livre, soma: usa.reduce((s, j, i) => s + (j ? vale(j, vagas[i]) : 0), 0) };
};
// Altura, pele e cabelo: sempre os mesmos para o mesmo jogador
const PELE = { es: [.45, .33, .14, .08], en: [.45, .18, .15, .22] }, ALTURA = { GOL: 188, ZAG: 185, LAT: 175, VOL: 179, MEI: 175, PON: 173, CA: 182 }, CABELO = [['short02', 40], ['short01', 25], ['medium02', 18], ['medium01', 14], ['bald', 3]], COR = [[['black', 60], ['brown', 30], ['darkblonde', 10]], [['black', 80], ['brown', 20]], [['black', 100]], [['black', 100]]];
const pesa = (r, l) => { let t = r * l.reduce((s, x) => s + x[1], 0); for (const [v, p] of l) if ((t -= p) < 0) return v; return l[l.length - 1][0]; };
E.cara = j => { const r = UN.dado('cara:' + j.id), p = +pesa(r(), (PELE[j.nac] || [.2, .3, .3, .2]).map((v, i) => [i + 1, v])), altura = Math.round(ALTURA[j.pos] + (r() + r() - 1) * 9); let cabelo = pesa(r(), CABELO), cor = pesa(r(), COR[p - 1]); if (j.nac === 'en' && p === 1 && r() < .3) cor = 'blonde'; if (j.idade > 31 && r() < .25) cabelo = 'bald'; return { altura, pele: p, cabelo, cor }; };
// { forma: desenho obrigatório; lista: só estes jogadores; atleta: posição do seu atleta, que tem a vaga garantida }
E.monta = (q, { forma, lista, atleta } = {}) => {
  const c = UN.clube(q); if (!c) return null; const todos = lista || UN.elenco(c.id), pref = E.preferida(c); let m = null;
  for (const n of forma ? [forma] : Object.keys(E.FORMACOES)) {
    const f = E.FORMACOES[n], vaga = atleta ? f.reduce((b, v, i) => v[1] !== 'GOL' && (b < 0 || E.custo(v[1], atleta) < E.custo(f[b][1], atleta)) ? i : b, -1) : -1, x = preenche(f.map((v, i) => i === vaga ? null : v), todos); x.soma += n === pref ? 14 : 0; if (!m || x.soma > m.soma + .001) m = { ...x, n, f, vaga };
  }
  // banco: um goleiro e o melhor de cada setor
  const banco = []; for (const p of ['GOL', 'ZAG', 'LAT', 'VOL', 'MEI', 'PON', 'CA']) { const v = [0, p]; let b = -1; m.livre.forEach((j, k) => { if (b < 0 || vale(j, v) > vale(m.livre[b], v)) b = k; }); if (b >= 0) banco.push(m.livre.splice(b, 1)[0]); }
  const num = m.f.map(v => v[4]); if (m.vaga >= 0) { const k = num.indexOf(10); if (k >= 0) num[k] = num[m.vaga]; num[m.vaga] = 10; } // a 10 é sua
  return { clube: c.id, forma: m.n, vaga: m.vaga, titulares: m.f.map((v, i) => ({ j: m.usa[i], papel: v[0], pos: v[1], x: v[2], y: v[3], num: num[i], fora: m.usa[i] ? E.custo(v[1], m.usa[i].pos) : 0 })), banco: banco.map((j, i) => ({ j, papel: '-', pos: j.pos, x: 0, y: 0, num: 12 + i, fora: 0 })), resto: m.livre };
};
// Os titulares na ordem em que o banco do motor espera os nomes: para treino e para o caminho de reserva
E.nomes = (q, numero, op) => { const e = E.monta(q, { ...op, forma: [1, 2, 8].includes(numero) ? '4-2-3-1' : '4-3-3' }); return [...e.titulares.map(t => t.j), ...e.banco.map(t => t.j), ...e.resto].slice(0, 22); };
// Texto para o motor: versão ~ alvo ~ jogador ~ jogador... Cada jogador: id,nome,papel,x,y,número,altura,pele,cabelo,cor,atributos (dois dígitos cada, na ordem de D.ATR). O seu atleta vai como "eu"
E.ORDEM = Object.keys(D.ATR);
E.texto = (e, alvo, fase = 0) => [E.VERSAO, Math.round(alvo * 1000), ...[...e.titulares, ...e.banco].map((t, i) => { if (i === e.vaga) return ['eu', 'eu', t.papel, t.x, t.y, t.num, 175, 2, 'short01', 'black', '50'.repeat(E.ORDEM.length)].join(','); const c = E.cara(t.j); return [t.j.id, t.j.chama.replace(/[,~;=|]/g, ' '), t.papel, t.x, t.y, t.num, c.altura, c.pele, c.cabelo, c.cor, E.ORDEM.map(a => String(Math.max(1, Math.min(99, Math.round(t.j.atributos[a] - t.fora + fase)))).padStart(2, '0')).join('')].join(','); })].join('~');
// Média dos titulares de cada time do banco, medida com a conta do próprio motor
const BANCO = [0, .648, .684, .723, .709, .698, .677, .671, .703];
E.alvo = (nivel, numero) => Math.min(.875, BANCO[numero] * Math.max(.55, Math.min(1.35, nivel / 58)));
// Jeito de jogar: os doze ajustes que o motor já tem, na ordem de ESTILO em teamdata.cpp, saindo do texto do cadastro
const MEDIO = [.45, .715, .43, .565, .61, .53, .61, .55, .57, .67, .68, .725], JEITO = [
  [/posse|curt|toque|passe|chão|triangul|técnic|meias/i, { 8: .25, 9: .1, 7: -.12, 1: -.1 }], [/pressão|aperta|intens|linha alta|ritmo alto|corrida|coragem|ataca|pouco medo/i, { 4: .3, 3: .2, 9: .15 }], [/contra-ataque|transição|baixa|fechad|atrás|firme|ferro|paciên|linha de cinco|saída rápida/i, { 4: -.35, 2: -.2, 7: .25, 1: .15 }],
  [/lados|ponta|cruzamento|laterais/i, { 11: .25, 0: -.28, 6: .1 }], [/direto|longa|vertical|chute|correria|físic|centroavante/i, { 7: .3, 8: -.25 }], [/marc|raça|garra|homem a homem/i, { 3: .3, 5: .15 }] ];
E.estilo = c => { const v = [...MEDIO]; for (const [re, m] of JEITO) if (re.test(c.estilo)) for (const k in m) v[k] += m[k]; return v.map(x => Math.max(.05, Math.min(1, x)).toFixed(2)).join(','); };
// Tudo o que uma partida entre dois clubes manda ao motor. "clubes": [o seu, o adversário]. "numeros": jogo do Interior. "fases": quanto cada clube está acima ou abaixo do normal neste ano
const folha = n => UN.clube(n).antigo.arquivo; // de quem são as folhas de uniforme e escudo; as cores do clube vão por cima (8D.4 troca)
E.partida = (clubes, { nivel, pos, numeros, emprestado, fases = [0, 0] }) => { const a = E.monta(clubes[0], { atleta: pos }), b = E.monta(clubes[1]); return { eu: a, eles: b, conf: { ...(numeros ? { eq1: E.texto(a, E.alvo(nivel, numeros[0])), eq2: E.texto(b, E.alvo(nivel, numeros[1])) } : { eq1: E.texto(a, 0, fases[0]), eq2: E.texto(b, 0, fases[1]), forca: 'real', est1: E.estilo(UN.clube(a.clube)), est2: E.estilo(UN.clube(b.clube)) }), vg: a.vaga, arq1: folha(emprestado[0]), arq2: folha(emprestado[1]) } }; };
// Quem o motor diz que jogou tem de ser quem a carreira mandou
E.confere = (p, r) => { if (!r || r.falhou) return []; if (r.equipes !== 'proprias') return ['o motor usou o time do banco']; const q = r.quem || [], e = []; [p.eu, p.eles].forEach((t, k) => t.titulares.forEach((v, i) => { const id = i === t.vaga ? 'eu' : v.j.id, veio = (q[k] || [])[i]; if (veio !== `${v.papel}:${id}`) e.push(`${t.clube}, vaga ${i}: ${veio} no lugar de ${v.papel}:${id}`); })); return e; };
})();
