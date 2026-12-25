// Runs the Blender scripts (in parallel) and packs the result for the web.
// Needs Python 3.13 with `pip install bpy pillow numpy scipy scikit-image`; set PYTHON to that interpreter.
// `node tools/assets.mjs --pack-only` skips Blender and only repacks assets/raw.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import { NodeIO } from '@gltf-transform/core';
import { EXTMeshoptCompression, KHRMeshQuantization } from '@gltf-transform/extensions';
import { dedup, weld, quantize, reorder, resample, prune } from '@gltf-transform/functions';
import { MeshoptEncoder, MeshoptDecoder } from 'meshoptimizer';
const RAW = process.env.ASSET_OUT || 'assets/raw', OUT = 'assets';
if (!process.argv.includes('--pack-only')) {
  const py = process.env.PYTHON || 'python3';
  const run = j => new Promise((ok, no) => spawn(py, ['tools/blender/make.py', ...j], { stdio: ['ignore', 'ignore', 'inherit'], env: { ...process.env, ASSET_OUT: RAW } }).on('exit', c => c ? no(new Error(j + ' failed')) : ok()));
  await Promise.all([run(['textures']), run(['foliage'])]); // the rest previews with these
  const jobs = [['models'], ['icons'], ['human'], ['troll', 'wolf', 'fox', 'hare', 'reindeer', 'moose', 'bear'], ['polarbear', 'arcticfox', 'roedeer', 'stoat', 'otter', 'lynx'], ['wolverine', 'muskox', 'dog', 'seal', 'walrus', 'ptarmigan', 'raven']];
  await Promise.all(jobs.map(run));
}
await MeshoptEncoder.ready; await MeshoptDecoder.ready;
const io = new NodeIO().registerExtensions([EXTMeshoptCompression, KHRMeshQuantization]).registerDependencies({ 'meshopt.encoder': MeshoptEncoder, 'meshopt.decoder': MeshoptDecoder });
let total = 0;
for (const f of fs.readdirSync(RAW).filter(f => f.endsWith('.glb'))) {
  const doc = await io.read(`${RAW}/${f}`);
  await doc.transform(dedup(), weld(), resample({ tolerance: 1e-3 }), prune({ keepLeaves: true, keepAttributes: true }), reorder({ encoder: MeshoptEncoder }), quantize({ quantizePosition: 14, quantizeNormal: 8, quantizeColor: 8, quantizeTexcoord: 12, quantizationVolume: 'mesh' }));
  doc.createExtension(EXTMeshoptCompression).setRequired(true).setEncoderOptions({ method: EXTMeshoptCompression.EncoderMethod.FILTER });
  await io.write(`${OUT}/${f}`, doc); const n = fs.statSync(`${OUT}/${f}`).size; total += n; console.log(f.padEnd(16), (n / 1024).toFixed(0) + ' KB');
}
for (const f of ['icons.webp', 'icons.json', 'materials.webp', 'foliage.webp']) { fs.copyFileSync(`${RAW}/${f}`, `${OUT}/${f}`); total += fs.statSync(`${OUT}/${f}`).size; }
console.log('total', (total / 1024).toFixed(0), 'KB');
