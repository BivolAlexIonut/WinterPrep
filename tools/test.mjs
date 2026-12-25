// Bundles tests/*.test.ts and runs them in parallel with node:test.
import { build } from 'esbuild'; import { spawnSync } from 'node:child_process'; import fs from 'node:fs';
const only = process.argv[2]; const files = fs.readdirSync('tests').filter(f => f.endsWith('.test.ts') && (!only || f.includes(only)));
fs.rmSync('dist/tests', { recursive: true, force: true });
await build({ entryPoints: files.map(f => 'tests/' + f), bundle: true, platform: 'node', format: 'esm', outdir: 'dist/tests', outExtension: { '.js': '.mjs' }, external: ['ws'], loader: { '.glb': 'binary', '.webp': 'dataurl' }, logLevel: 'error' });
const r = spawnSync(process.execPath, ['--test', '--test-reporter=spec', ...files.map(f => 'dist/tests/' + f.replace('.ts', '.mjs'))], { stdio: 'inherit' }); process.exit(r.status ?? 1);
