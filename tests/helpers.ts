import { Sim, type Options } from '../src/shared/sim.ts';
import { World } from '../src/shared/world.ts';
import { rng } from '../src/shared/util.ts';
let W: World | null = null;
export const world = () => (W ||= new World(7));
export function mk(o: Partial<Options> = {}) { const s = new Sim({ seed: 7, diff: 'normal', ...o }, world()); s.R = rng(5); /* same dice every run */ const p = s.join('a', 'Tester'); s.drain(); return { s, p }; }
export function run(s: Sim, sec: number, dt = .1) { const log: any[] = []; for (let i = 0; i < sec / dt; i++) { s.step(dt); log.push(...s.drain()); } return log; }
export const at = (s: Sim, p: any, x: number, z: number) => { p.x = x; p.z = z; void s; };
/** a point this far out on the fjord ice (negative) or inland (positive), level with the beach */
export function shore(s: Sim, d: number) { const w = s.world, S = w.start; let b = { x: S.x, z: S.z }, e = 1e9; for (let a = 0; a < 6.28; a += .1) for (let r = 0; r < 120; r += 1) { const x = S.x + Math.sin(a) * r, z = S.z + Math.cos(a) * r, k = Math.abs(w.sea(x, z) - d) + r * .002 + (d > 0 && w.height(x, z) < .4 ? 9 : 0); if (k < e) { e = k; b = { x, z }; } } return b; }
/** open level ground for building tests */
export function site(s: Sim) { for (let r = 0; r < 120; r += 2) for (let a = 0; a < 6.28; a += .3) { const x = Math.floor((-100 + Math.cos(a) * r) / 2) * 2 + 1, z = Math.floor((20 + Math.sin(a) * r) / 2) * 2 + 1; let ok = true; for (let i = -1; i < 4 && ok; i++) for (let j = -1; j < 4 && ok; j++) if (!s.st.place('floor', x + i * 2, z + j * 2, 0).ok || Math.abs(s.world.height(x + i * 2, z + j * 2) - s.world.height(x, z)) > .5) ok = false; if (ok) return { x, z }; } throw new Error('no site'); }
export function house(s: Sim, p: any, w = 2, d = 2) {
  const o = site(s); p.x = o.x; p.z = o.z; for (const i of ['log', 'log', 'log', 'log', 'log', 'log', 'fiber', 'stick', 'stone', 'resin']) s.give(p, i, 40); const b = (t: string, x: number, z: number, r = 0) => { const pl = s.st.place(t, x, z, r); if (!pl.ok) throw new Error(t + ' ' + pl.why); s.cmd('a', { c: 'build', b: t, x, z, r }); };
  p.inv = p.inv.concat(Array(60).fill(null)); for (let i = 0; i < 4; i++) { p.inv.push({ i: 'log', n: 99 }, { i: 'fiber', n: 99 }, { i: 'stick', n: 99 }, { i: 'stone', n: 99 }); }
  for (let i = 0; i < w; i++) for (let j = 0; j < d; j++) b('floor', o.x + i * 2, o.z + j * 2);
  for (let i = 0; i < w; i++) { b('wall', o.x + i * 2, o.z - .9); b(i ? 'wall' : 'wall_door', o.x + i * 2, o.z + (d - 1) * 2 + .9); } for (let j = 0; j < d; j++) { b('wall', o.x - .9, o.z + j * 2); b('wall', o.x + (w - 1) * 2 + .9, o.z + j * 2); }
  for (let i = 0; i < w; i++) for (let j = 0; j < d; j++) b('roof', o.x + i * 2, o.z + j * 2); p.y = s.st.stand(o.x, o.z, s.st.ground(o.x, o.z)); return o;
}
