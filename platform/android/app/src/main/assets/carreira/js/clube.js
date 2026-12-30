// Clube atual do atleta, pelo identificador do universo ('br_pinhal_alto'). Quem precisar saber de quem ele é, pergunta aqui.
//  - clube: dono do contrato. joga: por quem entra em campo (muda no empréstimo). Fora do empréstimo são o mesmo.
//  - O contrato salvo continua com o apelido antigo ('pinhal', 'litoral') ou, em clube novo, com o próprio identificador. Os dois servem.
//  - S.vinculo tem versão própria e pode ser refeito a partir do contrato: o jogo antigo ignora, e apagar o campo desfaz a migração.
//  - Divisão não é guardada aqui: muda todo ano e vem de S.nacional.
(() => {
const VC = window.VC, U = VC.universo, K = VC.clube = { VERSAO: 1 }, CASA = 'br_pinhal_alto', MAX = 60; // CASA: o clube da cidade, onde a história começa
K.CASA = CASA;
// Onde joga quem assina com este clube. "empresta" vale enquanto o clube não tem temporada própria na carreira
K.destino = q => { const c = U.clube(q); return c ? c.empresta || c.id : null; };
// A carreira sabe jogar por este clube? Precisa de número no motor e de campeonato
K.jogavel = q => { const id = K.destino(q); return !!id && U.num(id) !== null && U.porCampeonato('br_campeonato_do_interior').some(c => c.id === id); };
K.e = (a, b) => !!U.id(a) && U.id(a) === U.id(b); // compara sem se importar com a forma (número, apelido ou identificador)

// ---------- Migração: explícita, repetível e sem perder o que já existe ----------
K.sincroniza = (S = VC.S) => {
  if (!S || (S.vinculo && S.vinculo.v > K.VERSAO)) return S && S.vinculo; const ct = S.contrato, id = ct && U.id(ct.clube); if (!id) return S.vinculo || null;
  const v = S.vinculo; if (v && v.clube === id && U.clube(v.joga)) return v; // já está certo
  return S.vinculo = { v: K.VERSAO, clube: id, joga: K.destino(id), pais: U.clube(id).pais, propostas: v && Array.isArray(v.propostas) ? v.propostas : [] }; // carreira antiga, ou contrato assinado num jogo anterior
};
// Contrato novo: guarda o contrato, o vínculo e a passagem
K.assina = (contrato, tipo, S = VC.S) => {
  const ant = S.contrato, mudou = !ant || !K.e(ant.clube, contrato.clube); S.contrato = contrato; const v = K.sincroniza(S);
  if (mudou) (S.clubes ||= []).push({ clube: contrato.clube, desde: S.dia, joga: v.joga, divisao: K.divisao(S), tipo }); return v;
};
K.proposta = (p, resp, S = VC.S) => { const l = S.vinculo ? S.vinculo.propostas : (S.vinculo = { v: K.VERSAO, clube: null, joga: null, pais: null, propostas: [] }).propostas; l.push({ dia: S.dia, clube: U.id(p.clube), valor: p.ajuda, anos: p.anos, resp }); if (l.length > MAX) l.splice(0, l.length - MAX); };

// ---------- Consultas ----------
K.id = (S = VC.S) => { const v = K.sincroniza(S); return v ? v.clube : null; }; K.joga = (S = VC.S) => { const v = K.sincroniza(S); return v && v.joga || CASA; }; // sem contrato, o clube da cidade
K.dados = (S = VC.S) => U.clube(K.joga(S)); K.num = (S = VC.S) => U.num(K.joga(S)); K.fala = (S = VC.S) => { const c = K.dados(S); return c.fala || c.curto; };
K.emprestado = (S = VC.S) => { const v = K.sincroniza(S); return !!v && !!v.clube && v.joga !== v.clube; }; K.pais = (S = VC.S) => { const v = K.sincroniza(S); return v && v.pais || 'br'; };
K.divisao = (S = VC.S) => { const id = K.id(S); return !id ? null : S.nacional && VC.nacional.divisaoDe(id, S.nacional) || U.clube(id).divisao; };
K.passagens = (S = VC.S) => (S.clubes || []).map((p, i, l) => ({ clube: U.id(p.clube), joga: p.joga || K.destino(p.clube), desde: p.desde, ate: l[i + 1] ? l[i + 1].desde : null, divisao: p.divisao || null, tipo: p.tipo || null }));
K.propostas = (S = VC.S) => S.vinculo ? S.vinculo.propostas : [];
K.confere = (S = VC.S) => { const e = [], v = S.vinculo; if (!S.contrato) return e; if (!v) return ['sem vínculo']; if (!K.e(v.clube, S.contrato.clube)) e.push('vínculo e contrato discordam'); if (!U.clube(v.joga)) e.push('clube em que joga não existe'); else if (v.pais !== U.clube(v.clube).pais) e.push('país errado'); if (S.temporada && S.temporada.eu && !(S.temporada.eu in S.temporada.tab)) e.push('fora da própria tabela'); const p = K.passagens(S), u = p[p.length - 1]; if (u && u.clube !== v.clube) e.push('última passagem não é o clube atual'); return e; };

// ---------- Celular, aba Atleta ----------
K.html = S => {
  const X = VC.esc, q = d => { const x = VC.dados.data(d); return `${x.m} ${VC.nacional.anoDe(d)}`; }, dv = U.divisao(K.divisao(S)), c = U.clube(K.id(S)); if (!c) return '';
  return `<p class="linha">${X(c.nome)}: ${dv ? X(dv.nivel > 2 ? 'clube do interior' : dv.nome) : ''}, ${X(U.pais(c.pais).nome)}.${K.emprestado(S) ? ` Você joga emprestado ao ${X(K.dados(S).nome)}.` : ''}</p>${K.passagens(S).length > 1 ? `<h3>Clubes</h3>${K.passagens(S).map(p => `<p><b>${q(p.desde)}${p.ate ? ' a ' + q(p.ate) : ', até hoje'}</b> ${X(U.clube(p.clube).nome)}${p.joga !== p.clube ? `, emprestado ao ${X(U.clube(p.joga).nome)}` : ''}</p>`).join('')}` : ''}`;
};
})();
