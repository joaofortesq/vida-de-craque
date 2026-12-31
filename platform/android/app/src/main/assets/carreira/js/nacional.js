// Campeonatos em segundo plano: Séries A e B, Torneio de Acesso, liga espanhola e liga inglesa correm sozinhos enquanto a carreira segue.
//  - Seguem o calendário de cada país (Brasil de fevereiro a novembro, Europa de agosto a maio). A rodada é jogada quando o dia dela termina.
//  - Se o atleta jogou, vale o placar dele: a carreira anota em n.meus antes de o dia virar.
//  - Brasil fica em S.nacional; os outros, em S.ligas.es e S.ligas.en, no mesmo formato. Jogo, data e resultado são gravados uma vez e só lidos depois: a classificação sai dos resultados guardados.
//  - Não usa o sorteio do jogo (VC.rnd): cada carreira tem uma semente própria, tirada dos atributos iniciais.
//  - S.nacional tem versão própria. A versão do salvamento não muda, então o jogo antigo abre a carreira e apenas ignora esta parte.
// Regras e datas de cada campeonato ficam em universo.js. Conferir: node ferramentas/nacional.mjs
(() => {
const VC = window.VC, U = VC.universo, N = VC.nacional = { VERSAO: 1, ANO1: 2027, TABELAS: 5, PAISES: { br: { de: [2, 5], vira: [1, 1] }, es: { de: [8, 14], vira: [7, 1] }, en: { de: [8, 14], vira: [7, 1] } } } /* de: a temporada começa no primeiro domingo a partir deste dia; vira: quando nasce a tabela nova */, X = t => VC.esc(t), DIA = 864e5, BASE = Date.UTC(2027, 0, 31); // dia 1 da carreira = 1º de fevereiro de 2027
const lim = (v, a, b) => Math.max(a, Math.min(b, v)), LETRA = 'abcdefghijklmnopqrstuvwxyz', MAX_NOTICIAS = 40;
N.diaDe = (ano, mes, d) => Math.round((Date.UTC(ano, mes - 1, d) - BASE) / DIA); N.anoDe = dia => new Date(BASE + dia * DIA).getUTCFullYear();
const paisDe = n => n && n.pais || 'br', camps = (p = 'br') => U.campeonatos(p).filter(c => c.calendario), dado = (...p) => U.dado(p.join(':')), nome = id => U.clube(id).nome, curto = id => U.clube(id).curto;
const normal = r => Math.sqrt(-2 * Math.log(1 - r())) * Math.cos(6.283185307 * r());

// ---------- Tabela de jogos: turno e returno, casa e fora invertidos ----------
// Método do círculo. Devolve, por rodada, pares [casa, fora] de posições no sorteio
const turno = n => Array.from({ length: n - 1 }, (_, r) => { const m = n - 1, l = [r % 2 ? [m, r] : [r, m]]; for (let k = 1; k < n / 2; k++) { const a = (r + k) % m, b = (r - k + m) % m; l.push(k % 2 ? [a, b] : [b, a]); } return l; });
N.rodadas = n => { const t = turno(n); return t.concat(t.map(j => j.map(([a, b]) => [b, a]))); };
// Posições que nunca jogam em casa na mesma rodada: servem para quem divide o estádio
const opostas = n => { const t = turno(n), casa = t.map(j => new Set(j.map(x => x[0]))), junto = (a, b, r) => t[r].some(x => x.includes(a) && x.includes(b)), l = [], usado = new Set(); for (let a = 0; a < n; a++) for (let b = a + 1; b < n && !usado.has(a); b++) if (!usado.has(b) && t.every((_, r) => junto(a, b, r) || casa[r].has(a) !== casa[r].has(b))) { l.push([a, b]); usado.add(a); usado.add(b); } return l; };
const sorteia = (ids, r) => {
  const l = ids.slice(); for (let i = l.length - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [l[i], l[j]] = [l[j], l[i]]; }
  const op = opostas(l.length), presos = new Set(); for (const a of l.slice()) for (const b of l.slice()) if (a < b && U.clube(a).estadio === U.clube(b).estadio && !presos.has(a) && !presos.has(b)) { const par = op.find(p => !presos.has(l[p[0]]) && !presos.has(l[p[1]])); if (!par) continue; [a, b].forEach((q, i) => { const de = l.indexOf(q), para = par[i]; [l[de], l[para]] = [l[para], l[de]]; }); presos.add(a); presos.add(b); }
  return l;
};
// Primeiro domingo da temporada: todas as datas do ano saem dele
const domingo = (ano, p) => { let d = N.diaDe(ano, ...N.PAISES[p].de); while ((d - 1) % 7 !== 6) d++; return d; };
const datas = (c, ano, n) => { const k = c.calendario, d0 = domingo(ano, c.pais); return Array.from({ length: n }, (_, i) => d0 + 7 * (k.semana + i + (k.pausaApos && i >= k.pausaApos ? k.pausa : 0)) - (6 - k.dia)); };

// ---------- Temporada ----------
N.inicio = (camp, ano) => datas(U.campeonato(camp), ano, 1)[0];
N.rotulo = n => paisDe(n) === 'br' ? String(n.ano) : `${n.ano}/${String(n.ano + 1).slice(2)}`;
const novaTemporada = (n, ano) => {
  n.ano = ano; n.fechada = 0; n.series = {}; delete n.meus;
  for (const c of camps(paisDe(n))) { const ids = sorteia(U.porCampeonato(c.id, n.divs).map(q => q.id), dado(n.semente, ano, c.id, 'tabela')), r = N.rodadas(ids.length); n.series[c.id] = { clubes: ids, datas: datas(c, ano, r.length), jogos: r.map(j => j.map(([a, b]) => LETRA[a] + LETRA[b]).join('')).join(''), res: '', av: {} }; }
};
N.cria = (S, pais = 'br') => {
  const semente = Math.floor(U.dado('nacional:' + (pais === 'br' ? '' : pais + ':') + S.at.nome + S.at.sobrenome + JSON.stringify(S.inicial))() * 4294967296), n = { v: N.VERSAO, ...(pais === 'br' ? {} : { pais }), semente, ano: 0, dia: 0, divs: {}, fase: {}, series: {}, fechada: 0, historico: [], noticias: [] };
  const ini = U.divisoesIniciais(pais); for (const c of camps(pais)) n.divs[c.divisao] = ini[c.divisao]; for (const id of Object.values(n.divs).flat()) n.fase[id] = Math.round(normal(dado(semente, N.ANO1, id, 'fase')) * 22) / 10; novaTemporada(n, N.ANO1); return n;
};
// Os campeonatos do país de um clube, campeonato ou divisão
N.estado = (q, S = VC.S) => { const c = U.clube(q) || U.campeonato(q) || U.divisao(q), p = c ? c.pais : q; return !S ? null : p === 'br' ? S.nacional || null : S.ligas && S.ligas[p] || null; };
// Força do clube neste ano: a do cadastro mais a fase, que muda devagar de um ano para o outro
N.forca = (id, n = N.estado(id)) => !n ? U.forca(id) : U.forca(id) + (n.fase[U.id(id)] || 0);

// ---------- Partida ----------
const gols = (l, r) => { let k = 0, p = Math.exp(-l), q = p; const u = r(); while (u > q && k < 9) { k++; p *= l / k; q += p; } return k; };
N.simula = (fa, fb, r) => { const d = lim((fa + normal(r) * 3.4 - fb - normal(r) * 3.4) * .031, -1.5, 1.5); return [gols(1.4 * Math.exp(d), r), gols(1 * Math.exp(-d), r)]; };

// ---------- Leitura: tudo sai dos jogos e resultados guardados ----------
const porRodada = t => t.clubes.length / 2, feitas = N.feitas = t => t.res.length / 2 / porRodada(t);
N.jogos = (t, r) => { const q = porRodada(t), l = []; for (let i = r * q; i < (r + 1) * q; i++) l.push({ casa: t.clubes[LETRA.indexOf(t.jogos[i * 2])], fora: t.clubes[LETRA.indexOf(t.jogos[i * 2 + 1])], placar: i * 2 < t.res.length ? [+t.res[i * 2], +t.res[i * 2 + 1]] : null }); return l; };
// Ordem: pontos, vitórias, saldo, gols pró, confronto direto (só entre dois) e sorteio. Cartões não são simulados
N.tabela = (t, ano, semente, ate = feitas(t)) => {
  const m = {}, dir = {}; for (const id of t.clubes) m[id] = { id, p: 0, j: 0, v: 0, e: 0, d: 0, gp: 0, gc: 0 };
  for (let r = 0; r < ate; r++) for (const { casa, fora, placar: [a, b] } of N.jogos(t, r)) { const x = m[casa], y = m[fora]; x.j++; y.j++; x.gp += a; x.gc += b; y.gp += b; y.gc += a; dir[casa + ' ' + fora] = [a, b]; if (a === b) { x.p++; y.p++; x.e++; y.e++; } else { const [g, k] = a > b ? [x, y] : [y, x]; g.p += 3; g.v++; k.d++; } }
  const l = Object.values(m); for (const x of l) { x.sg = x.gp - x.gc; x.ap = x.j ? Math.round(x.p / x.j / 3 * 1000) / 10 : 0; }
  const chave = x => [x.p, x.v, x.sg, x.gp], cmp = (a, b) => { const p = chave(a), q = chave(b); for (let i = 0; i < 4; i++) if (p[i] !== q[i]) return q[i] - p[i]; return 0; }; l.sort(cmp);
  for (let i = 0; i < l.length;) { let k = i + 1; while (k < l.length && !cmp(l[i], l[k])) k++; if (k - i > 1) { const g = l.slice(i, k), sorte = Object.fromEntries(g.map(x => [x.id, dado(semente, ano, x.id, 'desempate')()])), duelo = (a, b) => { const x = dir[a.id + ' ' + b.id] || [0, 0], y = dir[b.id + ' ' + a.id] || [0, 0]; return y[0] + x[1] - x[0] - y[1]; }; g.sort((a, b) => (g.length === 2 ? duelo(a, b) : 0) || sorte[a.id] - sorte[b.id]); l.splice(i, k - i, ...g); } i = k; }
  l.forEach((x, i) => { x.pos = i + 1; }); return l;
};
N.classificacao = (camp, n = N.estado(camp)) => n && n.series[camp] ? N.tabela(n.series[camp], n.ano, n.semente) : [];

// ---------- Notícias: poucas, e só do que mudou ----------
const conta = (n, dia, camp, tipo, clubes, txt, forte) => { n.noticias.push({ dia, camp, tipo, clubes, t: txt, forte: forte ? 1 : 0 }); if (n.noticias.length > MAX_NOTICIAS) n.noticias.splice(0, n.noticias.length - MAX_NOTICIAS); };
const lista = l => l.length < 2 ? l.join('') : l.slice(0, -1).join(', ') + ' e ' + l[l.length - 1];
const comenta = (n, c, t, r, dia) => {
  const av = t.av, dv = U.divisao(c.divisao), total = t.datas.length, resta = total - r - 1, tab = N.tabela(t, n.ano, n.semente), [um, dois] = tab, sorte = dado(n.semente, n.ano, c.id, r, 'texto'), de = l => l[Math.floor(sorte() * l.length)], js = N.jogos(t, r), diz = (tipo, cl, x, f) => conta(n, dia, c.id, tipo, cl, x, f), nm = c.nome;
  if (!r) { diz('inicio', [], `Começou: ${nm} ${N.rotulo(n)}, com ${t.clubes.length} clubes e ${total} rodadas.`, dv.nivel === 1); av.r = dia; return; }
  const max = x => x.p + 3 * resta, certo = !dois || um.p > max(dois);
  if (resta && certo && !av.camp && dv.nivel < 3) { av.camp = um.id; diz('campeao', [um.id], `${nome(um.id)} conquista a ${nm} com ${resta} rodada${resta > 1 ? 's' : ''} de antecedência.`, 1); }
  if (resta && dv.sobem && dv.nivel < 3) for (const x of tab.slice(0, dv.sobem)) if (!(av.sobe ||= []).includes(x.id) && tab.filter(y => y !== x && max(y) >= x.p).length < dv.sobem) { av.sobe.push(x.id); if (av.camp !== x.id) diz('acesso', [x.id], `${nome(x.id)} garante a subida para a ${U.divisao(acima(dv).id).nome}.`, 1); }
  if (resta && dv.descem) for (const x of tab.slice(-dv.descem)) if (!(av.cai ||= []).includes(x.id) && tab.filter(y => y.p > max(x)).length >= t.clubes.length - dv.descem) { av.cai.push(x.id); diz('rebaixamento', [x.id], `${nome(x.id)} não escapa mais da queda na ${nm}.`, 1); }
  if (dv.nivel > 2 || !resta) return; // o Torneio de Acesso só aparece no começo e no fim; o fim da temporada fala por si
  if (r + 1 === total / 2) return diz('turno', [um.id], `${nome(um.id)} fecha o primeiro turno na frente da ${nm}, com ${um.p} pontos.`);
  if (!certo && [6, 3, 1].includes(resta) && um.p - dois.p <= 3) return diz('titulo', [um.id, dois.id], um.p === dois.p ? `${nm}: ${nome(um.id)} e ${nome(dois.id)} com os mesmos ${um.p} pontos, a ${resta} rodada${resta > 1 ? 's' : ''} do fim.` : `${nm}: ${nome(um.id)} tem ${um.p} pontos e ${nome(dois.id)}, ${dois.p}. ${resta > 1 ? `Faltam ${resta} rodadas.` : 'A última rodada decide.'}`, resta === 1);
  if (resta === 4 && dv.descem) { const corte = tab[t.clubes.length - dv.descem - 1], l = tab.filter(x => Math.abs(x.p - corte.p) <= 3); if (l.length > 2) return diz('queda', l.map(x => x.id), `${nm}: ${l.length} clubes separados por poucos pontos na briga contra o rebaixamento, a ${resta} rodadas do fim.`); }
  if (dia - (av.r || 0) < 21) return; let melhor = null; const cand = (peso, tipo, cl, x) => { if (!melhor || peso > melhor[0]) melhor = [peso, tipo, cl, x]; };
  for (const { casa, fora, placar: [a, b] } of js) { const [g, p, x, y] = a >= b ? [casa, fora, a, b] : [fora, casa, b, a], dif = N.forca(p, n) - N.forca(g, n) + (g === casa ? -2 : 2), placar = `${nome(g)} ${x} x ${y} ${nome(p)}`, riv = U.rivais(casa).find(q => q.clube === fora && q.peso >= 4);
    if (x - y >= 5) cand(20 + x - y, 'goleada', [g, p], `${de(['Goleada', 'Placar de treino', 'Atropelo'])} na ${nm}: ${placar}.`); if (x > y && dif >= 9) cand(10 + dif, 'zebra', [g, p], `${de(['Zebra', 'Surpresa', 'Ninguém esperava'])} na ${nm}: ${placar}${g === fora ? ', fora de casa' : ''}.`); if (riv && x > y) cand(8 + riv.peso + x - y, 'classico', [g, p], `${riv.nome || 'Clássico'}: ${placar}.`); }
  if (melhor && melhor[0] >= 12) { av.r = dia; diz(...melhor.slice(1)); }
};

// ---------- Fim da temporada: campeões, acesso, queda e divisões do ano seguinte ----------
const divs = (p = 'br') => camps(p).map(c => ({ c, d: U.divisao(c.divisao) })).sort((a, b) => a.d.nivel - b.d.nivel), acima = d => divs(d.pais).map(q => q.d).find(q => q.nivel === d.nivel - 1);
const encerra = (n, dia) => {
  const l = divs(paisDe(n)), h = { ano: n.ano, tab: {}, campeao: {}, vice: {}, sobe: {}, cai: {} }, novas = Object.fromEntries(Object.entries(n.divs).map(([k, v]) => [k, v.slice()])), bonus = {};
  for (const { c } of l) { const t = N.classificacao(c.id, n); h.tab[c.id] = t.map(x => [x.id, x.p, x.v, x.e, x.d, x.gp, x.gc]); h.campeao[c.id] = t[0].id; h.vice[c.id] = t[1].id; }
  for (let i = 0; i + 1 < l.length; i++) {
    const a = l[i], b = l[i + 1], q = Math.min(a.d.descem, b.d.sobem, h.tab[b.c.id].length), cai = h.tab[a.c.id].slice(-q).map(x => x[0]), sobe = h.tab[b.c.id].slice(0, q).map(x => x[0]); h.cai[a.c.id] = cai; h.sobe[b.c.id] = sobe; // quem cai e quem sobe é sempre a mesma quantidade
    novas[a.d.id] = novas[a.d.id].filter(x => !cai.includes(x)).concat(sobe); novas[b.d.id] = novas[b.d.id].filter(x => !sobe.includes(x)).concat(cai); for (const x of cai) bonus[x] = -1; for (const x of sobe) bonus[x] = 2;
  }
  for (const { c, d } of l) { const av = n.series[c.id].av, cp = h.campeao[c.id]; if (!av.camp) conta(n, dia, c.id, 'campeao', [cp], d.nivel < 3 ? `${nome(cp)} conquista a ${c.nome}. ${nome(h.vice[c.id])} fica em segundo.` : `${nome(cp)} vence o ${c.nome}.`, d.nivel < 3); if (h.sobe[c.id]) conta(n, dia, c.id, 'acesso', h.sobe[c.id], `Sobem para a ${acima(d).nome}: ${lista(h.sobe[c.id].map(curto))}.`, d.nivel < 3); if (h.cai[c.id]) conta(n, dia, c.id, 'rebaixamento', h.cai[c.id], `Caem da ${c.nome}: ${lista(h.cai[c.id].map(curto))}.`, 1); }
  n.historico.push(h); for (const x of n.historico.slice(0, -N.TABELAS)) delete x.tab; n.proxima = novas; n.fechada = 1;
  for (const id in n.fase) n.fase[id] = Math.round(lim(n.fase[id] * .65 + normal(dado(n.semente, n.ano + 1, id, 'fase')) * 2.2 + (bonus[id] || 0), -8, 8) * 10) / 10;
};

// ---------- O tempo passa: joga o que venceu e nada além disso ----------
// O resultado de uma partida, se ninguém interferir. É sempre o mesmo para a mesma carreira
N.resultadoDe = (n, camp, r, casa, fora) => N.simula(N.forca(casa, n), N.forca(fora, n), dado(n.semente, n.ano, camp, r, casa, fora));
// Placar que o atleta viveu em campo. Só vale antes de a rodada fechar
N.anota = (n, camp, r, placar) => { if (feitas(n.series[camp]) > r) return false; (n.meus ||= {})[camp + ':' + r] = placar.map(g => lim(Math.round(g), 0, 9)); return true; };
const anda = (n, S) => {
  if (n.dia >= S.dia) return; const p = paisDe(n), cs = camps(p);
  for (;;) {
    let c = null, d = Infinity; for (const q of cs) { const t = n.series[q.id], dq = t.datas[feitas(t)]; if (dq < d) { c = q; d = dq; } }
    if (c) { if (d >= S.dia) break; const t = n.series[c.id], r = feitas(t), meu = n.meus && n.meus[c.id + ':' + r]; let res = ''; for (const { casa, fora } of N.jogos(t, r)) res += (meu && S.temporada && [casa, fora].includes(S.temporada.eu) ? meu : N.resultadoDe(n, c.id, r, casa, fora)).join(''); t.res += res; if (meu) delete n.meus[c.id + ':' + r]; comenta(n, c, t, r, d); continue; }
    if (!n.fechada) encerra(n, Math.max(...Object.values(n.series).map(t => t.datas[t.datas.length - 1]))); if (N.diaDe(n.ano + 1, ...N.PAISES[p].vira) > S.dia) break; // até virar o ano da liga fica à mostra a tabela final
    n.divs = n.proxima; delete n.proxima; novaTemporada(n, n.ano + 1);
  }
  n.dia = S.dia;
};
// Pode ser chamada quantas vezes for: rodada com resultado guardado não volta a ser jogada
N.atualiza = (S = VC.S) => {
  if (!S || S.fase === 'fim') return null; let novas = 0;
  for (const p in N.PAISES) {
    if (!camps(p).length) continue; const onde = p === 'br' ? S : S.ligas ||= {}, k = p === 'br' ? 'nacional' : p; if (onde[k] && onde[k].v > N.VERSAO) continue; // gravado por um jogo mais novo: não mexe
    if (onde[k]) { const e = N.confere(onde[k]); if (e.length) { VC.anota('refeito: ' + e[0], 'futebol ' + p); onde[k] = null; } } const n = onde[k] ||= N.cria(S, p), antes = n.noticias[n.noticias.length - 1]; if (n.dia >= S.dia) continue;
    anda(n, S); if (p === 'br' || S.vinculo && S.vinculo.pais === p) novas += n.noticias.slice(antes ? n.noticias.lastIndexOf(antes) + 1 : 0).filter(x => x.forte && x.dia >= S.dia - 2).length;
  }
  if (novas && VC.ui && VC.ui.avisaCelular) VC.ui.avisaCelular(); return S.nacional && S.nacional.v <= N.VERSAO ? S.nacional : null;
};
N.confere = n => {
  const e = [], cs = camps(paisDe(n)); if (!n || !n.divs || !n.series || !n.fase || !Array.isArray(n.historico) || !Array.isArray(n.noticias) || !(n.ano >= N.ANO1)) return ['estrutura incompleta'];
  const todos = Object.values(n.divs).flat(); if (new Set(todos).size !== todos.length) e.push('clube em duas divisões'); for (const id of todos) if (!U.clube(id)) e.push('clube desconhecido ' + id);
  for (const c of cs) { const t = n.series[c.id], d = U.divisao(c.divisao); if ((n.divs[d.id] || []).length !== d.vagas) e.push(`${d.id}: ${(n.divs[d.id] || []).length} clubes para ${d.vagas} vagas`); if (!t) { e.push('falta ' + c.id); continue; } const k = t.clubes.length; if (new Set(t.clubes).size !== k || t.jogos.length !== k * (k - 1) * 2 || t.datas.length !== (k - 1) * 2 || t.res.length % k || t.res.length > t.jogos.length || !/^\d*$/.test(t.res)) e.push(c.id + ': jogos ou resultados inválidos'); if (t.clubes.some(x => !n.divs[d.id].includes(x))) e.push(c.id + ': clube de outra divisão'); }
  return e;
};

// ---------- Para o resto da carreira ----------
N.temporada = (ano, n = VC.S.nacional) => n.historico.find(h => h.ano === ano) || null; // campeões, vices, acessos, quedas e, nas cinco últimas, a classificação final
N.divisaoDe = (id, n = N.estado(id)) => Object.keys(n.divs).find(k => n.divs[k].includes(U.id(id))) || null;
N.noticias = (q = {}, n = VC.S.nacional) => n.noticias.filter(x => (!q.tipo || x.tipo === q.tipo) && (!q.clube || x.clubes.includes(U.id(q.clube))) && (!q.camp || x.camp === q.camp) && (!q.desde || x.dia >= q.desde) && (!q.forte || x.forte)).reverse();

// ---------- Celular, aba Copa ----------
let vista = ''; N.mostra = v => { vista = v; };
const quando = d => { const q = VC.dados.data(d); return `${q.d} ${q.m}`; };
N.tela = (n, c, eu) => {
  const t = n.series[c.id], d = U.divisao(c.divisao), f = feitas(t), tab = N.classificacao(c.id, n), k = tab.length, sinal = v => v > 0 ? '+' + v : v, linha = x => `<tr class="${x.id === eu ? 'eu ' : ''}${x.pos === d.sobem || d.descem && x.pos === k - d.descem ? 'corte' : ''}"><td>${x.pos}</td><td>${X(curto(x.id))}</td><td><b>${x.p}</b></td><td>${x.j}</td><td>${x.v}</td><td>${x.e}</td><td>${x.d}</td><td>${x.gp}</td><td>${x.gc}</td><td>${sinal(x.sg)}</td><td>${Math.round(x.ap)}%</td></tr>`;
  const ult = f ? `<h3>Rodada ${f}, ${quando(t.datas[f - 1])}</h3>${N.jogos(t, f - 1).map(j => `<p>${X(curto(j.casa))} <b>${j.placar.join(' x ')}</b> ${X(curto(j.fora))}</p>`).join('')}` : '';
  return `<h3>${X(c.nome)} ${N.rotulo(n)}</h3><p class="linha">${f === t.datas.length ? 'Temporada encerrada.' : f ? `Próxima rodada: ${quando(t.datas[f])}.` : `Começa em ${quando(t.datas[0])}.`} ${d.sobem ? `Os ${d.sobem} primeiros sobem para a ${acima(d).nome}.` : ''} ${d.descem ? `Os ${d.descem} últimos caem.` : ''}</p><table class="tab nac"><tr><th></th><th>Clube</th><th>P</th><th>J</th><th>V</th><th>E</th><th>D</th><th>GP</th><th>GC</th><th>SG</th><th>%</th></tr>${tab.map(linha).join('')}</table>${ult}`;
};
const estados = S => [S.nacional, ...Object.values(S.ligas || {})].filter(n => n && n.v <= N.VERSAO);
const novidades = S => { const l = estados(S), t = l.flatMap(n => N.noticias({}, n)).sort((a, b) => b.dia - a.dia).slice(0, 18); return `<h3>Notícias</h3>${t.map(x => `<p><b>${quando(x.dia)}</b> ${X(x.t)}</p>`).join('') || '<p class="vazio">Os campeonatos ainda não começaram.</p>'}${l.filter(n => n.historico.length).map(n => `<h3>Campeões${paisDe(n) === 'br' ? '' : ', ' + X(U.pais(paisDe(n)).nome)}</h3>${n.historico.slice().reverse().map(h => `<p><b>${N.rotulo({ ...n, ano: h.ano })}</b> ${divs(paisDe(n)).filter(q => q.d.nivel < 3).map(q => `${paisDe(n) === 'br' ? X(q.c.nome) + ': ' : ''}${X(curto(h.campeao[q.c.id]))}`).join('. ')}</p>`).join('')}`).join('')}`; };
N.html = clube => {
  N.atualiza(); const S = VC.S, ns = estados(S); if (!ns.length) return clube(); const l = [['', 'Meu campeonato'], ...ns.flatMap(n => divs(paisDe(n)).map(q => [q.c.id, q.c.curto || q.c.nome])), ['noticias', 'Notícias']]; if (!l.some(q => q[0] === vista)) vista = '';
  return `<div class="postar">${l.map(([k, t]) => `<button data-nac="${k}" class="${k === vista ? 'on' : ''}">${X(t)}</button>`).join('')}</div>${!vista ? clube() : vista === 'noticias' ? novidades(S) : N.tela(N.estado(vista), U.campeonato(vista), S.temporada && S.temporada.eu)}`;
};
})();
