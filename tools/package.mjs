// Makes release/Morketid.zip: a single-file solo game plus a ready-to-run co-op server.
import { execFileSync } from 'node:child_process'; import fs from 'node:fs';
execFileSync(process.execPath, ['tools/build.mjs'], { stdio: 'inherit' });
const dir = 'release/Morketid', coop = dir + '/coop'; fs.rmSync('release', { recursive: true, force: true }); fs.mkdirSync(coop, { recursive: true });
// Browsers refuse to load module files from file://, so the solo game carries its script inline.
const js = fs.readFileSync('dist/game.js', 'utf8').replace(/<\/script/gi, '<\\/script'), html = fs.readFileSync('dist/index.html', 'utf8'), tag = '<script type="module" src="./game.js"></script>';
if (!html.includes(tag)) throw new Error('index.html no longer has the expected script tag');
fs.writeFileSync(dir + '/Morketid.html', html.replace(tag, () => `<script type="module">${js}</script>`));
for (const f of ['index.html', 'game.js', 'server.mjs']) fs.copyFileSync('dist/' + f, `${coop}/${f}`);
fs.writeFileSync(coop + '/start-coop.bat', '@echo off\r\ncd /d "%~dp0"\r\nwhere node >nul 2>nul || (echo Install Node.js 20 or newer from https://nodejs.org first. & pause & exit /b 1)\r\nnode server.mjs %*\r\npause\r\n');
fs.writeFileSync(coop + '/start-coop.sh', '#!/bin/sh\ncd "$(dirname "$0")" || exit 1\ncommand -v node >/dev/null || { echo "Install Node.js 20 or newer from https://nodejs.org first."; exit 1; }\nexec node server.mjs "$@"\n', { mode: 0o755 });
fs.writeFileSync(dir + '/README.txt', 'MORKETID\r\n\r\nSOLO\r\nDouble-click Morketid.html. It opens in your browser and needs no internet.\r\nThe game saves in that browser.\r\n\r\nCO-OP\r\n1. Install Node.js 20 or newer from https://nodejs.org (only on the computer that hosts).\r\n2. Windows: double-click coop/start-coop.bat. Mac or Linux: run coop/start-coop.sh.\r\n3. Open the address it prints. Friends on the same network open the "Friends" address.\r\n4. Everyone presses "Join the camp here".\r\nThe shared world is saved in coop/saves.\r\n');
execFileSync('zip', ['-qr', 'Morketid.zip', 'Morketid'], { cwd: 'release' }); console.log('release/Morketid.zip', (fs.statSync('release/Morketid.zip').size / 1048576).toFixed(2), 'MB');
