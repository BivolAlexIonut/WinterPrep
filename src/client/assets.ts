import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import models from '../../assets/models.glb'; import human from '../../assets/human.glb'; import troll from '../../assets/troll.glb'; import wolf from '../../assets/wolf.glb'; import fox from '../../assets/fox.glb'; import hare from '../../assets/hare.glb'; import reindeer from '../../assets/reindeer.glb'; import moose from '../../assets/moose.glb'; import bear from '../../assets/bear.glb';
import matUrl from '../../assets/materials.webp'; import folUrl from '../../assets/foliage.webp'; import { loadTiles, LAYER } from './materials.ts';
import iconUrl from '../../assets/icons.webp'; import iconMap from '../../assets/icons.json';
export const GEO = new Map<string, THREE.BufferGeometry>();
export interface Rigged { scene: THREE.Group; clips: Map<string, THREE.AnimationClip> }
export const RIG = new Map<string, Rigged>();
export const icon = (n: string, size = 48) => { const m = iconMap as any, i = m.idx[n] ?? 0, k = size / m.px; return `<i class="ic" style="width:${size}px;height:${size}px;background-size:${m.cols * size}px ${m.rows * size}px;background-position:-${i % m.cols * m.px * k}px -${Math.floor(i / m.cols) * m.px * k}px"></i>`; };
export { iconUrl };
export async function loadAssets(progress: (k: number, what: string) => void) {
  const L = new GLTFLoader(); L.setMeshoptDecoder(MeshoptDecoder); const parse = (b: Uint8Array) => L.parseAsync(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, '');
  progress(.02, 'Mixing paint'); await loadTiles(matUrl, folUrl); progress(.08, 'Carving models'); const g = await parse(models); g.scene.updateMatrixWorld(true);
  g.scene.traverse(o => { const m = o as THREE.Mesh; if (!m.isMesh) return; const src = m.geometry, q = new THREE.BufferGeometry(), p = src.getAttribute('position'), n = p.count, a = new Float32Array(n * 3), v = new THREE.Vector3(); for (let i = 0; i < n; i++) { v.fromBufferAttribute(p as any, i).applyMatrix4(m.matrixWorld); a[i * 3] = v.x; a[i * 3 + 1] = v.y; a[i * 3 + 2] = v.z; } q.setAttribute('position', new THREE.BufferAttribute(a, 3)); for (const k of ['color', 'uv', 'uv1', 'normal']) { const t = src.getAttribute(k); if (t) q.setAttribute(k, t); } if (src.index) q.setIndex(src.index); q.computeBoundingSphere(); q.computeBoundingBox(); let nm = o.name; if (!nm || nm.startsWith('mesh')) nm = o.parent!.name; GEO.set(nm, q); });
  const chars: [string, Uint8Array][] = [['human', human], ['wolf', wolf], ['fox', fox], ['hare', hare], ['reindeer', reindeer], ['moose', moose], ['bear', bear], ['troll', troll]]; let i = 0;
  for (const [k, b] of chars) { progress(.15 + .35 * i++ / chars.length, 'Waking the ' + (k === 'human' ? 'survivors' : k)); const c = await parse(b); furShells(c.scene as any, FURL[k]); RIG.set(k, { scene: c.scene as any, clips: new Map(c.animations.map(a => [a.name, a])) }); }
}

const FURL: Record<string, number> = { human: 20, wolf: 42, fox: 34, hare: 22, reindeer: 30, moose: 44, bear: 62, troll: 0 };
/** find the furry triangles of each skinned mesh and stack them into one shell mesh */
function furShells(root: THREE.Object3D, len: number, N = 9) {
  if (!len) return; const list: THREE.SkinnedMesh[] = []; root.traverse(o => { if ((o as THREE.SkinnedMesh).isSkinnedMesh) list.push(o as THREE.SkinnedMesh); });
  for (const m of list) { const g = m.geometry, ix = g.index!, l = g.getAttribute('uv1'), pick: number[] = []; for (let i = 0; i < ix.count; i += 3) if (Math.floor(l.getX(ix.getX(i)) * 32) === LAYER.fur) pick.push(ix.getX(i), ix.getX(i + 1), ix.getX(i + 2)); if (pick.length < 60) continue; const map = new Map<number, number>(), src: number[] = [], idx = pick.map(v => { let k = map.get(v); if (k === undefined) { map.set(v, k = src.length); src.push(v); } return k; }), n = src.length, out = new THREE.BufferGeometry();
    for (const k of ['position', 'normal', 'color', 'uv', 'skinIndex', 'skinWeight']) { const a = g.getAttribute(k) as THREE.BufferAttribute; if (!a) continue; const S = a.itemSize, C = k === 'skinIndex' ? Uint16Array : Float32Array, d = new C(n * S * N); for (let s = 0; s < N; s++) for (let i = 0; i < n; i++) for (let c = 0; c < S; c++) d[(s * n + i) * S + c] = a.getComponent(src[i], c); out.setAttribute(k, new THREE.BufferAttribute(d, S)); }
    const sh = new Float32Array(n * N), ii = new Uint32Array(idx.length * N); for (let s = 0; s < N; s++) { for (let i = 0; i < n; i++) sh[s * n + i] = len + (s + .5) / N * .98; const slot = [0, 5, 1, 6, 2, 7, 3, 8, 4][s] ?? s; for (let i = 0; i < idx.length; i++) ii[slot * idx.length + i] = idx[i] + s * n; } out.setAttribute('sh', new THREE.BufferAttribute(sh, 1)); out.setIndex(new THREE.BufferAttribute(ii, 1)); const f = new THREE.SkinnedMesh(out, m.material); f.name = (m.name || m.parent!.name) + '#fur'; out.userData.layer = idx.length; f.bind(m.skeleton, m.bindMatrix); f.position.copy(m.position); f.quaternion.copy(m.quaternion); f.scale.copy(m.scale); m.parent!.add(f); }
}
