/** Makes the models only the C++ version has: node native/tools/assets.mjs [--pack-only]  (needs PYTHON with bpy, numpy, scipy, scikit-image, pillow)
 *  Raw files go to native/assets/raw, packed ones to native/assets. pack.mjs prefers them over ../assets. */
import { spawn } from 'node:child_process'; import fs from 'node:fs'; import { NodeIO } from '@gltf-transform/core'; import { EXTMeshoptCompression, KHRMeshQuantization } from '@gltf-transform/extensions'; import { dedup, weld, quantize, reorder, resample, prune } from '@gltf-transform/functions'; import { MeshoptEncoder, MeshoptDecoder } from 'meshoptimizer';
const RAW = process.env.RAW || 'native/assets/raw', OUT = 'native/assets', py = process.env.PYTHON || 'python3'; fs.mkdirSync(RAW, { recursive: true });
if (!process.argv.includes('--pack-only')) {
  const run = (...a) => new Promise((ok, no) => spawn(py, a, { stdio: ['ignore', 'ignore', 'inherit'] }).on('exit', c => c ? no(new Error(a + ' failed')) : ok())), R = 'native/tools/rig/', q = (...l) => run(R + 'quads.py', RAW, ...l);
  await Promise.all([run(R + 'human.py', 'shape', RAW + '/cache').then(() => run(R + 'human.py', 'moves', RAW + '/cache', RAW + '/human.glb')), q('wolf', 'fox', 'hare', 'reindeer', 'moose'), q('bear', 'polarbear', 'arcticfox', 'roedeer', 'stoat'), q('otter', 'lynx', 'wolverine', 'muskox', 'dog')]); await run(R + 'things.py', RAW);
}
await MeshoptEncoder.ready; await MeshoptDecoder.ready; const io = new NodeIO().registerExtensions([EXTMeshoptCompression, KHRMeshQuantization]).registerDependencies({ 'meshopt.encoder': MeshoptEncoder, 'meshopt.decoder': MeshoptDecoder }); let total = 0; const gaits = {};
for (const f of fs.readdirSync(RAW)) {
  if (f.endsWith('.gait')) gaits[f.slice(0, -5)] = JSON.parse(fs.readFileSync(`${RAW}/${f}`)); if (['icons.webp', 'icons.json'].includes(f)) fs.copyFileSync(`${RAW}/${f}`, `${OUT}/${f}`); if (!f.endsWith('.glb')) continue;
  const doc = await io.read(`${RAW}/${f}`); await doc.transform(dedup(), weld(), resample({ tolerance: 5e-4 }), prune({ keepLeaves: true, keepAttributes: true }), reorder({ encoder: MeshoptEncoder }), quantize({ quantizePosition: 14, quantizeNormal: 8, quantizeColor: 8, quantizeTexcoord: 12, quantizationVolume: 'mesh' })); doc.createExtension(EXTMeshoptCompression).setRequired(true).setEncoderOptions({ method: EXTMeshoptCompression.EncoderMethod.FILTER }); await io.write(`${OUT}/${f}`, doc); const n = fs.statSync(`${OUT}/${f}`).size; total += n; console.log(f.padEnd(16), (n / 1024).toFixed(0) + ' KB');
}
fs.writeFileSync(`${OUT}/gaits.json`, JSON.stringify(gaits, null, 1)); console.log('total', (total / 1024).toFixed(0), 'KB');
