// Universo do futebol: países, cidades, clubes, estádios, divisões, campeonatos, elencos e rivalidades.
// É o único lugar com nome, cor, força e estádio de clube. Quem precisar, pergunta aqui pelo identificador.
//  - O identificador ('br_enseada') nunca muda, mesmo que o clube troque de nome, de divisão ou de estádio.
//  - Aqui fica só o que é fixo. O que muda com a carreira (divisão de cada ano, transferências) vai para o salvamento.
//  - País novo entra com U.registra({...}), no mesmo formato do Brasil, sem mexer nas consultas.
//  - "antigo" liga o clube ao jogo de antes: num é o número no campeonato e no motor, apelido é o que os contratos salvos guardam.
// Conferir: node ferramentas/universo.mjs
(() => {
const VC = window.VC = window.VC || {}, U = VC.universo = { versao: 1 };
const LISTAS = ['paises', 'regioes', 'estados', 'cidades', 'estadios', 'divisoes', 'campeonatos', 'clubes'], T = {}, rivais = [], nomes = {}, antigos = {}, informais = {}, veto = new Set(), feitos = {};
for (const k of LISTAS) T[k] = {};

// ---------- Cadastro ----------
U.registra = p => {
  for (const k of LISTAS) for (const o of p[k] || []) {
    if (!/^[a-z0-9]+(_[a-z0-9]+)*$/.test(o.id)) throw Error(`universo: identificador inválido em ${k}: ${o.id}`);
    if (T[k][o.id]) throw Error(`universo: ${k} repetido: ${o.id}`); T[k][o.id] = o;
    if (k === 'clubes' && o.antigo) for (const a of [o.antigo.num, o.antigo.apelido]) if (a !== undefined) { if (antigos[a]) throw Error('universo: código antigo repetido: ' + a); antigos[a] = o.id; }
  }
  rivais.push(...(p.rivalidades || [])); Object.assign(nomes, p.nomes || {}); Object.assign(informais, p.informais || {}); for (const n of p.veto || []) veto.add(n); return U;
};

// ---------- Consultas ----------
const lista = k => Object.values(T[k]), um = k => id => T[k][id] || null;
U.pais = um('paises'); U.regiao = um('regioes'); U.estado = um('estados'); U.cidade = um('cidades'); U.estadio = um('estadios'); U.divisao = um('divisoes'); U.campeonato = um('campeonatos');
U.paises = () => lista('paises'); U.cidades = pais => lista('cidades').filter(c => !pais || U.paisDe(c.id) === pais); U.estadios = () => lista('estadios'); U.divisoes = pais => lista('divisoes').filter(d => !pais || d.pais === pais); U.campeonatos = pais => lista('campeonatos').filter(c => !pais || c.pais === pais); U.clubes = () => lista('clubes');
// Aceita o identificador novo, o número do motor ou o apelido dos contratos antigos
U.id = q => q == null ? null : T.clubes[q] ? q : antigos[q] || null; U.clube = q => T.clubes[U.id(q)] || null;
U.num = q => { const c = U.clube(q); return c && c.antigo ? c.antigo.num : null; }; // número no banco do motor; null: este clube ainda não entra em campo
U.paisDe = cidade => { const c = T.cidades[cidade], e = c && T.estados[c.estado], r = e && T.regioes[e.regiao]; return r ? r.pais : null; };
U.porPais = pais => lista('clubes').filter(c => c.pais === pais); U.porCidade = cidade => lista('clubes').filter(c => c.cidade === cidade);
// "divs" é opcional: { divisao: [clubes] } da temporada em curso. Sem ele, vale a divisão de partida
U.porDivisao = (div, divs) => divs && divs[div] ? divs[div].map(U.clube) : lista('clubes').filter(c => c.divisao === div);
U.porCampeonato = (id, divs) => { const c = T.campeonatos[id]; return !c ? [] : c.participantes ? c.participantes.map(U.clube) : c.divisao ? U.porDivisao(c.divisao, divs).filter(q => !(c.fora || []).includes(q.id)) : []; };
U.divisoesIniciais = pais => Object.fromEntries(U.divisoes(pais).map(d => [d.id, U.porDivisao(d.id).map(c => c.id)]));
U.forca = q => { const c = U.clube(q); return c ? c.forca : null; }; U.cores = q => { const c = U.clube(q); return c ? c.cores : []; };
// O estádio do clube: "base" é onde jogam os garotos, quando é outro
U.estadioDe = (q, base) => { const c = U.clube(q); return c ? T.estadios[base && c.estadioBase || c.estadio] : null; };
// Uniforme no formato do motor: camisa detalhe calção meia padrão número chuteira. Quem não tem desenho próprio ganha um pelas cores do cadastro
const lum = h => [1, 3, 5].reduce((s, i, k) => s + parseInt(h.slice(i, i + 2), 16) * [.3, .59, .11][k], 0), longe = (a, b) => Math.hypot(...[1, 3, 5].map(i => parseInt(a.slice(i, i + 2), 16) - parseInt(b.slice(i, i + 2), 16)));
U.uniforme = q => {
  const c = U.clube(q); if (!c) return null; if (c.uniformes) return c.uniformes; const [a, b] = c.cores.map(x => x.hex), s = a.length + c.id.split('').reduce((t, x) => t + x.charCodeAt(0), 0), n = h => lum(h) > 140 ? '#15161c' : '#f4f1e6', clara = lum(a) > lum(b) ? a : b, escura = clara === a ? b : a;
  return { casa: [a, b, s % 3 ? a : b, s % 2 ? a : b, ['liso', 'listras', 'faixa', 'diagonal', 'liso', 'aros', 'metade'][s % 7], n(a), n(a)].join(' '), fora: [lum(clara) > 190 ? clara : '#f4f1e6', escura, escura, lum(clara) > 190 ? clara : '#f4f1e6', 'liso', lum(escura) > 140 ? '#15161c' : escura, '#15161c'].join(' ') };
};
// Os dois uniformes de um jogo: o visitante troca quando as camisas se confundem
const junta = l => '#' + [1, 3, 5].map(i => Math.round(l.reduce((s, h) => s + parseInt(h.slice(i, i + 2), 16), 0) / l.length).toString(16).padStart(2, '0')).join('');
U.vista = t => { const [a, b, , , d] = t.split(' '); return /^(listras|aros|metade)/.test(d) ? junta([a, b, ...(d.split('+').slice(1))]) : a; }; // a cor que se vê de longe
U.camisas = (casa, fora) => { const a = U.uniforme(casa).casa, v = U.uniforme(fora), p = U.vista, l = [v.casa, v.fora, '#f4f1e6 #15161c #15161c #f4f1e6 liso #15161c #15161c', '#15161c #f4f1e6 #15161c #15161c liso #f4f1e6 #f4f1e6']; return [a, l.find(t => longe(p(a), p(t)) > 130 && longe(a.slice(0, 7), t.slice(0, 7)) > 60) || l[1]]; };
U.rivais = q => { const id = U.id(q); return rivais.filter(r => r.clubes.includes(id)).map(r => ({ clube: r.clubes.find(x => x !== id), nome: r.nome || null, peso: r.peso })); };
U.informal = (a, b) => { const l = informais[a + b]; return l ? l.map(U.num) : null; }; // jogo de rua e coletivo: quem empresta o uniforme

// ---------- Elencos: sempre os mesmos para o mesmo clube, sem sorteio a cada abertura ----------
// Mudar SEMENTE troca todos os jogadores do jogo: só com um plano para as carreiras salvas.
const SEMENTE = 1, ANO = 2027, MOLDE = 'GOL GOL GOL ZAG ZAG ZAG ZAG LAT LAT LAT LAT VOL VOL VOL MEI MEI MEI MEI PON PON PON CA CA CA'.split(' '), TITULARES = { GOL: 1, ZAG: 2, LAT: 2, VOL: 1, MEI: 2, PON: 2, CA: 1 };
const dado = t => { let h = 2166136261; for (let i = 0; i < t.length; i++) h = Math.imul(h ^ t.charCodeAt(i), 16777619); let a = h >>> 0; return () => { a = a + 0x6D2B79F5 | 0; let x = Math.imul(a ^ a >>> 15, 1 | a); x = x + Math.imul(x ^ x >>> 7, 61 | x) ^ x; return ((x ^ x >>> 14) >>> 0) / 4294967296; }; };
U.dado = dado; // sorteio com semente, para o que precisa sair sempre igual
const tira = (r, l) => l[Math.floor(r() * l.length)], lim = (v, a, b) => Math.max(a, Math.min(b, v)), fontes = {};
// Nomes do país, com os da região entrando em parte dos casos
const fonte = (pais, regiao) => fontes[pais + regiao] ||= (n => { const q = t => (t || '').split(' ').filter(Boolean).map(x => x.replace(/_/g, ' ')), g = (n.regioes || {})[regiao] || {}; return { nome: q(n.nomes), sobrenome: q(n.sobrenomes), nomeR: q(g.nomes), sobrenomeR: q(g.sobrenomes), apelido: q(n.apelidos).concat(q(g.apelidos)) }; })(nomes[pais]);
const jogador = (c, k, pos, vez, fixo, usados) => {
  const r = dado(`${SEMENTE}:${c.id}:${k}`), reg = (T.estados[(T.cidades[c.cidade] || {}).estado] || {}).regiao, fora = (T.paises[c.pais].vizinhos || []).filter(p => nomes[p]), nac = !fixo && fora.length && r() < lim((c.forca - 60) / 200, 0, .12) ? tira(r, fora) : c.pais, f = fonte(nac, nac === c.pais ? reg : ''), D = VC.dados;
  let nome, sobrenome, n = 0; do { nome = tira(r, f.nomeR.length && r() < .22 ? f.nomeR : f.nome); sobrenome = tira(r, f.sobrenomeR.length && r() < .3 ? f.sobrenomeR : f.sobrenome); } while (veto.has(nome + ' ' + sobrenome) || n++ < 40 && usados.has(nome + ' ' + sobrenome)); usados.add(nome + ' ' + sobrenome); // homônimo pode, mas não no mesmo time
  const titular = vez < TITULARES[pos], idade = Math.round(lim(titular ? 21 + r() * 11 + r() * 3 : r() < .45 ? 17 + r() * 4 : 21 + r() * 13, 17, 36)), nivel = c.forca + (titular ? 2.2 : -2.8 - vez * .5) + (r() + r() - 1) * 4 - (idade < 20 ? 3 : 0), at = {};
  const P = D.POS[pos], ch = P.chave; for (const a in D.ATR) at[a] = nivel - 8 + (P.b[a] || 0) * .8 + (r() + r() - 1) * 7; for (const a of ch) at[a] = Math.max(at[a], nivel - 2 + r() * 5); if (idade > 31) { at.vel -= 3; at.ace -= 3; at.dec += 2; }
  // acerta a média pela mesma conta do nível do seu atleta, para um 70 daqui valer o mesmo que um 70 dele
  const todos = Object.keys(at); for (let v = 0; v < 6; v++) { const geral = ch.reduce((s, a) => s + at[a], 0) / ch.length * .7 + todos.reduce((s, a) => s + at[a], 0) / todos.length * .3; for (const a of todos) at[a] = lim(at[a] + nivel - geral, 12, 97); } for (const a of todos) at[a] = Math.round(at[a]);
  let apelido = fixo || (nac === c.pais && f.apelido.length && r() < .22 ? tira(r, f.apelido) : ''); if (!fixo && usados.has(apelido)) apelido = ''; usados.add(apelido);
  return Object.freeze({ id: `${c.id}_j${String(k + 1).padStart(2, '0')}`, nome, sobrenome, apelido, chama: apelido || (r() < .4 ? nome : r() < .5 ? sobrenome : nome + ' ' + sobrenome), nasc: ANO - idade, idade, pos, titular, nac, clube: c.id, geral: Math.round(nivel), atributos: Object.freeze(at) });
};
// Nome de gente que não é jogador (técnico, repórter), sempre o mesmo para a mesma semente
U.pessoa = (pais, s) => { const r = dado(s), f = fonte(nomes[pais] ? pais : 'br', ''); return tira(r, f.nome) + ' ' + tira(r, f.sobrenome); };
U.elenco = q => { const c = U.clube(q); if (!c) return []; if (feitos[c.id]) return feitos[c.id]; const fixo = c.elenco && c.elenco.split(', ').map(t => [t.slice(0, t.indexOf(' ')), t.slice(t.indexOf(' ') + 1)]), vez = {}, usados = new Set(); return feitos[c.id] = Object.freeze((fixo || MOLDE.map(p => [p, ''])).map(([p, n], k) => jogador(c, k, p, (vez[p] = (vez[p] ?? -1) + 1), n, usados))); };
U.jogador = id => { const m = /^(.+)_j\d+$/.exec(id || ''); return m ? U.elenco(m[1]).find(j => j.id === id) || null : null; };
// Onde o elenco está mais fraco em relação ao resto: é a posição que o clube procura
U.carencias = q => { const e = U.elenco(q), m = {}; for (const p in TITULARES) { const l = e.filter(j => j.pos === p).sort((a, b) => b.geral - a.geral).slice(0, TITULARES[p] + 1); if (l.length) m[p] = l.reduce((s, j) => s + j.geral, 0) / l.length; } return Object.keys(m).filter(p => p !== 'GOL').sort((a, b) => m[a] - m[b]).slice(0, 3); };

// ---------- Propostas ----------
// Clubes que podem se interessar por um atleta, do mais ao menos provável. { nivel, pos, pais, divisao, contrata }
// "contrata: true" deixa só os clubes em que a carreira de hoje sabe continuar (Pinhal Alto e Litoral).
U.paraPropostas = ({ nivel, pos, pais, divisao, contrata } = {}) => lista('clubes').filter(c => (!pais || c.pais === pais) && (!divisao || c.divisao === divisao) && (!contrata || c.contrata) && (nivel === undefined || (nivel >= c.forca - 9 && nivel <= c.forca + 8)))
  .map(c => ({ clube: c, ajuste: (nivel === undefined ? 0 : -Math.abs(nivel - c.forca)) + (pos && U.carencias(c.id).includes(pos) ? 4 : 0) })).sort((a, b) => b.ajuste - a.ajuste || b.clube.forca - a.clube.forca || (a.clube.id < b.clube.id ? -1 : 1)).map(o => o.clube);

// ---------- Conferência: devolve a lista de problemas (vazia: tudo certo) ----------
U.confere = () => {
  const e = [], falta = (o, k, t) => { if (!T[t][o[k]]) e.push(`${o.id}: ${k} "${o[k]}" não existe`); }, vis = {}, unico = (t, v, id) => { const k = t + ':' + v; if (vis[k]) e.push(`${t} "${v}" em ${vis[k]} e ${id}`); vis[k] = id; };
  for (const r of lista('regioes')) falta(r, 'pais', 'paises'); for (const s of lista('estados')) falta(s, 'regiao', 'regioes'); for (const c of lista('cidades')) falta(c, 'estado', 'estados'); for (const s of lista('estadios')) falta(s, 'cidade', 'cidades');
  for (const d of lista('divisoes')) { falta(d, 'pais', 'paises'); const n = U.porDivisao(d.id).length; if (d.ativa && n !== d.vagas) e.push(`${d.id}: ${n} clubes para ${d.vagas} vagas`); }
  for (const c of lista('campeonatos')) { falta(c, 'pais', 'paises'); if (c.divisao) falta(c, 'divisao', 'divisoes'); for (const p of c.participantes || []) if (!T.clubes[p]) e.push(`${c.id}: participante "${p}" não existe`); }
  for (const c of lista('clubes')) {
    falta(c, 'cidade', 'cidades'); falta(c, 'divisao', 'divisoes'); falta(c, 'estadio', 'estadios'); if (c.estadioBase) falta(c, 'estadioBase', 'estadios'); if (U.paisDe(c.cidade) !== c.pais) e.push(`${c.id}: cidade de outro país`); if (T.divisoes[c.divisao] && T.divisoes[c.divisao].pais !== c.pais) e.push(`${c.id}: divisão de outro país`);
    for (const k of ['nome', 'curto', 'completo', 'porte', 'torcida', 'estilo']) if (!c[k]) e.push(`${c.id}: falta ${k}`); if (!/^[A-Z]{3}$/.test(c.sigla)) e.push(`${c.id}: sigla "${c.sigla}"`); if (!(c.forca >= 30 && c.forca <= 95)) e.push(`${c.id}: força ${c.forca}`); if (c.cores.length < 2 || c.cores.some(x => !/^#[0-9a-f]{6}$/.test(x.hex))) e.push(`${c.id}: cores`);
    unico('nome', c.nome, c.id); unico('sigla ' + c.pais, c.sigla, c.id);
  }
  for (const r of rivais) for (const c of r.clubes) if (!T.clubes[c]) e.push(`rivalidade com "${c}", que não existe`); return e;
};

// ---------- Brasil ----------
const cores = t => t.split(',').map(x => ({ nome: x.slice(0, x.indexOf('#')), hex: x.slice(x.indexOf('#')) }));
const c = (id, nome, curto, sigla, completo, cidade, divisao, forca, porte, estadio, co, torcida, estilo, mais) => ({ id, nome, curto, sigla, completo, pais: 'br', cidade, divisao, forca, porte, estadio, cores: cores(co), torcida, estilo, uniformes: null, ...mais });
const cid = (id, nome, estado, clima, marca, bairros, nivel = 'cadastro') => ({ id, nome, estado, clima, marca, bairros: bairros.split(', '), nivel }); // nivel: jogavel, texto (aparece na história) ou cadastro
const est = (id, nome, cidade, tipo, lugares, cenario) => ({ id, nome, cidade, tipo, lugares, cenario, modulos: null }); // cenario: o que o jogo desenha hoje. modulos: receita do estádio próprio, em etapa futura
// Uniforme no formato de media/atleta/uniformes.txt: camisa detalhe calção meia padrão número chuteira. Só os clubes que já entram em campo têm
const kit = (casa, fora) => ({ casa, fora });
const INTERIOR = ['br_pinhal_alto', 'br_litoral', 'br_vila_operaria', 'br_bairro_alto', 'br_uniao_da_serra', 'br_ferroviaria_do_vale', 'br_ribeirao_claro', 'br_real_capital']; // na ordem do número antigo
U.atalhos = { cores, est, cid, // para os arquivos dos outros países
  c: (pais, div) => (id, nome, curto, sigla, completo, cidade, forca, porte, estadio, co, torcida, estilo) => ({ ...c(`${pais}_${id}`, nome, curto, sigla, completo, `${pais}_${cidade}`, div, forca, porte, `${pais}_est_${estadio}`, co, torcida, estilo), pais }) };
U.registra({
paises: [{ id: 'br', nome: 'Brasil', vizinhos: ['ar', 'uy', 'py', 'co'] }, { id: 'es', nome: 'Espanha' }, { id: 'en', nome: 'Inglaterra' }, { id: 'ar', nome: 'Argentina' }, { id: 'uy', nome: 'Uruguai' }, { id: 'py', nome: 'Paraguai' }, { id: 'co', nome: 'Colômbia' }],
regioes: [['sudeste', 'Sudeste'], ['sul', 'Sul'], ['nordeste', 'Nordeste'], ['centro_oeste', 'Centro-Oeste'], ['norte', 'Norte']].map(([i, n]) => ({ id: 'br_' + i, nome: n, pais: 'br' })),
estados: [['sp', 'São Paulo', 'sudeste'], ['rj', 'Rio de Janeiro', 'sudeste'], ['mg', 'Minas Gerais', 'sudeste'], ['rs', 'Rio Grande do Sul', 'sul'], ['sc', 'Santa Catarina', 'sul'], ['pr', 'Paraná', 'sul'], ['ba', 'Bahia', 'nordeste'], ['pe', 'Pernambuco', 'nordeste'], ['ce', 'Ceará', 'nordeste'], ['al', 'Alagoas', 'nordeste'], ['go', 'Goiás', 'centro_oeste'], ['mt', 'Mato Grosso', 'centro_oeste'], ['pa', 'Pará', 'norte'], ['am', 'Amazonas', 'norte']].map(([i, n, r]) => ({ id: 'br_' + i, nome: n, sigla: i.toUpperCase(), regiao: 'br_' + r })),
// São cidades inventadas; o estado real só dá o clima, o sotaque e a distância. "renomear": o nome bate com um município de verdade
cidades: [
  { ...cid('br_nova_araca', 'Nova Araçá', 'br_sp', 'quente, noites frescas', 'Praça com fonte, padaria na avenida e o Municipal no fim da rua', 'Centro, Vila, Avenida', 'jogavel'), renomear: 'Nova Aroeira' },
  cid('br_guanabara', 'Guanabara', 'br_rj', 'quente e úmido', 'Morros de pedra dentro da baía, barcas e calçadão de ondas largas', 'Cais Velho, Ponta, Morro da Pipa'),
  cid('br_tibirica', 'Tibiriçá', 'br_sp', 'ameno, garoa', 'A maior do país: viadutos, galerias e um rio reto no meio', 'Beira-Tietê, Várzea Alta, Galerias'),
  cid('br_alterosas_cidade', 'Alterosas', 'br_mg', 'ameno de montanha', 'Ladeiras, mirantes e bar em cada esquina', 'Encosta, Mirante, Alto do Sino'),
  cid('br_porto_dos_casais', 'Porto dos Casais', 'br_rs', 'frio no inverno', 'Pôr do sol no lago, ilhas e casario açoriano', 'Casario, Beira-Lago, Ilhota'),
  cid('br_sao_salvador', 'São Salvador do Recôncavo', 'br_ba', 'quente, brisa', 'Cidade em dois andares, com elevador e tambores', 'Cidade Alta, Barra, Ribeira'),
  cid('br_vila_da_luz', 'Vila da Luz', 'br_pr', 'frio, neblina', 'Bosques, ônibus em canaletas e colônias ao redor', 'Colônia Velha, Alto, Capão'),
  cid('br_dunas_de_iracema', 'Dunas de Iracema', 'br_ce', 'quente e seco', 'Jangadas, vento e dunas que mudam de lugar', 'Enseada das Jangadas, Aldeia, Farolzinho'),
  cid('br_mauriceia_cidade', 'Mauriceia', 'br_pe', 'quente e úmido', 'Pontes, rios e sobrados coloridos', 'Ilha do Meio, Arraial, Margem'),
  cid('br_campos_do_girassol', 'Campos do Girassol', 'br_sp', 'quente', 'Plantações amarelas até o horizonte', 'Centro, Estação, Jardim do Sol'),
  cid('br_passo_do_oeste', 'Passo do Oeste', 'br_sc', 'frio, geada', 'Avenidas largas, agroindústria e chimarrão na calçada', 'Centro, Parque da Erva, Alto do Passo'),
  cid('br_bela_vista_dos_ipes', 'Bela Vista dos Ipês', 'br_go', 'quente e seco', 'Ipês floridos, pequi e música sertaneja', 'Pioneiros, Ipês, Setor Velho'),
  cid('br_santa_maria_da_baia', 'Santa Maria da Baía', 'br_pa', 'chuva toda tarde', 'Mercado de ferro, mangueiras e rio que parece mar', 'Mangal, Cidade Velha, Baixada'),
  cid('br_porto_marlim', 'Porto Marlim', 'br_sp', 'quente, maresia', 'A curva da estrada, o mar e um estádio do tamanho de um bairro', 'Orla, Porto, Morro do Marlim', 'texto'),
  cid('br_porto_pantaneiro', 'Porto Pantaneiro', 'br_mt', 'muito quente', 'Rio cheio de meio ano em meio ano, tuiuiús e peixe na brasa', 'Porto, Rio Cheio, Barranco'),
  cid('br_estancia_da_serra', 'Estância da Serra', 'br_sp', 'ameno de serra', 'Lagos, pousadas e linguiça artesanal', 'Lago, Matadouro Velho, Alto da Serra'),
  cid('br_nova_vindima', 'Nova Vindima', 'br_rs', 'frio de serra', 'Parreirais, cantinas de pedra e sotaque italiano', 'Parreiral, Cantina, São Vito'),
  cid('br_vale_das_minas', 'Vale das Minas', 'br_sc', 'ameno', 'Trilhos, vila de mineiros e morros de rejeito já verdes', 'Vila Mineira, Boca da Mina, Trilho'),
  cid('br_princesa_do_oeste', 'Princesa do Oeste', 'br_sp', 'ameno', 'Teatro, ferrovia desativada e universidades', 'Ópera, Pontilhão, Estação Velha'),
  cid('br_vale_do_nascente', 'Vale do Nascente', 'br_sp', 'quente', 'Cidade planejada, laranjais e usina', 'Centro, Laranjal, Horizonte'),
  cid('br_tres_forjas', 'Três Forjas', 'br_sp', 'ameno, neblina da serra', 'Portões de fábrica, sirene e assembleia', 'Forja Um, Forja Dois, Represa'),
  cid('br_campo_das_tropas', 'Campo das Tropas', 'br_pr', 'frio', 'Campos abertos, cânions e pouso de tropeiro', 'Trilhos, Pouso, Olaria'),
  cid('br_ilha_do_desterro', 'Ilha do Desterro', 'br_sc', 'ameno, vento sul', 'Pontes, dunas e rendeiras na varanda', 'Continente, Lagoa, Rendeiras'),
  cid('br_lagoas_de_massayo', 'Lagoas de Massayó', 'br_al', 'quente, brisa', 'Mar verde de um lado, lagoa do outro', 'Praia Verde, Trapiche, Lagoa'),
  cid('br_barra_das_aguas', 'Barra das Águas', 'br_am', 'muito úmido', 'Dois rios que correm juntos sem se misturar', 'Flutuante, Palafitas, Barra'),
  cid('br_pedra_do_tear', 'Pedra do Tear', 'br_sp', 'ameno', 'Vila de tecelões, chaminé de tijolo e apito às seis', 'Tecelagem, Vila Operária, Chaminé'),
  cid('br_ladeira_alta', 'Ladeira Alta', 'br_sp', 'ameno', 'Escadaria no lugar de rua e campo no topo', 'Bairro Alto, Escadão, Baixada'),
  { ...cid('br_uniao_da_serra', 'União da Serra', 'br_sp', 'frio', 'Neblina até as dez, pinhão na chapa', 'Alto, Colônia, Mirante'), renomear: 'Serra do Pinhão' },
  cid('br_entroncamento_do_vale', 'Entroncamento do Vale', 'br_sp', 'ameno', 'Onde duas ferrovias se cruzam e ninguém combina o horário', 'Estação, Oficina, Trilhos'),
  { ...cid('br_ribeirao_claro', 'Ribeirão Claro', 'br_sp', 'quente', 'Rio limpo, pesca de domingo e ponte de madeira', 'Ponte, Remanso, Centro'), renomear: 'Ribeirão das Garças' },
  cid('br_campina_real', 'Campina Real', 'br_sp', 'ameno', 'Solar de barão, clube social e avenida de palmeiras', 'Solar, Palmeiras, Jockey')
],
estadios: [
  est('br_municipal_nova_araca', 'Estádio Municipal de Nova Araçá', 'br_nova_araca', 'municipal', 3900, 'municipal'), est('br_campo_da_vila', 'Campo da Vila', 'br_nova_araca', 'varzea', 340, 'bairro'), est('br_ct_pinhal_alto', 'CT do Pinhal Alto', 'br_nova_araca', 'treino', 0, 'ct'),
  est('br_arena_litoral', 'Arena Litoral', 'br_porto_marlim', 'especifico', 18600, 'grande'), est('br_arena_real', 'Arena Real', 'br_campina_real', 'especifico', 18600, 'grande'),
  est('br_campo_da_tecelagem', 'Campo da Tecelagem', 'br_pedra_do_tear', 'varzea', 340, 'bairro'), est('br_municipal_pedra_do_tear', 'Estádio Municipal de Pedra do Tear', 'br_pedra_do_tear', 'municipal', 3900, 'municipal'),
  est('br_campo_do_escadao', 'Campo do Escadão', 'br_ladeira_alta', 'varzea', 340, 'bairro'), est('br_municipal_ladeira_alta', 'Estádio Municipal de Ladeira Alta', 'br_ladeira_alta', 'municipal', 3900, 'municipal'),
  est('br_municipal_uniao_da_serra', 'Estádio Municipal de União da Serra', 'br_uniao_da_serra', 'municipal', 3900, 'municipal'), est('br_municipal_entroncamento', 'Estádio Municipal do Entroncamento', 'br_entroncamento_do_vale', 'municipal', 3900, 'municipal'), est('br_municipal_ribeirao_claro', 'Estádio Municipal de Ribeirão Claro', 'br_ribeirao_claro', 'municipal', 3900, 'municipal'),
  est('br_est_guanabara', 'Estádio da Guanabara', 'br_guanabara', 'grande', 68000, 'grande'),
  est('br_est_popular', 'Arena do Povo', 'br_tibirica', 'especifico', 47000, 'grande'),
  est('br_est_peninsular', 'Parque Peninsular', 'br_tibirica', 'especifico', 43000, 'grande'),
  est('br_est_piratininga', 'Estádio do Planalto', 'br_tibirica', 'especifico', 60000, 'grande'),
  est('br_est_caravela', 'Estádio do Cais Velho', 'br_guanabara', 'grande', 24000, 'grande'),
  est('br_est_farol', 'Estádio da Ponta', 'br_guanabara', 'grande', 42000, 'grande'),
  est('br_est_alterosas', 'Arena da Encosta', 'br_alterosas_cidade', 'especifico', 45000, 'grande'),
  est('br_est_constelacao', 'Estádio das Montanhas', 'br_alterosas_cidade', 'especifico', 58000, 'grande'),
  est('br_est_porto_casalense', 'Arena dos Casais', 'br_porto_dos_casais', 'especifico', 52000, 'grande'),
  est('br_est_cosmopolita', 'Estádio do Lago', 'br_porto_dos_casais', 'especifico', 49000, 'grande'),
  est('br_est_todos_os_santos', 'Estádio da Ferradura', 'br_sao_salvador', 'especifico', 46000, 'grande'),
  est('br_est_vendaval', 'Caldeirão da Luz', 'br_vila_da_luz', 'grande', 40000, 'grande'),
  est('br_est_dunas', 'Estádio Estadual das Dunas', 'br_dunas_de_iracema', 'grande', 57000, 'grande'),
  est('br_est_triunfo', 'Estádio do Vale Fundo', 'br_sao_salvador', 'grande', 30000, 'grande'),
  est('br_est_mauriceia', 'Estádio da Margem', 'br_mauriceia_cidade', 'grande', 27000, 'grande'),
  est('br_est_girassol', 'Estádio do Girassol', 'br_campos_do_girassol', 'regional', 14000, 'municipal'),
  est('br_est_desbravador', 'Estádio do Oeste', 'br_passo_do_oeste', 'regional', 20000, 'municipal'),
  est('br_est_cerrado', 'Estádio dos Ipês', 'br_bela_vista_dos_ipes', 'regional', 19000, 'municipal'),
  est('br_est_baia', 'Estádio Estadual da Baía', 'br_santa_maria_da_baia', 'grande', 50000, 'grande'),
  est('br_est_imigrante', 'Estádio do Alto', 'br_vila_da_luz', 'grande', 36000, 'grande'),
  est('br_est_tuiuiu', 'Arena das Cheias', 'br_porto_pantaneiro', 'grande', 41000, 'grande'),
  est('br_est_estancia', 'Estádio da Serra', 'br_estancia_da_serra', 'regional', 12000, 'municipal'),
  est('br_est_novo_mundo', 'Estádio Novo Mundo', 'br_alterosas_cidade', 'regional', 16000, 'municipal'),
  est('br_est_mocidade', 'Estádio da Ladeira', 'br_nova_vindima', 'regional', 19000, 'municipal'),
  est('br_est_vila_pioneira', 'Estádio dos Pioneiros', 'br_bela_vista_dos_ipes', 'regional', 11000, 'municipal'),
  est('br_est_carvoeira', 'Estádio dos Mineiros', 'br_vale_das_minas', 'regional', 19000, 'municipal'),
  est('br_est_remadores', 'Estádio dos Remadores', 'br_mauriceia_cidade', 'regional', 18000, 'municipal'),
  est('br_est_arraial', 'Colosso do Arraial', 'br_mauriceia_cidade', 'grande', 55000, 'grande'),
  est('br_est_cabanos', 'Baixada dos Cabanos', 'br_santa_maria_da_baia', 'regional', 16000, 'municipal'),
  est('br_est_maestro', 'Estádio da Ópera', 'br_princesa_do_oeste', 'regional', 18000, 'municipal'),
  est('br_est_pontilhao', 'Estádio do Pontilhão', 'br_princesa_do_oeste', 'regional', 17000, 'municipal'),
  est('br_est_nascente_paulista', 'Estádio do Nascente', 'br_vale_do_nascente', 'regional', 15000, 'municipal'),
  est('br_est_metalurgica', 'Estádio das Forjas', 'br_tres_forjas', 'regional', 15000, 'municipal'),
  est('br_est_tropeiros', 'Estádio do Tropeiro', 'br_campo_das_tropas', 'regional', 10000, 'municipal'),
  est('br_est_garapuvu', 'Estádio da Ilha', 'br_ilha_do_desterro', 'regional', 18000, 'municipal'),
  est('br_est_mundau', 'Estádio da Lagoa', 'br_lagoas_de_massayo', 'regional', 17000, 'municipal'),
  est('br_est_igapo', 'Arena das Águas', 'br_barra_das_aguas', 'grande', 44000, 'grande')
],
divisoes: [
  { id: 'br_a', nome: 'Série A', pais: 'br', nivel: 1, vagas: 20, sobem: 0, descem: 4, ativa: true }, { id: 'br_b', nome: 'Série B', pais: 'br', nivel: 2, vagas: 20, sobem: 4, descem: 4, ativa: true },
  { id: 'br_interior', nome: 'Interior', pais: 'br', nivel: 3, vagas: 7, sobem: 4, descem: 0, ativa: true },
  { id: 'es_1', nome: 'Primeira divisão espanhola', pais: 'es', nivel: 1, vagas: 20, sobem: 0, descem: 0, ativa: true }, { id: 'en_1', nome: 'Primeira divisão inglesa', pais: 'en', nivel: 1, vagas: 20, sobem: 0, descem: 0, ativa: true } // clubes em espanha.js e inglaterra.js. Sem segunda divisão, ninguém cai
],
// equipe: qual time do clube disputa. Hoje existem 'principal' e 'sub17'; um time de aspirantes entraria aqui, e não como clube novo
campeonatos: [
  { id: 'br_copa_do_vale_sub17', nome: 'Copa do Vale Sub-17', pais: 'br', equipe: 'sub17', formato: 'turno_unico_e_mata_mata', jogavel: true, participantes: INTERIOR },
  { id: 'br_campeonato_do_interior', nome: 'Campeonato do Interior', pais: 'br', equipe: 'principal', formato: 'turno_unico_e_mata_mata', jogavel: true, participantes: INTERIOR }, // torneio regional: não é divisão, por isso o Litoral joga aqui e na Série B
  // Em segundo plano (nacional.js). calendario: semana de início contada do primeiro domingo a partir de 5 de fevereiro, dia (0 = segunda) e pausa no meio do ano
  { id: 'br_serie_a', nome: 'Série A', pais: 'br', equipe: 'principal', formato: 'turno_e_returno', rodadas: 38, jogavel: false, divisao: 'br_a', calendario: { semana: 0, dia: 6, pausaApos: 19, pausa: 4 } }, { id: 'br_serie_b', nome: 'Série B', pais: 'br', equipe: 'principal', formato: 'turno_e_returno', rodadas: 38, jogavel: false, divisao: 'br_b', calendario: { semana: 0, dia: 5, pausaApos: 19, pausa: 4 } },
  { id: 'br_acesso', nome: 'Torneio de Acesso', curto: 'Acesso', pais: 'br', equipe: 'principal', formato: 'turno_e_returno', rodadas: 10, jogavel: false, divisao: 'br_interior', fora: ['br_pinhal_alto'], calendario: { semana: 31, dia: 2 } } // fora: o clube do jogador só sobe quando puder jogar a Série B
],
clubes: [
  // Interior e formação. "base": força nos campeonatos de hoje; "forca": na escala dos profissionais
  c('br_pinhal_alto', 'Pinhal Alto', 'Pinhal Alto', 'PIN', 'Pinhal Alto EC', 'br_nova_araca', 'br_interior', 55, 'pequeno', 'br_municipal_nova_araca', 'amarelo#ffc928,azul#1746b5', 'a cidade inteira, da padaria à linha 12', 'simples, com garotos da casa', { antigo: { num: 1, arquivo: 'pin', apelido: 'pinhal' }, fala: 'Pinhal', placar: 'PINHAL', base: 45,
    contrata: true, cartaDeVisita: 'Clube pequeno da sua cidade. Você joga logo, perto de casa.',
    uniformes: kit('#ffc928 #1746b5 #1746b5 #ffc928 faixa #1746b5 #f4f1e6', '#f4f1e6 #ffc928 #1746b5 #f4f1e6 liso #1746b5 #15161c'),
    elenco: 'GOL Wanderson, LAT Renan, ZAG Tiãozinho, ZAG Zé Luís, LAT Marquinhos, VOL Nando, PON Dudu Serra, MEI Caíque, MEI Pingo, PON Jeferson, CA Tetê, ZAG Dênis, LAT Claudinho, CA Mauricinho, CA Birigui, MEI Leozão, PON Juca, PON Cadu, GOL Vaguinho, ZAG Juninho Reis, VOL Rômulo, CA Gaspar' }),
  c('br_vila_operaria', 'Vila Operária', 'Vila Operária', 'VIL', 'Vila Operária FC', 'br_pedra_do_tear', 'br_interior', 51, 'pequeno', 'br_municipal_pedra_do_tear', 'vermelho#d0402f,branco#f4f1e6', 'de operários e aposentados', 'marca em cima', { antigo: { num: 3, arquivo: 'vil' }, placar: 'VILA OPERÁRIA', base: 41, estadioBase: 'br_campo_da_tecelagem',
    uniformes: kit('#d0402f #f4f1e6 #f4f1e6 #d0402f liso #f4f1e6 #15161c', '#f4f1e6 #d0402f #d0402f #f4f1e6 liso #d0402f #15161c'),
    elenco: 'GOL Seu Nonato, LAT Tonhão, ZAG Ferro, ZAG Marretinha, LAT Jailson, MEI Operário, VOL Bigode, VOL Cícero, MEI Chicão, PON Nildo, PON Formiga, ZAG Edmílson Brás, LAT Pedreira, PON Gilmar, LAT Tijolo, PON Adão, CA Zuza, MEI Lindomar, GOL Carlão, ZAG Biro, VOL Ednaldo, CA Torresmo' }),
  c('br_bairro_alto', 'Bairro Alto', 'Bairro Alto', 'BAL', 'Bairro Alto', 'br_ladeira_alta', 'br_interior', 53, 'pequeno', 'br_municipal_ladeira_alta', 'verde#1f8a4c,branco#f4f1e6,preto#15161c', 'do morro, desce a pé para o jogo', 'aperta no começo e cansa no fim', { antigo: { num: 4, arquivo: 'bal' }, placar: 'BAIRRO ALTO', base: 43, estadioBase: 'br_campo_do_escadao',
    uniformes: kit('#1f8a4c #f4f1e6 #15161c #1f8a4c diagonal #15161c #f4f1e6', '#f4f1e6 #1f8a4c #1f8a4c #f4f1e6 liso #1f8a4c #15161c'),
    elenco: 'GOL Murilo Paz, ZAG Escadinha, ZAG Patrick, LAT Ladeira, VOL Wesley Alto, MEI Digão, MEI Luquinhas, PON Morro, PON Kevin, CA Sabiá, PON Fininho, LAT Maicon, ZAG Djalma, ZAG Jhonatan, VOL Rato, LAT Everton Lima, PON Piolho, CA Talles, GOL Buiú, ZAG Romário Dias, MEI Zoinho, CA Guga' }),
  c('br_uniao_da_serra', 'União da Serra', 'União da Serra', 'UNS', 'União da Serra', 'br_uniao_da_serra', 'br_interior', 56, 'pequeno', 'br_municipal_uniao_da_serra', 'vinho#7a1f2b,azul-claro#6fb7e8', 'de colonos, de poncho na arquibancada', 'fechado e forte no alto', { antigo: { num: 5, arquivo: 'uns' }, placar: 'UNIÃO DA SERRA', base: 46,
    uniformes: kit('#7a1f2b #6fb7e8 #7a1f2b #6fb7e8 metade #f4f1e6 #15161c', '#6fb7e8 #7a1f2b #7a1f2b #6fb7e8 liso #7a1f2b #15161c'),
    elenco: 'GOL Teodoro, ZAG Geada, ZAG Schneider, ZAG Vacaria, LAT Fritz, PON Lourenço, VOL Serrano, MEI Anselmo, PON Pinhão, CA Rodrigo Campos, MEI Neblina, LAT Giovani, ZAG Bento, LAT Zanella, VOL Agostinho, MEI Colono, PON Dalmolin, CA Ivo, GOL Cerração, ZAG Matheus Rosso, VOL Valentim, CA Gringo' }),
  c('br_ferroviaria_do_vale', 'Ferroviária do Vale', 'Ferroviária', 'FEV', 'Ferroviária do Vale', 'br_entroncamento_do_vale', 'br_interior', 57, 'pequeno', 'br_municipal_entroncamento', 'preto#15161c,laranja#e8742c', 'de ferroviários e filhos de ferroviários', 'bola longa e correria', { antigo: { num: 6, arquivo: 'fev' }, placar: 'FERROVIÁRIA', base: 47,
    uniformes: kit('#15161c #e8742c #15161c #15161c aros #f4f1e6 #e8742c', '#e8742c #15161c #15161c #e8742c liso #15161c #f4f1e6'),
    elenco: 'GOL Maquinista, ZAG Trilho, ZAG Osvaldo, ZAG Vagão, LAT Amadeu, VOL Estação, VOL Hélio Vale, PON Damião, MEI Bitola, MEI Reginaldo, CA Fumaça, ZAG Celso, ZAG Paulo Trem, PON Apito, PON Ernesto, LAT Juarez, VOL Dormente, CA Altair, GOL Moacir, LAT Expresso, MEI Waldir, CA Pacífico' }),
  c('br_ribeirao_claro', 'Ribeirão Claro', 'Ribeirão Claro', 'RIB', 'Ribeirão Claro', 'br_ribeirao_claro', 'br_interior', 53, 'pequeno', 'br_municipal_ribeirao_claro', 'azul-claro#6fb7e8,branco#f4f1e6', 'de pescadores, paciente', 'toque curto e pouca pressa', { antigo: { num: 7, arquivo: 'rib' }, placar: 'RIBEIRÃO CLARO', base: 43,
    uniformes: kit('#6fb7e8 #f4f1e6 #1746b5 #f4f1e6 listras #1746b5 #15161c', '#1746b5 #6fb7e8 #f4f1e6 #1746b5 liso #f4f1e6 #f4f1e6'),
    elenco: 'GOL Alan Rios, LAT Correnteza, ZAG Uélinton, ZAG Cascudo, LAT Jaú, PON Barranco, LAT Sidnei, MEI Piaba, CA Igor Claro, MEI Remanso, PON Dourado, ZAG Fabrício, VOL Canoa, PON Léo Ponte, VOL Nascente, LAT Ulisses, PON Pacu, MEI Ricardinho, GOL Balsa, ZAG Vítor Hugo, VOL Lambari, CA Ezequiel' }),
  c('br_real_capital', 'Real Capital', 'Real Capital', 'CAP', 'Real Capital', 'br_campina_real', 'br_interior', 61, 'médio', 'br_arena_real', 'branco#f4f1e6,roxo#5b2f8f', 'de clube social, exigente', 'elenco caro e posse de bola', { antigo: { num: 8, arquivo: 'cap' }, placar: 'REAL CAPITAL', base: 51,
    uniformes: kit('#f4f1e6 #5b2f8f #f4f1e6 #f4f1e6 liso #5b2f8f #15161c', '#5b2f8f #f4f1e6 #5b2f8f #5b2f8f liso #f4f1e6 #f4f1e6'),
    elenco: 'GOL Augusto, LAT Cavalcanti, ZAG Benício, ZAG Vasconcelos, PON Henrique Real, VOL Lorenzo, MEI Arthur Lins, PON Príncipe, PON Monteiro, MEI Samuel, CA Barão, LAT Otávio Sá, LAT Conde, ZAG Fernandinho, PON Leopoldo, LAT Miguel Torres, VOL Nicolas, MEI Heitor, GOL Medeiros, ZAG Dom Pepe, VOL Caetano, CA Vicente' }),
  // Série A
  c('br_enseada', 'Enseada', 'Enseada', 'ENS', 'Clube Atlético Enseada', 'br_guanabara', 'br_a', 82, 'gigante', 'br_est_guanabara', 'escarlate#c8202f,dourado#d9a93a', 'a maior do país, barulhenta, de todas as classes', 'posse e ataque pelos lados'),
  c('br_peninsular', 'Peninsular', 'Peninsular', 'PEN', 'Sociedade Esportiva Peninsular', 'br_tibirica', 'br_a', 82, 'gigante', 'br_est_peninsular', 'verde-oliva#5b6b2a,vinho#6e1d33', 'descendentes de italianos, exigente', 'pressão alta e bola parada'),
  c('br_popular', 'Popular do Tietê', 'Popular', 'POP', 'Sport Club Popular do Tietê', 'br_tibirica', 'br_a', 79, 'gigante', 'br_est_popular', 'preto#15161c,laranja#e8742c', 'operária, fiel na derrota, canta o jogo inteiro', 'marcação forte e jogo de um gol'),
  c('br_constelacao', 'Constelação', 'Constelação', 'CON', 'Constelação Esporte Clube', 'br_alterosas_cidade', 'br_a', 78, 'grande', 'br_est_constelacao', 'índigo#36318f,prata#c3c8cf', 'numerosa no interior', 'técnica e bola no chão'),
  c('br_piratininga', 'Campos de Piratininga', 'Piratininga', 'PIR', 'Campos de Piratininga Futebol Clube', 'br_tibirica', 'br_a', 77, 'gigante', 'br_est_piratininga', 'bordô#7b1e2b,grafite#3a3d45,creme#f1e6cf', 'espalhada pelo estado, orgulhosa dos títulos', 'toque curto e meias criativos'),
  c('br_alterosas', 'Alterosas', 'Alterosas', 'ALT', 'Clube Atlético das Alterosas', 'br_alterosas_cidade', 'br_a', 77, 'grande', 'br_est_alterosas', 'grafite#3a3d45,ocre#c58a2b', 'intensa, acredita até o fim', 'intensidade e jogo direto'),
  c('br_guanabarino', 'Guanabarino', 'Guanabarino', 'GUA', 'Guanabarino Football Club', 'br_guanabara', 'br_a', 76, 'grande', 'br_est_guanabara', 'vinho#6e1d33,marfim#f3ecd8', 'tradicional, elegante, de família', 'saída curta e troca de posição'),
  c('br_porto_casalense', 'Porto-Casalense', 'Porto-Casalense', 'PCA', 'Associação Esportiva Porto-Casalense', 'br_porto_dos_casais', 'br_a', 76, 'grande', 'br_est_porto_casalense', 'azul-petróleo#0f5a6b,cobre#b4683a', 'aguerrida, empurra em jogo de mata-mata', 'força, marcação e contra-ataque'),
  c('br_todos_os_santos', 'Todos os Santos', 'Todos os Santos', 'TDS', 'Esporte Clube Todos os Santos', 'br_sao_salvador', 'br_a', 75, 'grande', 'br_est_todos_os_santos', 'turquesa#22b3b0,coral#f2745f', 'festiva, ritmada por percussão', 'posse e laterais ofensivos'),
  c('br_farol', 'Farol da Guanabara', 'Farol', 'FAR', 'Farol da Guanabara Futebol e Regatas', 'br_guanabara', 'br_a', 74, 'grande', 'br_est_farol', 'azul-noite#141d3c,branco#f4f1e6', 'supersticiosa e fiel', 'velocidade e chute de fora'),
  c('br_cosmopolita', 'Cosmopolita', 'Cosmopolita', 'COS', 'Sport Club Cosmopolita', 'br_porto_dos_casais', 'br_a', 74, 'grande', 'br_est_cosmopolita', 'carmim#a8172f,cinza#9aa0a8', 'popular, aberta a todos desde a fundação', 'meio forte e bola aérea'),
  c('br_vendaval', 'Vendaval', 'Vendaval', 'VEN', 'Vendaval Futebol Clube', 'br_vila_da_luz', 'br_a', 74, 'médio para grande', 'br_est_vendaval', 'roxo-escuro#3d1f5c,branco#f4f1e6', 'jovem e barulhenta', 'ritmo alto e revelação de jovens'),
  c('br_caravela', 'Caravela', 'Caravela', 'CAR', 'Clube Náutico Caravela', 'br_guanabara', 'br_a', 73, 'grande', 'br_est_caravela', 'preto#15161c,verde-mar#2f9c8a', 'de origem portuguesa e popular, apaixonada', 'garra e contra-ataque'),
  c('br_girassol', 'Girassol', 'Girassol', 'GIR', 'Girassol Futebol Clube', 'br_campos_do_girassol', 'br_a', 72, 'emergente', 'br_est_girassol', 'amarelo#ffc928,marrom#5f3b22', 'pequena, orgulhosa do interior', 'organizado, ataca com muitos'),
  c('br_cidadela', 'Cidadela', 'Cidadela', 'CID', 'Cidadela Esporte Clube', 'br_dunas_de_iracema', 'br_a', 71, 'médio para grande', 'br_est_dunas', 'azul-royal#2a4fc4,laranja#e8742c', 'faz mosaicos, enche em qualquer divisão', 'transição rápida'),
  c('br_triunfo', 'Triunfo da Barra', 'Triunfo', 'TRI', 'Esporte Clube Triunfo da Barra', 'br_sao_salvador', 'br_a', 69, 'médio para grande', 'br_est_triunfo', 'ferrugem#a4481f,preto#15161c', 'orgulhosa da base', 'jovens da casa e contra-ataque'),
  c('br_mauriceia', 'Mauriceia', 'Mauriceia', 'MAU', 'Mauriceia Futebol Clube', 'br_mauriceia_cidade', 'br_a', 68, 'médio para grande', 'br_est_mauriceia', 'grená#7a1f2b,amarelo#ffc928', 'dona da cidade em dia de clássico', 'pressão em casa e cruzamento'),
  c('br_cerrado', 'Cerrado', 'Cerrado', 'CER', 'Cerrado Esporte Clube', 'br_bela_vista_dos_ipes', 'br_a', 68, 'médio', 'br_est_cerrado', 'verde-lima#8fc031,roxo#6a3a96', 'do interior, de tradição rural', 'ponta rápida e jogo vertical'),
  c('br_desbravador', 'Desbravador', 'Desbravador', 'DES', 'Associação Desbravador de Futebol', 'br_passo_do_oeste', 'br_a', 67, 'médio', 'br_est_desbravador', 'verde-mata#1e5636,cobre#b4683a', 'a cidade inteira', 'defesa firme e bola parada'),
  c('br_guajara', 'Regatas Guajará', 'Guajará', 'GJA', 'Clube de Regatas Guajará', 'br_santa_maria_da_baia', 'br_a', 67, 'médio, massa de grande', 'br_est_baia', 'azul-marinho#16264f,prata#c3c8cf', 'uma das mais presentes do país', 'calor, ritmo lento e bola longa'),
  // Série B
  c('br_imigrante', 'Sociedade Imigrante', 'Imigrante', 'IMI', 'Sociedade Imigrante de Futebol', 'br_vila_da_luz', 'br_b', 67, 'médio para grande', 'br_est_imigrante', 'verde-escuro#15472f,palha#e6d6a2', 'antiga, de famílias de colonos', 'jogo pelos lados'),
  c('br_litoral', 'Litoral Atlético', 'Litoral', 'LIT', 'Litoral Atlético Clube', 'br_porto_marlim', 'br_b', 66, 'grande em reconstrução', 'br_arena_litoral', 'azul#1746b5,branco#f4f1e6', 'saudosa dos grandes times, ama a base', 'drible e jovens revelados', { antigo: { num: 2, arquivo: 'lit', apelido: 'litoral', banco: 'Litoral Atlético' }, fala: 'Litoral', empresta: 'br_pinhal_alto', placar: 'LITORAL', base: 54,
    contrata: true, cartaDeVisita: 'Um dos maiores do estado. Alojamento longe da família e disputa pesada.',
    uniformes: kit('#1746b5 #f4f1e6 #f4f1e6 #1746b5 listras #ffc928 #f4f1e6', '#f4f1e6 #1746b5 #1746b5 #f4f1e6 liso #1746b5 #15161c'),
    elenco: 'GOL Bernardo, ZAG Valverde, ZAG Aranha, ZAG Lucas Farol, LAT Thales, MEI Maré, PON Eduardo Porto, PON Yan, PON Rafinha Sul, PON Montanha, CA Allan, MEI Veneno, VOL Gabriel Costeiro, VOL Tubarão, LAT Enzo, PON Pierre, MEI Matias, LAT Alemão, GOL Kauan, ZAG Vini Praia, VOL Salgado, CA Romeu' }),
  c('br_alencarino', 'Alencarino', 'Alencarino', 'ALE', 'Alencarino Sporting Club', 'br_dunas_de_iracema', 'br_b', 66, 'médio para grande', 'br_est_dunas', 'preto#15161c,areia#dcc79c', 'popular e bem-humorada', 'físico e bola aérea'),
  c('br_estancia', 'Estância Serrana', 'Estância', 'ESS', 'Estância Serrana Futebol S.A.', 'br_estancia_da_serra', 'br_b', 66, 'emergente, clube-empresa', 'br_est_estancia', 'branco#f4f1e6,anil#2b4a9e', 'pequena, exigente', 'pressão alta e elenco jovem'),
  c('br_nascente_paulista', 'Nascente Paulista', 'Nascente', 'NAS', 'Grêmio Nascente Paulista', 'br_vale_do_nascente', 'br_b', 66, 'emergente', 'br_est_nascente_paulista', 'pêssego#f7b58c,azul#1746b5', 'pequena cidade, casa cheia', 'organizado e físico'),
  c('br_tuiuiu', 'Tuiuiú', 'Tuiuiú', 'TUI', 'Tuiuiú Esporte Clube', 'br_porto_pantaneiro', 'br_b', 64, 'emergente', 'br_est_tuiuiu', 'ouro#e0ad27,azul-petróleo#0f5a6b', 'nova, em crescimento', 'defesa baixa e contra-ataque'),
  c('br_mocidade', 'Mocidade Serrana', 'Mocidade', 'MOC', 'Esporte Clube Mocidade Serrana', 'br_nova_vindima', 'br_b', 64, 'médio', 'br_est_mocidade', 'uva#4c2458,verde-claro#8ecb8f', 'de colônia, resistente ao frio', 'marcação e bola parada'),
  c('br_carvoeira', 'Carvoeira', 'Carvoeira', 'CRV', 'Carvoeira Esporte Clube', 'br_vale_das_minas', 'br_b', 64, 'médio', 'br_est_carvoeira', 'amarelo#ffc928,cinza#9aa0a8', 'de mineiros de carvão', 'jogo aéreo e força'),
  c('br_novo_mundo', 'Novo Mundo das Alterosas', 'Novo Mundo', 'NMU', 'Novo Mundo das Alterosas Futebol Clube', 'br_alterosas_cidade', 'br_b', 63, 'médio', 'br_est_novo_mundo', 'verde#1f8a4c,pêssego#f7b58c', 'pequena e culta, de bairro', 'passe curto e meninos da base'),
  c('br_vila_pioneira', 'Vila Pioneira', 'Vila Pioneira', 'VPI', 'Vila Pioneira Futebol Clube', 'br_bela_vista_dos_ipes', 'br_b', 63, 'médio', 'br_est_vila_pioneira', 'vermelho-terra#b2402a,branco#f4f1e6', 'operária, a mais barulhenta do estado', 'raça e pressão no começo'),
  c('br_tropeiros', 'Tropeiros', 'Tropeiros', 'TRO', 'Clube dos Tropeiros', 'br_campo_das_tropas', 'br_b', 62, 'médio', 'br_est_tropeiros', 'marrom#5f3b22,branco#f4f1e6', 'de feira e estrada', 'defesa e bola longa'),
  c('br_cabanos', 'Cabanos', 'Cabanos', 'CAB', 'Cabanos Sport Club', 'br_santa_maria_da_baia', 'br_b', 61, 'médio, massa de grande', 'br_est_cabanos', 'açaí#401a3a,branco#f4f1e6', 'rival em tudo do Guajará', 'ataque direto'),
  c('br_mundau', 'Regatas do Mundaú', 'Mundaú', 'MUN', 'Clube de Regatas do Mundaú', 'br_lagoas_de_massayo', 'br_b', 61, 'médio', 'br_est_mundau', 'vermelho#d0402f,azul-lagoa#2f8fb0', 'de praia e lagoa', 'cruzamento e centroavante'),
  c('br_remadores', 'Remadores', 'Remadores', 'REM', 'Clube dos Remadores', 'br_mauriceia_cidade', 'br_b', 60, 'médio', 'br_est_remadores', 'tijolo#b5523b,azul-claro#8fc4e8', 'antiga, de bairro nobre', 'meias técnicos'),
  c('br_arraial', 'Arraial Tricolor', 'Arraial', 'ARR', 'Arraial Tricolor Futebol Clube', 'br_mauriceia_cidade', 'br_b', 60, 'médio, massa de grande', 'br_est_arraial', 'âmbar#f0a21c,preto#15161c,branco#f4f1e6', 'enorme e popular, fiel na pior fase', 'empurrado pela torcida'),
  c('br_metalurgica', 'Metalúrgica', 'Metalúrgica', 'MET', 'Metalúrgica Futebol Clube', 'br_tres_forjas', 'br_b', 60, 'emergente', 'br_est_metalurgica', 'aço#7d8894,amarelo#ffc928', 'de fábrica e sindicato', 'força e segunda bola'),
  c('br_igapo', 'Igapó', 'Igapó', 'IGA', 'Igapó Futebol Clube', 'br_barra_das_aguas', 'br_b', 60, 'emergente', 'br_est_igapo', 'verde-escuro#15472f,âmbar#f0a21c', 'nova, curiosa', 'ritmo lento e contra-ataque'),
  c('br_pontilhao', 'Pontilhão', 'Pontilhão', 'PON', 'Associação Atlética Pontilhão', 'br_princesa_do_oeste', 'br_b', 59, 'tradicional', 'br_est_pontilhao', 'preto#15161c,lilás#a98bd0', 'de ferroviários, paciente', 'defesa e contra-ataque'),
  c('br_garapuvu', 'Garapuvu', 'Garapuvu', 'GAR', 'Garapuvu Futebol Clube', 'br_ilha_do_desterro', 'br_b', 59, 'médio', 'br_est_garapuvu', 'amarelo-flor#f6cf1d,verde-escuro#15472f', 'de ilha, pescadores e universitários', 'velocidade pelos lados'),
  c('br_maestro', 'Maestro', 'Maestro', 'MAE', 'Maestro Futebol Clube', 'br_princesa_do_oeste', 'br_b', 58, 'tradicional', 'br_est_maestro', 'verde-água#6fcbb0,dourado#d9a93a', 'de memória longa, lembra o título antigo', 'bola no chão')
],
rivalidades: [
  ['br_enseada', 'br_guanabarino', 'Clássico da Baía', 5], ['br_enseada', 'br_caravela', 'Clássico das Multidões do Mar', 5], ['br_enseada', 'br_farol', '', 4], ['br_guanabarino', 'br_farol', 'Clássico Vovô das Barcas', 4], ['br_guanabarino', 'br_caravela', '', 4], ['br_caravela', 'br_farol', '', 3], ['br_popular', 'br_peninsular', 'Clássico do Rio Reto', 5], ['br_popular', 'br_piratininga', '', 5], ['br_peninsular', 'br_piratininga', '', 4], ['br_alterosas', 'br_constelacao', 'Clássico das Montanhas', 5], ['br_novo_mundo', 'br_alterosas', '', 3], ['br_novo_mundo', 'br_constelacao', '', 3], ['br_porto_casalense', 'br_cosmopolita', 'Clássico do Lago', 5], ['br_todos_os_santos', 'br_triunfo', 'Clássico da Ladeira', 5], ['br_cidadela', 'br_alencarino', 'Clássico das Dunas', 5], ['br_mauriceia', 'br_arraial', 'Clássico das Pontes', 5], ['br_mauriceia', 'br_remadores', '', 4], ['br_remadores', 'br_arraial', '', 3], ['br_guajara', 'br_cabanos', 'Clássico da Baía do Norte', 5], ['br_cerrado', 'br_vila_pioneira', 'Clássico dos Ipês', 5], ['br_vendaval', 'br_imigrante', 'Clássico da Neblina', 5], ['br_maestro', 'br_pontilhao', 'Clássico da Princesa', 5], ['br_desbravador', 'br_carvoeira', '', 3], ['br_desbravador', 'br_garapuvu', '', 3], ['br_carvoeira', 'br_garapuvu', '', 3], ['br_mocidade', 'br_porto_casalense', '', 2], ['br_mocidade', 'br_cosmopolita', '', 2], ['br_girassol', 'br_nascente_paulista', '', 3], ['br_litoral', 'br_popular', '', 3], ['br_litoral', 'br_peninsular', '', 3], ['br_litoral', 'br_piratininga', '', 3], ['br_enseada', 'br_peninsular', '', 3], ['br_enseada', 'br_alterosas', '', 3], ['br_popular', 'br_caravela', '', 2], ['br_pinhal_alto', 'br_ribeirao_claro', '', 3], ['br_pinhal_alto', 'br_uniao_da_serra', '', 3], ['br_vila_operaria', 'br_bairro_alto', '', 4]
].map(([a, b, nome, peso]) => ({ clubes: [a, b], nome, peso })),
informais: { AMARELOAZUL: ['br_pinhal_alto', 'br_litoral'], 'VILAB. ALTO': ['br_vila_operaria', 'br_bairro_alto'], TITULARESRESERVAS: ['br_pinhal_alto', 'br_uniao_da_serra'] }, // só o uniforme: são times de rua, da peneira e do coletivo
// "_" vale espaço. Primeiro os nomes de todo o país; a região acrescenta os dela
nomes: {
  br: { nomes: 'João Pedro Lucas Mateus Rafael Bruno Caio Diego Felipe Gustavo Henrique Igor Jonas Kauã Leandro Murilo Natan Otávio Paulo Renan Samuel Thiago Vitor Wesley Yuri André Breno Danilo Everton Fábio Gabriel Hugo Ivan Jean Kleber Luan Marcos Nicolas Ruan Tales Alan Bernardo Cauê Davi Enzo Fernando Guilherme Heitor Ícaro Joaquim Kelvin Leonardo Maicon Nathan Patrick Ramon Sérgio Túlio Vinícius William Adriano Alex Anderson Arthur Carlos César Cristian Daniel Douglas Eduardo Elias Emerson Erick Fabrício Flávio Geovane Gilberto Jeferson Jorge José Juan Júlio Lázaro Luiz Marcelo Márcio Maurício Miguel Moisés Pablo Ricardo Roberto Rodrigo Rômulo Ronaldo Saulo Tiago Tomás Valdemir Wallace Wellington Welton',
    sobrenomes: 'Silva Souza Moraes Teixeira Barbosa Rocha Nunes Peixoto Farias Queiroz Lopes Amaral Batista Cardoso Duarte Esteves Figueira Godoy Leme Macedo Nogueira Pacheco Rezende Sampaio Tavares Vargas Xavier Bueno Camargo Dantas Freitas Guedes Prado Siqueira Toledo Assis Brito Cunha Franco Oliveira Santos Pereira Lima Costa Ferreira Rodrigues Almeida Nascimento Alves Carvalho Araújo Ribeiro Gomes Martins Barros Mendes Ramos Dias Castro Campos Moreira Correia Pinto Vieira Monteiro Moura Cavalcante Azevedo Machado Andrade Borges Miranda Reis Neves Fonseca Coelho Pires Antunes Paiva Falcão Matos Viana Coutinho Marques Medeiros Furtado Aguiar Bastos Porto Chaves Torres Galvão Braga Vasconcelos Maciel Simões Leal Pimentel',
    apelidos: 'Juninho Dudu Biro Neguinho Vaguinho Foguete Tico Pingo Maranhão Carioca Paulista Mineiro Baiano Serginho Marquinho Leozinho Tuta Zinho Cacá Bida Léo Nenê Tetéu Canela Pepe Guga Lico Xande Dinho Paulão Fabão Luizão Betinho Chiquinho Gui Rafinha Caçapa Miúdo Bolão Ligeirinho',
    regioes: {
      br_sul: { nomes: 'Cleiton Giovani Evandro Rudinei Jardel Maiquel Vágner Tobias Augusto Otto', sobrenomes: 'Schneider Zanetti Dalmolin Rossi Kuhn Becker Bortolini Weber Zanella Ferrari Müller Klein Piovesan Hoffmann Grando Pasinato Wolski Kowalski Lazzari Tonietto Schmitz Balbinot', apelidos: 'Alemão Polaco Gringo Gaúcho' },
      br_nordeste: { nomes: 'Francisco Severino Raimundo Damião Cícero Antônio Edivan Josué Genilson Ednaldo Jailson Uélinton', sobrenomes: 'Bezerra Cavalcanti Pessoa Holanda Gadelha Sobral Lins Wanderley Albuquerque Saraiva Alencar Sales Feitosa Bandeira Gurgel Nóbrega', apelidos: 'Ceará Pernambuco Bodinho Caju Sarará Jangada' },
      br_norte: { nomes: 'Raimundo Edinaldo Odair Manoel Benedito Jucelino Rosivaldo Iran Ademir Nazareno Aluísio Rosinaldo Ivanildo', sobrenomes: 'Tapajós Pantoja Lobato Cordovil Furtado Maués Tenório Trindade Seabra Paraense Jacundá Gurjão Pinheiro Corrêa Baía Monteverde', apelidos: 'Tucuxi Açaí Paraíba Marajó Pará' },
      br_centro_oeste: { nomes: 'Divino Welinton Valdivino Weverton Gleidson Jhonatan Edmar Lindomar Cleber', sobrenomes: 'Caetano Borges Arantes Bernardes Rezende Guimarães Naves Jacinto Taques Curado', apelidos: 'Goiano Pequi Cuiabano' },
      br_sudeste: { nomes: 'Thales Yan Patrício Washington Robson Edson Gérson', sobrenomes: 'Bianchi Marchetti Salles Lacerda Drummond Ferraz Penteado Quintanilha Valadares Fagundes Mancini Nakamura', apelidos: 'Mooca Mineirinho Japa' }
    } },
  ar: { nomes: 'Matías Facundo Nahuel Ezequiel Franco Lautaro Joaquín Agustín Gonzalo Ramiro Tomás Iván', sobrenomes: 'Ferreyra Benítez Quiroga Ledesma Ojeda Villalba Maidana Peralta Sosa Aguirre Barrios Cáceres' },
  uy: { nomes: 'Washington Santiago Maximiliano Rodrigo Gastón Mauricio Emiliano Brian', sobrenomes: 'Olivera Silvera Pereyra Techera Larrosa Bentancor Umpiérrez Acosta Machado Rivero' },
  py: { nomes: 'Derlis Óscar Blas Richard Aldo Hernán Cristhian Fredy', sobrenomes: 'Ayala Cabañas Villasanti Riveros Bareiro Benítez Franco Giménez Candia Meza' },
  co: { nomes: 'Jhon Yeison Duván Edwin Stiven Wilmar Camilo Andrés', sobrenomes: 'Mosquera Palacios Cuesta Hurtado Asprilla Córdoba Rentería Ibargüen Perea Mina' }
},
// Combinações que dariam o nome de um jogador ou técnico conhecido: o sorteio passa adiante
veto: ['Gabriel Barbosa', 'Lucas Moura', 'Lucas Lima', 'Bruno Henrique', 'Diego Souza', 'Diego Costa', 'Diego Ribas', 'Diego Tardelli', 'Thiago Silva', 'Thiago Neves', 'Thiago Mendes', 'Tiago Nunes', 'Felipe Melo', 'Felipe Anderson', 'Gabriel Silva', 'Gabriel Martins', 'Rafael Sobral', 'Rafael Borges', 'Paulo Nunes', 'Paulo Miranda', 'Anderson Silva', 'Everton Ribeiro', 'Everton Araújo', 'Everton Soares', 'William Costa', 'Fábio Santos', 'Fábio Costa', 'Marcos Assunção', 'Marcos Rocha', 'Ricardo Oliveira', 'Ricardo Rocha', 'Roberto Carlos', 'Roberto Rivelino', 'Júlio César', 'Luiz Fabiano', 'Luiz Gustavo', 'Luiz Araújo', 'Danilo Silva', 'Danilo Santos', 'Fernando Diniz', 'Fernando Prado', 'Leandro Castro', 'Leandro Pereira', 'Matheus Pereira', 'Mateus Pereira', 'Vinícius Souza', 'Alan Patrick', 'Alex Telles', 'Alex Santana', 'Alex Teixeira', 'Alex Dias', 'Carlos Miguel', 'Cristian Borja', 'Eduardo Vargas', 'Renan Lodi', 'Renan Ribeiro', 'Renan Bressan', 'Igor Gomes', 'Igor Coronado', 'Douglas Costa', 'Douglas Luiz', 'Bernardo Silva', 'João Gomes', 'João Pedro', 'João Paulo', 'Pedro Rocha', 'Pedro Henrique', 'Rodrigo Caio', 'Rodrigo Nestor', 'Rômulo Cardoso', 'Wellington Silva', 'Wellington Paulista', 'Wallace Reis', 'Wesley França', 'Wesley Ribeiro', 'Wesley Moraes', 'André Luiz', 'André Santos', 'Arthur Cabral', 'Arthur Gomes', 'Arthur Melo', 'Sérgio Ramos', 'Mauricio Isla', 'Santiago Rodríguez', 'Nicolas Andrade', 'Franco Aguirre', 'Lautaro Díaz', 'Óscar Cardozo', 'Derlis González', 'Jhon Arias', 'Duván Vergara', 'Gonzalo Plata', 'Jhon Mosquera', 'Jhon Córdoba', 'Davi Araújo', 'Caio Paulista', 'Cauê Souza', 'Emerson Santos', 'Emerson Leão', 'Marcelo Moreno', 'Marcelo Oliveira', 'Jean Lucas', 'Jean Pyerre', 'Juan Jesus', 'Hugo Souza', 'Hugo Moura', 'Miguel Borja', 'Rafael Ramos', 'Rafael Navarro', 'Gustavo Gómez', 'Gustavo Scarpa', 'Gustavo Henrique', 'Samuel Lino', 'Natan Souza', 'Murilo Cerqueira', 'Murilo Costa']
});
U.RESERVAS = 'Goiaba, Tuca, Nenê, Parafuso, Binho, Lelê, Soneca, Quico, Dedé Reserva, Tampinha, Cabeça, Boca, Beto, Pipoca, Guto, Magrelo, Nico, Zóio, Tico, Manteiga, Lipe, Fubá'; // quem completa o coletivo
})();
