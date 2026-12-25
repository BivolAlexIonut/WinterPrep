/** Growable instanced draw per model. Handles are stable ids; removal swaps the last instance in. */
import * as THREE from 'three';
import { GEO } from './assets.ts';
import { FOL, MAT } from './materials.ts';
class Pool {
  mesh!: THREE.InstancedMesh; ia!: THREE.InstancedBufferAttribute; ip!: THREE.InstancedBufferAttribute; n = 0; ids: number[] = []; at = new Map<number, number>(); private cap = 0;
  constructor(public name: string, private root: THREE.Object3D, private shadow: boolean) { this.grow(16); }
  private grow(cap: number) {
    const old = this.mesh, geo = new THREE.InstancedBufferGeometry(), src = GEO.get(this.name); if (!src) throw new Error('no model ' + this.name); for (const k of ['position', 'normal', 'color', 'uv', 'uv1']) { const t = src.getAttribute(k); if (t) geo.setAttribute(k, t); } geo.setIndex(src.index); const ia = new THREE.InstancedBufferAttribute(new Float32Array(cap * 4), 4); geo.setAttribute('iA', ia); const ip = new THREE.InstancedBufferAttribute(new Uint8Array(cap * 2), 2); geo.setAttribute('iP', ip);
    const m = new THREE.InstancedMesh(geo, this.name.endsWith('_f') ? FOL : MAT, cap); m.frustumCulled = false; if (this.name.endsWith('_f')) m.userData.noAO = true; m.castShadow = this.shadow; m.receiveShadow = true; m.count = this.n; if (old) { (m.instanceMatrix.array as Float32Array).set(old.instanceMatrix.array as Float32Array); (ia.array as Float32Array).set(this.ia.array as Float32Array); (ip.array as Uint8Array).set(this.ip.array as Uint8Array); this.root.remove(old); old.dispose(); } this.mesh = m; this.ia = ia; this.ip = ip; this.cap = cap; this.root.add(m);
  }
  set(id: number, mat: THREE.Matrix4, a: [number, number, number, number]) { let i = this.at.get(id); if (i === undefined) { if (this.n === this.cap) this.grow(this.cap * 2); i = this.n++; this.at.set(id, i); this.ids[i] = id; this.mesh.count = this.n; } mat.toArray(this.mesh.instanceMatrix.array as any, i * 16); this.ia.setXYZW(i, ...a); this.mesh.instanceMatrix.needsUpdate = true; this.ia.needsUpdate = true; }
  tint(id: number, a: number, b: number) { const i = this.at.get(id); if (i !== undefined) { this.ip.setXY(i, a, b); this.ip.needsUpdate = true; } }
  flash(id: number, v: number) { const i = this.at.get(id); if (i !== undefined) { this.ia.setZ(i, v); this.ia.needsUpdate = true; } }
  del(id: number) { const i = this.at.get(id); if (i === undefined) return; const l = --this.n; if (i !== l) { const M = this.mesh.instanceMatrix.array as Float32Array, A = this.ia.array as Float32Array; M.copyWithin(i * 16, l * 16, l * 16 + 16); A.copyWithin(i * 4, l * 4, l * 4 + 4); (this.ip.array as Uint8Array).copyWithin(i * 2, l * 2, l * 2 + 2); this.ip.needsUpdate = true; const o = this.ids[l]; this.ids[i] = o; this.at.set(o, i); } this.at.delete(id); this.mesh.count = this.n; this.mesh.instanceMatrix.needsUpdate = true; this.ia.needsUpdate = true; }
}
const M = new THREE.Matrix4(), Q = new THREE.Quaternion(), V = new THREE.Vector3(), S = new THREE.Vector3(), E = new THREE.Euler();
export class Pools {
  private pools = new Map<string, Pool>(); private next = 1; private where = new Map<number, Pool>(); private leaf = new Map<number, Pool>();
  constructor(private root: THREE.Object3D) {}
  add(model: string, x: number, y: number, z: number, r = 0, s = 1, o: { snow?: number; sway?: number; fade?: boolean; rx?: number; rz?: number; sy?: number; paint?: [number, number] } = {}) { const id = this.next++; let p = this.pools.get(model); if (!p) this.pools.set(model, p = new Pool(model, this.root, !/^(rug|pick_|i_arrow|icehole|tuft|twigs|pebbles)/.test(model))); this.where.set(id, p); if (GEO.has(model + '_f')) { let f = this.pools.get(model + '_f'); if (!f) this.pools.set(model + '_f', f = new Pool(model + '_f', this.root, model !== 'tuft')); this.leaf.set(id, f); } this.put(id, x, y, z, r, s, o); this.where.get(id)!.tint(id, o.paint?.[0] || 0, o.paint?.[1] || 0); return id; }
  put(id: number, x: number, y: number, z: number, r = 0, s = 1, o: { snow?: number; sway?: number; fade?: boolean; rx?: number; rz?: number; sy?: number } = {}) { const p = this.where.get(id); if (!p) return; E.set(o.rx || 0, r, o.rz || 0, 'YXZ'); M.compose(V.set(x, y, z), Q.setFromEuler(E), S.set(s, s * (o.sy ?? 1), s)); const a: [number, number, number, number] = [o.snow ?? 1, o.sway ?? 0, 0, o.fade ? 1 : 0]; p.set(id, M, a); this.leaf.get(id)?.set(id, M, a); }
  matrix(id: number, m: THREE.Matrix4, a: [number, number, number, number]) { this.where.get(id)?.set(id, m, a); this.leaf.get(id)?.set(id, m, a); }
  flash(id: number, v: number) { this.where.get(id)?.flash(id, v); this.leaf.get(id)?.flash(id, v); }
  del(id: number) { this.where.get(id)?.del(id); this.leaf.get(id)?.del(id); this.where.delete(id); this.leaf.delete(id); }
}
