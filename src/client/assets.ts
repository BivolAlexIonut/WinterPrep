import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import models from '../../assets/models.glb'; import human from '../../assets/human.glb'; import troll from '../../assets/troll.glb'; import wolf from '../../assets/wolf.glb'; import fox from '../../assets/fox.glb'; import hare from '../../assets/hare.glb'; import reindeer from '../../assets/reindeer.glb'; import moose from '../../assets/moose.glb'; import bear from '../../assets/bear.glb';
import iconUrl from '../../assets/icons.webp'; import iconMap from '../../assets/icons.json';
export const GEO = new Map<string, THREE.BufferGeometry>();
export interface Rigged { scene: THREE.Group; clips: Map<string, THREE.AnimationClip> }
export const RIG = new Map<string, Rigged>();
export const icon = (n: string, size = 48) => { const m = iconMap as any, i = m.idx[n] ?? 0, k = size / m.px; return `<i class="ic" style="width:${size}px;height:${size}px;background-size:${m.cols * size}px ${m.rows * size}px;background-position:-${i % m.cols * m.px * k}px -${Math.floor(i / m.cols) * m.px * k}px"></i>`; };
export { iconUrl };
export async function loadAssets(progress: (k: number, what: string) => void) {
  const L = new GLTFLoader(); L.setMeshoptDecoder(MeshoptDecoder); const parse = (b: Uint8Array) => L.parseAsync(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, '');
  progress(.05, 'Carving models'); const g = await parse(models); g.scene.updateMatrixWorld(true);
  g.scene.traverse(o => { const m = o as THREE.Mesh; if (!m.isMesh) return; const src = m.geometry, q = new THREE.BufferGeometry(), p = src.getAttribute('position'), n = p.count, a = new Float32Array(n * 3), v = new THREE.Vector3(); for (let i = 0; i < n; i++) { v.fromBufferAttribute(p as any, i).applyMatrix4(m.matrixWorld); a[i * 3] = v.x; a[i * 3 + 1] = v.y; a[i * 3 + 2] = v.z; } q.setAttribute('position', new THREE.BufferAttribute(a, 3)); q.setAttribute('color', src.getAttribute('color')); if (src.index) q.setIndex(src.index); q.computeBoundingSphere(); q.computeBoundingBox(); let nm = o.name; if (!nm || nm.startsWith('mesh')) nm = o.parent!.name; GEO.set(nm, q); });
  const chars: [string, Uint8Array][] = [['human', human], ['wolf', wolf], ['fox', fox], ['hare', hare], ['reindeer', reindeer], ['moose', moose], ['bear', bear], ['troll', troll]]; let i = 0;
  for (const [k, b] of chars) { progress(.15 + .35 * i++ / chars.length, 'Waking the ' + (k === 'human' ? 'survivors' : k)); const c = await parse(b); RIG.set(k, { scene: c.scene as any, clips: new Map(c.animations.map(a => [a.name, a])) }); }
}
