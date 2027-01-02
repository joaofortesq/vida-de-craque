// Vida: tempo, necessidades, evolução, lesões, relações, reputação e agenda. Tudo conversa por aqui.
(() => {
const VC = window.VC, D = VC.dados, V = VC.vida = {}; const c = VC.clamp;
const NOMES = { energia: 'Energia', fome: 'Alimentação', moral: 'Moral', rep: 'Reputação', fadiga: 'Cansaço muscular' };
V.ap = () => { const a = VC.S.at; return a.apelido || a.nome; };
V.relacao = (k, v) => {
  if (VC.fora) k = VC.fora.quem(k); const S = VC.S, p = S.at.pers; if (v > 0) { if (p === 'humilde') v *= 1.25; if (p === 'extrovertido' && ['biel', 'tonho', 'nestor'].includes(k)) v *= 1.3; if (p === 'timido') v *= .8; } else if (p === 'indisciplinado' && k === 'marlene') v *= 1.35; else if (p === 'ambicioso' && (k === 'mae' || k === 'pai')) v *= 1.2;
  v = Math.round(v) || Math.sign(v); S.rel[k] = c((S.rel[k] ?? 45) + v, 0, 100); return v;
};
// Aplica efeitos e mostra ao jogador o que mudou.
V.muda = (e, mudo) => {
  const S = VC.S, m = []; if (!e) return; if (e.din < 0 && VC.modo === 'mundo') VC.ambiente.caixa();
  for (const k of ['energia', 'fome', 'moral', 'fadiga']) if (e[k]) { let v = e[k]; if (k === 'moral' && v < 0 && S.at.pers === 'competitivo') v *= 1.4; S[k] = c(S[k] + v, 0, 100); if (k === 'moral' || Math.abs(v) >= 8) m.push([NOMES[k], v, k === 'fadiga' ? v < 0 : v > 0]); }
  if (e.rep) { const v = e.rep * (e.rep > 0 && S.at.pers === 'ambicioso' ? 1.3 : 1); S.rep = c(S.rep + v, 0, 100); S.seguidores = Math.max(0, Math.round(S.seguidores + v * VC.rnd(6, 14) * (v > 0 ? 1 + (D.ROUPAS[S.at.look] || { e: 0 }).e * .15 : 1))); m.push(['Reputação', v, v > 0]); }
  if (e.din) { S.din += e.din; m.push([(e.din > 0 ? '+' : '−') + VC.reais(Math.abs(e.din)), 0, e.din > 0]); }
  if (e.img) S.imagem = c(S.imagem + e.img, -100, 100);
  if (e.rel) for (const k in e.rel) { if (!e.rel[k]) continue; const v = V.relacao(k, e.rel[k]), z = VC.fora ? VC.fora.quem(k) : k; m.push([z !== k ? VC.fora.nome(z) + (v > 0 ? ' confia mais' : ' confia menos') : (k === 'mae' ? 'Mãe' : k === 'pai' ? 'Pai' : D.PESSOAS[k].n.split(' ')[k === 'tonho' ? 1 : 0]) + (v > 0 ? ' confia mais' : ' confia menos'), v, v > 0]); }
  if (e.atr) for (const k in e.atr) { S.attrs[k] = c(S.attrs[k] + e.atr[k], 5, S.pot[k]); m.push([D.ATR[k][0], e.atr[k], e.atr[k] > 0]); }
  if (e.flag) for (const f of [].concat(e.flag)) S.flags[f] = S.dia;
  if (e.diario) V.diario(e.diario); if (e.post) V.post(...[].concat(e.post)); if (e.passa) V.passa(e.passa);
  if (!mudo && m.length) VC.ui.chips(m);
};
V.diario = t => { VC.S.diario.push({ dia: VC.S.dia, h: VC.hora(VC.S.min), t }); };
V.post = (quem, t, tom = 0) => { const S = VC.S; S.posts.unshift({ dia: S.dia, h: VC.hora(S.min), quem, t, tom, cur: Math.round(S.seguidores * VC.rnd(.15, .6) + S.rep) }); S.posts.length = Math.min(S.posts.length, 40); VC.ui.avisaCelular(); };

// ---------- Tempo ----------
V.passa = (min, modo) => {
  const S = VC.S, dorme = modo === 'sono';
  S.energia = c(S.energia - (dorme ? 0 : min * .05), 0, 100); S.fome = c(S.fome - min * (dorme ? .035 : .072), 0, 100); S.fadiga = c(S.fadiga - min * (dorme ? .045 : .008), 0, 100);
  if (!dorme) { if (S.fome < 15) S.moral = c(S.moral - min * .02, 0, 100); }
  S.min += min; while (S.min >= 1440) { S.min -= 1440; V.viraDia(); }
};
V.util = d => (d - 1) % 7 < 5;
V.temTreino = d => (S => (S.fase === 'semana' && d < S.peneira) || S.fase === 'base')(VC.S) && (d - 1) % 7 < 6;
V.viraDia = () => {
  const S = VC.S, h = S.hoje, msg = [];
  if (S.fase !== 'fim') {
    if (V.temTreino(S.dia) && !h.treinou && !h.dispensa && !(S.lesao && S.lesao.hist)) { V.relacao('marlene', -8); S.attrs.dis = c(S.attrs.dis - .4, 5, 99); msg.push('Você faltou ao treino. Marlene anotou.'); V.diario(`Faltou ao treino do ${VC.clube.dados().nome}.`); S.faltasTreino = (S.faltasTreino || 0) + 1; S.faltasSemana = (S.faltasSemana || 0) + 1; if (VC.roteiro) VC.roteiro.ponto(-16, 'Faltou ao treino'); }
    if (h.jogo) S.faltasSemana = 0; if (VC.temporada && !h.jogo) msg.push(...VC.temporada.viraDia());
    if (V.util(S.dia) && !h.escola && S.at.idade < 18) { S.escola.falta++; V.relacao('mae', -5); V.relacao('pai', -5); msg.push('A escola avisou em casa que você faltou.'); }
    if (S.fase === 'semana' && S.dia === S.peneira && !S.flags['peneira' + S.tentativa]) { S.flags.perdeuHora = 1; }
    if (S.fase === 'base' && S.contrato && S.contrato.pro && (S.dia - 1) % 7 === 0) { const b = S.contrato.ajuda / 4, l = Math.round(b * .85 * (1 - (S.contrato.comissao || 0) / 100)); S.din += l; msg.push(`Salário da semana: ${VC.reais(l)}, já sem imposto${S.contrato.comissao ? ' e comissão' : ''}.`); }
    if (S.fase === 'base' && S.contrato && !S.contrato.pro && (S.dia - S.contrato.dia) % 30 === 29) { S.din += S.contrato.ajuda; msg.push('Caiu a ajuda de custo: ' + VC.reais(S.contrato.ajuda) + '.'); }
  }
  if (S.lesao) { S.lesao.dias -= h.tratou ? 1 : .7; if (S.lesao.dias <= 0) { msg.push('Você está recuperado da lesão.'); V.diario('Recuperado: ' + S.lesao.n + '.'); S.lesao = null; } }
  S.dia++; S.hoje = {}; if (VC.roteiro && (S.dia - 1) % 7 === 0) VC.roteiro.semana(); S.recados = msg; VC.nacional.atualiza(S); VC.olheiros.passa(S); if (VC.liga) VC.liga.vira(S);
};
// Dormir: horas dormidas viram energia; comer mal atrapalha a recuperação.
V.dorme = ate => {
  const S = VC.S, t = ate > S.min ? ate - S.min : 1440 - S.min + ate, h = t / 60, q = S.fome < 20 ? .75 : 1, ant = S.energia; V.passa(t, 'sono');
  S.energia = c(ant + h * 11.5 * q, 0, 100); S.sono = h; S.moral = c(S.moral + (62 - S.moral) * .22 + (h >= 7.5 ? 4 : h < 5.5 ? -7 : 0), 0, 100); if (h < 6) S.recados = (S.recados || []).concat('Você dormiu só ' + h.toFixed(1).replace('.', ',') + ' h. O corpo vai cobrar no treino.');
  VC.save.gravar(S); return h;
};
V.agenda = d => {
  const S = VC.S, w = (d - 1) % 7, a = [];
  const fisio = S.lesao && S.lesao.hist; if (fisio && d < S.dia + S.lesao.dias && w < 6) { if (d > S.dia || !S.hoje.tratou) a.push({ h: 540, ate: 1050, tol: 500, n: 'Fisioterapia na clínica', local: 'clinica', id: 'fisio' }); } else if (V.temTreino(d)) a.push({ h: w === 5 ? 540 : 480, ate: w === 5 ? 660 : 690, tol: 12, n: w === 5 ? 'Treino leve no CT' : 'Treino no CT', local: 'ct', id: 'treinou' });
  if (V.util(d) && S.at.idade < 18) a.push({ h: 810, ate: 870, n: 'Aula na escola', local: 'escola', id: 'escola' });
  if (w === 4 && !(S.temporada && S.temporada.pro)) a.push({ h: 1050, ate: 1170, n: 'Jogo no Campo da Vila', local: 'varzea', id: 'varzea' });
  if (S.flags.festaSim && d === 5) a.push({ h: 1260, ate: 1410, n: 'Festa com o Biel', local: 'praca', id: 'festa' });
  if (S.flags.turnoSim && d === S.flags.turnoSim + 1) a.push({ h: 450, ate: 570, n: 'Cobrir o balcão da padaria', local: 'padaria', id: 'turno' });
  if (S.fase === 'semana' && d === S.peneira) a.push({ h: 540, ate: 585, n: S.tentativa > 1 ? 'SEGUNDA CHAMADA' : 'PENEIRA', local: 'estadio', id: 'peneira', forte: 1 });
  if (VC.temporada) a.push(...VC.temporada.agenda(d));
  return a.sort((x, y) => x.h - y.h);
};
V.falta = () => { const p = V.proximo(), S = VC.S; if (!p || p.dia !== S.dia) return 0; const m = p.h - 25 - S.min; return m > 10 ? m : 0; };
V.proximo = () => { const S = VC.S; for (const a of V.agenda(S.dia)) if (!S.hoje[a.id] && S.min < a.ate) return { ...a, dia: S.dia }; const b = V.agenda(S.dia + 1)[0]; return b ? { ...b, dia: S.dia + 1 } : null; };
V.ativo = id => { const S = VC.S; return V.agenda(S.dia).find(a => a.id === id && !S.hoje[id] && S.min >= a.h - 45 && S.min < a.ate); };

// ---------- Evolução ----------
V.TREINOS = {
  finalizacao: { n: 'Finalização', d: 'Seis chutes. Mire no canto aceso.', a: { fin: 1, cnc: .4, con: .3 } }, conducao: { n: 'Condução e drible', d: 'Passe entre os cones com a bola no pé.', a: { dri: 1, con: .8, agi: .5, equ: .3 } }, passe: { n: 'Passe', d: 'Toque para quem estiver aceso.', a: { pcu: 1, vis: .6, plo: .5, dec: .4 } },
  cabeceio: { n: 'Cabeceio', d: 'Cruzamentos dos dois lados. Ataque a bola.', a: { cab: 1, imp: .6, fin: .3 } }, falta: { n: 'Cobrança de falta', d: 'Seis faltas com barreira. Curva ou força.', a: { fin: .7, plo: .5, cnc: .6 } }, penalti: { n: 'Pênaltis', d: 'Cinco cobranças. Só você e o goleiro.', a: { fin: .6, men: .6, cnc: .5 } }, duelo: { n: 'Um contra um', d: 'Passe pelo zagueiro e faça o gol.', a: { dri: 1, ace: .4, dec: .5, fin: .3 } },
  circuito: { n: 'Circuito com chute', d: 'Costure os cones e finalize contra o relógio.', a: { con: .7, dri: .6, fin: .6, agi: .3 } }, bobinho: { n: 'Bobinho', d: 'Troque passes com dois no meio. Sem perder.', a: { pcu: .9, con: .5, vis: .5, dec: .4 } }, cruzamento: { n: 'Cruzamento', d: 'Da ponta para a cabeça do centroavante.', a: { cru: 1, plo: .5, vis: .4 } }, reflexo: { n: 'Reflexo', d: 'Chutes de perto, um atrás do outro.', a: { agi: .9, imp: .5, cnc: .6 } }, coletivo: { n: 'Coletivo', d: 'Titulares contra reservas, 7 contra 7.', a: { pos: .7, dec: .7, vis: .5, res: .5, lid: .3 } },
  desarme: { n: 'Desarme', d: 'Segure o atacante antes do chute.', a: { des: 1, mar: .9, pos: .5, forc: .3 } }, defesa: { n: 'Defesas', d: 'Oito chutes no seu gol.', a: { pos: 1, agi: .7, imp: .6, cnc: .5 } }, fisico: { n: 'Tiros de velocidade', d: 'Corra os cones e dose o fôlego.', a: { vel: .8, ace: .8, res: 1, agi: .3 } }
};
V.treinosPara = pos => pos === 'GOL' ? ['defesa', 'reflexo', 'passe', 'bobinho', 'fisico'] : ({ ZAG: ['desarme', 'cabeceio'], LAT: ['cruzamento', 'desarme'], VOL: ['desarme', 'passe'], MEI: ['passe', 'falta'], PON: ['duelo', 'cruzamento'], CA: ['finalizacao', 'cabeceio'] }[pos]).concat(['finalizacao', 'duelo', 'circuito', 'passe', 'bobinho', 'falta', 'penalti', 'cruzamento', 'cabeceio', 'conducao', 'desarme', 'fisico']).filter((k, i, l) => l.indexOf(k) === i);
V.INT = { leve: { n: 'Leve', g: .6, f: 9, d: 'Pouco desgaste' }, normal: { n: 'Normal', g: 1, f: 17, d: 'Equilíbrio' }, forte: { n: 'Forte', g: 1.4, f: 29, d: 'Rende mais, risco de lesão' } };
V.ganho = (k, base, prof) => { const S = VC.S, falta = c((S.pot[k] - S.attrs[k]) / 30, .05, 1), corpo = c(.45 + S.energia / 160, .45, 1.05) * c(.7 + S.fome / 230, .7, 1.1), id = { 14: 1.15, 15: 1.07, 16: 1 }[S.at.idade] || 1, p = S.at.pers === 'disciplinado' ? 1.12 : 1; const g = base * falta * corpo * id * p * prof * (S.lesao ? .5 : 1); S.attrs[k] = Math.min(S.pot[k], S.attrs[k] + g); return g; };
V.aplicaTreino = (tipo, nota, int, local, peso = 1) => {
  const S = VC.S, t = V.TREINOS[tipo], i = V.INT[int], r = []; S.hoje.treinos = (S.hoje.treinos || 0) + peso; const rep = 1 / Math.sqrt(Math.max(1, S.hoje.treinos)) * peso * (1 + .06 * (((S.niveis || {})[tipo] || 1) - 1)) * (S.hoje.foco ? 1.06 : 1), prof = local === 'ct' ? 1.2 : .8;
  for (const k in t.a) r.push([k, V.ganho(k, .42 * t.a[k] * (.3 + nota / 100 * .7) * i.g * rep, prof)]);
  S.stats.treinos++; S.fadiga = c(S.fadiga + i.f * peso, 0, 100); S.energia = c(S.energia - i.f * .55 * peso, 0, 100); const rec = S.stats.recordes; if (!(rec[tipo] >= nota)) rec[tipo] = Math.round(nota);
  return { ganhos: r, lesao: V.riscoLesao(i.g * peso * .8) };
};
V.riscoLesao = (g = 1) => { const S = VC.S; let p = Math.max(0, S.fadiga - 48) / 100 * .55 * g + (S.energia < 25 ? .08 : 0) + (S.lesao ? .3 : 0); if (S.itens.caneleira) p *= .7; if (VC.rnd() > p) return null; return V.machuca(); };
V.machuca = () => { const S = VC.S; if (S.lesao) { S.lesao.dias += 3; S.lesao.grav = 2; S.stats.lesoes++; if (!S.diario.slice(-12).some(d => d.t === 'A lesão piorou.' && S.dia - d.dia < 8)) V.diario('A lesão piorou.'); return S.lesao; } const g = VC.rnd() < .72 || S.fadiga < 75 ? 1 : 2; S.lesao = { n: VC.um(g > 1 ? ['Entorse no tornozelo', 'Estiramento na coxa'] : ['Dor na panturrilha', 'Pancada no joelho', 'Contratura na coxa']), dias: g > 1 ? 6 : 3, grav: g }; S.stats.lesoes++; S.moral = c(S.moral - 8, 0, 100); V.diario('Machucou-se: ' + S.lesao.n + '.'); return S.lesao; };
// Atributos valendo em campo: cansaço, moral, lesão e chuteira entram na conta.
V.emCampo = () => { const S = VC.S, a = { ...S.attrs }, f = .8 + .2 * c(S.energia / 80, 0, 1) - Math.max(0, S.fadiga - 50) * .003 + (S.moral - 60) * .0012; for (const k in a) a[k] *= f; if (S.lesao) for (const k of ['vel', 'ace', 'agi', 'res']) a[k] *= S.lesao.grav > 1 ? .68 : .82; if (S.itens.chuteira) { a.con += 4; a.fin += 3; } if (S.flags.respira) { a.fin += 3; a.cnc += 3; } return a; };
V.guardaJogo = (r, comp) => { const s = VC.S.stats; s.jogos++; s.gols += r.gols; s.assist += r.assist; s.defesas += r.defesas; s.notas.push({ dia: VC.S.dia, comp, nota: r.nota, placar: r.placar.join(' x '), gols: r.gols, assist: r.assist }); if (!(s.recordes.nota >= r.nota)) s.recordes.nota = r.nota; for (const k of D.POS[VC.S.at.pos].chave) V.ganho(k, .14 * (r.nota / 7), 1); };
V.media = () => { const n = VC.S.stats.notas, z = VC.S.stats.velhas || { n: 0, soma: 0 }; return n.length ? (n.reduce((a, b) => a + b.nota, 0) + z.soma) / (n.length + z.n) : 0; };
})();
