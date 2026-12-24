// Builds dist/: index.html + game.js (assets inlined) and the Node co-op server.
import { build } from 'esbuild'; import fs from 'node:fs';
const dev = process.argv.includes('--dev'); fs.mkdirSync('dist', { recursive: true });
const loader = { '.glb': 'binary', '.webp': 'dataurl', '.woff2': 'dataurl' };
await Promise.all([
  build({ entryPoints: ['src/client/main.ts'], bundle: true, format: 'esm', target: 'es2022', outfile: 'dist/game.js', minify: !dev, sourcemap: dev ? 'inline' : false, loader, logLevel: 'warning', legalComments: 'none' }),
  build({ entryPoints: ['src/server/index.ts'], bundle: true, platform: 'node', format: 'esm', target: 'node20', outfile: 'dist/server.mjs', logLevel: 'warning', banner: { js: "import{createRequire as __cr}from'node:module';const require=__cr(import.meta.url);" } }),
]);
const css = fs.readFileSync('src/client/style.css', 'utf8'); fs.writeFileSync('dist/index.html', fs.readFileSync('src/client/index.html', 'utf8').replace('/*CSS*/', () => css).replace('<!--JS-->', '<script type="module" src="./game.js"></script>'));
console.log('dist/game.js', (fs.statSync('dist/game.js').size / 1048576).toFixed(2), 'MB');
