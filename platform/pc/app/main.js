// Vida de Craque no computador. Uma janela transparente mostra a carreira (a mesma pagina do celular) por cima da janela do motor.
// O motor roda a parte: um processo para a cidade, aberto o tempo todo, e outro para cada partida ou treino, como no Android. GPL v3.
const { app, BrowserWindow, ipcMain, protocol, screen, shell, net } = require('electron'), path = require('path'), fs = require('fs'), { spawn } = require('child_process'), { pathToFileURL } = require('url');
const WIN = process.platform === 'win32', JOGO = process.env.VDC_JOGO || path.join(path.dirname(process.execPath), 'jogo'), MOTOR = process.env.VDC_MOTOR || path.join(JOGO, WIN ? 'motor.exe' : 'motor'), TESTE = process.env.VDC_TESTE;
app.setName('Vida de Craque'); if (process.env.VDC_DADOS) app.setPath('userData', process.env.VDC_DADOS); app.commandLine.appendSwitch('autoplay-policy', 'no-user-gesture-required'); app.commandLine.appendSwitch('disable-features', 'CalculateNativeWinOcclusion');
if (!app.requestSingleInstanceLock()) app.quit();
protocol.registerSchemesAsPrivileged([{ scheme: 'jogo', privileges: { standard: true, secure: true, supportFetchAPI: true, stream: true } }]);
const DADOS = app.getPath('userData'), AJ = path.join(DADOS, 'ajustes.json'), ajustes = () => { try { return JSON.parse(fs.readFileSync(AJ, 'utf8')); } catch (e) { return {}; } }, registro = [];
const anota = t => { registro.push(new Date().toISOString().slice(11, 19) + ' ' + t); if (registro.length > 400) registro.shift(); try { fs.writeFileSync(path.join(DADOS, 'registro.txt'), registro.join('\n')); } catch (e) {} if (TESTE) console.log('PC ' + t); };
let tela, cidade, campo, saindo = false, area;
const alca = () => { try { const b = tela.getNativeWindowHandle(); return b.length >= 8 ? b.readBigUInt64LE(0).toString() : String(b.readUInt32LE(0)); } catch (e) { return '0'; } };
const manda = (m, l) => { if (m && !m.morreu && m.p.stdin.writable) m.p.stdin.write(l + '\n'); }, conta = (c, ...a) => { if (tela && !tela.isDestroyed()) tela.webContents.send(c, ...a); };
// a janela do motor que esta valendo fica colada atras da nossa
const arruma = () => { if (!tela || tela.isDestroyed()) return; const m = campo && campo.pronto ? campo : cidade; if (!m || !m.pronto || tela.isMinimized()) return; manda(m, `janela ${alca()} ${area.x} ${area.y} ${area.width} ${area.height} ${tela.isFocused() ? 1 : 0}`); if (!WIN) tela.moveTop(); };
const nivel = () => { const a = ajustes(); return Math.max(0, Math.min(2, a.auto === false ? a.qualidade ?? 1 : a.medida ?? 1)); };
const abre = (nome, env, ao) => {
  const n = nivel(), linhas = [540, 720, 0][n], m = { nome, pronto: false, morreu: false }, a = ajustes();
  m.p = spawn(MOTOR, [], { cwd: JOGO, windowsHide: false, env: { ...process.env, VDC_PONTE: '1', VDC_JANELA: `${area.x},${area.y},${area.width},${area.height}`, VDC_LEVE: n < 2 ? '1' : '0', VDC_H: String(linhas && linhas < area.height ? linhas : 0), VDC_CIDADE_VISUAL: a.cidadeAntiga ? 'antiga' : 'nova', SKIP_MAIN_MENU: '1', AUDIO_VOLUME: '0.8', TRAINING_MODE: '0', VDC_CIDADE: '0', ...env } });
  let resto = ''; const ultimas = []; m.p.stderr.setEncoding('utf8'); m.p.stderr.on('data', d => { resto += d; const l = resto.split('\n'); resto = l.pop(); for (const x of l) { const i = x.indexOf('@@{'); if (i < 0) { if (x.trim()) ultimas.push(x); continue; } let q; try { q = JSON.parse(x.slice(i + 2)); } catch (e) { continue; } if (q.t === 'pronto') { m.pronto = true; anota(nome + ' pronto'); } ao(q, m); } });
  m.p.stdout.setEncoding('utf8'); m.p.stdout.on('data', d => { for (const x of d.split('\n')) if (/ERROR|FATAL|Warning|CreateContext/.test(x)) ultimas.push(x.slice(0, 200)); if (ultimas.length > 40) ultimas.splice(0, ultimas.length - 40); });
  m.p.stdin.on('error', () => {}); m.p.on('error', e => { m.morreu = true; anota(nome + ' não abriu: ' + e.message); ao({ t: 'caiu', codigo: e.message }, m); }); m.p.on('exit', c => { if (m.morreu) return; m.morreu = true; anota(`${nome} fechou (${c})` + (c && !saindo ? '\n' + ultimas.join('\n') : '')); ao({ t: 'caiu', codigo: c }, m); });
  anota(`abrindo ${nome}, qualidade ${['leve', 'média', 'alta'][n]}, ${area.width}x${area.height}`); return m;
};
const abreCidade = () => { cidade = abre('cidade', { VDC_CIDADE: '1' }, (q, m) => { if (m !== cidade) return; if (q.t === 'pronto') { arruma(); tela.loadURL('jogo://local/index.html'); } else if (q.t === 'caiu') { if (!saindo) erro(q.codigo); } else conta('motor', q); }); };
const erro = c => tela.loadURL('jogo://local/pc/erro.html?c=' + encodeURIComponent(c) + '&r=' + encodeURIComponent(path.join(DADOS, 'registro.txt')));
const voltaDoCampo = (r, medida) => { const m = campo; if (!m) return; campo = null; manda(cidade, 'dorme 0'); arruma(); setTimeout(() => manda(m, 'sair'), 150); setTimeout(() => { if (!m.morreu) m.p.kill(); }, 4000); conta('resultado', r, medida); };
ipcMain.on('motor', (e, l) => manda(campo || cidade, l)); ipcMain.on('cidade', (e, l) => manda(cidade, l));
ipcMain.on('joga', (e, o, robo) => {
  if (campo) return; const c = ';' + o.conf + ';', treino = o.modo !== 'partida', v = (k, a, b) => c.includes(`;${k}=${a};`) ? a : b;
  campo = abre('campo', { VDC_CARREIRA: o.conf, TEAM1_ID: String(o.time1), TEAM2_ID: String(o.time2), MATCH_DIFFICULTY: String(o.dificuldade), TRAINING_MODE: treino ? '1' : '0', TRAINING_TYPE: '1', VDC_CORPO: v('corpo', 'classico', 'novo'), VDC_MOVIMENTO: v('movimento', 'classico', 'novo'), VDC_GRAMADO: v('gramado', 'classico', 'novo'), VDC_LUZ: v('luz', 'classica', 'nova'), ...(process.env.VDC_TESTE_CAMPO ? JSON.parse(process.env.VDC_TESTE_CAMPO) : {}) }, (q, m) => {
    if (m !== campo) return; if (q.t === 'pronto') { arruma(); setTimeout(() => { manda(cidade, 'esconde'); manda(cidade, 'dorme 1'); }, 400); conta('motor', q); } else if (q.t === 'resultado') voltaDoCampo(q.r, q.medida); else if (q.t === 'caiu') voltaDoCampo(null, ''); else conta('motor', q); });
});
ipcMain.on('fim', () => { manda(campo, 'resultado'); const m = campo; setTimeout(() => { if (campo && campo === m) voltaDoCampo(null, ''); }, 3000); });
ipcMain.on('sair', () => app.quit()); ipcMain.on('minimiza', () => tela.minimize()); ipcMain.on('reabre', () => { app.relaunch(); app.quit(); }); ipcMain.on('anota', (e, t) => anota('página: ' + t)); ipcMain.on('registro', () => shell.showItemInFolder(path.join(DADOS, 'registro.txt')));
app.on('second-instance', () => { if (tela) { if (tela.isMinimized()) tela.restore(); tela.focus(); } });
app.on('before-quit', () => { saindo = true; for (const m of [campo, cidade]) if (m) { manda(m, 'sair'); setTimeout(() => m.p.kill(), 1500).unref(); } });
app.on('window-all-closed', () => app.quit());
app.whenReady().then(() => {
  protocol.handle('jogo', r => { const u = decodeURIComponent(new URL(r.url).pathname), f = u.startsWith('/pc/') ? path.join(__dirname, u.slice(4)) : path.join(JOGO, 'carreira', u); return f.startsWith(__dirname) || f.startsWith(path.join(JOGO, 'carreira')) ? net.fetch(pathToFileURL(f).toString()) : new Response('', { status: 404 }); });
  const d = screen.getPrimaryDisplay(), b = d.bounds; tela = new BrowserWindow({ ...b, x: b.x, y: b.y, frame: false, transparent: true, hasShadow: false, resizable: false, movable: false, maximizable: false, fullscreenable: false, backgroundColor: '#00000000', title: 'Vida de Craque', icon: path.join(__dirname, 'icone.png'), show: false, webPreferences: { preload: path.join(__dirname, 'preload.js'), contextIsolation: false, sandbox: false, nodeIntegration: false, backgroundThrottling: false } });
  tela.setBounds(b); area = WIN ? screen.dipToScreenRect(tela, b) : { x: b.x, y: b.y, width: b.width, height: b.height }; tela.setMenu(null);
  tela.webContents.on('will-navigate', (e, u) => { if (!u.startsWith('jogo://local/')) e.preventDefault(); }); tela.webContents.setWindowOpenHandler(() => ({ action: 'deny' })); tela.webContents.on('render-process-gone', (e, x) => { anota('a página caiu: ' + x.reason); if (!saindo) tela.loadURL('jogo://local/index.html'); }); tela.webContents.on('console-message', (e, n, t) => { if (n > 1 || TESTE) anota('console: ' + t.slice(0, 300)); });
  tela.on('focus', () => { if (WIN) tela.setAlwaysOnTop(true, 'screen-saver'); arruma(); conta('foco', true); }); tela.on('blur', () => { if (WIN) tela.setAlwaysOnTop(false); arruma(); conta('foco', false); }); tela.on('minimize', () => { manda(campo && campo.pronto ? campo : cidade, 'esconde'); }); tela.on('restore', arruma); tela.on('show', arruma);
  tela.loadURL('jogo://local/pc/carregando.html'); tela.once('ready-to-show', () => { tela.show(); tela.focus(); }); abreCidade();
  if (TESTE) { setTimeout(() => app.quit(), +process.env.VDC_TESTE_SEG * 1000 || 120000); tela.webContents.on('did-finish-load', () => { if (tela.webContents.getURL().endsWith('/index.html')) setTimeout(() => tela.webContents.executeJavaScript(fs.readFileSync(TESTE, 'utf8')).catch(e => anota('teste: ' + e)), 2500); }); }
});
