// Ponte entre a carreira (este código) e o motor do jogo. No lugar do mundo em three.js, tudo vira pedido ao motor:
// VC.principal, VC.interiores e VC.mundo têm aqui a mesma interface que a história e os lugares já usavam.
(() => {
const VC = window.VC, M = window.VC_MAPA, $ = VC.$, P = VC.principal = {}, B = VC.ponte = {}, D = VC.dados, c = VC.clamp;
// Fora do Android (testes no computador) os pedidos só ficam anotados
const nat = B.nat = window.Nativo || { log: [], ordem(o) { this.log.push(o); if (this.log.length > 400) this.log.shift(); }, hud(j) { this.ultHud = JSON.parse(j); }, tela(v, b) { this.vis = v; this.bloq = b; }, joga(j) { this.jogo = JSON.parse(j); }, pasta: () => '/tmp/eu/', arquivo(n, d) { (this.arq ||= {})[n] = d; }, limpa() {}, anota() {}, qualidade: () => 1, poeQualidade() {}, qualidadeAuto: () => false, medidas: () => 'Só no celular.', cidadeAntiga: () => false, poeCidadeAntiga() {}, sair() {}, creditos() {}, le: k => localStorage.getItem(k), grava(k, t) { localStorage.setItem(k, t); return true; }, apaga: k => localStorage.removeItem(k), vibra() {} };
const num = v => typeof v === 'number' ? Math.round(v * 1000) / 1000 : v ?? '';
const ordem = B.ordem = (...a) => nat.ordem(a.map(num).join('|'));
const j = { x: -84, z: -30, ang: 0, v: 0, olha: Math.PI }; let chuvaAnt = -1, area = 'cidade', ocup = false, naBike = false, perto = null, npcs = [], chaveE = '', chaveM = '', tNpc = 0, tSave = 0, tAcaso = 8, passoS = 0, chega = null, ultT = 0, espera = null, pose = null, hudAnt = '', horaAnt = -1, lentoAnt = 1, looks = '', andou = 0;
VC.modo = 'titulo'; P.pertoTxt = ''; P.jogador = () => j;

// ---------- Opções ----------
const GP = 'vidadecraque.opcoes';
VC.graf = { tempoJogo: 4, dificuldade: 'normal', comando: 'atleta', camera: 'atras', ajuda: 'sempre', corpo: 'novo', movimento: 'novo', gramado: 'novo', minijogo: 'novo', material: 'novo', cinema: 'novo', replay: 'auto', chuva: 'auto', bordas: 'auto', ritmo: 'normal', vibra: true, inverteY: false, fps: true, qualidade: 1, luz: 'nova', cena: 'auto' };
try { Object.assign(VC.graf, JSON.parse(nat.le(GP) || '{}')); } catch (e) {} VC.graf.qualidade = nat.qualidadeAuto && nat.qualidadeAuto() ? -1 : nat.qualidade(); VC.graf.visual = nat.cidadeAntiga() ? 'antiga' : 'nova'; if (!VC.graf.v8) { VC.graf.v8 = 1; VC.graf.camera = 'atras'; }  // a camera atras do atleta passou a ser a padrao
P.setGraf = (k, v) => { VC.graf[k] = v; if (k === 'bordas') ordem('bordas', v); if (k === 'qualidade') { guarda(); nat.poeQualidade(v); return; } if (k === 'visual') { guarda(); nat.poeCidadeAntiga(v === 'antiga'); return; } try { nat.grava(GP, JSON.stringify(VC.graf)); } catch (e) {} hud(true); };

// ---------- Salas e cidade ----------
const I = VC.interiores = { areas: M.areas, fig: {}, barra: null };
for (const k in M.areas) for (const g of M.areas[k].gente) { I.fig[g.id] = g; if (!D.PESSOAS[g.id]) D.PESSOAS[g.id] = { n: g.n, papel: g.papel, alt: g.alt }; }
I.presentes = (a, min, dia) => { const q = I.areas[a]; return q ? q.gente.filter(g => min >= g.de && min < g.ate && !(g.util && (dia - 1) % 7 > 4)) : []; };
I.aberto = (k, min) => { const a = I.areas[k]; return !a || (min >= a.abre[0] && min < a.abre[1]); };
I.conversa = async id => { const g = I.fig[id], s = VC.S, k = 'papo_' + id, n = s.hoje[k] || 0; s.flags['viu_' + id] ??= s.dia; if (!await VC.falas.diz(id)) { s.hoje[k] = n + 1; await VC.ui.fala(id, g.falas[(s.dia * 3 + n) % g.falas.length]); } if (!n) VC.vida.muda({ moral: 1, passa: 3 }, true); };
const TA = () => VC.tarefas, avatar = id => (g => g && g.av)(TA().gente().find(g => g.id === id)) || M.elenco[id] || (I.fig[id] && I.fig[id].av) || 'Male_Adult_06', altura = id => (D.PESSOAS[id] || {}).alt || 172;
VC.mundo = { locais: M.locais }; const mapa = new Image(); mapa.src = 'mapa.webp';
VC.mundo.minimapa = (cv, o, ang, alvo, rota, raio, pinos = []) => { const g = cv.getContext('2d'), w = cv.width, h = cv.height, faz = () => { g.fillStyle = '#7f9a57'; g.fillRect(0, 0, w, h); g.drawImage(mapa, 0, 0, w, h); const e = w / 238; for (const p of pinos) { g.fillStyle = p.cor; g.strokeStyle = '#fff'; g.lineWidth = 5; g.beginPath(); g.arc((p.x + 119) * e, (p.z + 91) * e, 15, 0, 7); g.fill(); g.stroke(); } }; mapa.complete ? faz() : mapa.onload = faz; };
VC.particulas = { festa() {} }; VC.futebol = { treinoDa: p => ({ GOL: 'defesa', ZAG: 'desarme', LAT: 'desarme', VOL: 'desarme', MEI: 'passe', PON: 'conducao', CA: 'finalizacao' }[p]) };
VC.carregaFoto = async at => { VC.fotoImg = null; if (!at || !at.foto || at.fotoV !== 2 || !/^data:image\/(jpeg|png|webp);base64,/.test(at.foto)) return; await new Promise(r => { const i = new Image(); i.onload = () => { VC.fotoImg = i; r(); }; i.onerror = r; i.src = at.foto; }); };

// ---------- O que dá para fazer por perto ----------
const alvos = () => {
  const r = [], sala = I.areas[area], L = sala ? sala.pontos : M.locais; for (const n of npcs) if (n.area === area) r.push({ tipo: 'npc', id: n.id, x: n.x, z: n.z, t: 'Falar com ' + D.PESSOAS[n.id].n, r: 2.1 });
  for (const k in L) r.push({ tipo: sala ? 'movel' : 'local', id: k, x: L[k].x, z: L[k].z, n: L[k].n, t: sala ? L[k].t || { cama: 'Dormir', mesaEst: 'Estudar', armario: 'Trocar de roupa', cozinha: 'Comer', tv: 'Sentar no sofá', saida: 'Sair de casa', banho: 'Tomar banho' }[k] : { casa: 'Entrar em casa', ct: 'Treinar no CT', varzea: 'Campo da Vila', praca: 'Ficar na praça' }[k] || 'Entrar: ' + L[k].n, r: sala ? L[k].r || 1.25 : k === 'praca' ? 3 : 2.5 }); return r;
};
P.alvos = alvos; const achaPerto = lista => { let m = null, d = 99; for (const a of lista || alvos()) { const q = VC.dist(j.x, j.z, a.x, a.z) - (a.tipo === 'npc' ? .5 : 0); if (q < (a.r || 2) && q < d) { d = q; m = a; } } return m; };
const age = P.age = async a => {
  a = a || perto; if (!a || ocup || VC.ui.bloqueado() || !VC.S) return; ocup = true; ordem('para'); trava();
  try { if (a.tipo === 'npc') { P.foca(a.id); await VC.historia.falar(a.id); } else { const m = a.tipo === 'movel' && area !== 'casa' ? (a.id === 'saida' ? 'saida' : area + '_' + a.id) : a.id; if (naBike && a.tipo === 'local') { naBike = false; ordem('bike', 0); } await VC.locais[m](); } }
  catch (e) { VC.anota(e, 'ação ' + a.id); } finally { P.posa(null); P.foca(null); ocup = false; tNpc = 0; chaveE = ''; trava(); if (VC.S && VC.modo === 'mundo') { guarda(); } }
};
B.agir = () => { VC.som.iniciar(); if (TA().livre()) { const a = VC.ui.bloqueado() ? null : achaPerto(TA().alvos(area)); if (a) TA().age(a); return; } age(); };
B.muda = () => { chaveM = ''; tNpc = 0; if (VC.S && VC.modo === 'mundo') { npcsJa(); hud(); } trava(); }; B.npcs = () => { if (VC.S) npcsJa(); };
let focado = null; P.foca = q => { q = q && VC.modo === 'mundo' ? q : null; if (q === focado) return; focado = q; if (q && (q === 'tecnico' || q === 'colega' || VC.fora.quem(q) !== q)) q = null; if (!q) return ordem('foca'); if (naBike) naBike = false; ordem('foca', q, avatar(q), altura(q)); };
P.falou = (q, t) => { if (q && !q.local) ordem('fala', q, Math.min(6, .6 + t * .045)); };
P.posa = o => { if (!o) { if (pose) { j.x = pose.vx; j.z = pose.vz; ordem('pose'); if (pose.modo) ordem('poe', area, pose.vx, pose.vz, j.ang, j.olha); } pose = null; return; } const v = pose || { vx: j.x, vz: j.z }; pose = { vx: v.vx, vz: v.vz, ...o }; const p = pose; ordem('pose', p.modo || 'em_pe', p.x ?? j.x, p.z ?? j.z, p.y ?? (p.modo === 'deitado' ? .62 : p.modo === 'supino' ? .5 : 0), p.ang ?? j.ang, p.v || 0, p.giro === undefined ? '' : p.giro + Math.PI); };
P.encara = () => P.posa({ ang: j.olha + Math.PI });
const boneco = { acaoFaz() {}, sobe: 0, set leito(v) { if (pose) P.posa({ ...pose, y: v }); } }; P.boneco = () => boneco;
P.poe = (a, x, z, ang = Math.PI, olha) => { pose = null; chaveM = ''; area = a; VC.S.pos = { area, x, z }; j.x = x; j.z = z; j.v = 0; j.ang = ang; j.olha = olha ?? ang; naBike = false; perto = null; tNpc = 0; andou = performance.now(); ordem('poe', a, x, z, ang, j.olha); };
P.entra = async (k = 'casa') => VC.ui.escurece(async () => { const e = I.areas[k].entra; P.poe(k, e.x, e.z, Math.PI); VC.ambiente.entra(k); npcsJa(); });
P.sai = async ja => { const a = I.areas[area], l = M.locais[a ? a.loc : 'casa'], s = l.s || 1, f = async () => { P.poe('cidade', l.x, l.z + .8 * s, s > 0 ? 0 : Math.PI); npcsJa(); }; if (ja === true) await f(); else await VC.ui.escurece(f); };
P.vaiAte = k => { const l = M.locais[k]; if (area !== 'cidade') P.sai(true); chega = { tipo: 'local', id: k }; ordem('vai', l.x, l.z); };
// Uma cena pedida pelo celular ou pelo mapa: segura a cidade enquanto dura
P.faz = async fn => { if (ocup || !VC.S) return; ocup = true; ordem('para'); trava(); try { await fn(); } catch (e) { VC.anota(e, 'cena'); } finally { P.posa(null); P.foca(null); ocup = false; tNpc = 0; chaveE = ''; trava(); if (VC.S && VC.modo === 'mundo') guarda(); } };
P.alvo = () => VC.fora.ativo() ? null : VC.roteiro.alvo();
// A final do bairro é no domingo, antes de a carreira começar: a cena se passa no Campo da Vila, e depois amanhece segunda-feira em casa
P.domingo = () => { const l = M.locais.varzea; VC.S.min = 1010; P.poe('cidade', l.x, l.z + 1.4 * (l.s || 1), 0); }; P.segunda = async () => { if (VC.S.pos.area === 'casa') return; await VC.ui.escurece(async () => { VC.S.min = 390; P.poe('casa', 396.9, 398.2); }); };
P.refazBoneco = look => { const k = look || VC.S.at.look || 'basico', q = JSON.stringify([VC.S.at, k]); if (q === looks) return; looks = q; VC.aparencia.veste(VC.S.at, k); };
const guarda = B.guarda = () => { if (!VC.S || VC.modo === 'titulo' || VC.modo === 'criador') return; if (!pose) VC.S.pos = { area, x: j.x, z: j.z }; if (VC.S.fase !== 'fim') VC.save.gravar(VC.S); };

// ---------- Telas ----------
P.titulo = () => { VC.S = null; VC.modo = 'titulo'; pose = null; naBike = false; ocup = false; chega = null; focado = null; ordem('foca'); document.querySelectorAll('.celular').forEach(n => n.remove()); ordem('hora', 985); ordem('cena', 1); VC.ui.titulo(); hud(true); trava(); };
let rosto = false; P.previa = a => { const nova = VC.modo !== 'criador'; VC.modo = 'criador'; if (nova) { ordem('hora', 940); ordem('cena', 2, 0); ordem('elenco'); } looks = ''; VC.aparencia.veste(a, 'basico'); }; P.previaRosto = v => { rosto = v; ordem('cena', 2, v ? 1 : 0); }; P.giraPrevia = v => ordem('gira', v);
const comeca = async () => { VC.modo = 'mundo'; const S = VC.S; pose = null; const a = I.areas[S.pos.area]; let { x, z } = S.pos; area = S.pos.area; if (area !== 'cidade' && !a) { area = 'casa'; x = 396.9; z = 398.2; } if (a && (x < 300 || Math.abs(x - a.x) > a.w / 2 || Math.abs(z - a.z) > a.d / 2)) { x = area === 'casa' ? 396.9 : a.entra.x; z = area === 'casa' ? 398.2 : a.entra.z; } looks = ''; P.refazBoneco(); ordem('cena', 0); horaAnt = -1; chuvaAnt = -1; ordem('bordas', VC.graf.bordas || 'auto'); P.poe(area, x, z, Math.PI); ocup = false; npcsJa(); };
P.nova = async s => { VC.S = s; VC.roteiro.garante(s); VC.nacional.atualiza(s); await VC.ui.escurece(comeca); VC.save.gravar(s); ocup = true; trava(); try { await VC.historia.cenas.abertura(); } finally { P.foca(null); ocup = false; trava(); } VC.save.gravar(s); VC.ui.toast(window.PC ? 'WASD anda, o mouse gira a câmera e E interage. Tab abre o celular, com agenda, mapa e ajustes. F1 mostra os comandos.' : 'Arraste na esquerda para andar e na direita para girar a câmera. O celular guarda agenda, mapa e ajustes.'); };
P.continua = async s => { VC.S = s; VC.nacional.atualiza(s); VC.clube.sincroniza(s); if (s.fase === 'base' && !s.temporada) VC.temporada.cria(false); VC.roteiro.garante(s); await VC.carregaFoto(s.at); await VC.ui.escurece(comeca); if (s.pendente || s.flags.perdeuHora) { ocup = true; try { await VC.historia.retoma(); } finally { P.foca(null); ocup = false; trava(); } } };

// ---------- Treinos e partidas: abrem no campo, e o resultado volta para quem pediu ----------
// exercício: [tentativas, segundos, orientação, segundos a menos por nível]
const EX = { finalizacao: [6, 11, 'Seis chutes. Ajeite e bata no canto.'], duelo: [5, 16, 'Passe pelo zagueiro e faça o gol.'], desarme: [5, 11, 'Roube a bola antes do chute.'], passe: [10, 60, 'Passe para quem estiver marcado.', 4], bobinho: [10, 60, 'Troque passes sem deixar roubarem.', 3], conducao: [8, 40, 'Leve a bola até cada marca.', 3], circuito: [3, 16, 'Passe pelas marcas e finalize.'], fisico: [8, 34, 'Corra até cada marca. Segure CORRER.', 2], cruzamento: [5, 11, 'Cruze para os companheiros na área.'], cabeceio: [5, 11, 'A bola vem pelo alto. Ataque e finalize.'], falta: [6, 40, 'Mire no alvo e segure CHUTE para dar força.'], penalti: [5, 40, 'Mire e segure CHUTE para dar força.'] };
const sigla = n => n.normalize('NFD').replace(/[^A-Za-z]/g, '').slice(0, 3).toUpperCase(), corDe = h => { const [r, g, b] = [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)), l = r * .3 + g * .59 + b * .11; return l < 45 ? 'black' : l < 85 ? 'brown' : l < 140 ? 'darkblonde' : 'blonde'; };
// Tempo do jogo: sai do dia da carreira, por isso é sempre o mesmo para o mesmo dia. Só muda o que se vê
const chuvaDe = (g, S) => { if (g.chuva === 'nunca') return 0; if (g.chuva === 'sempre') return .8; let h = Math.imul(S.dia, 7919) + 104729 >>> 0; h = Math.imul(h ^ (h >>> 7), 2654435761) >>> 0; const q = (h >>> 8) % 100; return q < 18 ? [.35, .6, 1][(h >>> 16) % 3] : 0; };
// Uniforme, nomes e placas do clube vão no texto da partida. Os nomes só valem no treino e no caminho de reserva: em jogo de campeonato, a equipe inteira vai por equipe.js
const veste = (cl, o, S, times) => {
  const UN = VC.universo, Q = VC.equipe, txt = l => l.map(j => j.chama.replace(/[,;=|]/g, ' ')).join(','), pais = UN.clube(cl[0]).pais;
  if (!o.clubes) { const l = Q.nomes(cl[0], times[0]), onze = new Set(l.slice(0, 11)); return { uni1: UN.uniforme(cl[0]).casa, nomes1: txt(l), ...(o.modo === 'partida' ? { uni2: '#e8742c #22242b #ffffff #e8742c liso #22242b #15161c', nomes2: txt(Q.nomes(cl[0], times[1], { lista: UN.elenco(cl[0]).filter(j => !onze.has(j)) })) } : {}), placas: pais }; }
  const casa = o.fora ? [cl[1], cl[0]] : cl, u = UN.camisas(...casa), [a, b] = o.fora ? [u[1], u[0]] : u; return { uni1: a, uni2: b, nomes1: txt(Q.nomes(cl[0], times[0])), nomes2: txt(Q.nomes(cl[1], times[1])), placas: pais };
};
P.joga = async o => {
  const S = VC.S, g = VC.graf, pt = $('#preto'); guarda(); pt.dataset.t = o.titulo || ''; pt.classList.add('on'); trava(); await VC.ui.espera(450); const antes = VC.modo; VC.modo = 'jogo'; VC.som.pausa(true);
  const at = {}, e = VC.vida.emCampo(); for (const k in e) at[k] = Math.round(e[k] * 10) / 10;
  const part = o.modo === 'partida', T = EX[o.modo] || [6, 45, 'Valendo!'], [n1, n2] = o.nomes || ['PINHAL', 'VISITANTE'], fora = VC.fora.ativo(), meu = VC.clube.joga(S), cl = o.clubes || (fora ? [meu, meu] : null), times = o.times || (cl ? [1, 2 + (cl[1].length * 7 + cl[1].charCodeAt(4)) % 7] : null) || VC.universo.informal(n1, n2) || [1, 5], limpo = t => String(t).replace(/[;=|]/g, ' ').trim(), claro = parseInt(S.at.pele.slice(1, 3), 16);
  const som = part ? (o.campo === 'varzea' || o.biel ? 'varzea' : 'estadio') : o.modo === 'penalti' && o.campo === 'estadio' ? 'estadio' : o.campo === 'varzea' || /^Peneira/.test(o.titulo) ? 'varzea' : 'treino'; // o que se ouve no campo
  // onde se joga e quanta gente foi ver. Nos ajustes dá para fixar um estádio ou voltar ao antigo
  const coletivo = o.titulo === 'Coletivo', auto = o.cena || (coletivo ? 'ct' : o.campo === 'varzea' ? 'bairro' : o.campo === 'estadio' ? 'municipal' : 'ct'), fixa = g.cena && g.cena !== 'auto' ? g.cena : '', cena = fixa === 'classico' || (fixa && part && !coletivo) ? fixa : auto;
  const publico = coletivo ? 0 : o.publico ?? (/peneira/i.test(o.titulo) ? 9 : part ? 70 : o.modo === 'penalti' && o.campo === 'estadio' ? 80 : cena === 'bairro' ? 26 : 0);
  const eu = g.corpo === 'classico' ? '' : await VC.aparencia.campo(S.at);
  // jogo entre dois clubes: cada um com a sua equipe. Peneira, base, várzea e treino seguem com os times do banco
  const inter = part && o.pro && o.times, eq = part && (o.clubes || inter) ? VC.equipe.partida(o.clubes || o.times.map(VC.universo.id), { nivel: o.nivel || 45, pos: S.at.pos, numeros: inter && o.times, emprestado: times, fases: (o.clubes || []).map(q => VC.nacional.forca(q) - VC.universo.forca(q)) }) : null;
  const conf = { modo: o.modo, som: part && cena === 'bairro' ? 'varzea' : coletivo ? 'treino' : som, cena, publico, casa: o.fora ? 0 : 1, corpo: g.corpo === 'classico' ? 'classico' : 'novo', movimento: g.movimento === 'classico' ? 'classico' : 'novo', gramado: g.gramado === 'classico' ? 'classico' : 'novo', material: g.material === 'classico' ? 'classico' : 'novo', cinema: g.cinema === 'classico' ? 'classico' : 'novo', replay: g.replay === 'nao' ? 'nao' : 'auto', bordas: g.bordas || 'auto', chuva: chuvaDe(g, S), eu, tomdepele: S.at.pele, chuteira: S.at.chuteira || '', hora: Math.round(o.hora ?? S.min), luz: g.luz === 'classica' ? 'classica' : 'nova', titulo: o.titulo || 'Partida', nivel: o.nivel || 45, minutos: o.comeca ? Math.round(o.real * 900 / (90 - o.comeca)) / 10 : o.minutos || Math.max(2, g.tempoJogo * (o.curto || 1)), ...(o.comeca ? { comeca: o.comeca } : {}), ...(o.sai ? { sai: o.sai } : {}), ...(o.placar0 ? { placar1: o.placar0[0], placar2: o.placar0[1] } : {}), ...(o.missao ? { missao: o.missao, missaon: o.missaon || 1, missaot: o.missaot } : {}), ...(o.turma ? { nomes1: 'Canela,Nando,Tico,Jorjão,Dudu,Marquinho,Biel,Zeca,Lipe,Foguinho,Caju' } : {}), comando: g.comando, camera: g.camera, ajuda: g.ajuda || 'sempre', moral: Math.round(S.moralTime ?? 55), vaga: S.at.pos, nome: VC.vida.ap(), altura: S.at.altura, pele: claro > 215 ? 1 : claro > 180 ? 2 : claro > 110 ? 3 : 4, cabelo: { raspado: 'short02', curto: 'short01', topete: 'medium02', black: 'medium01', cacheado: 'medium01', moicano: 'short02', longo: 'medium02', trancas: 'medium01' }[S.at.cabelo] || 'short01', corcabelo: corDe(S.at.corCabelo), total: T[0], tempo: T[1] - ((o.nv || 1) - 1) * (T[3] || 0), nv: o.nv || 1, dica: T[2], ...(part ? { time1: n1, time2: n2, sigla1: o.clubes ? VC.universo.clube(cl[0]).sigla : sigla(n1), sigla2: o.clubes ? VC.universo.clube(cl[1]).sigla : sigla(n2) } : {}), ...(!cl && n2 === 'AZUL' ? { uni2: '#1746b5 #f4f1e6 #f4f1e6 #1746b5 listras #ffc928 #f4f1e6' } : {}), ...(cl ? veste(cl, o, S, times) : {}), ...(eq ? eq.conf : {}), ...at };
  const r = await new Promise(r => { espera = r; nat.joga(JSON.stringify({ modo: o.modo, time1: times[0], time2: times[1], dificuldade: { facil: .2, normal: .42, dificil: .68 }[g.dificuldade] ?? .42, conf: Object.entries(conf).map(([k, v]) => k + '=' + limpo(v)).join(';') })); });
  espera = null; VC.modo = antes; VC.som.pausa(false); ultT = 0; pt.dataset.t = ''; await VC.ui.espera(250); pt.classList.remove('on'); trava();
  const base = o.modo === 'partida' ? { nota: 6, gols: 0, assist: 0, defesas: 0, desarmes: 0, passes: [0, 0], placar: [0, 0], faltas: 0, dribles: 0 } : { nota: 0, gols: 0 }; const q = { ...base, ...(r || {}) }; if (o.modo === 'partida') q.nota = Math.round(q.nota * 10) / 10;
  if (o.modo === 'partida' && q.moral != null) S.moralTime = q.moral; if (o.modo === 'partida' && q.camera && q.camera !== g.camera) P.setGraf('camera', q.camera);  // trocou no botao da tela: vale para a proxima
  if (eq) { const e = VC.equipe.confere(eq, q); if (e.length) VC.anota(Error(e.slice(0, 3).join('; ')), 'equipe'); } delete q.quem; delete q.equipes;
  if (q.falhou && o.placar0) q.placar = [...o.placar0]; if (q.falhou) { VC.ui.toast('O campo não abriu. ' + (o.modo === 'partida' ? 'O jogo contou como empate.' : 'O treino contou como regular.')); if (o.modo !== 'partida') q.nota = 55; } return q;
};
B.onde = () => ({ modo: VC.modo, area, x: j.x, z: j.z, min: VC.S ? VC.S.min : 960 }); B.dorme = v => { if (VC.modo !== 'jogo') VC.som.pausa(v); };
B.resultado = r => { if (espera) espera(r); };

// ---------- Quem está onde ----------
const npcsJa = () => {
  npcs = VC.historia.onde().filter(n => !TA().escondida(n.id) && !TA().gente().some(g => g.id === n.id)); if (TA().ativa()) npcs = npcs.concat(TA().gente()); const k = npcs.map(n => [n.id, avatar(n.id), n.alt || altura(n.id), num(n.x), num(n.z), num(n.ang), n.area, n.modo || '', n.v || 0].join(';')).join('|'); if (k !== chaveE) { chaveE = k; nat.ordem('elenco|' + k); }
  const ta = TA().ativa(), mk = ta ? TA().alvos(area).filter(a => a.marca).map(a => `${num(a.x)};${num(a.z)};3`) : npcs.filter(n => n.area === area && VC.historia.novidade(n.id)).map(n => `${num(n.x)};${num(n.z)};1`), al = !ta && area === 'cidade' ? P.alvo() : null; if (al) mk.push(`${al.x};${al.z};2`); const m = mk.join('|'); if (m !== chaveM) { chaveM = m; nat.ordem('marcas|' + m); }
};

// ---------- Painel desenhado pelo aplicativo ----------
// Pontos do mapa pequeno: lugares, quem tem novidade, o destino e, dentro de um lugar, a porta dele
const PTS = Object.values(M.locais).map(l => `${num(l.x)};${num(l.z)}`).join(';');
const mapinha = () => { const sala = I.areas[area], q = sala ? M.locais[sala.loc] : null, a = TA().ativa() ? TA().destino() : P.alvo(), fora = v => M.locais[(I.areas[v.area] || {}).loc] || v; return { pts: PTS, nov: TA().ativa() ? '' : npcs.filter(n => VC.historia.novidade(n.id) && (n.area === 'cidade' || I.areas[n.area])).map(n => { const o = n.area === 'cidade' ? n : fora(n); return `${Math.round(o.x)};${Math.round(o.z)}`; }).join(';'), alvo: a ? `${num(a.x)};${num(a.z)}` : '', aqui: q ? `${num(q.x)};${num(q.z)}` : '' }; };
const hud = forca => {
  const s = VC.S; if (!s || VC.modo !== 'mundo' || VC.ui.cheia) { if (hudAnt !== '-') { hudAnt = '-'; nat.hud('{"on":0}'); } return; }
  const d = D.data(s.dia), p = VC.vida.proximo(); const ro = VC.roteiro.hud(); let ob = 'Dia livre', os = 'nenhum compromisso', tarde = 0; if (p) { const f = (p.dia - s.dia) * 1440 + p.h - s.min; ob = p.n; tarde = f < 0 ? 1 : 0; os = p.dia > s.dia ? 'amanhã às ' + VC.hora(p.h) : f > 0 ? `${VC.hora(p.h)}, faltam ${f >= 60 ? Math.floor(f / 60) + 'h' + String(Math.floor(f % 60)).padStart(2, '0') : Math.ceil(f) + ' min'}` : f > -(p.tol || 60) ? 'agora' : 'você está atrasado'; }
  const h = JSON.stringify({ on: 1, h: VC.hora(s.min), d: `${d.sem}, ${d.d} ${d.m}`, din: VC.reais(s.din), cap: ro.cap || '', ob: ro.ob, os: ro.os, tarde: ro.tarde, n: [s.energia, s.fome, 100 - s.fadiga, s.moral].map(Math.round), les: s.lesao ? s.lesao.n : '', acao: (ocup && !TA().livre()) || VC.ui.bloqueado() ? '' : P.pertoTxt, tp: -1, ta: TA().ativa() ? 1 : 0, ...(TA().ativa() ? { ...TA().painel(), tarde: 0, cap: '' } : {}), dentro: area === 'cidade' ? 0 : 1, novo: $('#bcel').classList.contains('novo') ? 1 : 0, fps: VC.graf.fps ? 1 : 0, inv: VC.graf.inverteY ? 1 : 0, semmapa: VC.fora.ativo() ? 1 : 0, rota: chega ? M.locais[chega.id].n : '', ...mapinha() }); if (h !== hudAnt || forca) { hudAnt = h; nat.hud(h); }
};
// A página só aparece quando há o que mostrar; o resto do tempo a cidade fica livre
let telaAnt = '', some = 0, presoAnt = -1; const trava = B.trava = () => {
  const blq = VC.ui.bloqueado() || VC.modo === 'titulo' || VC.modo === 'criador' || VC.modo === 'jogo', preto = $('#preto').classList.contains('on'), ve = blq || preto || $('#ui').children.length || $('#avisos').children.length || $('#chips').children.length; if (ve) some = 0; else if (!some) { some = 1; setTimeout(trava, 480); return; } else if (some === 1) some = 2;
  const k = (ve ? 1 : 0) + '' + (blq || preto ? 1 : 0); if (k !== telaAnt) { telaAnt = k; nat.tela(!!ve, !!(blq || preto)); } const pr = blq || preto || (ocup && !TA().livre()) ? 1 : 0; if (pr !== presoAnt) { presoAnt = pr; ordem('preso', pr); }
};
B.observa = () => { const o = new MutationObserver(() => { trava(); }); for (const q of ['#ui', '#avisos', '#chips']) o.observe($(q), { childList: true }); o.observe(document.body, { attributes: true, attributeFilter: ['class'] }); o.observe($('#preto'), { attributes: true, attributeFilter: ['class'] }); };

// ---------- Batida do jogo: o aplicativo chama umas dez vezes por segundo com o estado do atleta ----------
const RITMO = { lento: .3, normal: .5, rapido: 1.1 }; // minutos do jogo por segundo real
B.passo = est => {
  const agora = performance.now(), dt = ultT ? Math.min(.5, (agora - ultT) / 1000) : 0; ultT = agora; const S = VC.S; if (VC.modo !== 'mundo' || !S) return hud();
  const q = est.split('|'); if (q.length > 10) B.malabar = +q[9] < 0 ? null : { n: +q[9], ok: +q[10] }; if (q.length > 7 && !pose && agora - andou > 350 && q[5] === area) { j.x = +q[0]; j.z = +q[1]; j.ang = +q[2]; j.v = +q[3]; naBike = q[4] === '1'; j.olha = +q[6]; }
  const solto = TA().livre() && !VC.ui.bloqueado(); if (solto) { TA().corre(j.v); TA().passo(dt); } const livre = !ocup && !TA().ativa() && !VC.ui.bloqueado(), sala = I.areas[area], mov = j.v > .3;
  if (focado && (livre || solto)) P.foca(null); // quem já pode andar não fica preso na câmera da conversa, venha ela de onde vier
  if (livre && !pose && area === q[5] && I.areas[area] && (Math.abs(j.x - I.areas[area].x) > I.areas[area].w / 2 + 1 || Math.abs(j.z - I.areas[area].z) > I.areas[area].d / 2 + 1)) { const e = I.areas[area].entra; P.poe(area, e.x, e.z, Math.PI); } // fora das paredes: volta para a porta
  if (chega && livre) { if (q[7] === '2') { const a = alvos().find(o => o.tipo === chega.tipo && o.id === chega.id); chega = null; if (a && VC.dist(j.x, j.z, a.x, a.z) < 4) { hud(); return age(a); } } else if (q[7] === '0' && agora - andou > 1500 && !mov) chega = null; }
  if (livre) {
    VC.vida.passa(dt * RITMO[VC.graf.ritmo] * (sala ? .6 : 1)); if (j.v > 4 && !naBike) S.energia = Math.max(0, S.energia - dt * .06);
    const l = (S.energia < 15 ? .7 : 1) * (S.lesao ? S.lesao.grav > 1 ? .65 : .82 : 1); if (l !== lentoAnt) { lentoAnt = l; ordem('lento', l); }
    if (sala && S.min > sala.abre[1] + 12) { ocup = true; (async () => { await VC.ui.fala(null, 'As luzes começam a apagar. Hora de fechar.'); await P.sai(); ocup = false; trava(); })(); }
    else if (S.min > 130 && S.min < 300) { ocup = true; (async () => { await VC.ui.fala(null, 'Duas da manhã. O corpo decide por você: a vista escurece e o caminho até a cama é uma névoa.'); await VC.ui.escurece(async () => { VC.vida.dorme(530); VC.vida.muda({ moral: -5, rel: { mae: -4 } }); }); await VC.locais.acorda(); ocup = false; trava(); })(); }
    else { tAcaso -= mov ? dt : 0; if (tAcaso <= 0 && !sala && !S.hoje.acaso && S.fase !== 'fim' && S.min > 560 && S.min < 1180 && !VC.vida.ativo('peneira') && !naBike) { tAcaso = 30; if (VC.rnd() < .45) { ocup = true; chega = null; ordem('para'); VC.historia.acaso().catch(e => VC.anota(e, 'acaso')).finally(() => { P.posa(null); P.foca(null); ocup = false; trava(); }); } } }
  }
  if (Math.abs(S.min - horaAnt) >= 2 || S.min < horaAnt) { horaAnt = S.min; ordem('hora', Math.round(S.min)); const ch = chuvaDe(VC.graf, S); if (ch !== chuvaAnt) { chuvaAnt = ch; ordem('chuva', ch); } }
  if (mov && !naBike) { passoS += j.v * dt; if (passoS > (j.v > 4 ? 1.5 : .82)) { passoS = 0; !sala && VC.dist(j.x, j.z, -70, 0) < 19 ? VC.som.passo(.5) : VC.som.pisa(sala ? .5 : .8); } }
  tNpc -= dt; if (tNpc <= 0) { tNpc = .8; npcsJa(); } perto = livre ? achaPerto() : solto ? achaPerto(TA().alvos(area)) : null; if (solto && perto && perto.passa) { const a = perto; perto = null; TA().age(a); } P.pertoTxt = perto ? perto.t : ''; tSave += dt; if (tSave > 20 && livre) { tSave = 0; guarda(); } hud();
};
B.bike = () => { if (area !== 'cidade' || (ocup && !TA().livre()) || VC.ui.bloqueado() || !VC.S) return; if (VC.S.lesao && VC.S.lesao.grav > 1) return VC.ui.toast('Com essa lesão, melhor não pedalar.'); ordem('bike', 2); if (!naBike) VC.ambiente.sineta(); };
B.celular = a => { if (TA().livre()) { TA().parar(); return; } if (VC.modo === 'mundo' && !ocup) { VC.som.iniciar(); VC.ui.celular(a); } }; B.mapa = () => { if (TA().livre()) { const d = area === 'cidade' && TA().destino(); if (d) ordem('vai', d.x, d.z); else VC.ui.toast('O destino está marcado aí dentro.'); return; } if (VC.modo === 'mundo' && !ocup) { VC.som.iniciar(); VC.ui.mapa(); } };
B.voltar = () => { if (VC.ui.fechaCelular()) return; const l = [...document.querySelectorAll('.painel,.dialogo')], n = l[l.length - 1]; if (n) { const x = n.querySelector('.x'); if (x) x.click(); else { const o = [...n.querySelectorAll('.opcoes button')], u = o[o.length - 1]; if (u && u.textContent.replace(/^\d+/, '').trim() === 'Sair') u.click(); } return; } if (VC.modo === 'criador') { const v = $('#cv'); if (v) v.click(); return; } if (VC.modo === 'titulo') return nat.sair(); B.celular('ajustes'); };

// ---------- Controle físico nos menus: o aplicativo repassa os botões ----------
let padT = 0; B.pad = (nome, bits, x, y, rx, ry) => { const b = []; for (let i = 0; i < 17; i++) b.push({ pressed: !!(bits >> i & 1), value: bits >> i & 1 }); VC.controle.nat = { id: nome, connected: true, mapping: 'standard', timestamp: performance.now(), buttons: b, axes: [x, y, rx, ry] }; lePad(); };
const lePad = () => { const t = performance.now(), dt = Math.min(.1, (t - padT) / 1000 || .016); padT = t; if (VC.controle.nat) VC.controle.le(dt); VC.input.apertou = {}; VC.input.soltou = {}; }; setInterval(() => { if (VC.controle.nat && (VC.ui.bloqueado() || VC.modo === 'titulo' || VC.modo === 'criador')) lePad(); }, 60);
B.abre = () => { B.observa(); P.titulo(); }; const ini = async () => { try { await Promise.race([Promise.all([document.fonts.load('40px "Bowlby One"'), document.fonts.load('700 20px "Barlow Condensed"')]), new Promise(r => setTimeout(r, 1500))]); } catch (e) {} VC.tela.encaixa(); B.abre(); addEventListener('pointerdown', () => VC.som.iniciar()); }; ini();
})();
