// Controle (Xbox, PlayStation e compatíveis): joga, navega nos menus e vibra. Lido uma vez por quadro.
(() => {
const VC = window.VC, I = VC.input, C = VC.controle = { ativo: false, ligado: false, nome: '', ps: false }, $ = VC.$;
const ant = []; let foco = null, camada = null, rep = 0, dirAnt = '', aviso = false;
C.simb = k => (C.ps ? { a: '✕', b: '○', x: '□', y: '△', rt: 'R2', lb: 'L1', lt: 'L2', rb: 'R1', st: 'Options', bk: 'Create' } : { a: 'A', b: 'B', x: 'X', y: 'Y', rt: 'RT', lb: 'LB', lt: 'LT', rb: 'RB', st: 'Menu', bk: 'View' })[k];
// Botão do controle para ação do jogo, na cidade e em campo
const MUNDO = { 0: 'agir', 2: 'bike', 3: 'celular', 9: 'celular', 8: 'mapa', 5: 'correr', 7: 'correr', 10: 'correr' }, CAMPO = { 0: 'passe', 1: 'lanca', 2: 'chute', 3: 'enfia', 4: 'troca', 6: 'finta', 5: 'correr', 7: 'correr', 10: 'correr' }, CAMPOF = { ...CAMPO, 1: 'chute', 2: 'lanca' };
const eixo = (x, y) => { const m = Math.hypot(x, y), z = .17; if (m < z) return [0, 0]; const f = Math.min(1, (m - z) / (.95 - z)); return [x / m * f, y / m * f]; };
const pega = () => { let l = C.nat ? [C.nat] : []; if (!l.length) try { l = navigator.getGamepads ? navigator.getGamepads() : []; } catch (e) { return null; } let m = null; for (const p of l) if (p && p.connected && (p.mapping === 'standard' || (p.buttons.length >= 10 && p.axes.length >= 2)) && (!m || p.timestamp > m.timestamp)) m = p; return m; };
const marcaUso = on => { if (C.ativo === on) return; C.ativo = on; document.body.classList.toggle('controle', on); if (!on) tira(); VC.ui && VC.ui.dispositivo && VC.ui.dispositivo(); };
addEventListener('keydown', () => marcaUso(false), true); addEventListener('pointerdown', () => marcaUso(false), true);
C.vibra = (f = .5, ms = 120) => { if (!C.ativo || VC.graf && VC.graf.vibra === false) return; const p = pega(), v = p && p.vibrationActuator; if (v && v.playEffect) try { const r = v.playEffect('dual-rumble', { duration: ms, strongMagnitude: f, weakMagnitude: Math.min(1, f * 1.2) }); r && r.catch && r.catch(() => {}); } catch (e) {} };

// ---------- Menus ----------
const topo = () => { const l = [...document.querySelectorAll('.painel, .dialogo, .celular, .pj')]; return l[l.length - 1] || $('#criador') || $('#titulo'); };
const itens = n => [...n.querySelectorAll('button, input, textarea')].filter(e => !e.disabled && !e.readOnly && !e.classList.contains('pino') && e.getClientRects().length && !(n.classList.contains('celular') && e.closest('nav')) && !(n.id === 'criador' && e.closest('nav')));
const tira = () => { if (foco) foco.classList.remove('foco'); foco = null; const l = document.querySelector('label.foco'); if (l) l.classList.remove('foco'); };
const poe = e => { tira(); if (!e) return; foco = e; e.classList.add('foco'); if (e.type === 'file') e.parentNode.classList.add('foco'); e.scrollIntoView({ block: 'nearest', inline: 'nearest' }); };
const caixa = e => VC.caixa(e.type === 'file' ? e.parentNode : e);
const move = (n, d) => {
  const l = itens(n); if (!l.length) return; if (!foco || !l.includes(foco)) return poe(n.querySelector('.ouro:not([disabled])') && !n.classList.contains('dialogo') && !n.classList.contains('treino') && n.id !== 'criador' ? n.querySelector('.ouro:not([disabled])') : l[0]);
  if (foco.type === 'range' && (d === 'esq' || d === 'dir')) { const p = Math.max(+foco.step || 1, (foco.max - foco.min) / 40), s = foco.step === '' || +foco.step >= 1; let v = +foco.value + (d === 'dir' ? p : -p); foco.value = s ? Math.round(v) : v; foco.dispatchEvent(new Event('input', { bubbles: true })); return; }
  const a = caixa(foco), ax = a.left + a.width / 2, ay = a.top + a.height / 2; let m = null, md = 1e9; for (const e of l) { if (e === foco) continue; const b = caixa(e), dx = b.left + b.width / 2 - ax, dy = b.top + b.height / 2 - ay, vert = d === 'cima' || d === 'baixo', f = d === 'cima' ? -dy : d === 'baixo' ? dy : d === 'esq' ? -dx : dx; if (f < 5) continue; const sobre = vert ? Math.max(0, Math.max(a.left, b.left) - Math.min(a.right, b.right)) : Math.max(0, Math.max(a.top, b.top) - Math.min(a.bottom, b.bottom)), q = f + sobre * (vert ? 2.4 : 14) + (vert ? Math.abs(dx) * .15 : Math.abs(dy) * .6); if (q < md) { md = q; m = e; } } if (m) { poe(m); VC.som.clique(); }
};
const volta = n => { const b = n.querySelector('.x') || (n.id === 'criador' ? $('#cv') : null); if (b) b.click(); else if (n.classList.contains('dialogo')) { const l = [...n.querySelectorAll('.opcoes button')], s = l[l.length - 1]; if (s && s.textContent.replace(/^\d+/, '').trim() === 'Sair') s.click(); } };
const abas = (n, s) => { const l = [...n.querySelectorAll('nav button')], i = l.findIndex(b => b.classList.contains('on')); if (i < 0) return; tira(); l[(i + s + l.length) % l.length].click(); };
const menu = (n, bt, d, dt) => {
  if (n !== camada || (foco && !foco.isConnected)) { camada = n; tira(); move(n, 'baixo'); }
  if (d) { rep -= dt; if (d !== dirAnt) { rep = .36; move(n, d); } else if (rep <= 0) { rep = .11; move(n, d); } } dirAnt = d;
  if (bt(0) && foco) { if (/^(text|textarea)$/.test(foco.type) && foco.tagName === 'INPUT') { foco.focus(); VC.ui.toast('Digite no teclado, ou use “Sortear nome”.'); } else foco.click(); if (foco && !foco.isConnected) tira(); }
  else if (bt(9) && n.id === 'criador') $('#cs').click(); else if (bt(1)) volta(n); else if (bt(4)) abas(n, -1); else if (bt(5)) abas(n, 1); else if (bt(3) && n.classList.contains('celular')) volta(n); else if (bt(8) && n.classList.contains('mapao')) volta(n);
};

// ---------- Leitura ----------
C.le = dt => {
  const p = pega(); if (!p) { if (C.ligado) { C.ligado = false; I.pad = null; I.rx = I.ry = 0; soltaTudo(); marcaUso(false); VC.ui.toast('Controle desconectado.'); } return; }
  const on = i => { const b = p.buttons[i]; return !!b && (b.pressed || b.value > .45); }, [x, y] = eixo(p.axes[0] || 0, p.axes[1] || 0), [rx, ry] = eixo(p.axes[2] || 0, p.axes[3] || 0);
  if (!C.ligado) { C.ligado = true; C.nome = p.id; C.ps = /054c|playstation|dualsense|dualshock|wireless controller/i.test(p.id) && !/xbox/i.test(p.id); for (let i = 0; i < 17; i++) ant[i] = on(i); if (!aviso) { aviso = true; VC.ui.toast('Controle conectado.'); } }
  let usou = Math.hypot(x, y) > .3 || Math.hypot(rx, ry) > .3; const ed = []; for (let i = 0; i < 17; i++) { const o = on(i); ed[i] = o !== !!ant[i] ? (o ? 1 : -1) : 0; ant[i] = o; if (ed[i] > 0) usou = true; } if (usou) { marcaUso(true); if (ed.some(e => e > 0)) VC.som.iniciar(); }
  const dir = on(12) || y < -.55 ? 'cima' : on(13) || y > .55 ? 'baixo' : on(14) || x < -.55 ? 'esq' : on(15) || x > .55 ? 'dir' : '';
  const n = VC.ui.bloqueado() || VC.modo === 'titulo' || VC.modo === 'criador' ? topo() : null;
  if (n || VC.ui.bloqueado()) { I.pad = null; I.rx = I.ry = 0; soltaTudo(); if (VC.modo === 'criador' && VC.principal.giraPrevia) VC.principal.giraPrevia(rx * dt * 3); if (n && C.ativo) menu(n, i => ed[i] > 0, dir, dt); return; }
  camada = null; tira(); const dp = [(on(15) ? 1 : 0) - (on(14) ? 1 : 0), (on(13) ? 1 : 0) - (on(12) ? 1 : 0)], cp = VC.modo === 'jogo'; if (cp && ed[9] > 0) return VC.ui.pausa(); let px = x, py = y; if (cp && (dp[0] || dp[1])) [px, py] = dp; I.pad = Math.hypot(px, py) > .01 ? { x: px, y: py, f: Math.min(1, Math.hypot(px, py)) } : null; I.rx = rx; I.ry = ry * (VC.graf && VC.graf.inverteY ? -1 : 1); I.zoomPad = cp ? 0 : dp[1];
  const M = cp ? (VC.graf.layout === 'fifa' ? CAMPOF : CAMPO) : MUNDO; if (cp && Math.hypot(rx, ry) > .7) { if (!C.anl) { C.anl = 1; I.botao('finta', true); seg.finta = 1; } } else if (C.anl) { C.anl = 0; I.botao('finta', false); delete seg.finta; } for (const k of new Set(Object.values(M))) { const l = Object.keys(M).filter(i => M[i] === k).map(Number); if (l.some(i => ed[i] > 0)) { I.botao(k, true); seg[k] = 1; } else if (seg[k] && !l.some(on) && !(k === 'finta' && C.anl)) { I.botao(k, false); delete seg[k]; } }
};
const seg = {}, soltaTudo = () => { for (const k in seg) { I.teclas[k] = false; delete seg[k]; } };
})();
