import * as THREE from 'three';
import { clone } from 'three/addons/utils/SkeletonUtils.js';
import { GEO, RIG } from './assets.ts';
import { lit, tinted } from './materials.ts';
import { ITEMS, PLAYER_COLORS } from '../shared/data.ts';
const SK = lit(); const HAIR = ['7a4f32', 'c9a05a', '3a2c26', 'a8482c', 'b9b2a8'];
const tintCache = new Map<string, THREE.Material>(); const tint = (h: string) => { let m = tintCache.get(h); if (!m) tintCache.set(h, m = tinted(h)); return m; };
const ONCE = new Set(['chop', 'mine', 'stab', 'hammer', 'pick', 'fall', 'bow', 'attack', 'die', 'roar', 'smash', 'reel']);
export class Actor {
  root = new THREE.Group(); mixer: THREE.AnimationMixer; private acts = new Map<string, THREE.AnimationAction>(); cur = ''; parts = new Map<string, THREE.Mesh>(); bones = new Map<string, THREE.Object3D>(); held: THREE.Mesh | null = null; heldId = ''; flash = 0; speedRef = 1;
  constructor(public kind: string, npc = '') {
    const r = RIG.get(kind)!, s = clone(r.scene) as THREE.Group; this.root.add(s); s.traverse(o => { const m = o as THREE.SkinnedMesh; if (m.isMesh) { m.material = SK; m.castShadow = true; m.receiveShadow = true; m.frustumCulled = false; const n = m.name || m.parent!.name; this.parts.set(n, m); } if ((o as any).isBone) this.bones.set(o.name, o); });
    if (kind === 'human') for (const [n, m] of this.parts) m.visible = npc ? n === npc : false; this.mixer = new THREE.AnimationMixer(s); for (const [n, c] of r.clips) this.acts.set(n, this.mixer.clipAction(c)); this.play('idle', 0);
  }
  play(n: string, fade = .16, speed = 1, restart = false) { const a = this.acts.get(n); if (!a) return; a.timeScale = speed; if (this.cur === n && !restart) return; const p = this.acts.get(this.cur); a.reset(); a.timeScale = speed; if (ONCE.has(n)) { a.setLoop(THREE.LoopOnce, 1); a.clampWhenFinished = true; } a.setEffectiveWeight(1); a.play(); if (p && p !== a) { if (fade) a.crossFadeFrom(p, fade, false); else p.stop(); } this.cur = n; }
  dur(n: string) { return this.acts.get(n)?.getClip().duration || 1; }
  dress(eq: string[], color: number, hair: number, logs: number, skis: boolean) {
    const look = (i: number, d: string) => ITEMS[eq[i]]?.look || d, hat = look(0, ''), on = new Set(['base', 'scarf', 'pack', look(1, 'coat_anorak'), look(2, 'mitt_bare'), look(3, 'boot_leather')]); if (hat) on.add(hat); else on.add('hair'); if (hair % 2) on.add('beard'); for (let i = 1; i <= logs; i++) on.add('logs' + i); if (skis) on.add('skis'); if (eq[1] === 'bearcloak') on.delete('scarf');
    const c = PLAYER_COLORS[color % PLAYER_COLORS.length]; for (const [n, m] of this.parts) { m.visible = on.has(n); if (n === 'coat_anorak' || n === 'scarf' || n === 'hat_wool') m.material = tint(n === 'scarf' && !eq[1] ? 'f1e6d2' : c); if (n === 'hair' || n === 'beard') m.material = tint({ 0: 'ffffff', 1: 'ffd9a0', 2: '6a5a55', 3: 'ff9a70', 4: 'fff6ee' }[Math.floor(hair / 2) % 5] || HAIR[0]); }
  }
  hold(id: string) { if (id === this.heldId) return; this.heldId = id; if (this.held) { this.held.parent?.remove(this.held); this.held = null; } if (!id || !ITEMS[id]) return; const g = GEO.get(ITEMS[id].icon); if (!g || id === 'log' || id === 'skis') return; const t = ITEMS[id].tool, m = new THREE.Mesh(g, SK); m.castShadow = true; this.held = m; const b = this.bones.get(t === 'bow' ? 'handL' : 'handR')!; b.add(m); m.scale.setScalar(t ? 1 : .55); this.grip(0); }
  /** angle the tool: 0 carried, 1 in line with the arm (mid-swing) */
  grip(k: number) { const m = this.held; if (!m) return; const t = ITEMS[this.heldId].tool; m.position.set(0, -.03, .02); if (t === 'torch') m.rotation.set(.35, 0, 0); else if (t === 'lantern') { m.rotation.set(0, 0, 0); m.position.set(0, -.02, .06); } else if (t === 'bow') m.rotation.set(Math.PI / 2, 0, 0); else if (t === 'rod') m.rotation.set(Math.PI - .85, 0, 0); else if (t === 'spear') m.rotation.set(THREE.MathUtils.lerp(.12, Math.PI - 1.45, k), 0, 0); else if (!t) { m.rotation.set(0, 0, 0); m.position.set(0, -.12, .06); } else m.rotation.set(THREE.MathUtils.lerp(2.0, Math.PI + .12, k), t === 'pick' ? Math.PI / 2 : -Math.PI / 2, 0, 'YXZ'); if (t && !['torch', 'lantern', 'bow', 'rod', 'spear'].includes(t)) { const x = THREE.MathUtils.lerp(2.0, Math.PI + .12, k); m.rotation.set(x, 0, 0, 'XYZ'); m.rotateY(t === 'pick' ? Math.PI / 2 : -Math.PI / 2); } }
  tip(v: THREE.Vector3, y = .62) { if (!this.held) return this.root.getWorldPosition(v); return this.held.localToWorld(v.set(0, y, 0)); }
  update(dt: number) { this.mixer.update(dt); }
  dispose() { this.mixer.stopAllAction(); this.root.parent?.remove(this.root); }
}
