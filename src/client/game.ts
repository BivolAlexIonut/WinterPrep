/** Client-side mirror of the host: applies messages, interpolates others, predicts yourself. */
import { World } from '../shared/world.ts';
import { WorldState, type Slotted, type Struct } from '../shared/state.ts';
import { BUILD, ITEMS, NODES, type Skill } from '../shared/data.ts';
import { weatherAt, type Weather } from '../shared/calendar.ts';
import { clamp, dist, lerp, wrapPi } from '../shared/util.ts';
import { F, type Cmd, type Msg } from '../shared/sim.ts';
/** positions of the numbers in a player's snapshot tail */
export const V = { hp: 0, warm: 1, food: 2, water: 3, rest: 4, stam: 5, wet: 6, kos: 7, felt: 8, air: 9, shel: 10, down: 11, logs: 12, heat: 13, maxStam: 14, crack: 15 } as const;
export interface PView { id: string; name: string; color: number; hair: number; on: boolean; eq: string[]; buf: [number, number, number, number][]; x: number; z: number; r: number; a: string; held: string; f: number; v: number[]; down: number; logs: number }
export interface MView { id: number; k: string; buf: [number, number, number, number][]; x: number; z: number; r: number; a: string; hp: number; seen: number }
export interface Target { k: 'node' | 'struct' | 'item' | 'mob' | 'player' | 'ice'; id: any; x: number; z: number; y: number; text: string; alt?: string; name: string }
export interface Link { send(c: Cmd): void; state(s: any): void; close(): void; kind: 'solo' | 'host' | 'join' }
const sample = (b: [number, number, number, number][], t: number, o: { x: number; z: number; r: number }) => { while (b.length > 2 && b[1][0] <= t) b.shift(); if (!b.length) return; const a = b[0], c = b[1] || a, k = c === a ? 1 : clamp((t - a[0]) / (c[0] - a[0]), 0, 1.25); o.x = lerp(a[1], c[1], k); o.z = lerp(a[2], c[2], k); o.r = a[3] + wrapPi(c[3] - a[3]) * Math.min(1, k); };
export class Game {
  world!: World; st!: WorldState; me = ''; t = 0; speed = 1; force: any = null; w!: Weather; seed = 0; diff = 'normal'; players = new Map<string, PView>(); mobs = new Map<number, MView>(); inv: Slotted[] = []; eq: Record<string, Slotted> = {}; kg = 0; cap = 45; skills!: Record<Skill, number>;
  goals: string[] = []; lore: number[] = []; runes: string[] = []; won = false; link!: Link; ready = false;
  x = 0; z = 0; y = 0; r = 0; vx = 0; vz = 0; a = 'idle'; h = 0; f = 0; ski = false; stam = 100; dodge = 0; sleeping = false; dead = false; sit = 0; job: { r: string; d: number; n: number; t: number } | null = null; fish: { st: string; t: number; x: number; z: number } | null = null; ice = false; moving = 0; slowT = 0; safe = 0;
  on: Record<string, ((m: any) => void)[]> = {}; conts = new Map<string, Slotted[]>(); private lastSend = 0;
  listen(k: string, f: (m: any) => void) { (this.on[k] ||= []).push(f); } private fire(k: string, m: any) { for (const f of this.on[k] || []) f(m); }
  apply(m: Msg) {
    if (!this.ready && m.m !== 'init') return;
    switch (m.m) {
      case 'init': { if (!this.world || this.world.seed !== m.seed) this.world = new World(m.seed); this.st = new WorldState(this.world); this.seed = m.seed; this.diff = m.diff; this.me = m.you; this.t = m.t; this.force = m.force; this.st.nodes = new Map(m.nodes); for (const s of m.structs) this.st.add(s); for (const g of m.items) this.st.items.set(g.id, g); this.players.clear(); this.mobs.clear(); for (const p of m.players) this.player(p); this.goals = m.goals; this.lore = m.lore; this.runes = m.runes; this.skills = m.skills; this.won = m.won; [this.x, this.z] = m.at; this.h = m.h; this.dead = m.dead; this.w = weatherAt(this.seed, this.t, this.force); this.ready = true; break; }
      case 'pl': this.player(m.p); break; case 'node': { const o = this.st.nodes.get(m.id); if (m.d) this.st.nodes.set(m.id, m.d); else this.st.nodes.delete(m.id); m.was = o; break; }
      case 'st': { const o = this.st.structs.get(m.s.id); if (o) this.st.remove(o.id); m.old = o; this.st.add(m.s); if (m.s.s.inv) this.conts.set('s' + m.s.id, m.s.s.inv); break; }
      case 'sx': m.old = this.st.remove(m.id); break; case 'fuel': { const s = this.st.structs.get(m.id); if (s) s.s.fuel = m.f; break; } case 'it': m.old = this.st.items.get(m.g.id); this.st.items.set(m.g.id, m.g); break; case 'ix': m.old = this.st.items.get(m.id); this.st.items.delete(m.id); break;
      case 'inv': this.inv = m.inv; this.eq = m.eq; this.kg = m.kg; this.cap = m.cap; break; case 'cont': this.conts.set(m.id, m.inv); break; case 'open': this.conts.set(m.id, m.inv); break; case 'skills': this.skills = m.s; break;
      case 'job': this.job = m.j ? { ...m.j, t: 0 } : null; break; case 'warp': this.x = m.x; this.z = m.z; if (m.alive) this.dead = false; if (!m.soft) { this.vx = this.vz = 0; } break; case 'sleep': this.sleeping = !!m.on; this.x = m.x; this.z = m.z; if (m.on) this.r = m.r; this.sit = 0; break;
      case 'dead': this.dead = true; this.sleeping = false; break; case 'goal': this.goals = m.done; break; case 'lore': if (!this.lore.includes(m.n)) this.lore.push(m.n); break; case 'rune': if (!this.runes.includes(m.id)) this.runes.push(m.id); break; case 'win': this.won = true; break;
      case 'fish': if (m.st === 'wait') this.fish = { st: 'wait', t: 0, x: m.x, z: m.z }; else if (m.st === 'bite' && this.fish) this.fish = { ...this.fish, st: 'bite', t: 0 }; else if (m.st === 'end') this.fish = null; break;
    } this.fire(m.m, m); this.fire('*', m);
  }
  private player(p: any) { const o = this.players.get(p.id); if (o) Object.assign(o, p); else this.players.set(p.id, { ...p, buf: [], x: 0, z: 0, r: 0, a: 'idle', held: '', f: 0, v: [], down: 0, logs: 0 }); }
  snap(s: any, now: number) {
    this.t = s.t; this.speed = s.v; this.force = s.k; for (const q of s.p) { const p = this.players.get(q[0]); if (!p) continue; p.buf.push([now, q[1], q[2], q[3]]); if (p.buf.length > 8) p.buf.shift(); p.a = q[4]; p.held = q[5]; p.f = q[6]; p.v = q.slice(7); p.down = p.v[V.down]; p.logs = p.v[V.logs]; if (p.id === this.me) { if (Math.abs(this.stam - p.v[V.stam]) > 14 || !this.moving) this.stam = lerp(this.stam, p.v[V.stam], .5); } }
    for (const e of s.e) { let m = this.mobs.get(e[0]); if (!m) this.mobs.set(e[0], m = { id: e[0], k: e[1], buf: [], x: e[2], z: e[3], r: e[4], a: e[5], hp: 1, seen: now }); m.buf.push([now, e[2], e[3], e[4]]); if (m.buf.length > 8) m.buf.shift(); m.a = e[5]; m.hp = e[6]; m.seen = now; } for (const [id, m] of this.mobs) if (now - m.seen > .7) this.mobs.delete(id);
  }
  get my() { return this.players.get(this.me); } get vit() { return this.my?.v || []; } get down() { return (this.my?.down || 0) > 0; } get busy() { return this.dead || this.down || this.sleeping; }
  heldItem() { return this.inv[this.h]?.i || ''; } tool() { return ITEMS[this.heldItem()]?.tool; }
  count(i: string) { return this.inv.reduce((a, s) => a + (s?.i === i ? s.n : 0), 0); }
  /** pack plus nearby storage, as the host counts it */
  stock() { const c = new Map<string, number>(), add = (v?: Slotted[]) => { if (v) for (const s of v) if (s) c.set(s.i, (c.get(s.i) || 0) + s.n); }; add(this.inv); this.st.structsNear(this.x, this.z, 14, s => { if (s.s.inv && s.t !== 'crate' && s.t !== 'backpack') add(s.s.inv); }); for (const m of this.mobs.values()) if (m.k === 'sled' && dist(m.x, m.z, this.x, this.z) < 14) add(this.conts.get('e' + m.id)); return c; }
  station(at: string) { if (!at) return true; let ok = false; this.st.structsNear(this.x, this.z, 4.8, s => { if (BUILD[s.t].station === at && (at !== 'fire' || s.s.lit)) ok = true; }); if (at === 'fire') this.st.structsNear(this.x, this.z, 7, s => { if (s.t === 'varde' && s.s.lit) ok = true; }); return ok; }
  /** movement: mx,mz desired world direction, run flag */
  move(dt: number, mx: number, mz: number, run: boolean, trail: number, act: number) {
    const st = this.st, l = Math.hypot(mx, mz), v = this.vit, warm = v[1] ?? 90; this.dodge = Math.max(0, this.dodge - dt); this.ice = st.onIce(this.x, this.z); const fl = !!st.floorAt(this.x, this.z); if (this.ski && fl) this.ski = false; let sp = 0; const over = this.kg > this.cap;
    const can = run && this.stam > 3 && !act; if (l > .01) {
      if (this.ski) { sp = can ? 8.4 : 5.8; const dir = [mx / l, mz / l], g = (st.ground(this.x - dir[0] * .8, this.z - dir[1] * .8) - st.ground(this.x + dir[0] * .8, this.z + dir[1] * .8)) / 1.6; sp *= clamp(1 + g * 1.3, .5, 1.75); }
      else { const deep = fl || this.ice ? 1.06 : lerp(.76, 1.06, clamp(trail * 1.5)); sp = (can ? 5.7 : 3.55) * deep; const e = .5, g = (st.ground(this.x + mx / l * e, this.z + mz / l * e) - st.ground(this.x - mx / l * e, this.z - mz / l * e)); if (!fl) sp *= clamp(1 - g * .55, .5, 1.1); }
      if (over) sp *= .62; if (warm < 25) sp *= .85; if (this.runes.includes('raidho')) sp *= 1.08; if (this.f & F.sneak) sp *= .5; if (act) sp *= .22;
    }
    const tx = l > .01 ? mx / l * sp : 0, tz = l > .01 ? mz / l * sp : 0, k = 1 - Math.exp(-dt * (this.ski ? 2.4 : this.ice ? 4.5 : 13)); this.vx = lerp(this.vx, tx, k); this.vz = lerp(this.vz, tz, k); let vx = this.vx, vz = this.vz; if (this.dodge > 0) { const q = 9.5 * (this.dodge / .32); vx = Math.sin(this.dr) * q; vz = Math.cos(this.dr) * q; }
    const ox = this.x, oz = this.z;[this.x, this.z] = st.move(this.x, this.z, vx * dt, vz * dt, .3); this.moving = Math.hypot(this.x - ox, this.z - oz) / Math.max(dt, 1e-3); this.running = can && l > .01 && this.moving > 1.5; if (this.running) this.stam = Math.max(0, this.stam - dt * (this.ski ? 4.5 : 8.5)); const y = st.ground(this.x, this.z); this.y = lerp(this.y, y, 1 - Math.exp(-dt * 16)); if (Math.abs(this.y - y) > 2) this.y = y;
  }
  running = false; dr = 0;
  report(now: number) { if (now - this.lastSend < .08) return; this.lastSend = now; this.f = (this.running ? F.run : 0) | (this.ski ? F.ski : 0) | (this.dodge > .04 ? F.dodge : 0) | (this.f & F.sneak); this.link.state({ x: +this.x.toFixed(2), z: +this.z.toFixed(2), r: +this.r.toFixed(2), a: this.a, h: this.h, f: this.f }); }
  interp(now: number) { const t = now - .15; for (const p of this.players.values()) if (p.on) sample(p.buf, t, p); for (const m of this.mobs.values()) sample(m.buf, t, m); }
  /** what E would act on. aim is the facing or cursor direction */
  target(aim: number, cx: number, cz: number): Target | null {
    if (this.busy || this.fish) return null; let best: Target | null = null, bs = 1e9; const st = this.st, try_ = (t: Target, r: number, w = 0) => { const d = dist(this.x, this.z, t.x, t.z); if (d > r) return; const a = Math.abs(wrapPi(Math.atan2(t.x - this.x, t.z - this.z) - aim)), s = d + (d > .5 ? a * .7 : 0) + Math.min(2, dist(cx, cz, t.x, t.z)) * .8 + w; if (s < bs) { bs = s; best = t; } };
    this.world.near(this.x, this.z, 2.6, n => { const d = NODES[n.k]; if (d.tool || st.gone(n.id)) return; try_({ k: 'node', id: n.id, x: n.x, z: n.z, y: n.y + .6, name: d.name, text: 'Gather' }, 2.5); });
    for (const g of st.items.values()) if (Math.abs(g.x - this.x) < 2.6 && Math.abs(g.z - this.z) < 2.6) try_({ k: 'item', id: g.id, x: g.x, z: g.z, y: st.ground(g.x, g.z) + .4, name: ITEMS[g.i].name + (g.n > 1 ? ` \u00d7${g.n}` : ''), text: 'Take' }, 2.2, .15);
    st.structsNear(this.x, this.z, 3.6, s => { const u = this.verb(s); if (u) try_({ k: 'struct', id: s.id, x: s.x, z: s.z, y: s.y + (BUILD[s.t].kind === 'edge' ? 1.5 : .9), name: BUILD[s.t].name, text: u[0], alt: u[1] }, s.t === 'varde' ? 3.4 : 2.7, s.t === 'wall_door' ? -.3 : 0); });
    for (const m of this.mobs.values()) { if (m.k === 'sled') try_({ k: 'mob', id: m.id, x: m.x, z: m.z, y: st.ground(m.x, m.z) + .7, name: 'Pulk sled', text: m.a === this.me ? 'Let go' : 'Pull', alt: 'Open' }, 2.6, .2); if (m.k === 'sami') try_({ k: 'mob', id: m.id, x: m.x, z: m.z, y: st.ground(m.x, m.z) + 2, name: '\u00c1ilu', text: 'Talk and trade' }, 3.4, -.5); }
    for (const p of this.players.values()) if (p.id !== this.me && p.down > 0) try_({ k: 'player', id: p.id, x: p.x, z: p.z, y: st.ground(p.x, p.z) + .8, name: p.name, text: 'Pull to their feet' }, 3, -2);
    if (!best && (this.tool() === 'axe' || this.tool() === 'pick') && this.ice) { const x = this.x + Math.sin(aim) * 1.3, z = this.z + Math.cos(aim) * 1.3; if (st.onIce(x, z) && this.world.ice(x, z, this.t) > .7) return { k: 'ice', id: 0, x, z, y: .3, name: 'Ice', text: 'Cut a fishing hole' }; } return best;
  }
  private verb(s: Struct): [string, string?] | null { const d = BUILD[s.t]; if (d.fire) { if (s.s.ever) return null; return s.s.lit ? ['Add fuel', 'Fill up'] : s.s.fuel > 0 || s.s.emb > 0 ? ['Light', 'Fill up'] : ['Lay and light', 'Fill up']; } if (s.t === 'wall_door') return [s.s.open ? 'Close' : 'Open']; if (s.t === 'runestone') return this.runes.includes(s.s.rune) ? null : ['Read the runes']; if (s.t === 'varde') return s.s.lit ? null : [`Stack wood (${s.s.wood}/8 logs, ${s.s.resin}/2 resin)`]; if (s.t === 'icehole') return this.tool() === 'rod' ? ['Fish'] : ['Needs a rod in hand']; if (s.t === 'dryingrack') { const h = s.s.h || []; return [h.some((q: any) => this.t >= q.t) ? 'Take dried food' : h.length ? 'Drying\u2026' : 'Hang meat or fish']; } if (s.t === 'snare') return [s.s.full ? 'Take the hare' : 'Check']; if (d.inv) return [s.t === 'crate' || s.t === 'backpack' ? 'Search' : 'Open']; return d.use ? [d.use] : null; }
}
