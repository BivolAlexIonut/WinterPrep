// Mørketid desktop shell: serves the game from inside the app and can host co-op camps.
const { app, BrowserWindow, ipcMain, protocol, utilityProcess, shell, Menu } = require('electron');
const { fork } = require('node:child_process'), path = require('node:path'), fs = require('node:fs'), os = require('node:os'), net = require('node:net');
const GAME = path.join(__dirname, 'game'), MIME = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.json': 'application/json' };
app.commandLine.appendSwitch('force_high_performance_gpu'); app.commandLine.appendSwitch('ignore-gpu-blocklist'); app.commandLine.appendSwitch('disable-background-timer-throttling'); app.commandLine.appendSwitch('disable-component-update');
// not marked "secure" on purpose: joining a friend uses a plain ws:// address on the local network
protocol.registerSchemesAsPrivileged([{ scheme: 'morketid', privileges: { standard: true, supportFetchAPI: true, stream: true } }]);
if (!app.requestSingleInstanceLock() && !process.env.MT_MULTI) app.quit();
let win, camp = null;
/** the camp runs as plain Node inside our own executable; MT_UTILITY=1 selects Electron's utility process instead, for comparison */
const launch = args => { const f = path.join(GAME.replace('app.asar', 'app.asar.unpacked'), 'server.mjs'); if (process.env.MT_UTILITY) { const p = utilityProcess.fork(f, args, { stdio: 'pipe', serviceName: 'Morketid camp' }); p.tell = m => p.postMessage(m); return p; } const p = fork(f, args, { execPath: process.execPath, env: { ...process.env, ELECTRON_RUN_AS_NODE: '1' }, stdio: ['ignore', 'pipe', 'pipe', 'ipc'], windowsHide: true, cwd: app.getPath('userData') }); p.tell = m => p.connected && p.send(m); return p; };
const saveFile = () => path.join(app.getPath('userData'), 'camp', 'world.json');
const freePort = async from => { for (let p = from; p < from + 20; p++) { const ok = await new Promise(r => { const s = net.createServer().once('error', () => r(false)).once('listening', () => s.close(() => r(true))).listen(p); }); if (ok) return p; } throw new Error('No free port between ' + from + ' and ' + (from + 19)); };
const addresses = port => Object.entries(os.networkInterfaces()).flatMap(([n, l]) => (l || []).filter(a => a.family === 'IPv4' && !a.internal).map(a => ({ n, a: a.address }))).sort((x, y) => /^(192\.168|10\.)/.test(y.a) - /^(192\.168|10\.)/.test(x.a) || /virtual|vethernet|docker|wsl/i.test(x.n) - /virtual|vethernet|docker|wsl/i.test(y.n)).map(x => x.a + (port === 8080 ? '' : ':' + port));
const stop = () => new Promise(r => { if (!camp) return r(); const c = camp; camp = null; const t = setTimeout(() => { c.proc.kill(); r(); }, 2500); c.proc.once('exit', () => { clearTimeout(t); r(); }); c.proc.tell('stop'); });
ipcMain.handle('camp:info', () => ({ saved: fs.existsSync(saveFile()), running: !!camp }));
ipcMain.handle('camp:host', async (_e, o = {}) => {
  await stop(); const port = await freePort(8080), args = ['--port', String(port), '--save', saveFile(), '--diff', ['cosy', 'normal', 'fimbul'].includes(o.diff) ? o.diff : 'normal']; if (o.fresh) args.push('--new');
  const began = Date.now(), proc = launch(args); let log = ''; for (const s of [proc.stdout, proc.stderr]) s.on('data', d => { log = (log + d).slice(-2000); }); 
  proc.once('exit', () => { if (camp?.proc === proc) camp = null; });
  // building the valley takes a while on slow or busy machines: wait for the camp itself to report in
  const why = await new Promise(r => { const t = setTimeout(() => r('It did not answer within 90 seconds.'), 90000), end = x => { clearTimeout(t); r(x); }; proc.on('message', m => { if (m === 'ready') end(''); }); proc.once('exit', code => end('It stopped with code ' + code + '.')); });
  if (why) { proc.kill(); throw new Error(['The camp could not start.', why, log.trim().split('\n').pop()].filter(Boolean).join(' ')); }
  camp = { proc, port }; return { ms: Date.now() - began, port, addresses: addresses(port) };
});
ipcMain.handle('camp:stop', stop); ipcMain.on('app:quit', () => app.quit()); ipcMain.handle('app:full', (_e, v) => { win.setFullScreen(v ?? !win.isFullScreen()); return win.isFullScreen(); });
app.whenReady().then(() => {
  Menu.setApplicationMenu(null);
  protocol.handle('morketid', async q => { const u = decodeURIComponent(new URL(q.url).pathname), f = path.join(GAME, u === '/' ? 'index.html' : path.normalize(u)); if (!f.startsWith(GAME + path.sep) || !MIME[path.extname(f)]) return new Response('', { status: 404 }); try { return new Response(await fs.promises.readFile(f), { headers: { 'content-type': MIME[path.extname(f)] } }); } catch { return new Response('', { status: 404 }); } });
  win = new BrowserWindow({ width: process.env.MT_MULTI ? 900 : 1440, height: process.env.MT_MULTI ? 560 : 860, minWidth: 900, minHeight: 560, backgroundColor: '#0c1626', title: 'Mørketid', icon: path.join(__dirname, 'icon.png'), show: false, webPreferences: { preload: path.join(__dirname, 'preload.cjs'), contextIsolation: true, sandbox: true, backgroundThrottling: false } });
  win.once('ready-to-show', () => { if (!process.env.MT_MULTI) win.maximize(); win.show(); }); win.webContents.setWindowOpenHandler(({ url }) => { if (/^https:\/\//.test(url)) shell.openExternal(url); return { action: 'deny' }; }); win.webContents.on('will-navigate', (e, u) => { if (!u.startsWith('morketid://')) e.preventDefault(); });
  win.webContents.on('before-input-event', (e, i) => { if (i.type !== 'keyDown') return; if (i.key === 'F11') { win.setFullScreen(!win.isFullScreen()); e.preventDefault(); } if (i.key === 'F12' && i.control && i.shift) win.webContents.openDevTools(); });
  win.loadURL('morketid://game/' + (process.env.MT_QUERY || ''));
});
let leaving = false; app.on('window-all-closed', () => app.quit()); app.on('before-quit', e => { if (camp && !leaving) { e.preventDefault(); leaving = true; stop().then(() => app.quit()); } });
