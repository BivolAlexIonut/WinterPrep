/** Everything that breathes out there: where animals live, what they smell, and how they move.
 *
 *  Populations. Every kind has home ranges placed from the seed, each with a few animals. They are only
 *  brought to life when someone comes near, never more than a handful at once, and a range that has been
 *  hunted out stays quiet until it slowly recovers.
 *
 *  Scent. The wind carries your smell: animals downwind notice you from far off, animals upwind hardly at
 *  all. You also leave a trail on the snow that packs follow nose down until it ages or snow covers it.
 *
 *  Movement. Creatures steer: heading, turning speed and pace all change gradually, feelers bend the path
 *  round trunks and walls, and the gait shown follows the real speed. */
import { BUILD, HABITATS, ITEMS, MOBS, NODES, TROLL } from './data.ts';
import { JUL, daylight, hourOf, isNight } from './calendar.ts';
import { clamp, dist, lerp, rng, turn, wrapPi } from './util.ts';
import { isDoor, lvl, ups, type Struct } from './state.ts';
import type { Mob, Player, Sim } from './sim.ts';

export const RAW = new Set(['meat', 'fish', 'blubber', 'bird']);
export interface Range { id: number; k: string; x: number; z: number; r: number; n: number; max: number; from: number; hours: string; live: number[]; wait: number }
interface Pack { id: number; k: string; st: 'roam' | 'track' | 'stalk' | 'harass' | 'feed' | 'leave'; t: number; nerve: number; tgt: string; tx: number; tz: number; crumb: number; lost: number; atk: number; food: number; ate: number; n0: number; hx: number; hz: number; told: boolean; range: number }
interface Crumb { x: number; z: number; t: number }
const LOCO = new Set(['idle', 'walk', 'trot', 'run', 'look', 'sit', 'sniff', 'eat']);

export class Wild {
  ranges: Range[] = []; packs = new Map<number, Pack>(); trails = new Map<string, Crumb[]>(); private quiet = 0; private foodT = 0; private foods: { x: number; z: number; id: number; rack?: Struct }[] = [];
  private lull = 0;
  constructor(private s: Sim) {}
  // ---------------------------------------------------------------- populations
  /** lay out the home ranges for a new world, or for a save from before they existed */
  settle() {
    const w = this.s.world, R = rng(w.seed ^ 0x3a7f), S = w.start; let id = 1; this.ranges = [];
    const good = (h: string, x: number, z: number) => { const y = w.height(x, z), f = w.forest(x, z), cd = w.sea(x, z), P = w.plain; if (Math.abs(x) > 345 || Math.abs(z) > 345) return false; if (h === 'ice') return cd < -14 && cd > -40 && Math.abs(z) < 300 && w.ice(x, z, 6) > .75; if (y < .8 || w.slope(x, z) > .7) return false; for (const p of w.pois) if (p.flat && dist(p.x, p.z, x, z) < p.flat + 12) return false; return h === 'forest' ? f > .45 && y < 16 : h === 'deep' ? (w.gen === 1 ? x > 110 && f > .4 : f > .62) : h === 'open' ? f < .3 && cd > 26 : h === 'fell' ? y > (w.gen === 1 ? 12.5 : 16) : h === 'plain' ? dist(x, z, P.x, P.z) < P.r : h === 'shore' ? cd > 3 && cd < 16 : y < 20 && cd > 18; };
    for (const [k, count, n, r, h, from, hours] of HABITATS) for (let i = 0; i < count; i++) for (let q = 0; q < (h === 'ice' || h === 'shore' || h === 'fell' ? 900 : 260); q++) {
      const x = w.gen === 1 && (h === 'ice' || h === 'shore') ? -260 + R() * 90 : -330 + R() * 660, z = -330 + R() * 660, wild = MOBS[k].dmg > 0; if (!good(h, x, z) || dist(x, z, S.x, S.z) < (wild ? 85 : 34)) continue; if (this.ranges.some(o => dist(o.x, o.z, x, z) < (o.k === k ? 70 : 20)) && q < 160) continue;
      this.ranges.push({ id: id++, k, x, z, r, n, max: n, from, hours, live: [], wait: 0 }); break;
    }
    for (const [x, z] of w.gen === 1 ? [[90, 280], [-60, 290], [200, 250]] : [[w.plain.x + 45, w.plain.z + 10], [w.plain.x - 40, w.plain.z + 30], [w.plain.x + 5, w.plain.z - 48]]) this.ranges.push({ id: id++, k: 'reindeer', x, z, r: 16, n: 5, max: 5, from: 0, hours: 'any', live: [], wait: 0 });
  }
  /** bring one nearby range to life, or let a pack come looking */
  second(on: Player[]) {
    const s = this.s, c = s.clock, R = s.R; for (const r of this.ranges) if (r.live.length) { r.live = r.live.filter(id => s.mobs.has(id)); if (!r.live.length) r.wait = c + 80 + R() * 120; }
    let about = 0; for (const m of s.mobs.values()) if (!m.keep && MOBS[m.k].brain && m.k !== 'dog' && on.some(p => dist(p.x, p.z, m.x, m.z) < 95)) about++;
    if (c > this.quiet && about < 7 && s.speed === 1) {
      const near = this.ranges.filter(r => r.n > 0 && !r.live.length && c > r.wait && s.t >= r.from && r.k !== 'wolf' && this.about(r) && on.some(p => dist(p.x, p.z, r.x, r.z) < 92) && !on.some(p => dist(p.x, p.z, r.x, r.z) < 30)); if (near.length && this.wake(near[Math.floor(R() * near.length)], on)) this.quiet = c + (24 + R() * 52) / s.D.wild;
    }
    // herds move: after a long quiet spell one of the shyer ranges drifts to where people are
    if (about) this.lull = c; else if (c - this.lull > 115 / s.D.wild && s.speed === 1) { const p = on[Math.floor(R() * on.length)], l = this.ranges.filter(r => r.n > 0 && !r.live.length && s.t >= r.from && !MOBS[r.k].sea && MOBS[r.k].dmg < 12 && this.about(r) && !on.some(q => dist(q.x, q.z, r.x, r.z) < 45)).sort((a, b) => dist(a.x, a.z, p.x, p.z) - dist(b.x, b.z, p.x, p.z)).slice(0, 5); this.lull = c - 90 / s.D.wild; if (l.length) { const r = l[Math.floor(R() * l.length)], y = s.world.height(r.x, r.z); for (let i = 0; i < 20; i++) { const a = R() * 6.283, q = 56 + R() * 16, x = p.x + Math.sin(a) * q, z = p.z + Math.cos(a) * q; if (!this.free(x, z, 1) || s.world.height(x, z) < .5 || Math.abs(s.world.height(x, z) - y) > 16 || s.world.slope(x, z) > .8 || on.some(k => dist(k.x, k.z, x, z) < 50)) continue; const ox = r.x, oz = r.z; r.x = x; r.z = z; if (this.wake(r, on)) { this.lull = c; this.quiet = Math.max(this.quiet, c + 20); } else { r.x = ox; r.z = oz; } break; } } }
    const day = s.t, wolves = [...s.mobs.values()].some(m => m.k === 'wolf'), troll = [...s.mobs.values()].some(m => m.k === 'troll');
    if (isNight(day) && day > s.D.wolves[0] && Math.floor(day) !== JUL && s.speed === 1 && !wolves && !troll && day > (s.flags.wolf || 0) && R() < (.014 + Math.min(.022, day * .0018)) * s.D.wolves[1]) { const prey = on.filter(p => !s.kin(p)); if (prey.length) this.hunt(prey[Math.floor(R() * prey.length)], on); }
    for (const [id, p] of this.packs) if (![...s.mobs.values()].some(m => m.pack === id && m.st !== 'dead')) { void p; this.packs.delete(id); }
  }
  private about(r: Range) { const s = this.s, l = daylight(s.t); if (MOBS[r.k].sea && s.world.ice(r.x, r.z, s.t) < .55) return false; if (s.w.kind === 'blizzard' && s.w.wind > .7) return false; return r.hours === 'any' || (r.hours === 'day' ? l > .25 : r.hours === 'dusk' ? l < .75 : l < .3); }
  private wake(r: Range, on: Player[]) {
    const s = this.s, R = s.R, d = MOBS[r.k]; let o: [number, number] | null = null; for (let i = 0; i < 14 && !o; i++) { const a = R() * 6.283, q = Math.sqrt(R()) * r.r, x = r.x + Math.sin(a) * q, z = r.z + Math.cos(a) * q; if (!on.some(p => dist(p.x, p.z, x, z) < 47) && this.free(x, z, d.r + .2, !!d.sea)) o = [x, z]; } if (!o) return false;
    const pack = d.herd || r.k === 'polarbear' ? s.next : 0; for (let i = 0; i < r.n; i++) { const a = i * 2.4, q = i ? 1.8 + i * (d.r + .5) : 0, x = o[0] + Math.sin(a) * q, z = o[1] + Math.cos(a) * q; if (i && !this.free(x, z, d.r, !!d.sea)) continue; const m = s.spawn(r.k, x, z, { pack, hx: o[0], hz: o[1], range: r.id }); r.live.push(m.id); if (d.brain === 'seal') { m.hx = x; m.hz = z; if (d.sea) s.addStruct('icehole', x + 1.1, z + .4, 0, { die: s.t + .7, n: 2 }); } }
    if (r.k === 'polarbear') this.pack(pack, 'polarbear', { st: 'roam', hx: r.x, hz: r.z, range: r.id }); return true;
  }
  /** a wolf pack has caught someone's scent on the wind and comes up it */
  private hunt(p: Player, on: Player[]) {
    const s = this.s, w = s.w.windDir, homes = this.ranges.filter(r => r.k === 'wolf' && r.n > 1).sort((a, b) => dist(a.x, a.z, p.x, p.z) - dist(b.x, b.z, p.x, p.z)), r = homes[0]; if (!r) return; let o: [number, number] | null = null;
    for (let i = 0; i < 16 && !o; i++) { const a = w + (s.R() - .5) * (1 + i * .3), q = 56 + s.R() * 14, x = p.x + Math.sin(a) * q, z = p.z + Math.cos(a) * q; if (this.free(x, z, .6) && !on.some(k => dist(k.x, k.z, x, z) < 50)) o = [x, z]; } if (!o) return;
    const n = Math.min(r.n, 2 + Math.floor(s.t / 4) + (on.length > 1 ? 1 : 0)), id = s.next; for (let i = 0; i < n; i++) r.live.push(s.spawn('wolf', o[0] + Math.sin(i * 2) * i * .9, o[1] + Math.cos(i * 2) * i * .9, { pack: id, tgt: p.id, st: i ? 'pack' : 'howl', tm: 2.4, range: r.id }).id);
    this.pack(id, 'wolf', { st: 'track', tgt: p.id, n0: n, hx: r.x, hz: r.z, range: r.id }); s.flags.wolf = s.t + .34; s.fx('howl', o[0], o[1]); s.toast('Wolves, downwind. They have your scent', p.id, 'warn');
  }
  /** overnight the hunted-out ranges fill a little */
  newDay() { for (const r of this.ranges) if (r.n < r.max && this.s.R() < (r.max > 2 ? .7 : .45)) r.n++; }
  died(m: Mob) { const r = this.ranges.find(q => q.id === m.range); if (r) r.n = Math.max(0, r.n - 1); }

  // ---------------------------------------------------------------- senses
  scent(p: Player) { let k = 1; if (p.inv.some(q => q && RAW.has(q.i))) k += .4; if (p.hp < 55) k += .35; if (p.balm > this.s.clock) k *= .35; if (this.s.st.roomAt(p.x, p.z, p.y)?.closed) k *= .35; return k * Math.max(.25, 1 + s_(this.s, p)); }
  /** 0 nothing .. 1 right here; wind decides most of it */
  smells(m: Mob, x: number, z: number, k: number) { const w = this.s.w, vx = m.x - x, vz = m.z - z, d = Math.hypot(vx, vz) || 1e-3, c = (vx * Math.sin(w.windDir) + vz * Math.cos(w.windDir)) / d, R = (MOBS[m.k].nose || 0) * k * (.2 + .8 * Math.max(0, c)) * (.6 + .8 * w.wind) * (1 - w.snow * .45); return d < R ? 1 - d / R : 0; }
  private trail(dt: number) { void dt; const s = this.s, c = s.clock; for (const p of s.players.values()) { if (!p.on || p.dead) continue; const l = this.trails.get(p.id) || this.trails.set(p.id, []).get(p.id)!, e = l[l.length - 1]; if (!e || dist(e.x, e.z, p.x, p.z) > 3.2) l.push({ x: p.x, z: p.z, t: c }); const age = 210 * (1 - s.w.snow * .75) * (p.balm > c ? .3 : 1); while (l.length && (c - l[0].t > age || l.length > 160)) l.shift(); } }
  /** raw meat on the ground and open drying racks */
  private larder() { const s = this.s; this.foods = []; for (const g of s.st.items.values()) if (RAW.has(g.i) && !g.y) this.foods.push({ x: g.x, z: g.z, id: g.id }); for (const q of s.st.structs.values()) if (q.t === 'dryingrack' && q.s.h?.length && !ups(q).includes('smoker')) this.foods.push({ x: q.x, z: q.z, id: -q.id, rack: q }); }
  private sniffFood(m: Mob) { let b: { x: number; z: number; id: number; rack?: Struct } | null = null, bs = .02; for (const f of this.foods) { const k = this.smells(m, f.x, f.z, .75); if (k > bs && !this.feared(f.x, f.z) && !this.s.st.roomAt(f.x, f.z)?.closed) { bs = k; b = f; } } return b; }
  /** take one bite; false when nothing is left */
  private bite(id: number) { const s = this.s; if (id > 0) { const g = s.st.items.get(id); if (!g) return false; s.fx('eat', g.x, g.z); if (--g.n <= 0) { s.st.items.delete(id); s.emit({ m: 'ix', id }); } else s.emit({ m: 'it', g }); return true; } const q = s.st.structs.get(-id); if (!q?.s.h?.length) return false; q.s.h.shift(); s.fx('eat', q.x, q.z); s.upd(q); for (const p of s.online()) if (dist(p.x, p.z, q.x, q.z) < 70) s.toast('Something is stealing from your drying rack', p.id, 'warn'); return true; }
  /** how much this animal has noticed someone: sight, noise and wind together */
  private notice(m: Mob, p: Player, dt: number) { const s = this.s, d = MOBS[m.k], l = dist(p.x, p.z, m.x, m.z), a = Math.abs(wrapPi(Math.atan2(p.x - m.x, p.z - m.z) - m.r)), hid = 1 - s.worn(p, 'sneak'), see = d.sight * s.noise(p) * hid * (a < 2.1 ? 1 : .5); let k = 0; if (l < see) k += .5 + 1.3 * (1 - l / see); const n = this.smells(m, p.x, p.z, this.scent(p) * .8); if (n > 0) k += .25 + n * 1.4; m.aw = clamp((m.aw || 0) + (k > 0 ? k : -.22) * dt * 1.3, 0, 1.2); if (l < 2.8) m.aw = 1.2; return l; }
  feared(x: number, z: number) { let r = 0; this.s.st.structsNear(x, z, 9, q => { const d = BUILD[q.t].fire; if ((d && q.s.lit && dist(q.x, q.z, x, z) < d.r + .8) || (q.t === 'varde' && q.s.lit)) r = 1; }); return r; }

  // ---------------------------------------------------------------- movement
  private free(x: number, z: number, r: number, sea = false) { const w = this.s.world; if (w.isWater(x, z)) { if (w.ice(x, z, this.s.t) < (sea ? .3 : .72)) return false; } else if (sea && w.height(x, z) > 1.2) return false; const [a, b] = this.s.st.collide(x, z, r, true); return dist(a, b, x, z) < .05 && Math.abs(x) < 366 && Math.abs(z) < 366; }
  /** head for a point: smooth turning and pace, feelers round obstacles */
  drive(m: Mob, tx: number, tz: number, sp: number, dt: number, arrive = true) {
    const s = this.s, d = MOBS[m.k], big = m.k === 'troll', l = dist(tx, tz, m.x, m.z); let a = Math.atan2(tx - m.x, tz - m.z); if (arrive && l < 1.8) sp *= clamp(l / 1.8, .25, 1);
    m.probe = (m.probe || 0) - dt; if (m.probe <= 0) { m.probe = .12 + (m.id % 5) * .012; const look = .75 + (m.v || 0) * .34, side = m.side || (m.side = m.id % 2 ? 1 : -1); let pick = 2.6 * side; for (const o of [0, .42 * side, -.42 * side, .85 * side, -.85 * side, 1.35 * side, -1.35 * side, 2 * side, -2 * side]) { const b = a + o; if (this.free(m.x + Math.sin(b) * look * .55, m.z + Math.cos(b) * look * .55, d.r, d.sea) && (l < look || this.free(m.x + Math.sin(b) * look, m.z + Math.cos(b) * look, d.r * .9, d.sea))) { pick = o; break; } } m.bend = pick; if (Math.abs(pick) > .1) m.side = Math.sign(pick); }
    if (m.stuck! > 0) { m.stuck! -= dt; a += (m.side || 1) * 1.7; } else a += m.bend || 0; const err = wrapPi(a - m.r), rate = big ? 1.7 : (m.v || 0) > 4.2 ? 3.3 : 5.2, want = clamp(err * 5, -rate, rate); m.w = (m.w || 0) + clamp(want - (m.w || 0), -rate * 7 * dt, rate * 7 * dt); m.r += m.w * dt;
    const goal = sp * (1 - .72 * clamp((Math.abs(err) - .25) / 1.5)); m.v = (m.v || 0) + clamp(goal - (m.v || 0), -15 * dt, (big ? 4 : 8.5) * dt); const st = m.v * dt, ox = m.x, oz = m.z, nx = m.x + Math.sin(m.r) * st, nz = m.z + Math.cos(m.r) * st;
    if (s.world.isWater(nx, nz) && s.world.ice(nx, nz, s.t) < (d.sea ? .2 : .66)) { m.stuck = .7; m.v *= .4; } else [m.x, m.z] = s.st.move(m.x, m.z, Math.sin(m.r) * st, Math.cos(m.r) * st, d.r, true);
    if (st > .02 && dist(ox, oz, m.x, m.z) < st * .35 && !(m.stuck! > 0)) { m.stuck = .45 + s.R() * .35; m.side = -(m.side || 1); m.v *= .5; m.hits = (m.hits || 0) + 1; } else if (st > .02) m.hits = Math.max(0, (m.hits || 0) - dt * .8); this.gait(m);
  }
  /** change clip, but let each one play for a moment first */
  private clip(m: Mob, an: string) { if (an === m.an) return; const c = this.s.clock; if (LOCO.has(m.an) && LOCO.has(an) && c - (m.since || 0) < .34) return; m.an = an; m.since = c; }
  /** pick the clip that matches the real speed, with a margin so it never flickers */
  private gait(m: Mob) { const d = MOBS[m.k], v = m.v || 0, t = d.trot || (d.walk + d.run) / 2, A = (d.walk + t) / 2, B = (t + d.run * .8) / 2, k = (on: boolean) => on ? .88 : 1.1; if (m.k === 'troll') return this.clip(m, v > .25 ? 'walk' : 'idle'); this.clip(m, v < .18 ? 'idle' : v < A * k(m.an === 'trot' || m.an === 'run') ? 'walk' : v < B * k(m.an === 'run') ? 'trot' : 'run'); }
  /** come to rest, optionally turning to face a point */
  hold(m: Mob, dt: number, an = 'idle', fx?: number, fz?: number) { m.v = Math.max(0, (m.v || 0) - 9 * dt); if (m.v > .5) { const st = m.v * dt;[m.x, m.z] = this.s.st.move(m.x, m.z, Math.sin(m.r) * st, Math.cos(m.r) * st, MOBS[m.k].r, true); this.gait(m); return; } let w = 0; if (fx !== undefined) { const e = wrapPi(Math.atan2(fx - m.x, fz! - m.z) - m.r); if (Math.abs(e) > (Math.abs(m.w || 0) > .1 ? .08 : .4)) w = clamp(e * 4, -3, 3); } m.w = (m.w || 0) + clamp(w - (m.w || 0), -14 * dt, 14 * dt); m.r += m.w * dt; this.clip(m, Math.abs(m.w) > .9 ? 'walk' : an); }
  private away(m: Mob, x: number, z: number, sp: number, dt: number) { const a = Math.atan2(m.x - x, m.z - z) + Math.sin(this.s.clock * .7 + m.id * 1.7) * .35; this.drive(m, m.x + Math.sin(a) * 12, m.z + Math.cos(a) * 12, sp, dt, false); }
  private wander(m: Mob, dt: number, r: number) { const s = this.s, d = MOBS[m.k]; if (m.tm < 0) { if (m.st === 'walk' || s.R() < .5) { m.st = s.R() < .6 ? 'eat' : 'idle'; m.tm = 3 + s.R() * 7; } else { m.st = 'walk'; const a = s.R() * 6.3, q = 2 + s.R() * r; m.tx = m.hx + Math.sin(a) * q; m.tz = m.hz + Math.cos(a) * q; m.tm = 9; } } if (m.st === 'walk') { this.drive(m, m.tx, m.tz, d.walk, dt); if (dist(m.x, m.z, m.tx, m.tz) < .9) m.tm = -1; } else this.hold(m, dt, m.st === 'eat' ? 'eat' : 'idle'); }
  private calm(m: Mob) { return ['idle', 'eat', 'walk', 'alert', 'raid', 'gorge'].includes(m.st); }

  // ---------------------------------------------------------------- one step for one creature
  step(m: Mob, dt: number) {
    const s = this.s, d = MOBS[m.k]; if (m.st === 'dead') { if (m.tm < 0) s.mobs.delete(m.id); return; } if (m.bleed! > 0) { m.bleed! -= dt; m.hp -= 2.2 * dt; if (s.tick % 8 === 0) s.fx('blood', m.x, m.z); if (m.hp <= 0) { s.hurtMob(m, 1, s.players.get(m.tgt)); return; } }
    if (d.brain === 'dog') return this.dog(m, dt); const pl = s.target(m, 95); if (!pl) { if (!m.keep) s.mobs.delete(m.id); return; }
    if (m.st === 'sleep') { m.an = 'sleep'; m.v = 0; if (dist(pl.x, pl.z, m.x, m.z) < (pl.f & 1 ? 9 : 4.5) || this.smells(m, pl.x, pl.z, .12) > .3) { m.st = 'warn'; m.tm = 1.3; m.tgt = pl.id; s.fx('roar', m.x, m.z, { k: m.k }); } return; }
    if (d.brain === 'troll') return this.troll(m, dt); if (d.brain === 'pack' || d.brain === 'hunter') return this.member(m, dt); if (d.brain === 'guard') return this.guard(m, dt, pl); if (d.brain === 'raider' || d.brain === 'shy') return this.guard(m, dt, pl); this.prey(m, dt, pl);
  }
  tick(dt: number) { this.trail(dt); this.foodT -= dt; if (this.foodT < 0) { this.foodT = 1.1; this.larder(); } for (const p of this.packs.values()) this.think(p, dt); }

  // ---- prey, birds and seals
  private flush(m: Mob, p: Player) { const s = this.s, d = MOBS[m.k]; m.st = d.brain === 'bird' ? 'fly' : 'flee'; m.tm = d.brain === 'bird' ? 5 + s.R() : 4 + s.R() * 3; m.tgt = p.id; m.aw = 1.2; if (d.brain === 'bird') s.fx('flap', m.x, m.z); if (d.herd) for (const q of s.mobs.values()) if (q !== m && q.pack === m.pack && q.k === m.k && this.calm(q) && dist(q.x, q.z, m.x, m.z) < 26) { q.st = m.st; q.tm = m.tm + s.R(); q.tgt = m.tgt; q.aw = 1.2; } }
  private prey(m: Mob, dt: number, p: Player) {
    const s = this.s, d = MOBS[m.k];
    if (m.st === 'fly') { const q = s.players.get(m.tgt) || p, a = Math.atan2(m.x - q.x, m.z - q.z) + Math.sin(m.id) * .6; m.r = turn(m.r, a, 3 * dt); m.v = lerp(m.v || 2, d.run, dt * 2); m.alt = Math.min(14, (m.alt || 0) + dt * 3.4); m.x += Math.sin(m.r) * m.v * dt; m.z += Math.cos(m.r) * m.v * dt; m.an = 'fly'; if (m.tm < 0) s.mobs.delete(m.id); return; }
    if (m.st === 'flee') {
      const q = s.players.get(m.tgt) || p; if (d.brain === 'seal') { this.drive(m, m.hx + 1.1, m.hz + .4, d.run, dt, false); if (dist(m.x, m.z, m.hx + 1.1, m.hz + .4) < .7 || m.tm < -4) { s.fx('splash', m.x, m.z, { k2: 'seal' }); s.mobs.delete(m.id); } return; }
      this.away(m, q.x, q.z, d.run, dt); if (m.tm < 0) { if (dist(q.x, q.z, m.x, m.z) < d.sight * 2.1) m.tm = 1.4; else { m.st = 'idle'; m.tm = 2 + s.R() * 2; m.aw = .3; if (d.herd) { m.hx = lerp(m.x, m.hx, .5); m.hz = lerp(m.z, m.hz, .5); } else { m.hx = m.x; m.hz = m.z; } } } return;
    }
    const l = this.notice(m, p, dt); if (m.aw! >= 1 || (l < d.sight * 1.2 && p.f & 1)) return this.flush(m, p); if (m.aw! > .34) { m.st = 'alert'; m.tm = 1.2; return this.hold(m, dt, 'look', p.x, p.z); } if (m.st === 'alert' && m.tm > 0) return this.hold(m, dt, 'look', p.x, p.z);
    if (d.raid && this.raid(m, dt)) return; if (m.st === 'alert') m.st = 'idle'; if (d.brain === 'seal' && m.st === 'walk') m.st = 'idle'; this.wander(m, dt, d.brain === 'seal' ? 1 : m.k === 'reindeer' ? 15 : 9);
  }
  /** follow the smell of unguarded food and eat it */
  private raid(m: Mob, dt: number) {
    if (m.st === 'gorge') { this.hold(m, dt, 'eat'); if (m.tm < 0) { this.bite(m.food || 0); m.full = (m.full || 0) + 1; m.st = 'idle'; m.tm = 1; if (m.full >= 3) m.food = 0; } return true; } if ((m.full || 0) >= 3) return false; m.nt = (m.nt || 0) - dt; if (m.nt! < 0) { m.nt = 1.5; const f = this.sniffFood(m); m.food = f?.id || 0; if (f) { m.tx = f.x; m.tz = f.z; } } if (!m.food) return false;
    if (dist(m.x, m.z, m.tx, m.tz) < 1.1 + MOBS[m.k].r) { m.st = 'gorge'; m.tm = 2.6; } else { m.st = 'raid'; this.drive(m, m.tx, m.tz, MOBS[m.k].trot || 2.4, dt); } return true;
  }

  // ---- those that stand their ground: moose, musk ox, bear, walrus, wolverine, lynx
  private guard(m: Mob, dt: number, near: Player) {
    const s = this.s, d = MOBS[m.k], shy = d.brain === 'shy' || d.brain === 'raider'; if (m.st === 'flee') return this.prey(m, dt, near); if (m.st === 'warn') { const p = s.players.get(m.tgt); this.hold(m, dt, 'howl', p?.x, p?.z); if (m.tm < 0) { m.st = 'chase'; m.tm = shy ? 6 : 14; } return; } const p = s.players.get(m.tgt); if (this.strike(m, dt, p)) return;
    if (m.st === 'chase') {
      const home = d.sea ? 9 : 34; if (!p || p.dead || p.down || !p.on) { m.st = 'idle'; m.tm = 2; m.tgt = ''; return; } const l = dist(p.x, p.z, m.x, m.z); if (shy && m.tm < 0) return this.flush(m, p); if (l > 28 || dist(m.x, m.z, m.hx, m.hz) > home || (m.tm < 0 && l > 9) || (this.feared(p.x, p.z) && m.k !== 'bear') || s.st.roomAt(p.x, p.z, p.y)?.closed) { m.st = 'idle'; m.tm = 3; m.tgt = ''; m.aw = 0; if (!d.sea) { m.hx = lerp(m.hx, m.x, .5); m.hz = lerp(m.hz, m.z, .5); } return; }
      if (l < d.reach + 1.3 && m.cd < 0 && Math.abs(wrapPi(Math.atan2(p.x - m.x, p.z - m.z) - m.r)) < .9) { m.st = 'wind'; m.tm = d.wind; s.fx('growl', m.x, m.z, { k: m.k }); return; } if (m.cd > 0 && l < 3.6) return this.hold(m, dt, 'look', p.x, p.z); this.drive(m, p.x, p.z, d.run, dt, false); return;
    }
    const l = this.notice(m, near, dt), room = s.st.roomAt(near.x, near.z, near.y)?.closed; if (d.brain === 'shy') { if (m.aw! >= 1) return l < 3.4 && s.R() < .5 ? void (m.st = 'warn', m.tm = .5, m.tgt = near.id) : this.flush(m, near); } else if (m.aw! >= 1 && !room && l < d.sight * 1.05) { m.st = 'warn'; m.tm = m.k === 'bear' ? 1.1 : 1.5; m.tgt = near.id; s.fx('roar', m.x, m.z, { k: m.k }); if (d.herd) for (const q of s.mobs.values()) if (q.pack === m.pack && q !== m && q.k === m.k && q.st !== 'dead') { q.aw = Math.max(q.aw || 0, .6); } return; }
    if (m.aw! > .4 && l < d.sight * 1.7) return this.hold(m, dt, 'look', near.x, near.z); if (d.raid && this.raid(m, dt)) return; this.wander(m, dt, d.sea ? 3 : 12);
  }
  /** shared wind-up and lunge. true while busy */
  strike(m: Mob, dt: number, p: Player | undefined) {
    const s = this.s, d = MOBS[m.k], big = m.k === 'troll'; if (m.st === 'wind') { m.v = Math.max(0, (m.v || 0) - 18 * dt); m.an = 'attack'; m.w = 0; if (p) m.r = turn(m.r, Math.atan2(p.x - m.x, p.z - m.z), dt * (big ? 1.4 : 4)); if (m.tm < 0) { m.st = 'strike'; m.tm = big ? .15 : .32; m.hit = false; m.bit = false; if (big) { s.smash(m); m.tx = .1; } } return true; }
    if (m.st === 'strike') { if (!big) { const v = (m.k === 'wolf' ? 8.5 : d.sea ? 6 : 9.5), q0 = v * dt; m.v = v * .8;[m.x, m.z] = s.st.move(m.x, m.z, Math.sin(m.r) * q0, Math.cos(m.r) * q0, d.r, true); if (!m.bit) for (const q of s.players.values()) if (q.on && !q.dead && !q.down && Math.abs(q.y - s.st.ground(m.x, m.z)) < 1.3) { const l = dist(q.x, q.z, m.x, m.z); if (l < d.reach * .72 + .3 && Math.abs(wrapPi(Math.atan2(q.x - m.x, q.z - m.z) - m.r)) < 1.2 && s.st.sight(m.x, m.z, q.x, q.z)) { m.bit = true; s.hurt(q, d.dmg * (.85 + s.R() * .3), m.k === 'wolf' ? 'wolves' : `a ${d.name.toLowerCase()}`, false, m); const P = this.packs.get(m.pack); if (P) P.nerve = Math.min(1.3, P.nerve + .08); } } } if (m.tm < 0) { m.st = 'recover'; m.tm = big ? .8 : m.k === 'wolf' ? .95 : .55; m.cd = d.cd * (.8 + s.R() * .6); } return true; }
    if (m.st === 'recover') { if (big) m.an = 'attack'; else if (m.k === 'wolf' || m.k === 'lynx') { const a = m.r + (m.side || 1) * .7; this.drive(m, m.x + Math.sin(a) * 6, m.z + Math.cos(a) * 6, d.run * .8, dt, false); } else this.hold(m, dt, 'idle', p?.x, p?.z); if (m.tm < 0) m.st = MOBS[m.k].brain === 'pack' || MOBS[m.k].brain === 'hunter' ? 'pack' : 'chase'; return true; } return false;
  }

  // ---- packs and lone hunters
  pack(id: number, k: string, x: Partial<Pack> = {}) { const p: Pack = { id, k, st: 'harass', t: 0, nerve: .75, tgt: '', tx: 0, tz: 0, crumb: 0, lost: 0, atk: this.s.clock + 1.2, food: 0, ate: 0, n0: 1, hx: 0, hz: 0, told: false, range: 0, ...x }; if (k === 'polarbear') p.nerve = 1; this.packs.set(id, p); return p; }
  private crew(id: number) { const l: Mob[] = []; for (const m of this.s.mobs.values()) if (m.pack === id && m.st !== 'dead') l.push(m); return l; }
  lost(m: Mob) { const p = this.packs.get(m.pack); if (!p) return; p.nerve -= p.k === 'polarbear' ? 0 : .28; if (this.crew(m.pack).length <= p.n0 / 2) this.quit(p, true); }
  shaken(m: Mob, k: number) { const p = this.packs.get(m.pack); if (!p) return; p.nerve -= k; if (p.st === 'roam' || p.st === 'track' || p.st === 'stalk' || p.st === 'feed') { p.st = 'harass'; p.t = 0; if (m.tgt) p.tgt = m.tgt; } }
  private quit(p: Pack, run = false) { if (p.st === 'leave') return; p.st = 'leave'; p.t = run ? -99 : 0; for (const m of this.crew(p.id)) m.st = 'pack'; }
  /** the pack's shared mind: what are we doing, to whom, and is it worth it */
  private think(P: Pack, dt: number) {
    const s = this.s, L = this.crew(P.id); if (!L.length) return; P.t += dt; const lead = L[0], solo = P.k === 'polarbear', day = daylight(s.t) > .5, yule = Math.floor(s.t) === JUL; let p = s.players.get(P.tgt); if (p && (p.dead || p.down || !p.on)) p = undefined;
    if (P.st === 'leave') return; if (!solo && (yule || (day && P.t > 6))) return this.quit(P);
    if (P.st !== 'harass' || !p) { const f = P.ate < (solo ? 4 : 3) ? this.sniffFood(lead) : null; if (f && (P.st !== 'stalk')) { if (P.food !== f.id) P.food = f.id; P.tx = f.x; P.tz = f.z; P.st = 'feed'; } else if (P.st === 'feed') { P.st = P.ate ? 'leave' : 'roam'; P.t = 0; } }
    if (P.st === 'feed') return;
    if (P.st === 'roam') { let b = 0; for (const q of s.online()) if (!q.dead && !q.down && !(P.k === 'wolf' && s.kin(q))) { const k = Math.max(this.smells(lead, q.x, q.z, this.scent(q)), dist(q.x, q.z, lead.x, lead.z) < MOBS[P.k].sight * s.noise(q) ? .5 : 0); if (k > b) { b = k; P.tgt = q.id; } } if (b > .06) { P.st = 'track'; P.t = 0; P.lost = 0; } else if (dist(lead.x, lead.z, P.tx, P.tz) < 3 || !P.tx || P.t > 25) { P.t = 0; for (let i = 0; i < 8; i++) { const a = s.R() * 6.3, q = 12 + s.R() * 34; P.tx = P.hx + Math.sin(a) * q; P.tz = P.hz + Math.cos(a) * q; if (this.free(P.tx, P.tz, .6)) break; } } return; }
    if (!p) { const q = s.target(lead, 50); if (q) P.tgt = q.id; else this.quit(P); return; } const l = dist(p.x, p.z, lead.x, lead.z), air = this.smells(lead, p.x, p.z, this.scent(p));
    if (P.st === 'track') {
      if (l < 25 && (l < 13 || air > 0 || s.st.sight(lead.x, lead.z, p.x, p.z))) { P.st = 'stalk'; P.t = 0; return; } let c: Crumb | null = null; for (const q of this.trails.get(P.tgt) || []) if (q.t > P.crumb && dist(q.x, q.z, lead.x, lead.z) < 11 && (!c || q.t < c.t)) c = q; if (c && dist(c.x, c.z, lead.x, lead.z) < 2.4) P.crumb = c.t;
      if (c) { P.tx = c.x; P.tz = c.z; P.lost = 0; } else if (air > 0) { const a = Math.atan2(p.x - lead.x, p.z - lead.z) + Math.sin(s.clock * .5) * .45; P.tx = lead.x + Math.sin(a) * 9; P.tz = lead.z + Math.cos(a) * 9; P.lost = 0; } else { P.lost += dt; if (P.lost > 11) { P.st = 'roam'; P.t = 0; P.tx = 0; P.hx = lerp(P.hx, lead.x, .7); P.hz = lerp(P.hz, lead.z, .7); if (l < 90 && !P.told) { P.told = true; s.toast('The wolves have lost your scent', p.id, 'info'); } } } if (P.t > 170) this.quit(P); return;
    }
    if (P.st === 'stalk') { if (P.t > (solo ? 2.5 : 5) || l < 9 || p.f & 1) { P.st = 'harass'; P.t = 0; P.atk = s.clock + .8; } if (l > 40) P.st = 'track'; return; }
    // harass: courage runs out against fire, walls, torches and losses, and grows with weakness
    const room = s.st.roomAt(p.x, p.z, p.y)?.closed, safe = !!(room || this.feared(p.x, p.z)) && !(solo && !room), torch = p.inv[p.h]?.i === 'torch'; P.nerve += dt * (safe ? (solo ? -.02 : -.014) : torch ? -.006 : .003) + (p.hp < 35 ? dt * .004 : 0) - ([...s.mobs.values()].some(q => q.k === 'dog' && q.own === p!.id && dist(q.x, q.z, p!.x, p!.z) < 9) ? dt * .006 : 0); if (P.nerve < .08) return this.quit(P); if (l > 46) { P.st = 'track'; P.t = 0; P.lost = 0; return; }
    if (safe && solo && room) { P.tx = 1; return; } P.tx = 0; if (!safe && s.clock > P.atk) { const ready = L.filter(m => m.st === 'pack' && m.cd < 0 && dist(m.x, m.z, p!.x, p!.z) < 15), busy = L.filter(m => ['charge', 'wind', 'strike'].includes(m.st)).length; if (ready.length && busy < (L.length > 3 ? 2 : 1)) { const back = (m: Mob) => Math.abs(wrapPi(Math.atan2(m.x - p!.x, m.z - p!.z) - p!.r)) + s.R(), m = ready.sort((a, b) => back(b) - back(a))[0]; m.st = 'charge'; m.tm = 3.2; P.atk = s.clock + (torch ? 5 : 2.7) * (.7 + s.R() * .6); } }
  }
  private member(m: Mob, dt: number) {
    const s = this.s, d = MOBS[m.k]; let P = this.packs.get(m.pack); if (!P) { if (!m.pack) m.pack = m.id; P = this.pack(m.pack, m.k, { tgt: m.tgt, n0: Math.max(1, this.crew(m.pack).length), hx: m.x, hz: m.z, range: m.range || 0, st: m.tgt ? 'harass' : 'roam' }); } if (m.st === 'circle') m.st = 'pack'; const L = this.crew(m.pack), i = L.indexOf(m), lead = L[0], solo = m.k === 'polarbear';
    if (m.st === 'howl') { this.hold(m, dt, 'howl'); if (m.tm < 0) m.st = 'pack'; return; } const p = s.players.get(P.tgt); m.tgt = P.tgt;
    if (P.st === 'leave') { m.st = 'pack'; const q = p && p.on ? p : s.target(m, 99); if (q) this.away(m, q.x, q.z, P.t < 0 ? d.run : d.trot || 3, dt); if (!s.online().some(k => dist(k.x, k.z, m.x, m.z) < 58)) s.mobs.delete(m.id); return; }
    if (this.strike(m, dt, p)) return; if (m.st === 'warn') m.st = 'pack';
    if (P.st === 'feed') { const l = dist(m.x, m.z, P.tx, P.tz), ring = i ? 1.3 : .8; if (l > ring + d.r) this.drive(m, P.tx + Math.sin(i * 2.1) * ring * .8, P.tz + Math.cos(i * 2.1) * ring * .8, d.trot || 3, dt); else { this.hold(m, dt, 'eat', P.tx, P.tz); if (!i) { m.nt = (m.nt || 0) - dt; if (m.nt! < 0) { m.nt = 2.4; if (this.bite(P.food)) P.ate++; } } } return; }
    if (P.st === 'roam' || P.st === 'track') {
      if (i) { const q = L[i - 1], x = q.x - Math.sin(q.r) * 2.1, z = q.z - Math.cos(q.r) * 2.1, l = dist(x, z, m.x, m.z); if (l < .7 && (q.v || 0) < .3) return this.hold(m, dt, q.an === 'sniff' ? 'look' : 'idle'); return this.drive(m, x, z, l > 7 ? d.run : (q.v || 1) + (l - .4) * 1.6, dt); } // single file, in the leader's track
      if (P.st === 'track') { m.nt = (m.nt || 0) - dt; if (m.nt! < -5) m.nt = 1.1; if (m.nt! > 0) return this.hold(m, dt, 'sniff'); } return this.drive(m, P.tx, P.tz, P.st === 'track' ? d.trot || 3 : d.walk, dt);
    }
    if (!p) return this.hold(m, dt); const l = dist(p.x, p.z, m.x, m.z), room = s.st.roomAt(p.x, p.z, p.y)?.closed, safe = !!(room || this.feared(p.x, p.z));
    if (solo && P.st === 'harass') { // a polar bear does not circle. It comes, and it tries the walls
      if (room) { let w: Struct | null = null, bd = 60; for (const q of s.st.structs.values()) if (BUILD[q.t].kind === 'edge' && !lvl(q) && q.s && dist(q.x, q.z, p.x, p.z) < 9) { const e = dist(q.x, q.z, m.x, m.z) - (isDoor(q.t) ? 3 : 0); if (e < bd) { bd = e; w = q; } } if (!w) return this.hold(m, dt, 'look', p.x, p.z); const q = w as Struct; if (dist(q.x, q.z, m.x, m.z) > 2.1) return this.drive(m, q.x, q.z, d.trot || 3, dt); this.hold(m, dt, m.cd > d.cd - .7 ? 'attack' : 'idle', q.x, q.z); if (m.cd < 0) { m.cd = d.cd; s.fx('growl', m.x, m.z, { k: m.k }); s.batter(q, 14, m); } return; }
      if (l < d.reach + 1.3 && m.cd < 0) { m.st = 'wind'; m.tm = d.wind; s.fx('growl', m.x, m.z, { k: m.k }); return; } if (m.cd > 0 && l < 3.8) return this.hold(m, dt, 'look', p.x, p.z); return this.drive(m, p.x, p.z, d.run, dt, false);
    }
    if (m.st === 'charge') { if (safe || m.tm < 0) m.st = 'pack'; else { const k = Math.min(.45, l / 14), tx = p.x + (p.vx || 0) * k, tz = p.z + (p.vz || 0) * k; if (l < 3.5 && Math.abs(wrapPi(Math.atan2(p.x - m.x, p.z - m.z) - m.r)) < .7 && s.st.sight(m.x, m.z, p.x, p.z)) { m.st = 'wind'; m.tm = d.wind * .8; s.fx('growl', m.x, m.z); return; } return this.drive(m, tx, tz, d.run, dt, false); } }
    // everyone else keeps a place on a loose ring, and only moves when it is really out of place
    const torch = p.inv[p.h]?.i === 'torch', R = (P.st === 'stalk' ? 14 : safe ? 11.5 : torch ? 9 : 7.6) + (m.id % 3) * 1.1, b = Math.atan2(m.x - p.x, m.z - p.z); if (m.slot === undefined) m.slot = b + (i - (L.length - 1) / 2) * .5;
    for (const q of L) if (q !== m && q.slot !== undefined) { const e = wrapPi(m.slot - q.slot), gap = 5.2 / L.length; if (Math.abs(e) < gap) m.slot += (Math.sign(e) || (m.id % 2 ? 1 : -1)) * (gap - Math.abs(e)) * dt * .8; } m.nt = (m.nt || 0) - dt; if (m.nt! < 0) { m.nt = 6 + s.R() * 7; m.slot += (s.R() - .5) * 1.1; m.rest = s.R() < .5; }
    const e = wrapPi(m.slot - b), k = Math.abs(e) > .55 ? b + Math.sign(e) * .55 : m.slot; let tx = p.x + Math.sin(k) * R, tz = p.z + Math.cos(k) * R; if (this.feared(tx, tz)) { tx = p.x + Math.sin(k) * (R + 5); tz = p.z + Math.cos(k) * (R + 5); } const o = dist(tx, tz, m.x, m.z), hot = this.feared(m.x, m.z); if (hot) return this.away(m, p.x, p.z, d.run * .8, dt);
    m.move = m.move ? o > .9 : o > 2.8; if (m.move) return this.drive(m, tx, tz, P.st === 'stalk' ? 1.5 : l > R + 8 ? d.run * .9 : o > 3.4 ? d.trot || 3.4 : d.walk, dt); if (safe && m.rest && P.t > 14) { if (!i && s.R() < dt * .03) { m.st = 'howl'; m.tm = 2.4; s.fx('howl', m.x, m.z); return; } return this.hold(m, dt, 'sit', p.x, p.z); } this.hold(m, dt, 'look', p.x, p.z);
  }

  // ---- the troll
  private troll(m: Mob, dt: number) {
    const s = this.s, d = MOBS.troll, h = hourOf(s.t); if (h > 7.2 && h < 17) { s.fx('petrify', m.x, m.z); s.toast('Morning. The troll stops mid-stride and is stone.', undefined, 'rune'); s.addStruct('trollstone', m.x, m.z, m.r); s.dropItem('iron', 2, m.x + 1.5, m.z); s.mobs.delete(m.id); return; }
    if (m.st === 'warn') { const q = s.players.get(m.tgt); this.hold(m, dt, 'roar', q?.x, q?.z); if (m.tm < 0) m.st = 'chase'; return; } let p = s.players.get(m.tgt); if (!p || p.dead || p.down || !p.on) { const q = s.target(m, 80); m.tgt = q?.id || ''; p = q || undefined; if (!p) return; } if (this.strike(m, dt, p)) return; const l = dist(p.x, p.z, m.x, m.z), fear = this.feared(m.x, m.z), T = s.tick;
    // firelight holds it at the edge until its courage builds for a single charge
    if (this.feared(p.x, p.z) && l < 16 && (m.n || 0) <= TROLL.rage) { m.tx = m.tx > 0 && m.tx < 60 ? m.tx + dt : .1; if (m.tx < 24) { const a = Math.atan2(m.x - p.x, m.z - p.z), b = a + .5; if (l < 9.5) this.drive(m, p.x + Math.sin(a + .35) * 13, p.z + Math.cos(a + .35) * 13, d.walk, dt, false); else if (l > 13.5) this.drive(m, p.x, p.z, d.walk, dt, false); else this.drive(m, p.x + Math.sin(b) * 11.5, p.z + Math.cos(b) * 11.5, d.walk * .7, dt, false); if (Math.floor(m.tx) === 23 && Math.floor(m.tx - dt) === 22) { m.st = 'warn'; m.tm = 1.6; s.fx('roar', m.x, m.z, { k: 'troll' }); } if (T % 9 === 0 && m.v! > .4) s.fx('stomp', m.x, m.z); return; } } else if (l > 20) m.tx = 0;
    m.hx = m.hx > 1e5 ? m.hx + dt : 1e5; if (m.hx > 1e5 + 115 && (m.n || 0) < 50) { m.n = 99; s.toast('The troll turns back toward the hills.', undefined, 'info'); }
    if ((m.n || 0) > TROLL.rage) { this.away(m, p.x, p.z, d.run, dt); if (l > 60) s.mobs.delete(m.id); return; } let block: Struct | null = null, bd = 2.6; s.st.structsNear(m.x + Math.sin(m.r) * 1.6, m.z + Math.cos(m.r) * 1.6, 2.6, q => { const k = BUILD[q.t]; if (lvl(q) || k.noburn || k.kind === 'cell' || k.kind === 'stair' || (k.kind === 'free' && (!k.box || k.box[0] < .2))) return; const e = dist(q.x, q.z, m.x, m.z); if (e < bd + .6 && e < 3) { bd = e; block = q; } });
    if (m.cd < 0 && (l < d.reach && Math.abs(p.y - s.st.ground(m.x, m.z)) < 2 || (block && ((m.hits || 0) > .4 || m.stuck! > 0 || Math.abs(m.bend || 0) > .8)))) { m.st = 'wind'; m.tm = d.wind; m.hits = 0; s.fx('growl', m.x, m.z, { k: 'troll' }); return; } if (l > 2) this.drive(m, p.x, p.z, (l > 16 ? d.run : d.walk) * (fear ? .75 : 1), dt, false); else this.hold(m, dt, 'idle', p.x, p.z); if (T % 7 === 0 && m.v! > .4) s.fx('stomp', m.x, m.z);
  }

  // ---- a husky of your own
  private dog(m: Mob, dt: number) {
    const s = this.s, d = MOBS.dog; m.hp = Math.min(d.hp, m.hp + dt * .8); if (m.st === 'hurt') { this.hold(m, dt, 'sleep'); if (m.tm < 0) { m.st = 'follow'; m.hp = 40; } return; } const p = m.own ? s.players.get(m.own) : undefined; if (!p || !p.on) return this.hold(m, dt, 'sleep');
    let foe: Mob | null = null, fd = 46; for (const q of s.mobs.values()) if (MOBS[q.k].dmg && q.st !== 'dead' && q.st !== 'sleep') { const e = dist(q.x, q.z, m.x, m.z); if (e < fd && (e < 22 || this.smells(m, q.x, q.z, 1) > 0)) { fd = e; foe = q; } } m.nt = (m.nt || 0) - dt; if (foe && m.nt! < 0) { m.nt = 5 + s.R() * 3; s.fx('bark', m.x, m.z); if (fd > 20) s.toast('Your husky growls into the dark', p.id, 'warn'); }
    const f = foe as Mob | null; if (f && f.k !== 'troll' && fd < 11 && dist(p.x, p.z, f.x, f.z) < 13) { if (fd > 1.5) return this.drive(m, f.x, f.z, d.run, dt, false); this.hold(m, dt, m.cd > .7 ? 'attack' : 'look', f.x, f.z); if (m.cd < 0) { m.cd = 1.4; const own = f.tgt; s.hurtMob(f, 9, undefined, m.r); f.tgt = own || p.id; } return; }
    if (m.st === 'stay') return this.hold(m, dt, 'sit', f?.x, f?.z); const l = dist(p.x, p.z, m.x, m.z); if (l > 55) { m.x = p.x - Math.sin(p.r) * 2; m.z = p.z - Math.cos(p.r) * 2; return; } const a = p.r + Math.PI - .7, tx = p.x + Math.sin(a) * 1.9, tz = p.z + Math.cos(a) * 1.9, o = dist(tx, tz, m.x, m.z); m.move = m.move ? o > .6 : o > 2.4; if (m.move) { m.tm = 3; return this.drive(m, tx, tz, o > 7 ? d.run : o > 2.5 ? Math.max(d.trot || 3, Math.min(d.run, Math.hypot(p.vx || 0, p.vz || 0) * 1.1)) : d.walk + 1, dt); } this.hold(m, dt, f ? 'look' : m.tm < 0 ? 'sit' : 'idle', f ? f.x : p.x, f ? f.z : p.z);
  }
}
void ITEMS; void NODES;
const s_ = (s: any, p: Player) => s.fxOf(p, 'scent') as number;
