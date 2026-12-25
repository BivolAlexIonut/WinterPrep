import * as THREE from 'three';
import { clone } from 'three/addons/utils/SkeletonUtils.js';
import { GEO, RIG } from './assets.ts';
import { FURMAT, MAT, dye, dyeHex, furTint, tinted } from './materials.ts'; import { HAIRS, heroOf, type Dye, type Hero } from '../shared/heroes.ts';
import { ITEMS, PLAYER_COLORS } from '../shared/data.ts';
const GAIT = new Set(['walk', 'wade', 'trot', 'run']);
const ONCE = new Set(['chop', 'mine', 'stab', 'hammer', 'pick', 'fall', 'bow', 'attack', 'die', 'roar', 'smash', 'reel', 'slash', 'throw']);
const id_ = (s: string) => s;
export class Actor {
  root = new THREE.Group(); mixer: THREE.AnimationMixer; private acts = new Map<string, THREE.AnimationAction>(); cur = ''; parts = new Map<string, THREE.Mesh>(); bones = new Map<string, THREE.Object3D>(); held: THREE.Mesh | null = null; heldId = ''; flash = 0; speedRef = 1;
  constructor(public kind: string, npc = '') {
    const r = RIG.get(kind)!, s = clone(r.scene) as THREE.Group; this.root.add(s); s.traverse(o => { const m = o as THREE.SkinnedMesh; if (m.isMesh) { const n = m.name || m.parent!.name, f = n.endsWith('#fur'); m.material = f ? FURMAT || MAT : MAT; m.castShadow = !f; m.receiveShadow = true; m.frustumCulled = false; if (f) { m.userData.noAO = true; if (!FURMAT) m.userData.off = true; } this.parts.set(n, m); } if ((o as any).isBone) this.bones.set(o.name, o); });
    if (kind === 'human') for (const [n, m] of this.parts) m.visible = npc ? n.split('#')[0] === npc && !m.userData.off : false; else for (const m of this.parts.values()) if (m.userData.off) m.visible = false; this.mixer = new THREE.AnimationMixer(s); for (const [n, c] of r.clips) this.acts.set(n, this.mixer.clipAction(c)); this.play('idle', 0);
  }
  private live = new Map<string, number>(); private rate = 6;
  /** Cross-fade to a clip. Gaits hand over their phase, so changing pace never restarts a step. */
  play(n: string, fade = .16, speed = 1, restart = false) {
    const a = this.acts.get(n); if (!a) return; a.timeScale = speed; if (this.cur === n && !restart) return; const p = this.acts.get(this.cur), phase = p && GAIT.has(n) && GAIT.has(this.cur) ? p.time / p.getClip().duration : -1;
    if (!this.live.has(n) || restart || ONCE.has(n)) a.reset(); a.timeScale = speed; if (ONCE.has(n)) { a.setLoop(THREE.LoopOnce, 1); a.clampWhenFinished = true; } if (phase >= 0) a.time = phase * a.getClip().duration; a.play(); this.live.set(n, this.live.get(n) ?? 0); this.cur = n; this.rate = 1 / Math.max(fade, 1e-3); if (fade <= 0) { for (const k of this.live.keys()) this.live.set(k, k === n ? 1 : 0); } this.weigh(0);
  }
  private weigh(dt: number) { let sum = 0; for (const [k, w] of this.live) { const v = Math.max(0, Math.min(1, w + (k === this.cur ? 1 : -1) * dt * this.rate)); if (v <= 0 && k !== this.cur) { this.acts.get(k)!.stop(); this.live.delete(k); } else { this.live.set(k, v); sum += v; } } for (const [k, w] of this.live) this.acts.get(k)!.setEffectiveWeight(sum > 0 ? w / sum : k === this.cur ? 1 : 0); }
  dur(n: string) { return this.acts.get(n)?.getClip().duration || 1; }
  /** put on what they wear, in their colours; empty places show the survivor's own clothes */
  dress(p: { eq: string[]; dy: (Dye | 0)[]; ch?: string; color: number; hair: number }, logs: number, skis: boolean, bare = 0) {
    const H = heroOf(p.ch), L = H.look, eq = p.eq, key = `${p.ch}|${eq.join()}|${p.dy.join('/')}|${p.color}|${p.hair}|${logs}|${skis}|${bare}`; this.guard(bare ? '' : eq[4] || ''); if (key === this.dressed) return; this.dressed = key; this.size(H);
    const at = (i: number, d = '') => ITEMS[eq[i]]?.look || d, own = !!p.ch, D = (i: number): Dye => p.dy[i] || [0, 0, 0], on = new Map<string, Dye>(), put = (n: string | undefined, d: Dye = [0, 0, 0]) => { if (n) on.set(n, d); };
    put(L.face); put(L.tail); if (L.beard) put(L.beard); else if (!own && p.hair % 2) put('beard'); const hat = bare > 1 ? '' : at(0, L.hat || ''); if (hat) { put(hat, D(0)); if (!L.tail || p.ch === 'halvard') put('hairlow'); } else put(L.hair); put(at(1, L.coat), D(1)); put(at(2, L.mitt || 'mitt_bare'), D(2)); put(at(3, L.boot || 'boot_leather'), D(3));
    if (bare < 2 && !['bearcloak', 'polarcoat', 'sealcoat'].includes(eq[1]) && (L.scarf !== false || eq[1] || p.dy[4])) put('scarf', D(4)); if (!bare) put('pack', D(5)); for (let i = 1; i <= logs; i++) put('logs' + i); if (skis) put('skis');
    const c = PLAYER_COLORS[p.color % PLAYER_COLORS.length], hc = own ? HAIRS[p.hair]?.[1] || H.hc : ['6b4630', 'c99a55', '3a2c26', 'a34a2a', 'b9b4ab'][Math.floor(p.hair / 2) % 5];
    for (const [k, m] of this.parts) { const [n, f] = k.split('#'), d = on.get(n); m.visible = !!d && !m.userData.off; if (!m.visible) continue; const furry = f !== undefined && !!FURMAT; if (/^(hair|beard|tail)/.test(n)) { m.material = (furry ? furTint : tinted)(hc); continue; } let a = dyeHex(d![0]), b = dyeHex(d![1]); if (!a && (n === 'coat_anorak' || n === 'hat_wool' || n === 'scarf')) a = n === 'scarf' && !eq[1] ? 'f1e6d2' : own ? n === 'scarf' ? 'b8483c' : c : c; m.material = a || b || d![2] ? dye(a, b, d![2], furry) : furry ? FURMAT! : MAT; }
  }
  /** build: tall or short, broad or narrow, and a head that does not follow */
  private size(H: Hero) { this.tall = H.h; this.wide = H.w; this.root.scale.set(H.w, H.h, H.w); this.bones.get('head')?.scale.set(H.head * Math.sqrt(H.h / H.w), H.head * Math.sqrt(H.w / H.h), H.head * Math.sqrt(H.h / H.w)); }
  tall = 1; wide = 1;
  private dressed = ''; private shield: THREE.Mesh | null = null; private shieldId = '';
  /** a shield strapped to the left forearm */
  private guard(id: string) { if (id === this.shieldId) return; this.shieldId = id; if (this.shield) { this.shield.parent?.remove(this.shield); this.shield = null; } const g = id && GEO.get(ITEMS[id]?.icon); if (!g) return; const m = new THREE.Mesh(g, MAT); m.castShadow = true; m.position.set(.1, -.12, .02); m.rotation.set(0, 1.25, 0); this.bones.get('foreL')!.add(m); this.shield = m; }
  hold(id: string) { if (ITEMS[id]?.wear || ITEMS[id]?.mul) id = ''; if (id === this.heldId) return; this.heldId = id; if (this.held) { this.held.parent?.remove(this.held); this.held = null; } if (!id || !ITEMS[id]) return; const g = GEO.get(ITEMS[id].icon); if (!g || id === 'log' || id === 'skis') return; const t = ITEMS[id].tool, m = new THREE.Mesh(g, MAT); m.castShadow = true; this.held = m; const b = this.bones.get(t === 'bow' ? 'handL' : 'handR')!; b.add(m); m.scale.setScalar(id === 'snowball' ? .5 : t ? 1 : .55); this.grip(0); }
  /** angle the tool: 0 carried, 1 in line with the arm (mid-swing) */
  grip(k: number) { const m = this.held; if (!m) return; const t = ITEMS[this.heldId].tool; m.position.set(0, -.03, .02); if (t === 'torch') m.rotation.set(.35, 0, 0); else if (t === 'lantern') { m.rotation.set(0, 0, 0); m.position.set(0, -.02, .06); } else if (t === 'bow') m.rotation.set(Math.PI / 2, 0, 0); else if (t === 'rod') m.rotation.set(Math.PI - .85, 0, 0); else if (t === 'crossbow') { m.rotation.set(Math.PI / 2 + .45, 0, 0); m.position.set(0, -.02, .1); } else if (id_(this.heldId) === 'sling') m.rotation.set(.2, 0, 0); else if (t === 'spear') m.rotation.set(THREE.MathUtils.lerp(.12, Math.PI - 1.45, k), 0, 0); else if (!t) { m.rotation.set(0, 0, 0); m.position.set(0, -.12, .06); } else m.rotation.set(THREE.MathUtils.lerp(2.0, Math.PI + .12, k), t === 'pick' ? Math.PI / 2 : -Math.PI / 2, 0, 'YXZ'); if (t && !['torch', 'lantern', 'bow', 'rod', 'spear', 'crossbow'].includes(t) && this.heldId !== 'snowball') { const x = THREE.MathUtils.lerp(2.0, Math.PI + .12, k); m.rotation.set(x, 0, 0, 'XYZ'); m.rotateY(t === 'pick' ? Math.PI / 2 : -Math.PI / 2); } }
  tip(v: THREE.Vector3, y = .62) { if (!this.held) return this.root.getWorldPosition(v); return this.held.localToWorld(v.set(0, y, 0)); }
  update(dt: number) { this.weigh(dt); this.mixer.update(dt); }
  private sp = 0; /** ground speed without frame jitter */
  pace(moved: number, dt: number) { if (dt > 1e-3) this.sp += (Math.min(14, moved / dt) - this.sp) * (1 - Math.exp(-dt * 9)); return this.sp; }
  private lz = 0; /** fewer fur layers when the camera is far */
  lod(zoom: number) { const n = zoom < 11 ? 9 : zoom < 19 ? 7 : 5; if (n === this.lz) return; this.lz = n; for (const [k, m] of this.parts) if (k.endsWith('#fur')) (m.geometry as THREE.InstancedBufferGeometry).instanceCount = n; }
  dispose() { this.mixer.stopAllAction(); this.root.parent?.remove(this.root); }
}
