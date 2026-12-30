// Tarefas jogáveis: o atleta anda até cada ponto, pega, leva, entrega e atende. O texto da história só abre e fecha a tarefa.
(() => {
const VC = window.VC, M = window.VC_MAPA, V = VC.vida, T = VC.tarefas = {}, S = () => VC.S, U = () => VC.ui, P = () => VC.principal, B = () => VC.ponte, f = (q, t) => U().fala(q, t);
let at = null; const sorte = l => l[Math.floor(VC.rnd() * l.length)], sala = k => M.areas[k], em = (k, x, z) => k === 'cidade' ? { area: k, x, z } : { area: k, x: sala(k).x + x, z: sala(k).z + z };
const mao = o => B().ordem('mao', o || ''), nome = () => V.ap();
T.ativa = () => at; T.livre = () => !!(at && at.quer); T.gente = () => at ? at.gente : [];
T.escondida = id => !!at && at.some.includes(id);
const abre = (n, o = {}) => { at = { n, sub: '', pts: [], gente: [], some: o.some || [], quer: null, lim: 0, t: 0, faixa: 0 }; B().muda(); };
const fecha = () => { P().foca(null); at = null; mao(); B().ordem('para'); B().muda(); };
// Espera o atleta chegar num dos pontos e apertar AÇÃO. Volta o id do ponto, '#tempo' ou '#parou'.
const ponto = (pts, sub, lim) => new Promise(r => { P().foca(null); at.pts = [].concat(pts); at.sub = sub; if (lim !== undefined) { at.lim = lim; at.t = 0; } at.quer = v => { at.quer = null; at.pts = []; B().muda(); r(v); }; B().muda(); });
const gente = (id, av, o) => { const a = at.gente, i = a.findIndex(g => g.id === id), n = { id, av, alt: /Child/.test(av) ? 146 : /Female/.test(av) ? 165 : 175, ang: 0, passo: 1.35, ...(i < 0 ? {} : a[i]), ...o }; if (o.v) n.passo = o.v; n.v = /anda|segue/.test(n.modo || '') ? n.passo : 0; i < 0 ? a.push(n) : a[i] = n; B().npcs(); };
const sai = id => { at.gente = at.gente.filter(g => g.id !== id); B().npcs(); };
// O que vale agora: se o ponto está em outro lugar, o caminho é a porta
T.alvos = area => {
  if (!at || !at.quer) return []; const r = []; for (const p of at.pts) {
    if (p.area === area) { r.push({ tipo: 'tarefa', id: p.id, x: p.x, z: p.z, t: p.t, r: p.r || 1.25, marca: !p.quieto, passa: p.passa }); continue; }
    if (area !== 'cidade') { const s = sala(area).pontos.saida; if (!r.some(q => q.id === '#sai')) r.push({ tipo: 'tarefa', id: '#sai', x: s.x, z: s.z, t: 'Sair', r: 1.3, marca: 1 }); }
    else { const l = M.locais[sala(p.area).loc || p.area]; r.push({ tipo: 'tarefa', id: '#entra' + p.area, x: l.x, z: l.z, t: 'Entrar: ' + l.n, r: 2.6, marca: 1 }); }
  } return r;
};
T.age = async a => { if (!at || !at.quer) return; if (a.id === '#sai') { const q = at.quer; at.quer = null; await P().sai(); if (at) { at.quer = q; B().muda(); } return; } if (a.id.startsWith('#entra')) { const q = at.quer; at.quer = null; B().ordem('bike', 0); await P().entra(a.id.slice(6)); if (at) { at.quer = q; B().muda(); } return; } VC.som.clique(); at.quer(a.id); };
T.passo = dt => { if (!at || !at.quer) return; at.t += dt; if (at.lim && at.t >= at.lim) { at.lim = 0; at.quer('#tempo'); } };
T.painel = () => at && { ob: at.n, os: at.sub, tp: at.lim ? Math.round(100 - at.t / at.lim * 100) : at.faixa ? Math.min(100, Math.round(at.t / at.faixa * 100)) : -1 };
T.parar = async () => { const q = at && at.quer; if (!q) return; at.quer = null; const i = await U().escolha({ local: at.n }, 'Quer parar no meio?', [{ t: 'Continuar', ef: {} }, { t: 'Parar por aqui', ef: {} }]); if (i === 1) { at.quer = q; q('#parou'); } else if (at) { at.quer = q; B().muda(); } };
T.destino = () => { const l = at && at.quer ? T.alvos('cidade') : []; return l[0] || null; };
// Garante que nada fica preso se a tarefa der erro
const roda = fn => async (...a) => { try { return await fn(...a); } finally { if (at) fecha(); } };

// ---------- Padaria: balcão ----------
const PAD = { pao: [-3.4, -3.55, 'Pegar pão', 'pão'], cafe: [-.1, -2.5, 'Servir café', 'café'], sonho: [-3, -2.5, 'Pegar sonho', 'sonho'], suco: [2.6, -3.25, 'Pegar suco', 'suco'], salgado: [.4, -3.25, 'Pegar salgado do forno', 'salgado'] }, PRECO = { pao: 1, cafe: 3, sonho: 4, suco: 6, salgado: 5 };
const RUA = ['Female_Adult_12', 'Male_Adult_13', 'Female_Adult_08', 'Male_Adult_17', 'Business_Female_01', 'Male_Adult_20', 'Female_Adult_17', 'Male_Adult_04', 'Business_Male_06', 'Female_Adult_03', 'Sports_Female_02', 'Business_Male_01'];
const troco = async (q, total) => { const nota = [10, 20, 50].find(v => v > total), certo = nota - total, op = VC.embaralha([certo, certo + (certo > 3 ? -2 : 2), certo + 5]); const i = await U().escolha(q, `Deu ${VC.reais(total)}, né? Só tenho uma nota de ${VC.reais(nota)}.`, op.map(v => ({ t: 'Devolver ' + VC.reais(v), ef: {} }))); return op[i] === certo; };
T.balcao = roda(async () => {
  const D = VC.dados; abre('Balcão da padaria', { some: ['caixa'] }); gente('mae', M.elenco.mae, { ...em('padaria', 2.2, -3.1), ang: 2.6 }); await f('mae', 'Eu cuido do forno e você do balcão. O freguês pede, você pega e entrega. Fila parada é freguês perdido.');
  const N = 5, itens = Object.keys(PAD), avs = VC.embaralha([...RUA]).slice(0, N); let bons = 0, tot = 0, gorjeta = 0, erros = 0, feitos = 0;
  for (let c = 0; c < N; c++) {
    const id = 'freg' + c, x = [-3.2, -1.7, 0][c % 3], cx = em('padaria', x, -.75); D.PESSOAS[id] = { n: sorte(['Freguesa apressada', 'Vizinha', 'Freguês']), papel: 'Na fila do pão', alt: 170 }; if (/Male/.test(avs[c]) && !/Female/.test(avs[c])) D.PESSOAS[id].n = sorte(['Freguês', 'Vizinho', 'Moço da obra']); else D.PESSOAS[id].n = sorte(['Freguesa', 'Vizinha', 'Moça do salão']);
    gente(id, avs[c], { ...em('padaria', 2.2, 3.6), ang: Math.PI, modo: 'anda' }); await U().espera(120); gente(id, avs[c], { ...cx, ang: Math.PI, modo: 'anda' });
    const ped = VC.embaralha([...itens]).slice(0, c < 1 ? 1 : c < 3 ? 2 : 3), falta = [...ped], txt = l => l.map(k => PAD[k][3]).join(' e '), lim = 26 + ped.length * 15; let ok = true, com = 0;
    while (falta.length) { const r = await ponto(itens.map(k => ({ id: k, ...em('padaria', PAD[k][0], PAD[k][1]), t: PAD[k][2], r: 1.05, quieto: !falta.includes(k) })), (com ? 'Falta: ' : `${D.PESSOAS[id].n} pediu: `) + txt(falta), com++ ? undefined : lim); if (r === '#tempo') { ok = false; break; } if (r === '#parou') { return { parou: 1, feitos }; } const i = falta.indexOf(r); if (i < 0) { erros++; VC.som.ruim(); U().toast('Isso ele não pediu.'); } else { falta.splice(i, 1); mao('saco'); } }
    if (ok) { const r = await ponto({ id: 'entrega', ...em('padaria', x, -2.45), t: 'Entregar', r: 1.2 }, 'Entregue o pedido'); if (r === '#parou') return { parou: 1, feitos }; if (r === '#tempo') ok = false; }
    mao(); if (!ok) { VC.som.ruim(); U().toast('A fila cansou de esperar e foi embora.'); } else {
      feitos++; tot += ped.reduce((a, k) => a + PRECO[k], 0); const rap = at.t < lim * .6; at.lim = 0; let certo = true; if (c % 2) { certo = await troco(id, ped.reduce((a, k) => a + PRECO[k], 0)); certo ? VC.som.bom() : VC.som.ruim(); if (!certo) erros++; await f(id, certo ? sorte(['Certinho. Você é filho da Rosana mesmo.', 'Isso. Bom dia para você.']) : 'Epa, faz essa conta de novo… Deixa, eu ajudo.'); } else VC.som.bom(); if (certo) bons++; if (rap && certo) { gorjeta += 2; U().toast('Atendimento rápido. Ganhou R$ 2 de gorjeta.'); } }
    gente(id, avs[c], { ...em('padaria', 2.2, 4), ang: 0, modo: 'anda' }); setTimeout(() => at && sai(id), 5200);
  }
  return { bons, N, gorjeta, erros, tot };
});
// ---------- Padaria: massa e forno ----------
T.massa = roda(async () => {
  abre('Massa do dia'); const q = await U().ritmo({ t: 'Sovar a massa', sub: 'Empurre a massa na faixa amarela', n: 7, vel: .75 }); mao('massa');
  let r = await ponto({ id: 'poe', ...em('padaria', .4, -3.25), t: 'Colocar no forno', r: 1.1 }, 'Leve a bandeja até o forno'); if (r === '#parou') return null; mao(); at.t = 0; at.faixa = 16;
  r = await ponto({ id: 'tira', ...em('padaria', .4, -3.25), t: 'Tirar do forno', r: 1.1 }, 'Tire com a barra entre 70 e 90%'); if (r === '#parou') return null; const a = at.t / 16; at.faixa = 0; mao('paes'); const forno = a < .55 ? 0 : a < .7 ? .6 : a <= .92 ? 1 : a < 1.15 ? .5 : 0; U().toast(forno === 1 ? 'No ponto! Cheiro na rua inteira.' : a < .7 ? 'Ainda está pálido por dentro.' : 'Passou do ponto. Torrada também vende.');
  r = await ponto({ id: 'guarda', ...em('padaria', -3.4, -3.55), t: 'Colocar na prateleira', r: 1.1 }, 'Leve os pães para a prateleira'); return r === '#parou' ? null : { q: q * .5 + forno * .5 };
});
// ---------- Entregas de bicicleta ----------
const PORTAS = [['Zé Navalha', -14, -64, 'Business_Male_05'], ['a escola', 63, -33, 'Female_Adult_08'], ['a clínica', 14, -33, 'Business_Female_01'], ['a Cantina da Nona', 42, 33.8, 'Female_Adult_09'], ['a rodoviária', 84, 33.8, 'Business_Male_01'], ['o fliper', 0, -64, 'Male_Adult_17'], ['a sede do clube', 70, -11, 'Male_Adult_05'], ['a banca de jornal', -48, -18, 'Male_Adult_13'], ['a praça', -63, 8, 'Male_Adult_04'], ['o Campo da Vila', -29, 38.6, 'Male_Adult_20'], ['o Mercado Bom Preço', 42, 64.2, 'Female_Adult_13']];
T.entregas = roda(async (n = 3) => {
  abre('Entregas da padaria'); let r = await ponto({ id: 'caixa', ...em('padaria', 2.3, -2.3), t: 'Pegar a caixa', r: 1.3 }, `${n} entregas. Pegue a caixa de pão`); if (r === '#parou') return null; mao('caixa'); let x = -28, z = -33, ok = 0, gorj = 0; const l = VC.embaralha([...PORTAS]).slice(0, n);
  for (const [i, [qual, a, b, av]] of l.entries()) { const id = 'cli' + i, d = Math.hypot(a - x, b - z), lim = Math.round(24 + d * .42 + (i ? 0 : 22)); VC.dados.PESSOAS[id] = { n: 'Encomenda para ' + qual, papel: 'Esperando o pão', alt: 172 }; gente(id, av, { area: 'cidade', x: a + .9, z: b, ang: -Math.PI / 2 });
    r = await ponto({ id: 'e', area: 'cidade', x: a, z: b, t: 'Entregar', r: 2.8 }, `${i + 1} de ${n}: leve para ${qual}`, lim); if (r === '#parou') return { ok, gorj, parou: 1, n };
    if (r === '#tempo') { U().toast('Demorou, mas ainda dá para entregar. Sem gorjeta.'); r = await ponto({ id: 'e', area: 'cidade', x: a, z: b, t: 'Entregar', r: 2.8 }, `${i + 1} de ${n}: ${qual} está esperando`, 0); if (r === '#parou') return { ok, gorj, parou: 1, n }; ok++; VC.som.clique(); await f(id, sorte(['Chegou! Meio frio, mas chegou.', 'Achei que o pão vinha andando sozinho.'])); }
    else { const s = at.t < lim * .6 ? 5 : 3; at.lim = 0; ok++; gorj += s; VC.som.bom(); await f(id, sorte(['Quentinho ainda! Toma, isso é para você.', 'Rápido desse jeito, só jogador mesmo.', 'Diz para a Rosana que ela me salvou.'])); U().toast('Gorjeta: ' + VC.reais(s)); }
    if (i === n - 1) mao(); x = a; z = b; const q = id; setTimeout(() => at && sai(q), 6000); }
  return { ok, gorj, n };
});
// ---------- Dona Neide e as sacolas ----------
T.sacolas = roda(async () => {
  const j = P().jogador(), casa = [[-56, -34.2], [-42.6, -48], [-70, 34.6], [-56, 62.8]].sort((a, b) => Math.hypot(a[0] - j.x, a[1] - j.z) - Math.hypot(b[0] - j.x, b[1] - j.z))[1]; abre('Sacolas da Dona Neide'); mao('feira'); gente('neide', M.elenco.neide, { area: 'cidade', x: j.x + 1.4, z: j.z, modo: 'segue', v: 1.7 });
  const falas = ['Devagar, menino, que eu tenho 78 anos e uma prótese.', 'O Tonho me tirou para dançar em 1983. Eu disse não. Que burra.', 'Meu neto também vai na peneira. Torço para os dois. Mais para ele.']; let k = 0; const fio = setInterval(() => { if (at && at.quer && !U().bloqueado() && k < 3) U().toast('Dona Neide: “' + falas[k++] + '”'); }, 9000);
  try { const r = await ponto({ id: 'casa', area: 'cidade', x: casa[0], z: casa[1], t: 'Deixar as sacolas', r: 2.4 }, 'Leve as sacolas até a casa dela'); if (r === '#parou') return false; mao(); await f('neide', 'Aqui está bom. Não sai daqui sem um pedaço de bolo, que atleta magro o vento leva.'); return true; } finally { clearInterval(fio); }
});
// ---------- A carteira perdida: seguir as pistas até o dono ----------
T.carteira = roda(async () => {
  abre('A carteira perdida'); mao('carteira'); await f(null, 'Dentro tem um crachá: “Edson Prado, representante”. E um cartão da Clínica do Bairro, com consulta marcada para hoje.');
  let r = await ponto({ id: 'rec', ...em('clinica', -4.2, -2.2), t: 'Perguntar na recepção', r: 1.4 }, 'Pergunte na Clínica do Bairro'); if (r === '#parou') return false; const onde = sorte([['praca', 'na praça', -72, 6], ['rodoviaria', 'na rodoviária', 0, 0], ['varzea', 'no Campo da Vila', -29, 40]]);
  await f(null, `“O Edson? De terno escuro? Saiu daqui branco, procurando a carteira. Disse que ia esperar ${onde[1]}.”`); const o = VC.dados.PESSOAS; o.edson = { n: 'Edson', papel: 'Dono da carteira', alt: 178 }; o.errado1 = { n: 'Rapaz de moletom', papel: 'Passando por ali', alt: 176 }; o.errado2 = { n: 'Moça de roxo', papel: 'Passando por ali', alt: 166 };
  const area = onde[0] === 'rodoviaria' ? 'rodoviaria' : 'cidade', b = area === 'cidade' ? { x: onde[2], z: onde[3] } : em('rodoviaria', -2, 3.2), L = VC.embaralha([['edson', 'Business_Male_01'], ['errado1', 'Male_Adult_20'], ['errado2', 'Female_Adult_17']]); L.forEach(([id, av], i) => gente(id, av, { area, x: b.x + i * 2.1 - 2.1, z: b.z + (i % 2) * .8, ang: i }));
  for (;;) { r = await ponto(L.map(([id], i) => ({ id, area, x: b.x + i * 2.1 - 2.1, z: b.z + (i % 2) * .8, t: 'Falar com ele', r: 1.7 })).map((p, i) => ({ ...p, t: L[i][0] === 'errado2' ? 'Falar com ela' : 'Falar com ele' })), `Procure o homem de terno ${onde[1]}`); if (r === '#parou') return false; if (r === 'edson') break; await f(r, 'Carteira? Minha não é. Quem dera, com noventa reais dentro.'); }
  mao(); await f('edson', 'Você achou? Com tudo dentro? A foto do meu filho… Garoto, eu nem sei o que dizer.'); return true;
});
// ---------- Embaixadinha: cada acerto vale uma sequência de toques, e o atleta faz todos eles ----------
T.embaixa = async (tit, n, vel = .9, x = {}) => { const o = B().ordem, velho = VC.graf.minijogo === 'classico'; if (velho) o('embaixa', 1); try { return await U().ritmo({ t: tit, sub: 'Toque na bola quando a marca passar no amarelo', n, vel, visual: 'bola', toques: x.toques || n, conta: x.conta, recorde: x.recorde, bate: ok => { if (velho) o('toca', ok ? .62 : .45, ok ? .5 : .18); } }); } finally { if (velho) o('embaixa', 0); else o('malabar', -1); } };
T.menino = roda(async () => {
  const j = P().jogador(), D = VC.dados; abre('A embaixadinha'); D.PESSOAS.guri = { n: 'Caio', papel: 'Sete anos e uma bola murcha', alt: 128 }; gente('guri', 'Male_Child_01', { area: 'cidade', x: j.x + 1.3, z: j.z + .9, ang: Math.PI, alt: 128 }); await f('guri', 'Faz aí primeiro, moço! Eu olho e depois eu faço.'); const q = await T.embaixa('Mostre como se faz', 7, .8, { conta: 'toques' });
  await f('guri', q > .7 ? 'Caraca! Você é profissional?' : 'Eita, quase! Até eu derrubo assim.'); const i = await U().escolha('guri', 'Agora eu! O que eu faço para não cair?', [{ t: 'Trava o tornozelo e toca de leve.', ef: {} }, { t: 'Chuta forte para cima.', ef: {} }, { t: 'Olha para mim, não para a bola.', ef: {} }]); await f('guri', i === 0 ? 'Um… dois… três! TRÊS! VOCÊ VIU? FOI TRÊS!' : 'Ih… foi parar no telhado. Mas foi alto, né?'); return q * .6 + (i === 0 ? .4 : 0);
});
// ---------- Volta na praça contra o relógio ----------
T.corrida = roda(async () => {
  abre('Volta na praça'); const L = [[-70, 9], [-82, 8], [-86, -9], [-70, -12], [-56, -14.5], [-53, 3], [-60, 12], [-70, 9]]; let r = await ponto({ id: 'l', area: 'cidade', x: L[0][0], z: L[0][1], t: 'Largar', r: 2 }, 'Vá até a largada'); if (r === '#parou') return null; const t0 = performance.now(); let pausa = 0;
  for (let i = 1; i < L.length; i++) { r = await T.passa({ id: 'p' + i, area: 'cidade', x: L[i][0], z: L[i][1], t: '', r: 2.3, passa: 1 }, `Marca ${i} de ${L.length - 1}`, i === 1 ? 45 : undefined); if (r === '#parou') return null; if (r === '#tempo') return { t: 45, fim: 0 }; VC.som.clique(); } return { t: (performance.now() - t0 - pausa) / 1000, fim: 1 };
});
T.passa = (p, sub, lim) => ponto(p, sub, lim); // com "passa", basta encostar na marca
// ---------- Compras no mercado ----------
T.compras = roda(async () => {
  abre('Compras para a padaria'); const it = { farinha: [-5.2, 2.7, 'Pegar farinha', 13], leite: [-3, -3.5, 'Pegar leite', 6], tomate: [1.6, -3.1, 'Pegar tomate', 5], laranja: [2.9, -3.1, 'Pegar laranja', 7], cafe: [-2.3, .4, 'Pegar café', 11] }, ks = Object.keys(it), ped = VC.embaralha([...ks]).slice(0, 3); await f('mae', `Anota aí: ${ped.join(', ')}. Só isso. Se vier com biscoito eu devolvo você.`); const cesta = [];
  await ponto({ id: 'ini', ...em('mercado', 3.6, 3.4), t: 'Começar as compras', r: 1.8 }, 'Vá ao Mercado Bom Preço'); if (!at) return null; const lista = 'Lista: ' + ped.join(', ');
  for (;;) { const r = await ponto([...ks.filter(k => !cesta.includes(k)).map(k => ({ id: k, ...em('mercado', it[k][0], it[k][1]), t: it[k][2], r: k === 'laranja' || k === 'tomate' ? .75 : 1.2, quieto: 1 })), { id: 'caixa', ...em('mercado', 3.1, .9), t: 'Passar no caixa', r: 1.1, quieto: cesta.length < 3 }], cesta.length < 2 ? lista : `Na cesta: ${cesta.join(', ')}`); if (r === '#parou') return null; if (r === 'caixa') { if (!cesta.length) { U().toast('A cesta está vazia.'); continue; } break; } cesta.push(r); mao('feira'); VC.som.clique(); U().toast('Na cesta: ' + r); }
  const tot = cesta.reduce((a, k) => a + it[k][3], 0), ok = await troco('cida', tot); await f('cida', ok ? 'Conta certa. Tem gente com faculdade que não acerta.' : 'Não, meu bem. Faz de novo com calma. Isso.'); const r = await ponto({ id: 'volta', ...em('padaria', -.4, -.75), t: 'Entregar para a mãe', r: 1.6 }, 'Volte para a padaria'); if (r === '#parou') return null; const certos = ped.filter(k => cesta.includes(k)).length, extra = cesta.length - certos; return { certos, extra, troco: ok };
});
// ---------- Marmita do pai ----------
T.marmita = roda(async () => { abre('A marmita do pai'); mao('marmita'); gente('pai', M.elenco.pai, { ...em('rodoviaria', 2.6, -4), ang: 0 }); const r = await ponto({ id: 'pai', ...em('rodoviaria', 2.9, -3), t: 'Entregar a marmita', r: 1.7 }, 'Leve até a rodoviária antes de o ônibus sair', 260); mao(); if (r === '#parou') return null; return r !== '#tempo'; });
// ---------- Garçom na Cantina ----------
T.garcom = roda(async () => {
  abre('Garçom da Cantina', { some: ['casal'] }); await f('nona', 'Prato na mão não corre. Quem corre, derruba. Quem para, esfria. Entendeu? Vai.'); const M6 = [[-4.6, -.6], [-1.6, .4], [1.6, .4], [4.6, -.6], [-4.3, 2.8], [4.3, 2.8]], L = VC.embaralha([0, 1, 2, 3, 4, 5]).slice(0, 5), avs = VC.embaralha([...RUA]); L.forEach((m, i) => gente('mesa' + i, avs[i], { ...em('restaurante', M6[m][0] - .95, M6[m][1]), ang: Math.PI / 2, modo: 'sentado' })); let ok = 0, caiu = 0, frio = 0;
  for (const [i, m] of L.entries()) { let r = await ponto({ id: 'pega', ...em('restaurante', 3, -2.25), t: 'Pegar o prato', r: 1.3 }, `Pedido ${i + 1} de 5: pegue no balcão`, i ? undefined : 0); if (r === '#parou') return { ok, caiu, parou: 1 }; mao('pratos'); at.cuida = 1; const d = Math.hypot(M6[m][0] - 3, M6[m][1] + 2.25); r = await ponto({ id: 'mesa', ...em('restaurante', M6[m][0], M6[m][1] + (m > 3 ? -.95 : .95)), t: 'Servir', r: 1.35 }, 'Leve à mesa marcada, sem correr', Math.round(10 + d * 1.6)); at.cuida = 0; at.lim = 0; mao(); if (r === '#parou') return { ok, caiu, parou: 1 }; if (r === '#caiu') { caiu++; VC.som.ruim(); U().toast('O prato foi ao chão. A Nona fechou os olhos.'); } else if (r === '#tempo') { frio++; U().toast('Esfriou. O freguês devolveu.'); } else { ok++; VC.som.bom(); } }
  return { ok, caiu, frio };
});
T.corre = v => { if (at && at.cuida && at.quer && v > 3.1) { at.susto = (at.susto || 0) + 1; if (at.susto > 9) { at.susto = 0; at.quer('#caiu'); } } else if (at) at.susto = 0; };
// ---------- Festa na praça ----------
T.festa = roda(async () => {
  const s = S(), D = VC.dados, c = [-70, 7]; abre('Aniversário da Lari'); D.PESSOAS.lari = { n: 'Lari', papel: 'Aniversariante', alt: 163 }; const av = ['Female_Adult_12', 'Male_Adult_16', 'Female_Adult_08', 'Male_Adult_12', 'Male_Adult_04', 'Sports_Female_02']; av.forEach((a, i) => { const g = i / 6 * 6.28; gente('fest' + i, a, { area: 'cidade', x: c[0] + Math.cos(g) * 3.4, z: c[1] + 3 + Math.sin(g) * 2.2, ang: -g - Math.PI / 2, modo: 'danca' }); }); gente('lari', 'Female_Adult_17', { area: 'cidade', x: -73.6, z: 7, ang: .6 }); gente('biel', M.elenco.biel, { area: 'cidade', x: -66, z: 6.6, ang: -.8 });
  await f(null, 'Som alto, luz de varal, a turma inteira. O Biel já está suado.'); const fez = {}; let r = 0, moral = 0;
  for (;;) {
    const h = VC.hora(s.min), tarde = s.min >= 1380 || s.min < 300; r = await ponto([{ id: 'danca', area: 'cidade', x: c[0], z: c[1] + 2.6, t: 'Dançar', r: 1.7, quieto: fez.danca > 1 }, { id: 'lari', area: 'cidade', x: -73.6, z: 8.1, t: 'Falar com a Lari', r: 1.5, quieto: fez.lari }, { id: 'biel', area: 'cidade', x: -66, z: 7.6, t: 'Falar com o Biel', r: 1.5, quieto: fez.biel }, { id: 'bolo', area: 'cidade', x: -63.6, z: 7.6, t: 'Atacar o bolo', r: 1.3, quieto: fez.bolo }, { id: 'embora', area: 'cidade', x: -70, z: 17.5, t: 'Ir embora', r: 2.2, quieto: !tarde }], tarde ? `São ${h}. Amanhã o corpo cobra` : `São ${h}. Aproveite`, 0); if (r === 'embora' || r === '#parou') break; fez[r] = (fez[r] || 0) + 1;
    if (r === 'danca') { P().posa({ modo: 'danca' }); const q = await U().ritmo({ t: 'Pista de dança', sub: 'No tempo da música', n: 8, vel: 1.05 }); P().posa(null); V.muda({ passa: 40, moral: fez.danca < 3 ? 2 + Math.round(q * 5) : 0, energia: -6, fadiga: 4, rep: q > .8 && fez.danca < 2 ? 1 : 0 }); if (q > .8) U().toast('Abriram uma roda só para você.'); }
    if (r === 'lari') { if (fez.lari > 1) await f('lari', 'Fica mais um pouco! Vão tocar aquela.'); else if (s.itens.presente) { s.itens.presente--; V.muda({ moral: 6, rel: { biel: 4 }, passa: 15, diario: 'Deu um presente para a Lari.' }); await f('lari', 'Você lembrou! Ninguém tinha trazido presente. Ninguém!'); } else { V.muda({ moral: 2, passa: 15 }); await f('lari', 'Que bom que você veio! Presente? Vir já é presente. Mas eu anotei, viu.'); } }
    if (r === 'biel') { if (fez.biel > 1) await f('biel', 'Mais uma música e eu vou. Essa é a terceira vez que eu falo isso.'); else await U().escolha('biel', 'E aí? Domingo tá chegando. Você tá com medo?', [{ t: 'Um pouco. E você?', ef: { rel: { biel: 6 }, passa: 15 }, r: 'Eu? Pavor. Dança aí que passa.' }, { t: 'Nada. Tô pronto.', ef: { rel: { biel: 2 }, img: 3, passa: 15 }, r: 'Então me empresta um pouco disso aí.' }]); }
    if (r === 'bolo') { if (fez.bolo > 2) await f(null, 'O bolo acabou. Você olha para o prato. O prato não olha para você.'); else V.muda({ fome: 14, moral: 2, passa: 10 }); }
    if (s.min > 1430 || (s.min < 300 && s.min > 60)) { await f('biel', 'Cara, olha a hora. A Marlene mata a gente.'); break; }
  } return { ate: s.min, danca: fez.danca || 0 };
});
// ---------- Respirar com Seu Tonho ----------
T.respira = () => U().ritmo({ t: 'Respirar antes da jogada', sub: 'Solte o ar quando a marca passar no amarelo', n: 6, vel: .42 });
})();
