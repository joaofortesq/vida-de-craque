// Dados do jogo: atributos, posições, estilos, personalidades, pessoas, clubes e itens.
(() => {
const VC = window.VC;
const D = VC.dados = {};
D.ATR = {
  fin: ['Finalização', 't'], pcu: ['Passe curto', 't'], plo: ['Passe longo', 't'], dri: ['Drible', 't'], con: ['Controle de bola', 't'], cru: ['Cruzamento', 't'], cab: ['Cabeceio', 't'], mar: ['Marcação', 't'], des: ['Desarme', 't'], pos: ['Posicionamento', 't'],
  vel: ['Velocidade', 'f'], ace: ['Aceleração', 'f'], forc: ['Força', 'f'], res: ['Resistência', 'f'], agi: ['Agilidade', 'f'], equ: ['Equilíbrio', 'f'], imp: ['Impulsão', 'f'],
  vis: ['Visão de jogo', 'm'], cnc: ['Concentração', 'm'], dec: ['Tomada de decisão', 'm'], dis: ['Disciplina', 'm'], lid: ['Liderança', 'm'], men: ['Mentalidade', 'm']
};
D.GRUPOS = { t: 'Com a bola', f: 'Corpo', m: 'Cabeça' };
D.POS = {
  GOL: { n: 'Goleiro', b: { pos: 12, cnc: 8, imp: 8, agi: 6, fin: -14, dri: -10, cru: -8 }, hx: -.94, hz: 0, chave: ['pos', 'agi', 'imp', 'cnc', 'dec'] },
  ZAG: { n: 'Zagueiro', b: { mar: 10, des: 10, forc: 8, cab: 8, fin: -8, dri: -6 }, hx: -.6, hz: 0, chave: ['mar', 'des', 'forc', 'cab', 'pos'] },
  LAT: { n: 'Lateral', b: { vel: 8, cru: 8, des: 5, res: 6, fin: -6 }, hx: -.42, hz: .55, chave: ['vel', 'cru', 'des', 'res', 'mar'] },
  VOL: { n: 'Volante', b: { des: 8, pcu: 6, mar: 6, res: 6, pos: 4 }, hx: -.35, hz: -.1, chave: ['des', 'pcu', 'mar', 'res', 'dec'] },
  MEI: { n: 'Meia', b: { pcu: 9, plo: 8, vis: 9, con: 5, des: -5 }, hx: .02, hz: 0, chave: ['pcu', 'plo', 'vis', 'con', 'dec'] },
  PON: { n: 'Ponta', b: { vel: 8, dri: 9, ace: 6, cru: 5, mar: -7 }, hx: .28, hz: .58, chave: ['vel', 'dri', 'ace', 'cru', 'con'] },
  CA: { n: 'Centroavante', b: { fin: 11, cab: 6, forc: 5, pos: 6, mar: -8, des: -7 }, hx: .48, hz: 0, chave: ['fin', 'cab', 'pos', 'forc', 'con'] }
};
D.ESTILO = {
  liso: { n: 'Liso', d: 'Parte para cima no drible.', b: { dri: 6, agi: 4, dec: -2 } },
  motor: { n: 'Motorzinho', d: 'Corre o jogo inteiro.', b: { res: 7, vel: 3, con: -2 } },
  cerebral: { n: 'Cerebral', d: 'Pensa antes dos outros.', b: { vis: 6, pcu: 4, ace: -2 } },
  xerife: { n: 'Xerife', d: 'Ganha no corpo e na voz.', b: { forc: 6, lid: 5, agi: -2 } }
};
D.PERS = {
  disciplinado: { n: 'Disciplinado', d: 'Rende mais no treino. Sofre quando quebra a rotina.', b: { dis: 14, cnc: 5 } },
  indisciplinado: { n: 'Talentoso e indisciplinado', d: 'Nasce mais craque, mas a treinadora perdoa menos.', b: { dis: -14, dri: 6, con: 6, fin: 4 } },
  ambicioso: { n: 'Ambicioso', d: 'Reputação sobe mais rápido. Em casa, cobram presença.', b: { men: 8, dis: 3 } },
  humilde: { n: 'Humilde', d: 'Todo mundo confia mais em você. Negocia pior.', b: { dis: 5, dec: 4 } },
  competitivo: { n: 'Competitivo', d: 'Cresce quando está perdendo. Derrota dói em dobro.', b: { men: 12, dec: -3 } },
  timido: { n: 'Tímido', d: 'Muito foco, mas se abre devagar com as pessoas.', b: { cnc: 11, lid: -10 } },
  extrovertido: { n: 'Extrovertido', d: 'Faz amizade fácil. Festa tenta mais.', b: { lid: 9, cnc: -5 } }
};
D.PELES = ['#f3cfb0', '#e3b08a', '#c98d62', '#a56a42', '#7b4a2d', '#50301f'];
D.CABELOS = { raspado: 'Baixinho', curto: 'Franja curta', topete: 'Bagunçado', black: 'Black power', cacheado: 'Cacheado', moicano: 'Arrepiado', longo: 'Liso', trancas: 'Dreads' };
D.CORES_CABELO = ['#17110d', '#3a2316', '#6b4224', '#b98a48', '#d9c08a', '#a33a24'];
D.PESSOAS = {
  mae: { n: 'Rosana', papel: 'Sua mãe, dona da padaria', cor: '#d0503f', pele: '#a56a42', cab: 'longo', cc: '#2a1a12', cal: '#33415f', alt: 164, f: 1 },
  pai: { n: 'Valdir', papel: 'Seu pai, motorista de ônibus', cor: '#7fa6c9', pele: '#7b4a2d', cab: 'curto', cc: '#4a4a4a', cal: '#2b2f3a', alt: 176 },
  marlene: { n: 'Marlene Duarte', papel: 'Treinadora da base do Pinhal Alto', cor: '#1d47b8', pele: '#c98d62', cab: 'trancas', cc: '#17110d', cal: '#101b3a', alt: 170, f: 1 },
  biel: { n: 'Biel', papel: 'Seu melhor amigo e rival de posição', cor: '#e8742c', pele: '#50301f', cab: 'moicano', cc: '#17110d', cal: '#ececec', alt: 171, curto: 1 },
  tonho: { n: 'Seu Tonho', papel: 'Ex-ponta que quase foi craque', cor: '#efe6d2', pele: '#7b4a2d', cab: 'curto', cc: '#d8d8d8', cal: '#6b5a48', alt: 168 },
  regis: { n: 'Régis Falcão', papel: 'Empresário com pressa', cor: '#2a2a33', pele: '#e3b08a', cab: 'topete', cc: '#17110d', cal: '#2a2a33', alt: 182 },
  helena: { n: 'Helena Prado', papel: 'Empresária que cuida de jovens', cor: '#e9d9f2', pele: '#f3cfb0', cab: 'longo', cc: '#6b4224', cal: '#4b3a63', alt: 169, f: 1 },
  nestor: { n: 'Nestor Paiva', papel: 'Olheiro do Litoral Atlético', cor: '#6c7a53', pele: '#c98d62', cab: 'raspado', cc: '#17110d', cal: '#4a4334', alt: 174 }
};
// Clube como a carreira mostra (contrato, histórico, vaga salva). Vem do universo, pelo identificador novo ou pelo apelido antigo
D.CLUBES = {}; for (const c of VC.universo.clubes()) { const q = { n: c.completo, cidade: VC.universo.cidade(c.cidade).nome, d: c.cartaDeVisita || c.torcida }; D.CLUBES[c.id] = q; if (c.antigo && c.antigo.apelido) D.CLUBES[c.antigo.apelido] = q; }
D.ITENS = {
  chuteira: { n: 'Chuteira nova', d: 'Controle e chute mais firmes em treinos e jogos.', p: 140, unico: 1 },
  caneleira: { n: 'Caneleira boa', d: 'Menor risco de se machucar em campo.', p: 45, unico: 1 },
  isotonico: { n: 'Isotônico', d: 'Use no celular: +15 de energia.', p: 8 },
  flor: { n: 'Flores', d: 'Converse com a sua mãe para entregar.', p: 18 }, relogio: { n: 'Relógio de pulso', d: 'Converse com o seu pai para entregar.', p: 85 }, presente: { n: 'Presente embrulhado', d: 'Para a Lari, na festa da praça.', p: 30 },
  fone: { n: 'Fone sem fio', d: 'Descansa mais no ônibus dos jogos fora.', p: 120, unico: 1 }, videogame: { n: 'Videogame', d: 'Nova opção no sofá de casa.', p: 1200, unico: 1 }, celular: { n: 'Celular novo', d: 'Fotos melhores: cada postagem rende mais seguidores.', p: 1600, unico: 1 },
  livro: { n: 'Livro de tática', d: 'Estudar em casa também melhora a visão de jogo.', p: 35, unico: 1 }
};
// Roupas: "av" é o corpo usado, "e" é o estilo (rende seguidores), "ja" já vem no armário.
// cor, baixo e chu liberam a troca de cor da camisa, da parte de baixo e da chuteira; "uniforme" usa o corpo de jogo com a folha pintada
const claraCor = h => parseInt(h.slice(1, 3), 16) * .3 + parseInt(h.slice(3, 5), 16) * .59 + parseInt(h.slice(5, 7), 16) * .11 > 140, dupla = h => claraCor(h) ? '#23262e' : '#f4f4f2';
D.ROUPAS = {
  basico: { n: 'Camisa polo e bermuda', d: 'O de todo dia.', p: 0, e: 0, cor: 1, baixo: 1, ja: 1 },
  treino: { n: 'Conjunto de treino', d: 'Camisa lisa, calção, meião e chuteira.', p: 0, e: 0, cor: 1, baixo: 1, chu: 1, ja: 1, uniforme: a => [a.camisa, dupla(a.camisa), a.bermuda, a.camisa, 'liso', dupla(a.camisa), a.chuteira].join(',') },
  estampada: { n: 'Camiseta estampada e jeans', d: 'Simples e boa.', p: 60, e: 1, av: 'Male_Adult_16', ja: 1 },
  uniforme: { n: 'Uniforme do clube', d: 'A camisa do seu clube. É a mesma do campo.', p: 0, e: 1, chu: 1, clube: 1, uniforme: a => VC.fora && VC.fora.ativo() ? VC.universo.uniforme(VC.clube.joga()).casa.split(' ').slice(0, 6).concat(a.chuteira).join(',') : 'pin_kit_01+' + a.chuteira },
  regata: { n: 'Regata e calção', d: 'Para academia e dia de sol.', p: 45, e: 1, av: 'Sports_Male_04' },
  manga: { n: 'Camisa de botão e jeans', d: 'Leve, para dia quente.', p: 55, e: 1, av: 'Male_Adult_11' },
  gola: { n: 'Camiseta vermelha de manga longa', d: 'Com jeans escuro e tênis.', p: 65, e: 1, av: 'Male_Adult_06' },
  retro: { n: 'Camisa listrada antiga', d: 'De colecionador.', p: 70, e: 2, cor: 1, baixo: 1, chu: 1, uniforme: a => [a.camisa, dupla(a.camisa), a.bermuda, dupla(a.camisa), 'listras', dupla(a.camisa), a.chuteira].join(',') },
  moletom: { n: 'Moletom marrom', d: 'Para manhã fria no CT.', p: 75, e: 1, av: 'Male_Adult_20' },
  jaqueta: { n: 'Jaqueta de capuz', d: 'Boa para a noite na praça.', p: 85, e: 1, av: 'Male_Adult_04' },
  xadrez: { n: 'Camisa xadrez e coturno', d: 'Jeans dobrado na barra.', p: 90, e: 2, av: 'Delivery_Male_01' },
  agasalho: { n: 'Agasalho esportivo', d: 'Cara de atleta.', p: 95, e: 2, av: 'Male_Adult_10' },
  trico: { n: 'Suéter de tricô', d: 'Para o almoço de domingo.', p: 110, e: 2, av: 'Male_Adult_02' },
  corta: { n: 'Corta-vento azul', d: 'O que os garotos do Litoral usam.', p: 120, e: 2, av: 'Male_Adult_17' },
  cardiga: { n: 'Cardigã de losangos', d: 'Chama atenção em qualquer foto.', p: 130, e: 3, av: 'Male_Adult_13' },
  jeans: { n: 'Jaqueta jeans', d: 'Para sair na foto.', p: 140, e: 3, av: 'Male_Adult_12' },
  social: { n: 'Camisa social', d: 'Para assinar contrato sem parecer criança.', p: 150, e: 3, av: 'Business_Male_06' },
  terno: { n: 'Terno com gravata', d: 'Para premiação e entrevista.', p: 380, e: 4, av: 'Business_Male_05' }
};
D.SEMANA = ['segunda', 'terça', 'quarta', 'quinta', 'sexta', 'sábado', 'domingo'];
const calculaData = dia => { const d = new Date(2027, 1, dia, 12); return { sem: D.SEMANA[(dia - 1) % 7], d: d.getDate(), m: d.toLocaleDateString('pt-BR', { month: 'short' }).replace('.', ''), estacao: d.getMonth() < 2 || (d.getMonth() === 2 && d.getDate() < 20) ? 'verão' : d.getMonth() < 5 ? 'outono' : d.getMonth() < 8 ? 'inverno' : 'primavera' }; };
const datas = {}; D.data = dia => datas[dia] ||= calculaData(dia);

D.novaCarreira = (vaga, at) => {
  const attrs = {}, pot = {};
  for (const k in D.ATR) {
    let v = 40 + VC.rnd(-3, 3) + (D.POS[at.pos].b[k] || 0) + (D.ESTILO[at.estilo].b[k] || 0) + (D.PERS[at.pers].b[k] || 0) + (at.idade - 15) * 1.5;
    const alt = (at.altura - 172) / 10, pes = (at.peso - 64) / 10;
    if (k === 'cab' || k === 'imp') v += alt * 4; if (k === 'agi' || k === 'ace') v -= alt * 2.5 + pes * 1.5; if (k === 'forc') v += pes * 5; if (k === 'equ') v += pes * 2 - alt * 2; if (k === 'res') v -= Math.max(0, pes) * 2;
    attrs[k] = VC.clamp(v, 15, 65); pot[k] = VC.clamp(attrs[k] + VC.rnd(22, 40) - (at.idade - 14) * 2, 50, 95);
  }
  return { v: VC.VERSAO_SAVE, vaga, at, attrs, pot, inicial: { ...attrs }, dia: 1, min: 390, energia: 88, fome: 62, fadiga: 8, moral: 68, lesao: null, din: 60, rep: 4, imagem: 0,
    rel: { mae: 60, pai: 52, marlene: 40, biel: 58, tonho: 35, regis: 20, helena: 25, nestor: 20 }, flags: {}, hoje: {}, escola: { pres: 0, falta: 0 }, itens: {}, diario: [], posts: [], seguidores: 38,
    stats: { treinos: 0, jogos: 0, gols: 0, assist: 0, defesas: 0, notas: [], lesoes: 0, recordes: {} }, pos: { area: 'casa', x: -4.2, z: 0 }, fase: 'semana', peneira: 7, tentativa: 1, contrato: null, fim: null };
};
D.valida = S => { const n = v => typeof v === 'number' && isFinite(v); return n(S.dia) && n(S.min) && n(S.energia) && n(S.din) && D.POS[S.at.pos] && D.PERS[S.at.pers] && D.CABELOS[S.at.cabelo] && Object.keys(D.ATR).every(k => n(S.attrs[k]) && n(S.pot[k])) && S.rel && S.flags && S.stats && S.pos && /^#[0-9a-f]{6}$/i.test(S.at.pele) && /^#[0-9a-f]{6}$/i.test(S.at.corCabelo) && Array.isArray(S.diario) && Array.isArray(S.posts); };
D.geral = S => { const c = D.POS[S.at.pos].chave; let a = 0, b = 0; for (const k in S.attrs) b += S.attrs[k]; for (const k of c) a += S.attrs[k]; return a / c.length * .7 + b / Object.keys(S.attrs).length * .3; };
})();
