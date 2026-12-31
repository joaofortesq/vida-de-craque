// Observadores: que clubes acompanham o atleta, por quê, e quem chega a fazer proposta.
//  - Uma vez por semana cada clube das ligas pode ou não ver o atleta. O interesse sobe ou desce aos poucos em direção à avaliação dele.
//  - A avaliação usa: nível e atributos da posição, idade, evolução, jogos recentes, reputação, carência do elenco, força e divisão do clube neste ano.
//  - Clubes diferentes gostam de coisas diferentes, e nem todo interesse vira proposta.
//  - Não usa o sorteio do jogo: a semente é a mesma dos campeonatos da carreira. Fica em S.olheiros, com versão própria.
(() => {
const VC = window.VC, U = VC.universo, N = VC.nacional, K = VC.clube, O = VC.olheiros = { VERSAO: 1, OBSERVA: 36, INTERESSE: 52, PROPOSTA: 60 }, lim = (v, a, b) => Math.max(a, Math.min(b, v)), POSN = { GOL: 'goleiro', ZAG: 'zagueiro', LAT: 'lateral', VOL: 'volante', MEI: 'meia', PON: 'ponta', CA: 'centroavante' };
const media = l => l.reduce((a, b) => a + b, 0) / Math.max(1, l.length);
// O que falta no elenco muda um pouco a cada ano: gente sai, gente chega. Devolve as três posições mais fracas, da pior para a melhor
const falta = {}; O.carencias = (id, ano) => falta[id + ano] ||= (() => { const e = U.elenco(id), r = U.dado(`carencia:${id}:${ano}`), n = { GOL: 1, ZAG: 2, LAT: 2, VOL: 1, MEI: 2, PON: 2, CA: 1 }; return Object.keys(n).map(p => [p, media(e.filter(j => j.pos === p).sort((a, b) => b.geral - a.geral).slice(0, n[p] + 1).map(j => j.geral)) + r() * 5]).sort((a, b) => a[1] - b[1]).slice(0, 3).map(x => x[0]); })();
// O retrato do atleta nesta semana, igual para todos os clubes
O.retrato = S => {
  const D = VC.dados, g = D.geral(S), ch = D.POS[S.at.pos].chave, h = S.olheiros ? S.olheiros.hist : [], ult = S.stats.notas.slice(-6), id = K.id(S), c = U.clube(id), dv = id && U.divisao(K.divisaoDe(id, S)), grupo = k => { const l = ch.filter(a => D.ATR[a][1] === k); return l.length ? media(l.map(a => S.attrs[a])) - g : 0; };
  return { g, idade: S.at.idade, pos: S.at.pos, forma: ult.length ? media(ult.map(n => n.nota)) - 6.3 : 0, evo: h.length > 1 ? g - h[0][1] : 0, rep: S.rep, grupos: { t: grupo('t'), f: grupo('f'), m: grupo('m') }, pais: c ? c.pais : 'br', vitrine: !dv || dv.nivel > 2 ? 0 : dv.nivel === 2 ? .5 : 1, jogos: S.stats.jogos };
};
// Quanto o clube gostaria de ter o atleta, de 0 a 100, com os motivos
O.avalia = (id, a, n) => {
  const c = U.clube(id), f = N.forca(id, n), nivel = U.divisao(N.divisaoDe(id, n) || c.divisao).nivel, gosto = U.dado(`gosto:${n.semente}:${id}`), prefere = 'tfm'[Math.floor(gosto() * 3)], cisma = (gosto() - .5) * 14;
  const promessa = a.idade < 23 ? (23 - a.idade) * 1.1 : a.idade > 30 ? (30 - a.idade) * 1.4 : 0, dif = a.g + promessa - f, vaga = O.carencias(id, n.ano).indexOf(a.pos);
  let q = Math.exp(-dif * dif / (2 * (dif < 0 ? 22 : 90))) * 60 + ([22, 14, 8][vaga] || 0);
  q += lim(a.forma * 9, -16, 16) + a.rep * .1 + lim(a.evo, -3, 4) * 4 + lim(a.grupos[prefere] * .7, -6, 8) + cisma; if (c.pais !== a.pais && c.pais !== 'br') q -= a.rep < 45 ? 14 : a.rep < 70 ? 5 : 0; if (nivel === 1 && a.rep < 25) q -= 10;
  const m = vaga >= 0 && vaga < 2 ? `procura ${POSN[a.pos]}` : promessa > 2 && dif > -6 ? 'vê futuro em você' : a.forma > .7 ? 'gostou da sua fase' : dif >= 0 ? 'acha que você já joga lá' : 'quer ver você evoluir'; return { q: lim(q, 0, 100), dif, vaga, motivo: m };
};
const estado = S => S.olheiros && S.olheiros.v > O.VERSAO ? null : S.olheiros ||= { v: O.VERSAO, sem: Math.floor(S.dia / 7) - 1, c: {}, hist: [], rec: {} };
const ligas = S => Object.keys(N.PAISES).map(p => N.estado(p, S)).filter(n => n && n.v <= N.VERSAO); O.clubes = S => ligas(S).flatMap(n => Object.entries(n.divs).filter(([d]) => U.divisao(d).nivel < 3).flatMap(([, l]) => l.map(id => [id, n])));
const semana = (S, o, w) => {
  const a = O.retrato(S), eu = K.id(S), novos = [];
  for (const [id, n] of O.clubes(S)) {
    if (id === eu) { delete o.c[id]; continue; } const c = U.clube(id), r = U.dado(`olho:${n.semente}:${w}:${id}`), perto = c.pais === a.pais, ve = perto ? .16 + a.vitrine * .16 + a.rep / 260 : a.vitrine * .1 + a.rep / 420, x = o.c[id];
    if (r() < ve) { const { q } = O.avalia(id, a, n), y = x || { i: 0, v: 0, d: 0, a: 0 }; y.i = Math.round((y.i + (q * (.93 + r() * .14) - y.i) * (.3 + r() * .2)) * 10) / 10; y.v++; y.d = S.dia; if (y.i >= 10) o.c[id] = y; else delete o.c[id]; const k = y.i >= O.INTERESSE ? 2 : y.i >= O.OBSERVA ? 1 : 0; if (k > y.a) { y.a = k; novos.push([id, k, y.i]); } else if (y.i < O.OBSERVA - 8) y.a = 0; }
    else if (x) { x.i = Math.round(x.i * .985 * 10) / 10; if (x.i < 10) delete o.c[id]; }
  }
  o.hist.push([w, Math.round(a.g * 100) / 100]); if (o.hist.length > 10) o.hist.shift(); return novos.sort((x, y) => y[2] - x[2]);
};
const AVISO = [null, [c => `Um senhor com o casaco do ${c} passou o jogo anotando. O seu nome estava sublinhado.`, c => `Ligaram para o clube pedindo os seus vídeos. O número era do ${c}.`, c => `O roupeiro jura que viu gente do ${c} na arquibancada.`, c => `O ${c} pediu a lista dos seus jogos. Ninguém pede lista à toa.`],
  [(c, m) => `O observador do ${c} voltou. Terceira vez. Dizem que o clube ${m}.`, (c, m) => `Saiu numa coluna pequena: o ${c} ${m} e o seu nome está na mesa.`, (c, m) => `Um conhecido do ${c} mandou recado: o clube ${m}. Por enquanto, é só conversa.`]];
// Chamada quando o dia vira e quando as férias pulam semanas
O.passa = S => {
  if (!S || S.fase !== 'base' || !S.contrato || !S.stats.jogos) return; const o = estado(S); if (!o) return; const w = Math.floor(S.dia / 7); if (o.sem >= w) return; const de = Math.max(o.sem + 1, w - 11); let novos = []; for (let i = de; i <= w; i++) novos = semana(S, o, i); o.sem = w;
  const [x] = novos; if (!x) return; const n = N.estado(x[0], S), { motivo } = O.avalia(x[0], O.retrato(S), n), l = AVISO[x[1]], t = l[Math.floor(U.dado(`aviso:${w}:${x[0]}`)() * l.length)](U.clube(x[0]).nome, motivo); (S.recados ||= []).push(t); if (x[1] === 2) VC.vida.diario(`O ${U.clube(x[0]).nome} mostrou interesse.`);
};
O.lista = S => !S.olheiros || S.olheiros.v > O.VERSAO ? [] : Object.entries(S.olheiros.c).filter(([id, x]) => x.i >= O.OBSERVA && id !== K.id(S) && N.estado(id, S)).map(([id, x]) => ({ id, ...x })).sort((a, b) => b.i - a.i);
// Quem põe proposta na mesa agora. Quem ouviu "não" espera a próxima temporada; dois "nãos" seguidos esfriam por dois anos
O.ofertas = (S, max = 3, corte = O.PROPOSTA) => {
  const o = estado(S); if (!o) return []; const a = O.retrato(S), r = U.dado(`mesa:${S.nacional.semente}:${S.dia}`); return O.lista(S).filter(x => { const q = o.rec[x.id], n = N.estado(x.id, S); if (x.i < corte || !VC.liga.campDe(x.id, S, true) || (U.clube(x.id).pais !== 'br' && S.at.idade < 18)) return false; if (q && S.dia - q.d < (q.n > 1 ? 700 : 300)) return false; return O.avalia(x.id, a, n).dif > -6.5; }).map(x => ({ ...x, o: x.i + r() * 12 })).sort((x, y) => y.o - x.o).slice(0, max).map(x => x.id);
};
O.recusou = (id, S = VC.S) => { const o = estado(S); if (!o) return; const q = o.rec[id]; o.rec[id] = { d: S.dia, n: q && S.dia - q.d < 800 ? q.n + 1 : 1 }; if (o.c[id]) o.c[id].i = Math.round(o.c[id].i * .6); };
O.html = S => {
  const X = VC.esc, l = O.lista(S).slice(0, 6); if (!S.contrato) return ''; const a = l.length && O.retrato(S);
  return `<h3>Quem está de olho</h3>${l.map(x => { const n = N.estado(x.id, S), c = U.clube(x.id), d = U.divisao(K.divisaoDe(x.id, S)); return `<div class="pessoa"><h3>${X(c.nome)}</h3><p>${X(c.pais === 'br' ? d.nome : U.pais(c.pais).nome)}: ${X(O.avalia(x.id, a, n).motivo)}</p><i class="barra"><u style="width:${Math.min(100, x.i)}%"></u></i><small>${x.i >= O.PROPOSTA ? 'Pode fazer proposta' : x.i >= O.INTERESSE ? 'Interessado' : 'Só observando'}</small></div>`; }).join('') || '<p class="vazio">Por enquanto, ninguém de fora. Jogo bom chama gente.</p>'}`;
};
})();
