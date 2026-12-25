import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import models from '../../assets/models.glb'; import human from '../../assets/human.glb'; import troll from '../../assets/troll.glb'; import wolf from '../../assets/wolf.glb'; import fox from '../../assets/fox.glb'; import hare from '../../assets/hare.glb'; import reindeer from '../../assets/reindeer.glb'; import moose from '../../assets/moose.glb'; import bear from '../../assets/bear.glb';
import polarbear from '../../assets/polarbear.glb'; import arcticfox from '../../assets/arcticfox.glb'; import roedeer from '../../assets/roedeer.glb'; import stoat from '../../assets/stoat.glb'; import otter from '../../assets/otter.glb'; import lynx from '../../assets/lynx.glb'; import wolverine from '../../assets/wolverine.glb'; import muskox from '../../assets/muskox.glb'; import dog from '../../assets/dog.glb'; import seal from '../../assets/seal.glb'; import walrus from '../../assets/walrus.glb'; import ptarmigan from '../../assets/ptarmigan.glb'; import raven from '../../assets/raven.glb';
import matUrl from '../../assets/materials.webp'; import folUrl from '../../assets/foliage.webp'; import { loadTiles, LAYER } from './materials.ts';
import iconUrl from '../../assets/icons.webp'; import iconMap from '../../assets/icons.json';
import { MOBS } from '../shared/data.ts';
export const GEO = new Map<string, THREE.BufferGeometry>();
export interface Rigged { scene: THREE.Group; clips: Map<string, THREE.AnimationClip> }
export const RIG = new Map<string, Rigged>();
export const icon = (n: string, size = 48) => { const m = iconMap as any, i = m.idx[n] ?? 0, k = size / m.px; return `<i class="ic" style="width:${size}px;height:${size}px;background-size:${m.cols * size}px ${m.rows * size}px;background-position:-${i % m.cols * m.px * k}px -${Math.floor(i / m.cols) * m.px * k}px"></i>`; };
export { iconUrl };
const RAWRIG = new Map<string, Uint8Array>([['human', human], ['wolf', wolf], ['fox', fox], ['hare', hare], ['reindeer', reindeer], ['moose', moose], ['bear', bear], ['troll', troll], ['polarbear', polarbear], ['arcticfox', arcticfox], ['roedeer', roedeer], ['stoat', stoat], ['otter', otter], ['lynx', lynx], ['wolverine', wolverine], ['muskox', muskox], ['dog', dog], ['seal', seal], ['walrus', walrus], ['ptarmigan', ptarmigan], ['raven', raven]]), busy = new Map<string, Promise<void>>();
/** animals are unpacked the first time one comes near, not all at start */
export function needRig(k: string): Promise<void> { let p = busy.get(k); if (!p) busy.set(k, p = (async () => { const b = RAWRIG.get(k)!, L = new GLTFLoader(); L.setMeshoptDecoder(MeshoptDecoder); const c = await L.parseAsync(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, ''); furShells(c.scene as any, FURL[k]); for (const a of c.animations) a.tracks = a.tracks.filter(t => !t.name.endsWith('.scale')); RIG.set(k, { scene: c.scene as any, clips: new Map(c.animations.map(a => [a.name, a])) }); RAWRIG.delete(k); })()); return p; }
export async function loadAssets(progress: (k: number, what: string) => void) {
  const L = new GLTFLoader(); L.setMeshoptDecoder(MeshoptDecoder); const parse = (b: Uint8Array) => L.parseAsync(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, '');
  progress(.02, 'Mixing paint'); await loadTiles(matUrl, folUrl); progress(.08, 'Carving models'); const g = await parse(models); g.scene.updateMatrixWorld(true);
  g.scene.traverse(o => { const m = o as THREE.Mesh; if (!m.isMesh) return; const src = m.geometry, q = new THREE.BufferGeometry(), p = src.getAttribute('position'), n = p.count, a = new Float32Array(n * 3), v = new THREE.Vector3(); for (let i = 0; i < n; i++) { v.fromBufferAttribute(p as any, i).applyMatrix4(m.matrixWorld); a[i * 3] = v.x; a[i * 3 + 1] = v.y; a[i * 3 + 2] = v.z; } q.setAttribute('position', new THREE.BufferAttribute(a, 3)); for (const k of ['color', 'uv', 'uv1', 'normal']) { const t = src.getAttribute(k); if (t) q.setAttribute(k, t); } if (src.index) q.setIndex(src.index); q.computeBoundingSphere(); q.computeBoundingBox(); let nm = o.name; if (!nm || nm.startsWith('mesh')) nm = o.parent!.name; GEO.set(nm, q); });
progress(.4, 'Waking the survivors'); await needRig('human');
}

const FURL: Record<string, number> = { human: 20, wolf: 42, fox: 34, hare: 22, reindeer: 30, moose: 44, bear: 62, troll: 0, polarbear: 58, arcticfox: 34, roedeer: 24, stoat: 9, otter: 18, lynx: 36, wolverine: 46, muskox: 80, dog: 36, seal: 0, walrus: 0, ptarmigan: 0, raven: 0 };
/** find the furry triangles of each skinned mesh; the layers are instances of that one patch of skin */
function furShells(root: THREE.Object3D, len: number, N = 9) {
  if (!len) return; const list: THREE.SkinnedMesh[] = []; root.traverse(o => { if ((o as THREE.SkinnedMesh).isSkinnedMesh) list.push(o as THREE.SkinnedMesh); }); const sh = new THREE.InstancedBufferAttribute(new Float32Array([0, 5, 1, 6, 2, 7, 3, 8, 4].map(s => len + (s + .5) / N * .98)), 1);
  for (const m of list) {
    const g = m.geometry, ix = g.index!, l = g.getAttribute('uv1'), pick: number[] = []; for (let i = 0; i < ix.count; i += 3) if (Math.floor(l.getX(ix.getX(i)) * 32) === LAYER.fur) pick.push(ix.getX(i), ix.getX(i + 1), ix.getX(i + 2)); if (pick.length < 60) continue;
    const out = new THREE.InstancedBufferGeometry(); for (const k of ['position', 'normal', 'color', 'uv', 'uv1', 'skinIndex', 'skinWeight']) { const a = g.getAttribute(k); if (a) out.setAttribute(k, a); } out.setAttribute('sh', sh); out.setIndex(pick); out.instanceCount = N; out.boundingSphere = new THREE.Sphere(new THREE.Vector3(), 9);
    const f = new THREE.SkinnedMesh(out, m.material); f.name = (m.name || m.parent!.name) + '#fur'; f.bind(m.skeleton, m.bindMatrix); f.position.copy(m.position); f.quaternion.copy(m.quaternion); f.scale.copy(m.scale); m.parent!.add(f);
  }
}
