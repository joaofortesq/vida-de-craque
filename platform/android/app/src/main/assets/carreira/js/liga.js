// Temporada do atleta numa liga de verdade: Série A, Série B, Torneio de Acesso, Espanha ou Inglaterra.
//  - O campeonato é o mesmo que corre em segundo plano (nacional.js): mesmas datas, mesmos adversários. O placar do atleta entra na tabela.
//  - Pinhal Alto continua com a Copa do Vale e o Campeonato do Interior de temporada.js. Aqui só se desvia o que muda quando S.temporada.liga existe.
//  - Clube, propostas e mudança: clube.js, olheiros.js e fora.js.
(() => {
const VC = window.VC, UN = VC.universo, N = VC.nacional, K = VC.clube, O = VC.olheiros, D = VC.dados, V = VC.vida, C = VC.temporada, A = VC.locais, H = VC.historia, L = VC.liga = {}, S = () => VC.S, U = () => VC.ui, X = VC.esc, f = (q, t) => U().fala(q, t), e = (q, t, o) => U().escolha(q, t, o), lim = VC.clamp, virg = v => v.toFixed(1).replace('.', ','), PAUSA = 10;
// Qualquer clube do universo pelo identificador, no mesmo formato dos oito antigos: nome, placar e força
for (const c of UN.clubes()) Object.defineProperty(C.CLUBES, c.id, { value: [c.nome, c.curto.toUpperCase(), c.forca] }); // fora da contagem: a tabela do Interior continua com oito
const nm = id => C.CLUBES[id][0], tem = () => S() && S().temporada && S().temporada.liga ? S().temporada : null, est = t => N.estado(t.liga), serie = t => { const n = est(t); return n && n.ano === t.ano ? n.series[t.liga] : null; };
// ---------- Em que campeonato joga cada clube. "prox": já com quem subiu e quem caiu ----------
L.campDe = (q, s = S(), prox) => { const id = UN.id(q), n = id && N.estado(id, s); if (!n) return null; const dv = prox && n.proxima || n.divs, d = Object.keys(dv).find(k => dv[k].includes(id)), c = UN.campeonatos(UN.clube(id).pais).find(k => k.calendario && k.divisao === d && !(k.fora || []).includes(id)); return c ? c.id : null; };
// Dia em que o atleta se apresenta: ainda neste campeonato, se couber, ou dez dias antes do próximo
L.apresenta = (camp, s = S(), folga = PAUSA) => { const n = N.estado(camp, s), t = n.series[camp], min = camp === 'br_acesso' ? 4 : 8; if (!n.fechada && n.proxima === undefined && t.datas.filter(d => d >= s.dia + folga).length >= min) return s.dia + folga; let a = n.ano + 1; while (N.inicio(camp, a) - PAUSA < s.dia + folga) a++; return N.inicio(camp, a) - PAUSA; };
L.cria = camp => {
  const s = S(), n = N.estado(camp), t = n.series[camp], eu = K.joga(s), desde = t.datas.findIndex(d => d >= s.dia + 3); if (desde < 0 || !t.clubes.includes(eu)) return false;
  s.temporada = { n: (s.temporada ? s.temporada.n : 0) + 1, pro: 1, liga: camp, pais: UN.campeonato(camp).pais, ano: n.ano, nome: UN.campeonato(camp).nome, eu, desde, rodada: N.feitas(t), cal: [], tab: { [eu]: 1 }, jogos: 0, gols: 0, assist: 0, notas: [], fase: 'grupo' }; return true;
};
const rodadaDe = (t, d) => { const q = serie(t); return q ? q.datas.indexOf(d) : -1; }, jogoDa = (t, r) => { const j = N.jogos(serie(t), r).find(x => x.casa === t.eu || x.fora === t.eu); return { r, casa: j.casa === t.eu, adv: j.casa === t.eu ? j.fora : j.casa, h: UN.campeonato(t.liga).calendario.h || 960, dia: serie(t).datas[r], placar: j.placar }; };
L.jogo = (d = S().dia) => { const t = tem(); if (!t || t.fase === 'fim' || S().visita) return null; const r = rodadaDe(t, d); return r < 0 || r < t.desde || r < N.feitas(serie(t)) ? null : jogoDa(t, r); };
L.proximo = (d = S().dia) => { const t = tem(), q = t && serie(t); if (!q) return null; for (let r = Math.max(t.desde, N.feitas(q)); r < q.datas.length; r++) if (q.datas[r] > d || (q.datas[r] === d && !S().hoje.jogo)) return jogoDa(t, r); return null; };
L.tabela = () => N.classificacao(tem().liga); L.pos = () => { const x = L.tabela().find(q => q.id === tem().eu); return x ? x.pos : 0; };
// Folga: a semana seguinte ao fim do turno. Dia de jogo não tem treino
L.folga = d => { const t = tem(), q = t && serie(t), p = q && UN.campeonato(t.liga).calendario.pausaApos; return !!p && d > q.datas[p - 1] && d <= q.datas[p - 1] + 8; };
const treinoAntes = V.temTreino; V.temTreino = d => { const t = tem(); if (!t) return treinoAntes(d); return treinoAntes(d) && t.fase !== 'fim' && !S().visita && !L.folga(d) && rodadaDe(t, d) < 0; };
const mando = j => j.casa ? { h: j.h - 60, ate: j.h + 20, n: `Jogo em casa: ${nm(j.adv)}` } : { h: j.h - 150, ate: j.h - 60, n: `Viagem para o jogo: ${nm(j.adv)}` };
L.agenda = d => { const j = L.jogo(d); return j ? [{ ...mando(j), local: 'fora', id: 'jogo', forte: 1 }] : []; };
// ---------- Os pontos de temporada.js que mudam ----------
const antes = {}; for (const k of ['jogo', 'agenda', 'ordem', 'escala', 'entra', 'viraDia', 'fim', 'ferias', 'cria', 'podeAvancar', 'avanca', 'html', 'propostas']) antes[k] = C[k];
C.jogo = (d = S().dia) => tem() || (S().visita && S().temporada && S().temporada.liga) ? L.jogo(d) : antes.jogo(d); C.agenda = d => tem() ? L.agenda(d) : antes.agenda(d); C.ordem = () => tem() ? L.tabela().map(x => x.id) : antes.ordem(); C.entra = s => tem() ? L.entra(s) : antes.entra(); C.viraDia = () => tem() ? L.faltou() : antes.viraDia(); C.fim = () => tem() ? L.fim() : antes.fim();
C.cria = pro => { const camp = pro && S().contrato && S().contrato.pro && K.joga() !== K.CASA ? L.campDe(K.joga()) : null; if (!camp || !L.cria(camp)) antes.cria(pro); };
C.podeAvancar = () => { const s = S(), t = tem(); if (!t) return antes.podeAvancar(); if (s.fase !== 'base' || s.visita || t.fase === 'fim' || s.pendente) return false; const p = L.proximo(s.dia); return !p || p.dia > s.dia; };
C.avanca = () => tem() ? L.avanca() : antes.avanca(); C.html = () => tem() ? L.html() : antes.html();
// ---------- Escalação: disputa a vaga com quem joga na posição ----------
const elencoPos = (id, pos) => { const l = UN.elenco(id).filter(j => j.pos === pos && j.titular).map(j => j.geral), v = N.forca(id) - UN.forca(id); return (l.length ? l.reduce((a, b) => a + b, 0) / l.length : UN.forca(id) + 2) + v; };
L.nota = () => { const s = S(), ul = s.stats.notas.slice(-3), md = ul.length ? ul.reduce((a, b) => a + b.nota, 0) / ul.length : 6.2, ad = s.vinculo && s.vinculo.adapta !== undefined ? s.vinculo.adapta : 60; return D.geral(s) + (VC.fora.rel('marlene') - 45) * .12 + (md - 6.2) * 3.5 - (s.faltasSemana || 0) * 3 - Math.max(0, s.fadiga - 60) * .12 - (s.lesao ? s.lesao.grav * 6 : 0) - Math.max(0, 60 - ad) * .05; };
// As mesmas parcelas da nota acima, para mostrar ao jogador
L.pesos = () => { const s = S(), t = tem(), ul = s.stats.notas.slice(-3), md = ul.length ? ul.reduce((a, b) => a + b.nota, 0) / ul.length : 6.2, ad = s.vinculo && s.vinculo.adapta !== undefined ? s.vinculo.adapta : 60; return [['O seu nível perto dos titulares da posição', D.geral(s) - elencoPos(t.eu, s.at.pos)], ['Notas dos últimos três jogos', (md - 6.2) * 3.5], ['Confiança do técnico', (VC.fora.rel('marlene') - 45) * .12], ['Treinos perdidos na semana', -(s.faltasSemana || 0) * 3], ['Cansaço', -Math.max(0, s.fadiga - 60) * .12], ['Lesão', -(s.lesao ? s.lesao.grav * 6 : 0)], ['Adaptação à cidade', -Math.max(0, 60 - ad) * .05]].map(([n, v]) => [n, Math.round(v)]).filter(([, v]) => v); };
C.escala = () => { const t = tem(); if (!t) return antes.escala(); const v = L.margem = L.nota() - elencoPos(t.eu, S().at.pos); return v >= -4 ? 'titular' : v >= -13 ? 'reserva' : 'fora'; };
const palco = j => { const c = UN.clube(j.casa ? tem().eu : j.adv), es = UN.estadioDe(c.id), t = tem(), p = { gigante: 90, grande: 82, 'médio para grande': 76 }[c.porte] || 68; return { cena: es.cenario, fora: !j.casa, publico: Math.min(98, p + (t.liga === 'br_serie_b' ? -12 : t.liga === 'br_acesso' ? -25 : 0) + (classico(j) ? 14 : 0) + (j.r > 33 ? 6 : 0)) }; };
const classico = j => UN.rivais(tem().eu).find(q => q.clube === j.adv && q.peso >= 4);
L.importante = j => { const t = tem(), tb = L.tabela(), p = id => (tb.find(x => x.id === id) || { pos: 10 }).pos, jogou = N.feitas(serie(t)); return j.r === t.desde || j.r >= serie(t).datas.length - 2 || !!classico(j) || (jogou > 5 && ((p(t.eu) <= 4 && p(j.adv) <= 4) || (UN.divisao(UN.campeonato(t.liga).divisao).descem && p(t.eu) > 14 && p(j.adv) > 14))); };
// Trinta e oito jogos por ano: o salvamento guarda a nota dos últimos 120 e a soma dos anteriores; o diário, as últimas 260 linhas
// Cada divisão tem um tamanho de vitrine: perto do teto, a reputação quase não sobe
const fama = v => { const s = S(), t = tem(), teto = { br_acesso: 50, br_serie_b: 68, br_serie_a: 88 }[t && t.liga] || 104; return v <= 0 ? v * .6 : v * .8 * lim((teto - s.rep) / 32, .04, 1); };
const poda = s => { const n = s.stats.notas; while (n.length > 120) { const x = n.shift(), z = s.stats.velhas ||= { n: 0, soma: 0 }; z.n++; z.soma = Math.round((z.soma + x.nota) * 10) / 10; } if (s.diario.length > 260) s.diario.splice(0, s.diario.length - 260); };
// ---------- Dia de jogo ----------
const ESTILO = c => c.estilo[0].toUpperCase() + c.estilo.slice(1);
L.entra = async simular => {
  const s = S(), t = tem(), j = L.jogo(); if (!j || s.hoje.jogo) return U().toast('Hoje não tem jogo.'); const adv = UN.clube(j.adv), cl = classico(j); let esc = C.escala();
  if (!simular) {
    if (!j.casa) await VC.fora.viagem(j); if (s.lesao) { const i = await e('marlene', `${s.lesao.n}. O departamento médico deixou a decisão com você. Dá para jogar?`, [{ t: 'Dá. Eu aguento.', nota: 'Rende menos e pode piorar', ef: {} }, { t: 'Não dá. Prefiro ficar fora.', ef: { rel: { marlene: 3 } } }]); if (i === 1) esc = 'fora'; }
    if (cl) await f(null, `${cl.nome || 'Clássico'}. ${j.casa ? 'Desde cedo a rua do estádio não anda.' : 'O ônibus entra escoltado e ninguém fala alto.'}`); await VC.fora.tecnico(esc, j);
  }
  s.hoje.jogo = 1; const n = est(t), par = j.casa ? [t.eu, j.adv] : [j.adv, t.eu], base = N.resultadoDe(n, t.liga, j.r, ...par), meu = p => j.casa ? p : [p[1], p[0]]; let [gA, gB] = meu(base), r = null, min = 90, entra = 0; const nivel = Math.round((N.forca(t.eu) + N.forca(j.adv)) / 2);
  if (esc === 'fora') { if (!simular) await f(null, `Você vê o jogo de terno, na tribuna. Acaba ${gA} a ${gB}.`); V.muda({ moral: gA > gB ? 1 : -3, atr: { vis: .1 } }, simular); }
  else if (simular) { r = L.simula(gA, gB, esc); min = esc === 'titular' ? 90 : 35; }
  else {
    const i = await e('marlene', `${adv.nome}: ${ESTILO(adv)}. O que você faz com isso?`, [{ t: 'O simples. Ajudo o time a ter a bola.', ef: { atr: { dec: .05 } } }, { t: 'Vou para cima. Quero decidir.', ef: { moral: 3, img: 2 } }, { t: 'Fecho o meu lado primeiro.', ef: { atr: { mar: .05 } } }]); let pA = 0, pB = 0;
    if (esc === 'reserva') { entra = L.margem >= -7 ? 46 : L.margem >= -10 ? 64 : 75; pA = Math.floor(gA * entra / 90); pB = Math.floor(gB * entra / 90); await f(null, entra < 50 ? `Intervalo: ${pA} a ${pB}. No vestiário, alguém grita o seu nome e aponta o campo.` : `${pA} a ${pB}, ${entra} minutos. Alguém grita o seu nome e aponta o campo.`); }
    min = 90 - entra; const real = entra ? Math.max(1.5, VC.graf.tempoJogo * min / 90) : VC.graf.tempoJogo, mis = VC.roteiro.missao(pA - pB, min, real); await f('marlene', mis.fala);
    r = await VC.principal.joga({ modo: 'partida', campo: 'estadio', ...palco(j), hora: j.h, nivel, ...(entra ? { comeca: entra, placar0: [pA, pB], real } : {}), missao: mis.missao, missaon: mis.missaon, missaot: mis.missaot, titulo: `${t.nome}: ${j.casa ? nm(t.eu) + ' x ' + adv.nome : adv.nome + ' x ' + nm(t.eu)}`, nomes: [C.CLUBES[t.eu][1], C.CLUBES[j.adv][1]], clubes: [t.eu, j.adv] });
    [gA, gB] = r.placar; if (r.falhou) r.missao = null; r.missaot = mis.missaot; if (r.missao) { V.muda({ rel: { marlene: 2 } }, true); r.nota += .2; } if (i === 0 && r.passes[1] > 6 && r.passes[0] / r.passes[1] > .75) r.nota = Math.min(10, r.nota + .3); r.nota = Math.round(r.nota * 10) / 10; N.anota(n, t.liga, j.r, j.casa ? [gA, gB] : [gB, gA]);
  }
  const venceu = gA > gB, plac = `${K.fala()} ${gA} x ${gB} ${adv.nome}`;
  if (r) {
    V.guardaJogo(r, t.nome); poda(s); t.jogos++; t.gols += r.gols; t.assist += r.assist; t.notas.push(r.nota); { const q = .35 + .65 * min / 90; s.energia = Math.max(5, s.energia - 26 * q); s.fadiga = Math.min(100, s.fadiga + 24 * q); } if (!simular) await U().resultadoJogo(r, `${t.nome}, rodada ${j.r + 1}`);
    const q = r.nota, bicho = { br_serie_a: 1500, br_serie_b: 700, br_acesso: 350 }[t.liga] || 3000; V.muda({ rep: fama(Math.max(-1.5, (q - 6.2) * 1.3 + r.gols * .8 + r.assist * .4)), moral: venceu ? 5 : gA === gB ? 0 : -3, din: (venceu ? bicho : 0) + (s.patro ? s.patro.v : 0), rel: { marlene: Math.round((q - 6) * 1.8), biel: 1 }, diario: simular && !r.gols && q < 7.8 ? null : `${t.nome}: ${plac}. Nota ${virg(q)}${r.gols ? `, ${r.gols} gol${r.gols > 1 ? 's' : ''}` : ''}.` }, simular); VC.fora.cresce(1.2 + (q > 7 ? 1 : 0));
    if (!simular) { if (r.gols && !s.flags['gol_' + t.eu]) V.post(VC.fora.jornal(), `Primeiro gol de ${V.ap()} pelo ${nm(t.eu)}!`, 1); else if (q >= 7.8 || r.gols > 1) V.post(VC.fora.jornal(), `${V.ap()} ${r.gols > 1 ? 'fez ' + r.gols : 'comandou o time'} contra o ${adv.nome}: ${gA} a ${gB}.`, 1); else if (q < 5.2) V.post(VC.fora.jornal(), `Noite apagada de ${V.ap()} contra o ${adv.nome}.`, -1); } if (r.gols) s.flags['gol_' + t.eu] ??= s.dia;
  } else if (!simular) V.diario(`${t.nome}: ${plac}. Ficou fora da relação.`);
  if (simular) return { ...j, gA, gB, esc, r };
  s.min = Math.max(s.min, j.casa ? j.h + 130 : Math.min(1430, j.h + 260)); s.fome = Math.max(8, s.fome - 18); const l = r && V.riscoLesao(1.05); if (l) await f(null, `No vestiário, o corpo esfria e a dor aparece. ${l.n}.`); if (r && (r.nota >= 7.6 || (!venceu && cl)) && VC.rnd() < .5) await C.coletiva(r, venceu, adv.nome);
  VC.save.gravar(s); await U().escurece(async () => { VC.principal.poe('casa', 396.9, 398.2); }); U().toast('A tabela fecha à noite, com os outros resultados.');
};
// Jogo que o atleta prefere não jogar na tela: o time faz o resultado dele; a nota sai do nível, da fase e do que o time fez
const PESO = { CA: [.36, .12], PON: [.24, .22], MEI: [.17, .26], VOL: [.07, .1], LAT: [.05, .14], ZAG: [.06, .03], GOL: [0, .01] };
L.simula = (gA, gB, esc) => { const s = S(), t = tem(), g = D.geral(s) - N.forca(t.eu) - 2, tempo = esc === 'titular' ? 1 : .45, [pg, pa] = PESO[s.at.pos]; let gols = 0, assist = 0; for (let i = 0; i < gA; i++) if (VC.rnd() < pg * tempo * lim(1 + g * .03, .5, 1.5)) gols++; else if (VC.rnd() < pa * tempo * lim(1 + g * .03, .5, 1.5)) assist++; const nota = Math.round(lim(6.35 + g * .045 + (s.moral - 60) * .008 + (gA > gB ? .35 : gA < gB ? -.35 : 0) + gols * .9 + assist * .5 + VC.gauss() * .8 - (gB > 2 && ['GOL', 'ZAG'].includes(s.at.pos) ? .5 : 0), 3.5, 10) * 10) / 10; return { nota, gols, assist, defesas: s.at.pos === 'GOL' ? Math.max(0, 4 - gB) : 0, desarmes: 0, passes: [0, 0], placar: [gA, gB], faltas: 0, dribles: 0, simulado: 1 }; };
L.faltou = () => { const s = S(), j = L.jogo(); if (!j) return []; V.relacao('marlene', -14); V.diario('Faltou ao jogo contra o ' + nm(j.adv) + '.'); s.rep = Math.max(0, s.rep - 3); return [`O ${K.fala()} jogou contra o ${nm(j.adv)} sem você. O clube quer uma explicação por escrito.`]; };
// Depois que os campeonatos andam: rodada nova, meio do ano e fim da temporada
L.vira = s => {
  const t = s.temporada; if (!t || !t.liga || s.fase !== 'base') return; const n = est(t), q = serie(t); VC.fora.dia(s); if (!q) { t.fase = 'fim'; s.pendente = 'temporada'; return; } const fe = N.feitas(q);
  if (fe !== t.rodada) { t.rodada = fe; const x = L.tabela().find(y => y.id === t.eu), j = fe > t.desde && jogoDa(t, fe - 1); if (j && j.dia === s.dia - 1) (s.recados ||= []).push(`Rodada ${fe}: ${nm(t.eu)} ${(j.casa ? j.placar : [j.placar[1], j.placar[0]]).join(' x ')} ${nm(j.adv)}. ${x.pos}º lugar, ${x.p} pontos.`); }
  if (fe === q.datas.length) { if (n.fechada && t.fase !== 'fim') s.pendente = 'temporada'; return; }
  const p = UN.campeonato(t.liga).calendario.pausaApos; if (p && fe === p && !t.janela && s.dia - s.contrato.dia > 120 && s.dia >= q.datas[p - 1] + 5 && !s.pendente) { t.janela = 1; const l = O.ofertas(s, 1, 72); if (l.length) { s.pendente = 'janela'; t.alvo = l[0]; } }
};
// ---------- Fim da temporada ----------
const fecha = (s, t, x, tot) => { const md = t.notas.length ? t.notas.reduce((a, b) => a + b, 0) / t.notas.length : 0; s.historico = (s.historico || []).concat({ n: t.n, idade: s.at.idade, nome: `${t.nome} ${N.rotulo(est(t))}`, clube: t.eu, jogos: t.jogos, gols: t.gols, assist: t.assist, media: md, pos: x ? x.pos : 0, ...(tot ? {} : { parte: 1 }) }); return md; };
L.fim = async () => {
  const s = S(), t = tem(); s.pendente = 'temporada'; t.fase = 'fim'; VC.save.gravar(s); s.titulos = s.titulos || []; const n = est(t), c = UN.campeonato(t.liga), d = UN.divisao(c.divisao), tb = n.ano === t.ano ? L.tabela() : [], x = tb.find(q => q.id === t.eu); let md = t.notas.length ? t.notas.reduce((a, b) => a + b, 0) / t.notas.length : 0;
  if (!t.pago && x) {
    t.pos = x.pos; t.camp = tb[0].id; t.vice = tb[1].id; const camp = x.pos === 1, sobe = d.sobem && x.pos <= d.sobem, cai = d.descem && x.pos > tb.length - d.descem, premio = { br_serie_a: 60000, br_serie_b: 15000, br_acesso: 5000 }[t.liga] || 150000;
    if (camp) { s.titulos.push(`${t.nome} ${N.rotulo(n)}`); V.muda({ moral: 25, rep: d.nivel === 1 ? 14 : 8, din: premio, diario: `CAMPEÃO: ${t.nome}!`, post: [UN.clube(t.eu).completo, `É CAMPEÃO! ${t.nome} ${N.rotulo(n)} é do ${nm(t.eu)}!`, 1] }); await VC.fora.taca(t); }
    else if (sobe) { s.titulos.push(`Acesso com o ${nm(t.eu)}, ${n.ano}`); V.muda({ moral: 16, rep: 5, din: Math.round(premio / 3), diario: `Subiu de divisão com o ${nm(t.eu)}.` }); await f(null, `Quando o juiz apita, ninguém sabe a quem abraçar. ${nm(t.eu)} sobe. ${UN.clube(t.eu).torcida[0].toUpperCase() + UN.clube(t.eu).torcida.slice(1)}: a torcida inteira cabe no gramado hoje.`); }
    else if (cai) { V.muda({ moral: -16, rep: -3, diario: `Rebaixado com o ${nm(t.eu)}.` }); await f(null, `O rádio de alguém confirma o outro resultado. ${nm(t.eu)} cai. No vestiário, só o barulho do chuveiro.`); }
    else await f('marlene', x.pos <= 6 ? `${x.pos}º lugar. Faltou um passo, e a gente sabe qual foi.` : x.pos <= 12 ? `${x.pos}º. Ninguém faz festa por isso, ninguém perde o sono. No ano que vem eu quero perder o sono.` : `${x.pos}º. Sofremos mais do que devia.`);
    if (md >= 7.2 && t.jogos >= 15) { s.titulos.push(`Seleção do campeonato: ${t.nome} ${N.rotulo(n)}`); V.muda({ rep: 6, moral: 6, diario: 'Eleito para a seleção do campeonato.', post: [VC.fora.jornal(), `${V.ap()} está entre os onze melhores da ${t.nome}: ${t.gols} gols e média ${virg(md)}.`, 1] }); }
    fecha(s, t, x, true); await U().fimTemporada(t, md, camp);
  }
  const novo = !t.pago; t.pago = 1; VC.save.gravar(s); if (novo && s.rep >= 62 && md >= 6.9 && t.jogos >= 12) await C.selecao(); await L.propostas(md); if (S().fase === 'fim') return; await C.ferias();
};
// ---------- Propostas: o clube atual, quem os observadores trouxeram e, quando faz sentido, a volta para casa ----------
const base = v => Math.round(v / (v > 20000 ? 1000 : 100)) * (v > 20000 ? 1000 : 100);
L.salario = (id, s = S()) => { const c = UN.clube(id), camp = L.campDe(id, s, true), g = D.geral(s), k = lim(.7 + (N.forca(id) - 60) / 40, .6, 1.5); return base(id === K.CASA ? 1800 + Math.max(0, g - 45) * 190 + s.rep * 22 : camp === 'br_serie_b' ? (4000 + Math.max(0, g - 50) * 330 + s.rep * 45) * k : camp === 'br_acesso' ? 2600 + Math.max(0, g - 48) * 220 + s.rep * 28 : camp === 'br_serie_a' ? (11000 + Math.max(0, g - 52) * 1100 + s.rep * 140) * k : (38000 + Math.max(0, g - 58) * 3800 + s.rep * 500) * k); };
L.proposta = (id, s = S()) => {
  const c = UN.clube(id), camp = L.campDe(id, s, true), n = N.estado(id, s), dv = UN.divisao(UN.campeonato(camp || 'br_campeonato_do_interior').divisao || 'br_interior'), v = D.geral(s) - elencoPos(id, s.at.pos), vaga = O.carencias(id, n.ano).includes(s.at.pos), atual = K.e(id, K.id(s)), cid = UN.cidade(c.cidade);
  return { clube: { [K.CASA]: 'pinhal', br_litoral: 'litoral' }[id] || id, ajuda: L.salario(id, s), anos: s.at.idade > 31 ? 1 : s.at.idade > 28 ? 2 : c.pais === 'br' ? 3 : 4, casa: cid.id === s.vinculo.mora ? (id === K.CASA ? 'Perto da família' : 'Você continua na mesma cidade') : id === K.CASA ? 'De volta a Nova Araçá' : `Apartamento em ${cid.nome}${c.pais === 'br' ? '' : `, ${UN.pais(c.pais).nome}`}`, escola: v >= -4 ? 'Chega para ser titular' : vaga ? 'A posição está aberta. Brigue por ela' : v >= -13 ? 'Começa no banco' : 'Aposta para o futuro', info: `${atual ? 'Renovação. ' : ''}${id === K.CASA ? 'Campeonato do Interior' : `${UN.campeonato(camp).nome}`}. Força ${Math.round(N.forca(id, n))}.` };
};
L.quer = () => { const s = S(), t = tem(), md = t && t.notas.length ? t.notas.reduce((a, b) => a + b, 0) / t.notas.length : 6; return D.geral(s) - N.forca(K.id(s)) > -13 || md >= 6.4; }; // o clube atual renova?
const conversa = async (L0, tent) => { // negocia até escolher; a mesma conta de antes
  const s = S(), regis = !!s.flags.regisAssinou, helena = !!s.flags.helenaOk; let tentou = !!tent, o = null; while (!o) { const r = await U().contratos(L0, { regis, helena, tentou, pro: 1 }); if (r.acao === 'pedir') { tentou = true; const q = L0[r.i]; if (VC.rnd() < .42 + s.rep / 220 + (helena ? .2 : 0)) { q.ajuda = base(q.ajuda * 1.18); await f(null, `O ${D.CLUBES[q.clube].n} melhorou: ${VC.reais(q.ajuda)} por mês.`); } else await f(null, '“É o que temos.” O papel volta para o meio da mesa do mesmo jeito.'); } else o = L0[r.i]; } return o;
};
L.assina = async (o, lista, motivo) => {
  const s = S(), de = K.joga(s), regis = !!s.flags.regisAssinou, helena = !!s.flags.helenaOk, mesmo = K.e(o.clube, K.id(s)) && !K.emprestado(s); for (const q of lista) { K.proposta(q, q === o ? 'aceita' : 'recusada'); if (q !== o && !K.e(q.clube, K.id(s))) O.recusou(UN.id(q.clube), s); }
  if (o.fica) return false; const { info, fica, ...ct } = o; K.assina({ ...ct, pro: 1, dia: s.dia, comissao: regis ? 30 : helena ? 10 : 0, agente: regis ? 'Régis Falcão' : helena ? 'Helena Prado' : null }, motivo || 'profissional'); const N0 = D.CLUBES[o.clube].n; V.muda({ rep: fama(mesmo ? 1 : 4), moral: 8, diario: `${mesmo ? 'Renovou' : 'Assinou'} com o ${N0}: ${VC.reais(o.ajuda)} por mês.`, post: [N0, mesmo ? `${V.ap()} fica!` : `${V.ap()} é nosso!`, 1] }); VC.save.gravar(s); if (!mesmo) await VC.fora.muda(de, UN.id(o.clube)); return true;
};
L.propostas = async () => {
  const s = S(), id = K.id(s), of = O.ofertas(s, 3), l = []; if (s.at.idade >= 33 && !of.length && !L.quer()) { await f(null, 'O telefone não toca. Aos trinta e poucos, silêncio também é resposta.'); return; }
  if (L.quer()) l.push(L.proposta(id)); else await f('marlene', 'Vou falar olhando para você: o clube não vai renovar. Não é o que você fez. É o que o time precisa.'); for (const q of of) l.push(L.proposta(q));
  if (id !== K.CASA && (s.at.idade >= 30 || !l.length || (s.vinculo.saudade || 0) > 75)) l.push(L.proposta(K.CASA)); if (of.length) await VC.fora.mesa(of); const o = await conversa(l); await L.assina(o, l);
};
// No meio do ano, só chega proposta de quem quer muito
L.janela = async () => {
  const s = S(), t = tem(), id = t && t.alvo; s.pendente = null; if (!id || !L.campDe(id)) return; delete t.alvo; const at = { clube: s.contrato.clube, ajuda: s.contrato.ajuda, anos: s.contrato.anos, casa: 'Nada muda', escola: 'O seu contrato de hoje', info: 'Ficar e terminar o campeonato.', fica: 1 }, l = [at, L.proposta(id)]; await VC.fora.mesa([id], true); const o = await conversa(l); if (o === at) { await L.assina(o, l); VC.save.gravar(s); return; }
  fecha(s, t, L.tabela().find(q => q.id === t.eu), false); t.pago = 1; t.fase = 'fim'; await L.assina(o, l, 'meio do ano'); await L.salta(UN.id(o.clube), 7); VC.save.gravar(s);
};
// ---------- Férias e apresentação ----------
const envelhece = s => { if (s.dia - (s.idadeDia ?? s.dia - 400) < 300) return; s.idadeDia = s.dia; s.at.idade++; for (const k in s.attrs) { const fis = D.ATR[k][1] === 'f'; s.attrs[k] = lim(s.attrs[k] + (s.at.idade < 24 ? (s.pot[k] - s.attrs[k]) * .10 : s.at.idade > 30 ? fis ? -1.8 : .2 : 0), 5, s.pot[k]); } };
L.salta = async (id, folga) => { const s = S(); await U().escurece(async () => { const camp = L.campDe(id, s, true); s.dia = Math.max(s.dia + 2, L.apresenta(camp, s, folga)); s.min = 420; s.hoje = {}; s.lesao = null; s.energia = 95; s.fome = 70; s.fadiga = 5; s.faltasSemana = 0; s.moral = Math.max(55, s.moral); envelhece(s); s.pendente = null; N.atualiza(s); O.passa(s); if (!L.cria(L.campDe(id, s))) { s.temporada = { ...s.temporada, liga: undefined }; antes.cria(true); } s.recados = (s.recados || []).slice(-2); VC.principal.poe('casa', 396.9, 398.2); }); };
C.ferias = async () => {
  const s = S(), id = K.joga(s); if (id === K.CASA || !s.contrato.pro) { const ant = s.at.idade; await antes.ferias(); if (S().at.idade > ant) S().idadeDia = S().dia; return; }
  if (s.at.idade >= 33) { const i = await e(null, `${s.at.idade} anos. O joelho avisa a chuva com dois dias de antecedência.`, [{ t: 'Mais uma temporada.', ef: {} }, { t: 'Está na hora de parar.', ef: {} }]); if (i === 1) return C.aposenta(); }
  const d = s.dia, idade = s.at.idade; await L.salta(id, 12); VC.save.gravar(s); V.diario(`Começou a temporada ${s.temporada.n}, com ${s.at.idade} anos: ${s.temporada.nome}.`); await VC.fora.volta(s.dia - d, s.at.idade > idade);
};
// Do primeiro contrato em diante: Pinhal, os interessados e, no empréstimo, o dono do contrato
C.propostas = async md => {
  const s = S(), t = s.temporada, g = D.geral(s), ok = VC.roteiro.chamado(s); if (!ok) return antes.propostas(md);
  if (!t.pro) await f('marlene', 'Senta. O pessoal do profissional pediu o seu nome. Eu disse que já estava escrito.'); const k = Math.max(0, g - 45), b50 = v => Math.round(v / 50) * 50, l = [], dono = K.id(s), lit = K.e(dono, 'litoral'), regis = !!s.flags.regisAssinou, helena = !!s.flags.helenaOk;
  l.push({ clube: 'pinhal', ajuda: b50(1800 + k * 190 + s.rep * 22 + t.n * 200), anos: 2, casa: 'Perto da família', escola: C.escola() ? 'Horário livre para a escola' : 'Titularidade disputada', info: 'Campeonato do Interior.' });
  s.vinculo.mora ||= UN.clube(K.CASA).cidade; const of = O.ofertas(s, 3).filter(x => !K.e(x, 'litoral')); if ((lit || (s.rep >= 34 && (md >= 6.6 || g >= 54))) && L.campDe('litoral', s, true)) l.push(L.proposta('br_litoral')); for (const q of of) if (l.length < 4) l.push(L.proposta(q));
  if (regis) await f('regis', 'Trinta por cento, campeão. Lembra? Eu lembro.'); else if (helena) await f('helena', 'Li tudo com a sua mãe. Marquei com lápis o que dá para pedir.'); if (lit) await f('nestor', 'O empréstimo acabou. O Litoral quer você de verdade agora, em Porto Marlim. Mas o papel ainda é seu.'); if (of.length) await VC.fora.mesa(of);
  const o = await conversa(l); for (const q of l) { K.proposta(q, q === o ? 'aceita' : 'recusada'); if (q !== o && !K.e(q.clube, 'pinhal')) O.recusou(UN.id(q.clube), s); } const { info, ...ct } = o, era = t.pro, casa = K.e(o.clube, 'pinhal'); K.assina({ ...ct, pro: 1, dia: s.dia, comissao: regis ? 30 : helena ? 10 : 0, agente: regis ? 'Régis Falcão' : helena ? 'Helena Prado' : null }, 'profissional');
  V.muda({ rep: era ? 2 : 8, moral: 12, din: era ? 0 : 1000, diario: `${era ? 'Assinou' : 'PROFISSIONAL! Assinou'} com o ${D.CLUBES[o.clube].n}: ${VC.reais(o.ajuda)} por mês.`, post: [D.CLUBES[o.clube].n, `${V.ap()} ${era ? 'é nosso' : 'assina o primeiro contrato profissional'}!`, 1] }); s.promovido = 1; VC.save.gravar(s);
  if (!era) { await f('mae', 'Profissional. Meu filho é profissional. Eu vou ter que sentar, segura esse pão.'); await f('pai', 'A linha 12 inteira vai saber amanhã. Cinco da manhã eu já conto para o primeiro.'); } if (!casa) await VC.fora.muda(K.CASA, UN.id(o.clube));
};
// ---------- Adiantar: treino e descanso normais, com o peso de um dia de elenco grande ----------
const passaAte = alvo => { const s = S(), tipos = V.treinosPara(s.at.pos).filter(k => k !== 'coletivo'); let n = 0; while (s.dia < alvo && n++ < 90) { if (V.temTreino(s.dia) && !s.hoje.treinou && s.min < 700) { s.hoje.treinou = 1; if (!s.lesao) V.aplicaTreino(tipos[n % Math.min(4, tipos.length)], 50 + VC.rnd(20), 'leve', 'ct', .15); if (n % 4 === 0) V.relacao('marlene', 1); } if (V.util(s.dia) && C.escola() && !s.hoje.escola && s.min < 870) { s.hoje.escola = 1; s.escola.pres++; } if (s.lesao) s.hoje.tratou = 1; s.fome = 60; s.fadiga = Math.max(0, s.fadiga - 16); s.min = Math.max(s.min, 1320); V.dorme(420); if (s.pendente) break; } };
const resolve = async () => { const s = S(); if (s.pendente === 'temporada') await C.fim(); else if (s.pendente === 'janela') await L.janela(); };
const alvoDe = () => { const s = S(), p = L.proximo(), t = tem(); if (p) return p.dia; const n = est(t); return Math.max(s.dia + 1, ...Object.values(n.series).map(q => q.datas[q.datas.length - 1] + 1)); };
L.avanca = async () => { const s = S(); if (!C.podeAvancar()) return; const m = s.moral; await U().escurece(async () => { passaAte(alvoDe()); VC.principal.poe('casa', 396.9, 398.2); }); s.recados = []; const j = L.jogo(); U().toast(`Hoje é ${D.data(s.dia).sem}${j ? `, dia de jogo contra o ${nm(j.adv)}` : ''}.`); await resolve(); };
L.podeCorrer = () => { const s = S(), t = tem(); return !!t && s.fase === 'base' && !s.visita && t.fase !== 'fim' && !s.pendente && !!L.proximo(); };
// Várias rodadas de uma vez: para no próximo jogo grande, numa lesão, numa proposta ou depois de seis jogos
L.corre = async () => {
  const s = S(); if (!L.podeCorrer()) return; const l = []; await U().escurece(async () => { while (l.length < 6 && !s.pendente) { const p = L.proximo(); if (!p) { passaAte(alvoDe()); break; } if (p.dia > s.dia) passaAte(p.dia); if (s.pendente) break; const j = L.jogo(); if (!j) break; if (l.length && L.importante(j)) break; s.min = Math.max(s.min, j.h); const q = await L.entra(true); l.push(q); const les = q.r && V.riscoLesao(.8); s.min = 1320; V.dorme(420); if (les && les.grav > 1) break; } VC.principal.poe('casa', 396.9, 398.2); }); s.recados = []; VC.save.gravar(s);
  if (l.length) { const t = tem(), n = U().painel(`<header><h1>${l.length} rodada${l.length > 1 ? 's' : ''}</h1></header><div class="tela solta">${l.map(q => `<p><b>${q.gA} x ${q.gB}</b> ${q.casa ? 'contra' : 'fora, contra'} ${X(nm(q.adv))}. ${q.r ? `Nota ${virg(q.r.nota)}${q.r.gols ? `, ${q.r.gols} gol${q.r.gols > 1 ? 's' : ''}` : ''}${q.r.assist ? `, ${q.r.assist} assistência${q.r.assist > 1 ? 's' : ''}` : ''}` : 'Você ficou fora'}</p>`).join('')}<p class="linha">${X(nm(t.eu))}: ${L.pos()}º lugar.${s.lesao ? ` ${X(s.lesao.n)}, uns ${Math.ceil(s.lesao.dias)} dias.` : ''}</p></div><button class="ouro">Continuar</button>`, 'larga'); await new Promise(r => { n.querySelector('.ouro').onclick = () => { VC.som.clique(); n.fim(); r(); }; }); }
  const j = L.jogo(); if (j && !s.pendente) U().toast(`Hoje: ${classico(j) ? 'clássico' : 'jogo grande'} contra o ${nm(j.adv)}.`); await resolve();
};
L.botoes = s => { if (!tem()) return ''; const j = L.jogo(); return `<div class="postar">${j && !s.hoje.jogo ? '<button data-vaijogo="1">Ir para o jogo</button>' : ''}${L.podeCorrer() ? '<button data-corre="1">Simular até o próximo jogo grande</button>' : ''}</div>`; };
L.vai = async () => { const s = S(), j = L.jogo(); if (!j || s.hoje.jogo) return U().toast('Hoje não tem jogo.'); const g = mando(j); if (s.min > g.ate) return U().toast(j.casa ? 'O jogo já começou sem você.' : 'O time já viajou.'); if (s.min < g.h) V.passa(g.h - s.min); if (j.casa && s.min < j.h) V.passa(j.h - s.min); await L.entra(); };
// Quem acorda com assunto pendente resolve antes de sair
const acorda = A.acorda; A.acorda = async () => { await acorda(); if (S() && S().pendente === 'janela') await L.janela(); }; const retoma = H.retoma; H.retoma = async () => S().pendente === 'janela' ? L.janela() : retoma();
L.html = () => {
  const s = S(), t = tem(), q = serie(t), px = []; if (q) for (let r = Math.max(t.desde, N.feitas(q)); r < q.datas.length && px.length < 4; r++) px.push(jogoDa(t, r)); const md = t.notas.length ? t.notas.reduce((a, b) => a + b, 0) / t.notas.length : 0;
  return `${q ? N.tela(est(t), UN.campeonato(t.liga), t.eu).replace(/<h3>Rodada [\s\S]*$/, '') : '<p class="vazio">Temporada encerrada.</p>'}${px.length ? '<h3>Próximos jogos</h3>' + px.map(j => { const d = D.data(j.dia); return `<p><b>${d.sem}, ${d.d} ${d.m}, ${VC.hora(j.h)}</b> ${j.casa ? 'em casa contra ' : 'fora, contra '}${X(nm(j.adv))}</p>`; }).join('') : ''}<p class="linha">Você: ${t.jogos} jogos, ${t.gols} gols, ${t.assist} assistências${md ? ', média ' + virg(md) : ''}. Hoje ${X(VC.fora.nome('tecnico'))} ${{ titular: 'escalaria você como titular', reserva: 'deixaria você no banco', fora: 'não relacionaria você' }[C.escala()]}.</p>${C.cauda(s)}`;
};
})();
