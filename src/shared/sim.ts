/** The authoritative game. No rendering, no DOM: runs in a browser tab (solo or
 *  hosting) and in Node (dedicated co-op server) from the same code. */
import { BUILD, EQUIP, GOALS, ITEMS, LOOT, MOBS, NODES, PAGES, RECIPES, RUNES, SKILLS, TRADES, skillLevel, type ItemDef, type Skill, type Slot } from './data.ts';
import { DAY, JUL, START_T, SUN_DAY, TROLL_NIGHTS, airTemp, dayOf, daylight, hourOf, isNight, stormIn, weatherAt, type Kind, type Weather } from './calendar.ts';
import { clamp, dist, lerp, r1, r2, rng, segDist, turn, wrapPi, type Rng } from './util.ts';
import { World, type Node } from './world.ts';
import { FLOOR_TOP, WorldState, cellOf, ck, isWall, yaw, type Ground, type Slotted, type Struct } from './state.ts';

export const INV = 24, HOT = 8;
export type Msg = { m: string; to?: string;[k: string]: any };
export type Cmd = { c: string;[k: string]: any };
export const F = { run: 1, ski: 2, dodge: 4, aim: 8, sneak: 16 };
export interface Player {
  id: string; name: string; color: number; hair: number; x: number; z: number; r: number; a: string; h: number; f: number; on: boolean;
  hp: number; warm: number; food: number; water: number; rest: number; stam: number; wet: number; kos: number; heat: number;
  inv: Slotted[]; eq: Record<Slot, Slotted>; skills: Record<Skill, number>; bed: { x: number; z: number } | null; sleep: number; down: number; dead: boolean;
  felt: number; air: number; shel: number; crack: number; safe: { x: number; z: number }; cd: number; job: { r: string; t: number; n: number } | null; fish: { id: number; at: number; t: number } | null; hurt: number; slept: number; warned: Record<string, number>; stats: Record<string, number>;
}
export interface Mob { id: number; k: string; x: number; z: number; r: number; hp: number; st: string; tm: number; tx: number; tz: number; tgt: string; cd: number; an: string; pack: number; hx: number; hz: number; turn: number; keep?: boolean; inv?: Slotted[]; own?: string; n?: number; hit?: boolean }
export interface Options { seed: number; diff: 'cosy' | 'normal' | 'fimbul'; save?: any }
const DIFF = { cosy: { cold: .6, dmg: .55, drain: .7, perma: false }, normal: { cold: 1, dmg: 1, drain: 1, perma: false }, fimbul: { cold: 1.3, dmg: 1.45, drain: 1.2, perma: true } };
const add = (inv: Slotted[], i: string, n: number, d?: number) => {
  const def = ITEMS[i]; if (!def) return n;
  if (def.stack > 1) for (const s of inv) if (s && s.i === i && s.n < def.stack) { const k = Math.min(n, def.stack - s.n); s.n += k; n -= k; if (!n) return 0; }
  for (let j = 0; j < inv.length && n > 0; j++) if (!inv[j]) { const k = Math.min(n, def.stack); inv[j] = { i, n: k, ...(def.dur ? { d: d ?? def.dur } : {}) }; n -= k; }
  return n;
};
const count = (inv: Slotted[], i: string) => inv.reduce((a, s) => a + (s && s.i === i ? s.n : 0), 0);
const take = (inv: Slotted[], i: string, n: number) => { for (let j = inv.length - 1; j >= 0 && n > 0; j--) { const s = inv[j]; if (s && s.i === i) { const k = Math.min(n, s.n); s.n -= k; n -= k; if (!s.n) inv[j] = null; } } return n; };
export const weight = (inv: Slotted[]) => inv.reduce((a, s) => a + (s ? ITEMS[s.i].kg * s.n : 0), 0);
export const invCount = count;

export class Sim {
  world: World; st: WorldState; t = START_T; diff: Options['diff']; seed: number; R: Rng;
  players = new Map<string, Player>(); mobs = new Map<number, Mob>(); next = 1; force: Kind | null = null; w!: Weather;
  goals: string[] = []; stats: Record<string, number> = {}; lore: number[] = []; runes: string[] = []; won = false; over = false; flags: Record<string, number> = {};
  private out: Msg[] = []; private falling: { id: number; a: number; at: number; x: number; z: number; by: string }[] = []; private arrows: { x: number; z: number; vx: number; vz: number; life: number; dmg: number; by: string }[] = [];
  private tick = 0; private clock = 0; private slow = 0; speed = 1; private dirtyInv = new Set<string>(); private stormTold = -1;

  constructor(o: Options, world?: World) {
    this.seed = o.save?.seed ?? o.seed; this.diff = o.save?.diff ?? o.diff; this.world = world && world.seed === this.seed ? world : new World(this.seed); this.st = new WorldState(this.world); this.R = rng(this.seed ^ Date.now());
    if (o.save) this.load(o.save); else this.populate(); this.w = weatherAt(this.seed, this.t);
  }
  get D() { return DIFF[this.diff]; }
  get vardes() { let n = 0; for (const s of this.st.structs.values()) if (s.t === 'varde' && s.s.lit) n++; return n; }
  // ---------------------------------------------------------------- messaging
  private send(m: Msg, to?: string) { if (to) m.to = to; this.out.push(m); }
  drain() { for (const id of this.dirtyInv) { const p = this.players.get(id); if (p) this.send({ m: 'inv', inv: p.inv, eq: p.eq, kg: r1(weight(p.inv)), cap: this.cap(p) }, id); } this.dirtyInv.clear(); const o = this.out; this.out = []; return o; }
  toast(x: string, to?: string, k = '') { this.send({ m: 'toast', x, k }, to); }
  fx(k: string, x: number, z: number, e: Record<string, any> = {}) { this.send({ m: 'fx', k, x: r2(x), z: r2(z), ...e }); }
  private upd(s: Struct) { this.st.version++; this.send({ m: 'st', s }); }
  private looks(p: Player) { return { id: p.id, name: p.name, color: p.color, hair: p.hair, on: p.on, eq: EQUIP.map(e => p.eq[e]?.i || '') }; }
  // ---------------------------------------------------------------- setup
  private populate() {
    const w = this.world, put = (t: string, x: number, z: number, r = 0, s: any = {}) => this.addStruct(t, x, z, r, s, true), P = (id: string) => w.poi(id);
    const crate = (id: string, ox: number, oz: number, loot: string) => { const p = P(id), c = Math.cos(p.rot), q = Math.sin(p.rot); put('crate', p.x + ox * c + oz * q, p.z - ox * q + oz * c, this.R() * 3, { inv: this.loot(loot, 10) }); };
    const page = (id: string, ox: number, oz: number, n: number) => { const p = P(id); put('page', p.x + ox, p.z + oz, this.R() * 6, { n }); };
    crate('start', 2.5, 2, 'start'); crate('rorbu', 3.8, 1.5, 'hut'); crate('rorbu', -3.4, 3.4, 'hut'); crate('farm', -4.6, 2, 'farm'); crate('farm', 4.7, -1, 'hut'); crate('stabbur', 0, 3.3, 'farm'); crate('church', 5.6, 1, 'church'); crate('church', -5.6, 2, 'church'); crate('mine', 5, 3, 'mine'); crate('mine', -4.6, 4.2, 'mine');
    for (const [x, z] of [[4.4, 3], [-4.6, -2], [4.2, -6]]) crate('ship', x, z, 'ship');
    page('rorbu', 2, 5.5, 0); page('farm', 2.2, 5.2, 1); page('stabbur', 4.4, 1, 2); page('church', -1, 6.5, 3); page('mine', 2.6, 5, 4); page('petrified', 2.2, 1.6, 5); page('lavvu', -4.6, 1.6, 6); page('ship', 3.6, .6, 7);
    for (let i = 1; i <= 4; i++) put('varde', P('varde' + i).x, P('varde' + i).z, 0, { wood: 0, resin: 0, lit: false, n: i });
    RUNES.forEach((r, i) => put('runestone', P('rune' + (i + 1)).x, P('rune' + (i + 1)).z, i, { rune: r.id }));
    const l = P('lavvu'); put('campfire', l.x + 4.2, l.z + 3.2, 0, { fuel: 1e6, lit: true, ever: true }); put('bench', l.x + 5.8, l.z + 5, 2.2); this.spawn('sami', l.x + 3, l.z + 4.6, { r: 2.2, keep: true });
    this.herds();
    const den = P('den'); this.spawn('bear', den.x + Math.sin(den.rot) * 2.6, den.z + Math.cos(den.rot) * 2.6, { r: den.rot, st: 'sleep', keep: true });
    for (const [x, z] of [[-30, 30], [120, -150], [210, 90], [-90, -150]]) this.spawn('moose', x, z, { keep: true });
  }
  private herds() { for (const [i, x, z] of [[1, 90, 280], [2, -60, 290], [3, 200, 250]]) for (let k = 0; k < 5; k++) this.spawn('reindeer', x + this.R() * 14, z + this.R() * 14, { pack: i, hx: x, hz: z, keep: true }); }
  private loot(table: string, slots: number) { const inv: Slotted[] = Array(slots).fill(null); for (const [i, a, b, p] of LOOT[table]) if (this.R() < p) add(inv, i, a + Math.floor(this.R() * (b - a + 1))); return inv; }
  spawn(k: string, x: number, z: number, e: Partial<Mob> = {}): Mob { const m: Mob = { id: this.next++, k, x, z, r: this.R() * 6, hp: MOBS[k].hp, st: 'idle', tm: this.R() * 3, tx: x, tz: z, tgt: '', cd: 0, an: 'idle', pack: 0, hx: x, hz: z, turn: 0, ...e }; this.mobs.set(m.id, m); return m; }
  private addStruct(t: string, x: number, z: number, r: number, s: any = {}, quiet = false) { const d = BUILD[t], y = d.kind === 'free' ? this.st.ground(x, z) : 0; const o: Struct = { id: this.next++, t, x: r2(x), z: r2(z), y: r2(y), r, hp: d.hp, s }; this.st.add(o); if (!quiet) this.send({ m: 'st', s: o }); return o; }
  private removeStruct(s: Struct) { this.st.remove(s.id); this.send({ m: 'sx', id: s.id }); for (const p of this.players.values()) if (p.sleep === s.id) this.wake(p); }
  dropItem(i: string, n: number, x: number, z: number, d?: number, by?: string) { if (n <= 0) return; const g: Ground = { id: this.next++, i, n, x: r2(x), z: r2(z), ...(d !== undefined ? { d } : {}), ...(by ? { by, at: this.clock } : {}) }; this.st.items.set(g.id, g); this.send({ m: 'it', g }); }

  join(id: string, name: string, color = 0, hair = 0) {
    let p = this.players.get(id); const s = this.world.start;
    if (!p) { const a = this.players.size * 1.3; p = { id, name, color, hair, x: s.x + Math.cos(a) * 1.5, z: s.z + Math.sin(a) * 1.5, r: Math.PI / 2, a: 'idle', h: 0, f: 0, on: true, hp: 100, warm: 88, food: 78, water: 72, rest: 96, stam: 100, wet: 0, kos: 0, heat: 0, inv: Array(INV).fill(null), eq: { head: null, body: null, hands: null, feet: null }, skills: { wood: 0, hunt: 0, fish: 0, build: 0, endure: 0 }, bed: null, sleep: 0, down: 0, dead: false, felt: 0, air: 0, shel: 0, crack: 0, safe: { ...s }, cd: 0, job: null, fish: null, hurt: 0, slept: 0, warned: {}, stats: {} }; this.players.set(id, p); p.inv[HOT - 1] = { i: 'torch', n: 1, d: ITEMS.torch.dur }; p.inv[HOT] = { i: 'bark', n: 2 }; }
    p.on = true; p.name = name; p.color = color; p.hair = hair; p.a = 'idle'; p.job = null; p.fish = null;
    this.send({ m: 'init', you: id, seed: this.seed, diff: this.diff, t: this.t, force: this.force, nodes: [...this.st.nodes], structs: [...this.st.structs.values()], items: [...this.st.items.values()], players: [...this.players.values()].map(q => this.looks(q)), goals: this.goals, lore: this.lore, runes: this.runes, skills: p.skills, won: this.won, at: [p.x, p.z], h: p.h, dead: p.dead }, id);
    this.send({ m: 'pl', p: this.looks(p) }); this.dirtyInv.add(id); this.toast(`${name} is here`, undefined, 'join'); this.sleepers(); return p;
  }
  leave(id: string) { const p = this.players.get(id); if (!p || !p.on) return; p.on = false; p.sleep = 0; p.job = null; for (const m of this.mobs.values()) if (m.own === id) m.own = undefined; this.send({ m: 'pl', p: this.looks(p) }); this.toast(`${p.name} left`, undefined, 'join'); this.sleepers(); }
  online() { return [...this.players.values()].filter(p => p.on); }
  /** unreliable per-client movement report */
  state(id: string, s: { x: number; z: number; r: number; a: string; h: number; f: number }) {
    const p = this.players.get(id); if (!p || p.dead || p.down || p.sleep || !isFinite(s.x) || !isFinite(s.z)) return; if (dist(p.x, p.z, s.x, s.z) > 14) return;
    if (p.job && dist(p.x, p.z, s.x, s.z) > .5) { p.job = null; this.send({ m: 'job', j: null }, id); } if (p.fish && dist(p.x, p.z, s.x, s.z) > .6) { p.fish = null; this.send({ m: 'fish', st: 'end' }, id); }
    p.x = s.x; p.z = s.z; p.r = s.r; p.a = String(s.a).slice(0, 10); p.h = clamp(s.h | 0, 0, HOT - 1); p.f = s.f | 0;
  }
  // ---------------------------------------------------------------- helpers
  lvl(p: Player, k: Skill) { return skillLevel(p.skills[k]); }
  xp(p: Player, k: Skill, n: number) { const a = this.lvl(p, k); p.skills[k] += n * (1 + p.kos / 200); const b = this.lvl(p, k); if (b > a) { this.toast(`${SKILLS[k].name} ${b}. ${SKILLS[k].per}`, p.id, 'skill'); this.fx('level', p.x, p.z, { p: p.id }); } this.send({ m: 'skills', s: p.skills }, p.id); }
  rune(id: string) { return this.runes.includes(id); }
  cap(p: Player) { return 60 + (this.rune('uruz') ? 15 : 0); }
  maxStam(p: Player) { return (70 + p.kos * .35 + this.lvl(p, 'endure') * 4) * (p.rest < 20 ? .5 : p.rest < 45 ? .8 : 1) + (p.food > 50 ? 20 : 0); }
  held(p: Player): ItemDef | null { const s = p.inv[p.h]; return s ? ITEMS[s.i] : null; }
  give(p: Player, i: string, n: number, d?: number, force = false) { const w = weight(p.inv), left = !force && w > this.cap(p) * 1.5 ? n : add(p.inv, i, n, d); if (left) { this.dropItem(i, left, p.x + (this.R() - .5), p.z + (this.R() - .5), d, p.id); this.toast('Your pack is full', p.id, 'warn'); } if (left < n) this.send({ m: 'got', i, n: n - left }, p.id); this.dirtyInv.add(p.id); this.bump('got_' + i, n); }
  bump(k: string, n = 1) { this.stats[k] = (this.stats[k] || 0) + n; }
  private wear(p: Player, n = 1) { const s = p.inv[p.h]; if (!s || s.d === undefined) return; s.d -= n; if (s.d <= 0) { const nm = ITEMS[s.i].name; s.n--; if (s.n <= 0) p.inv[p.h] = null; else s.d = ITEMS[s.i].dur; this.toast(`${nm} ${s.i === 'torch' ? 'burned out' : 'broke'}`, p.id, 'warn'); this.fx('break', p.x, p.z); this.dirtyInv.add(p.id); } else if (n >= 1) this.dirtyInv.add(p.id); }
  /** the player's pack plus nearby storage */
  private stores(p: Player): { inv: Slotted[]; s?: Struct; m?: Mob }[] { const l: { inv: Slotted[]; s?: Struct; m?: Mob }[] = [{ inv: p.inv }]; this.st.structsNear(p.x, p.z, 14, s => { if (s.s.inv && s.t !== 'crate' && s.t !== 'backpack') l.push({ inv: s.s.inv, s }); }); for (const m of this.mobs.values()) if (m.inv && dist(m.x, m.z, p.x, p.z) < 14) l.push({ inv: m.inv, m }); return l; }
  private has(p: Player, cost: Record<string, number>) { const l = this.stores(p); return Object.entries(cost).every(([i, n]) => l.reduce((a, s) => a + count(s.inv, i), 0) >= n); }
  private pay(p: Player, cost: Record<string, number>) { const l = this.stores(p); for (const [i, n0] of Object.entries(cost)) { let n = n0; for (const s of l) { if (!n) break; const b = n; n = take(s.inv, i, n); if (n !== b) { if (s.s) this.upd(s.s); if (s.m) this.send({ m: 'cont', id: 'e' + s.m.id, inv: s.m.inv }); } } } this.dirtyInv.add(p.id); }
  station(p: Player, at: string) { if (!at) return true; let ok = false; this.st.structsNear(p.x, p.z, 4.8, s => { const d = BUILD[s.t]; if (d.station === at && (at !== 'fire' || s.s.lit)) ok = true; }); if (at === 'fire') this.st.structsNear(p.x, p.z, 7, s => { if (s.t === 'varde' && s.s.lit) ok = true; }); return ok; }
  private near(p: Player, x: number, z: number, r = 3.4) { return dist(p.x, p.z, x, z) <= r; }

  // ---------------------------------------------------------------- commands
  cmd(id: string, c: Cmd) {
    const p = this.players.get(id); if (!p || !c) return; if (c.c === 'chat') { const x = String(c.x || '').slice(0, 160).trim(); if (x) this.send({ m: 'chat', id, name: p.name, x }); return; } if (c.c === 'ping') { if (isFinite(c.x) && isFinite(c.z)) this.send({ m: 'ping', id, x: +c.x, z: +c.z }); return; }
    if (c.c === 'respawn') return this.respawn(p); if (p.dead || p.down) return; if (p.sleep && c.c !== 'wake') return; const f = (this as any)['c_' + c.c]; if (typeof f === 'function') f.call(this, p, c);
  }
  c_swing(p: Player, c: Cmd) {
    if (this.clock < p.cd - .08) return; const def = this.held(p), tool = def?.tool, reach = tool === 'spear' ? 3.1 : 2.15, arc = tool === 'spear' ? .5 : 1.15, a = +c.a || 0; p.cd = this.clock + (tool === 'pick' ? .6 : .48);
    const cost = tool === 'axe' || tool === 'pick' ? 4.2 : 5; const tired = p.stam < cost; p.stam = Math.max(0, p.stam - cost);
    let best: Mob | null = null, bd = 9; for (const m of this.mobs.values()) { if (m.st === 'dead' || MOBS[m.k].mood === 'none') continue; const d = dist(p.x, p.z, m.x, m.z) - MOBS[m.k].r; if (d < reach && d < bd && Math.abs(wrapPi(Math.atan2(m.x - p.x, m.z - p.z) - a)) < arc + (d < .5 ? .6 : 0)) { best = m; bd = d; } }
    if (best) { let dm = (def?.dmg ?? 4) * (1 + this.lvl(p, 'hunt') * .06) * (tired ? .5 : 1) * (.9 + this.R() * .2) * (this.rune('uruz') ? 1.1 : 1); if (best.k === 'troll' && tool === 'torch') dm *= 4; this.hurtMob(best, dm, p, a); if (tool === 'torch' && best.k !== 'troll') { best.st = 'flee'; best.tm = 2.5; } if (def?.dur) this.wear(p); return; }
    if (c.sid) { const s = this.st.structs.get(c.sid); if (s && this.near(p, s.x, s.z, 4) && tool === 'hammer') { const d = BUILD[s.t], mx = d.hp * (1 + this.lvl(p, 'build') * .05); if (s.hp < mx) { s.hp = Math.min(mx, s.hp + 45); this.fx('hammer', s.x, s.z); this.upd(s); this.wear(p); this.xp(p, 'build', .5); } } return; }
    const n = this.world.nodes[c.id]; if (!n || this.st.gone(n.id) || !this.near(p, n.x, n.z, 2.9 + NODES[n.k].r)) return; const d = NODES[n.k];
    if (d.tool && tool !== d.tool) { this.fx('thud', n.x, n.z); if (!p.warned['tool' + d.tool] || this.clock - p.warned['tool' + d.tool] > 6) { p.warned['tool' + d.tool] = this.clock; this.toast(d.tool === 'axe' ? 'You need an axe for this' : 'You need a pick for this', p.id, 'warn'); } return; }
    let pw = (def?.power ?? 5) * (1 + this.lvl(p, d.skill) * .07) * (tired ? .55 : 1) * (this.rune('uruz') ? 1.1 : 1); const cur = this.st.nodes.get(n.id), e: any = cur || {};
    if (d.tree && e.last && e.last !== p.id && this.clock - e.lt < 3) { pw *= 1.6; this.fx('rhythm', n.x, n.z); } e.last = p.id; e.lt = this.clock;
    e.hp = (e.hp ?? d.hp * n.s) - pw; this.st.nodes.set(n.id, e); this.wear(p); this.fx(d.tree ? 'chop' : 'mine', n.x, n.z, { id: n.id, a, k: n.k }); this.xp(p, d.skill, .6);
    if (e.hp <= 0) this.breakNode(n, p); else this.send({ m: 'node', id: n.id, d: { hp: r1(e.hp) } });
  }
  private breakNode(n: Node, p: Player) {
    const d = NODES[n.k]; this.st.nodes.set(n.id, { gone: this.t + d.respawn }); this.send({ m: 'node', id: n.id, d: { gone: this.t + d.respawn } }); this.xp(p, d.skill, d.tree ? 6 : 4); this.bump('n_' + n.k); if (d.tree) this.bump('trees');
    if (d.tree) { const a = Math.atan2(n.x - p.x, n.z - p.z) + (this.R() - .5) * .5; this.send({ m: 'fall', id: n.id, a: r2(a) }); this.falling.push({ id: n.id, a, at: this.clock + 1.55, x: n.x, z: n.z, by: p.id }); }
    else for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { const c = lo + Math.floor(this.R() * (hi - lo + 1)); if (d.tool) for (let q = c; q > 0; q -= 4) this.dropItem(i, Math.min(4, q), n.x + (this.R() - .5) * 2.4, n.z + (this.R() - .5) * 2.4); else this.give(p, i, c + (d.skill === 'fish' && this.R() < this.lvl(p, 'fish') * .06 ? 1 : 0)); }
  }
  private land(f: { id: number; a: number; x: number; z: number; by: string }) {
    const n = this.world.nodes[f.id], d = NODES[n.k], L = 5.5 * n.s, sx = Math.sin(f.a), sz = Math.cos(f.a); this.fx('crash', f.x + sx * L * .6, f.z + sz * L * .6, { a: f.a });
    for (const m of this.mobs.values()) if (m.st !== 'dead' && MOBS[m.k].mood !== 'none' && segDist(m.x, m.z, f.x, f.z, f.x + sx * L, f.z + sz * L)[0] < 1) this.hurtMob(m, 70, this.players.get(f.by), f.a);
    for (const p of this.online()) if (!p.dead && segDist(p.x, p.z, f.x + sx, f.z + sz, f.x + sx * L, f.z + sz * L)[0] < .75) this.hurt(p, 28, 'a falling tree');
    for (let i = 0; i < (d.logs || 0); i++) { const k = 1.4 + i * 1.7; this.dropItem('log', 1, f.x + sx * k, f.z + sz * k); }
    for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { const k = 1 + this.R() * L * .8; this.dropItem(i, lo + Math.floor(this.R() * (hi - lo + 1)), f.x + sx * k + (this.R() - .5) * 1.6, f.z + sz * k + (this.R() - .5) * 1.6); }
  }
  c_shoot(p: Player, c: Cmd) {
    const s = p.inv[p.h]; if (!s || ITEMS[s.i].tool !== 'bow' || this.clock < p.cd - .1) return; if (!count(p.inv, 'arrow')) return this.toast('No arrows', p.id, 'warn'); const pow = clamp(+c.pow || 0, .25, 1), a = +c.a || 0; take(p.inv, 'arrow', 1); this.dirtyInv.add(p.id); p.cd = this.clock + .4; p.stam = Math.max(0, p.stam - 5);
    const v = 14 + 18 * pow; this.arrows.push({ x: p.x + Math.sin(a) * .5, z: p.z + Math.cos(a) * .5, vx: Math.sin(a) * v, vz: Math.cos(a) * v, life: .35 + .6 * pow, dmg: ITEMS[s.i].dmg! * (.35 + .65 * pow) * (1 + this.lvl(p, 'hunt') * .06), by: p.id }); this.fx('arrow', p.x, p.z, { a: r2(a), v, l: .35 + .6 * pow }); this.wear(p);
  }
  c_use(p: Player, c: Cmd) {
    if (c.k === 'node') { const n = this.world.nodes[c.id]; if (!n || this.st.gone(n.id) || !this.near(p, n.x, n.z)) return; if (NODES[n.k].tool) return; this.fx('pick', n.x, n.z, { k: n.k }); this.breakNode(n, p); return; }
    if (c.k === 'item') { const g = this.st.items.get(c.id); if (g && this.near(p, g.x, g.z)) this.pickup(p, g); return; }
    if (c.k === 'mob') {
      const m = this.mobs.get(c.id); if (!m || !this.near(p, m.x, m.z, 4)) return;
      if (m.k === 'sled') { if (c.alt) { const l = this.stores(p); void l; this.send({ m: 'open', id: 'e' + m.id, inv: m.inv, name: 'Pulk sled' }, p.id); } else if (m.own === p.id) { m.own = undefined; this.fx('drop', m.x, m.z); } else if (!m.own) { for (const q of this.mobs.values()) if (q.own === p.id) q.own = undefined; m.own = p.id; this.fx('drop', m.x, m.z); } }
      if (m.k === 'sami') { this.bump('ailu'); this.send({ m: 'trade', line: this.ailu() }, p.id); m.an = 'wave'; m.tm = 1.4; } return;
    }
    if (c.k === 'player') { const q = this.players.get(c.id); if (q && q.down && this.near(p, q.x, q.z)) { q.down = 0; q.hp = 30; q.warm = Math.max(q.warm, 30); this.toast(`${p.name} pulled ${q.name} back to their feet`); this.fx('revive', q.x, q.z); this.xp(p, 'endure', 15); } return; }
    if (c.k === 'ice') return this.cutHole(p, +c.x, +c.z);
    const s = this.st.structs.get(c.id); if (!s || !this.near(p, s.x, s.z, 4)) return; const d = BUILD[s.t];
    if (d.fire) return this.useFire(p, s, c);
    switch (s.t) {
      case 'wall_door': s.s.open = !s.s.open; this.fx('door', s.x, s.z); this.upd(s); break;
      case 'bedroll': case 'bed': this.sleep(p, s); break;
      case 'icehole': this.startFish(p, s); break;
      case 'runestone': if (!this.runes.includes(s.s.rune)) { this.runes.push(s.s.rune); const r = RUNES.find(q => q.id === s.s.rune)!; this.send({ m: 'rune', id: r.id }); this.toast(`${r.name}. ${r.fx}`, undefined, 'rune'); this.fx('rune', s.x, s.z); this.dirtyInv.add(p.id); for (const q of this.online()) this.xp(q, 'endure', 20); } break;
      case 'page': if (!this.lore.includes(s.s.n)) this.lore.push(s.s.n); this.send({ m: 'lore', n: s.s.n }); this.removeStruct(s); break;
      case 'gift': { const l = this.loot('gift', 8); for (const q of l) if (q) this.give(p, q.i, q.n, q.d); this.fx('gift', s.x, s.z); this.removeStruct(s); break; }
      case 'varde': this.useVarde(p, s); break;
      case 'dryingrack': this.useRack(p, s); break;
      case 'snare': if (s.s.full) { s.s.full = false; this.give(p, 'meat', 1); this.give(p, 'hide', 1); this.bump('game'); this.xp(p, 'hunt', 8); this.upd(s); } else this.toast('Empty. Hares move at night, far from noise', p.id); break;
      case 'barometer': { const h = stormIn(this.seed, this.t); this.toast(h < 0 ? 'High pressure. No storm within the day.' : h === 0 ? 'The needle lies on the floor. This is the storm.' : `Falling. Storm in about ${Math.max(1, Math.round(h))} hours.`, p.id, 'info'); break; }
      case 'fiddle': this.fx('music', s.x, s.z, { p: p.id }); for (const q of this.online()) if (this.near(q, s.x, s.z, 10)) q.kos = Math.min(100, q.kos + 12); break;
      default: if (s.s.inv) this.send({ m: 'open', id: 's' + s.id, inv: s.s.inv, name: d.name }, p.id);
    }
  }
  private ailu() {
    const h = stormIn(this.seed, this.t), d = dayOf(this.t), L = ['Come in from the wind. Sit. What have you to trade?', 'The herd knows before we do. When they turn their tails to the west, find a roof.', 'Skis, friend. A man on foot in deep snow is a man standing still.', 'Do not cross new ice on foot. Dark ice is thin ice.', 'There are four varder on the heights. My grandfather saw them all burning, once.', 'The big one in the hills walks when there is no sun. Stone and fire, that is what it understands.', 'You smell of smoke. Good. That means you are alive.'];
    if (h > 0 && h < 14) return `Weather is coming. ${Math.round(h)} hours, no more. Be under a roof.`; if (TROLL_NIGHTS.includes(d - 1)) return 'Stay near a big fire tonight. The ground has been talking.'; if (d === JUL + 1) return 'Good yule. Tonight even the wolves keep the peace.'; return L[d % L.length];
  }
  private useFire(p: Player, s: Struct, c: Cmd) {
    const d = BUILD[s.t].fire!, st = s.s;
    if (st.ever) return; let item: string | undefined = c.item; const l = this.stores(p);
    if (!item) for (const i of ['firewood', 'stick', 'log', 'coal', 'plank', 'resin', 'tallow']) if (l.some(q => count(q.inv, i))) { item = i; break; }
    const lit = () => { if (st.lit) return true; if ((st.emb || 0) > 0) { st.lit = true; st.emb = 0; this.fx('ignite', s.x, s.z); return true; } if ((st.fuel || 0) <= 0) return false; const t = p.inv[p.h]?.i; const tinder = t === 'torch' ? '' : ['bark', 'resin', 'tallow'].find(i => l.some(q => count(q.inv, i))); if (tinder === undefined) { this.toast('You need tinder: birch bark or resin, or a burning torch', p.id, 'warn'); return false; } if (tinder) this.pay(p, { [tinder]: 1 }); st.lit = true; this.fx('ignite', s.x, s.z); this.bump('fires'); if (s.t === 'campfire') this.bump('campfire'); return true; };
    if (!st.lit && (st.fuel || 0) > 0 && !c.item) { lit(); return this.upd(s); }
    if (!item || !ITEMS[item]?.fuel) return this.toast('Nothing to burn. Sticks, firewood, logs or coal', p.id, 'warn'); if ((st.fuel || 0) + ITEMS[item].fuel! * .4 > d.max) return this.toast('It cannot take more', p.id);
    const n = Math.max(1, Math.min(c.many ? 99 : 1, Math.floor((d.max - (st.fuel || 0)) / ITEMS[item].fuel! + .6), l.reduce((a, q) => a + count(q.inv, item!), 0))); if (!this.has(p, { [item]: n })) return; this.pay(p, { [item]: n }); st.fuel = Math.min(d.max, (st.fuel || 0) + ITEMS[item].fuel! * n); this.fx('fuel', s.x, s.z); if (!st.lit) lit(); this.upd(s);
  }
  private useVarde(p: Player, s: Struct) {
    if (s.s.lit) return this.toast('It burns for all the coast to see', p.id); const nl = 8 - s.s.wood, nr = 2 - s.s.resin; let did = false; const l = this.stores(p), c = (i: string) => l.reduce((a, q) => a + count(q.inv, i), 0);
    if (nl > 0) { const n = Math.min(nl, c('log')); if (n) { this.pay(p, { log: n }); s.s.wood += n; did = true; } } if (nr > 0) { const n = Math.min(nr, c('resin')); if (n) { this.pay(p, { resin: n }); s.s.resin += n; did = true; } }
    if (s.s.wood >= 8 && s.s.resin >= 2) { s.s.lit = true; this.upd(s); this.fx('varde', s.x, s.z, { n: s.s.n }); const n = this.vardes; this.toast(n === 4 ? 'All four varder burn. The whole coast knows someone lived.' : `The varde burns. ${n} of 4. The winter draws back a little.`, undefined, 'rune'); for (const q of this.online()) this.xp(q, 'endure', 40); return; }
    if (did) { this.fx('fuel', s.x, s.z); this.upd(s); } this.toast(`Varde: ${s.s.wood}/8 logs, ${s.s.resin}/2 resin`, p.id, 'info');
  }
  private useRack(p: Player, s: Struct) {
    const h: { i: string; t: number }[] = s.s.h || (s.s.h = []); const done = h.filter(q => this.t >= q.t); if (done.length) { for (const q of done) this.give(p, q.i === 'fish' ? 'dfish' : 'dmeat', 1 + (this.R() < this.lvl(p, 'fish') * .06 ? 1 : 0)); s.s.h = h.filter(q => this.t < q.t); this.xp(p, 'fish', 3 * done.length); this.upd(s); return; }
    let n = 0; while (h.length < 8) { const i = count(p.inv, 'fish') ? 'fish' : count(p.inv, 'meat') ? 'meat' : ''; if (!i) break; take(p.inv, i, 1); h.push({ i, t: this.t + .8 }); n++; } if (n) { this.dirtyInv.add(p.id); this.fx('drop', s.x, s.z); this.upd(s); } else this.toast(h.length ? `Drying. Ready in ${Math.max(1, Math.round((h[0].t - this.t) * 24))} hours` : 'Bring raw meat or fish', p.id);
  }
  private cutHole(p: Player, x: number, z: number) {
    if (!isFinite(x) || !this.near(p, x, z, 3)) return; const tl = this.held(p)?.tool; if (tl !== 'axe' && tl !== 'pick') return; if (!this.st.onIce(x, z)) return; if (this.world.ice(x, z, this.t) < .7) return this.toast('Too thin here to stand and cut', p.id, 'warn'); let near = false; this.st.structsNear(x, z, 3, s => { if (s.t === 'icehole') near = true; }); if (near) return;
    this.addStruct('icehole', x, z, 0, { die: this.t + 1.2, n: 4 + Math.floor(this.R() * 4) }); this.fx('mine', x, z, { k: 'ice' }); this.wear(p, 3);
  }
  private startFish(p: Player, s: Struct) { if (this.held(p)?.tool !== 'rod') return this.toast('Hold an ice-fishing rod', p.id, 'warn'); if (s.s.n <= 0) return this.toast('Nothing left down there. Cut another hole', p.id); const lv = this.lvl(p, 'fish'); p.fish = { id: s.id, at: this.clock + (3 + this.R() * 9) * (1 - lv * .04), t: 0 }; this.send({ m: 'fish', st: 'wait', x: s.x, z: s.z }, p.id); }
  c_fish(p: Player, c: Cmd) {
    if (!p.fish) return; const s = this.st.structs.get(p.fish.id); if (c.st === 'stop' || !s) { p.fish = null; return; }
    if (c.st === 'lost') { this.toast('It got away', p.id); this.wear(p, 1); p.fish = null; return; }
    if (c.st === 'land' && p.fish.t) { const sea = s.x < -150, big = this.R() < .16 + this.lvl(p, 'fish') * .03, n = (big ? 3 : 1) + (this.R() < this.lvl(p, 'fish') * .06 ? 1 : 0); s.s.n--; this.give(p, 'fish', n); this.toast(big ? (sea ? 'A great skrei cod!' : 'A lake trout as long as your arm!') : sea ? 'Cod' : 'Arctic char', p.id, 'good'); this.bump('game'); this.bump('fish'); this.xp(p, 'fish', big ? 18 : 9); this.wear(p, 2); p.fish = null; }
  }
  c_craft(p: Player, c: Cmd) { const r = RECIPES.find(q => q.id === c.r); if (!r) return; if (!this.canCraft(p, r.id, true)) return; p.job = { r: r.id, t: 0, n: clamp(c.n | 0, 1, 20) }; this.send({ m: 'job', j: { r: r.id, d: r.t, n: p.job.n } }, p.id); }
  c_stop(p: Player) { p.job = null; p.fish = null; this.send({ m: 'job', j: null }, p.id); }
  private canCraft(p: Player, id: string, tell = false) {
    const r = RECIPES.find(q => q.id === id)!; const no = (x: string) => { if (tell) this.toast(x, p.id, 'warn'); return false; };
    if (!this.station(p, r.at)) return no(r.at === 'fire' ? 'You need a burning fire' : `You need a ${r.at === 'chop' ? 'chopping block' : r.at}`); if (r.needTool && !p.inv.some(s => s && ITEMS[s.i].tool === r.needTool)) return no(`You need an ${r.needTool}`); if (!this.has(p, r.in)) return no('Missing materials');
    const t = p.inv.map(s => s ? { ...s } : null); for (const [i, n] of Object.entries(r.in)) take(t, i, n); if (add(t, r.out, r.n)) return no('No room in your pack'); return true;
  }
  private finishCraft(p: Player) {
    const j = p.job!, r = RECIPES.find(q => q.id === j.r)!; if (!this.canCraft(p, r.id, true)) { p.job = null; this.send({ m: 'job', j: null }, p.id); return; } this.pay(p, r.in); let n = r.n; if (r.cat === 'Food' && this.R() < this.lvl(p, 'fish') * .05) n++; this.give(p, r.out, n, undefined, true); this.bump('c_' + r.out, n); this.xp(p, r.cat === 'Food' ? 'fish' : 'build', r.cat === 'Food' ? 3 : 2.5); this.fx('craft', p.x, p.z, { i: r.out });
    if (['ironaxe', 'ironpick', 'ironspear'].includes(r.out)) this.bump('irontool'); j.n--; j.t = 0; if (j.n <= 0 || !this.canCraft(p, r.id)) p.job = null; this.send({ m: 'job', j: p.job ? { r: r.id, d: r.t, n: p.job.n } : null }, p.id);
  }
  c_build(p: Player, c: Cmd) {
    const d = BUILD[c.b]; if (!d || d.hidden || !this.near(p, +c.x, +c.z, 9)) return; const pl = this.st.place(c.b, +c.x, +c.z, (c.r | 0) & 7); if (!pl.ok) return this.toast(pl.why || 'Cannot build here', p.id, 'warn'); if (!this.has(p, d.cost)) return this.toast('Missing materials', p.id, 'warn');
    if (BUILD[c.b].kind !== 'wall') for (const q of this.online()) if (d.kind === 'free' && d.box![0] > .1 && dist(q.x, q.z, pl.x, pl.z) < Math.min(...d.box!) * .8 + .1) return this.toast('Someone is standing there', p.id, 'warn');
    this.pay(p, d.cost); this.bump('b_' + c.b); this.xp(p, 'build', 3); this.fx('build', pl.x, pl.z, { b: c.b });
    if (d.kind === 'entity') { this.spawn('sled', pl.x, pl.z, { r: pl.r, inv: Array(20).fill(null), keep: true }); return; }
    const s: any = {}; if (d.inv) s.inv = Array(d.inv).fill(null); if (d.fire) { s.fuel = 0; s.lit = false; } if (c.b === 'porridge') s.full = true; if (c.b === 'snare') s.at = this.t; const o = this.addStruct(c.b, pl.x, pl.z, pl.r, s, true); o.y = r2(pl.y); o.hp = d.hp * (1 + this.lvl(p, 'build') * .05); this.send({ m: 'st', s: o }); this.st.version++;
    if (d.kind === 'edge' || d.kind === 'cell') for (const q of this.online()) { const [x, z] = this.st.collide(q.x, q.z, .3); if (dist(x, z, q.x, q.z) > .05) { q.x = x; q.z = z; this.send({ m: 'warp', x, z, soft: 1 }, q.id); } }
  }
  c_demolish(p: Player, c: Cmd) {
    if (c.k === 'mob') { const m = this.mobs.get(c.id); if (m?.k === 'sled' && this.near(p, m.x, m.z, 5)) { if (m.inv!.some(Boolean)) return this.toast('Empty it first', p.id, 'warn'); this.mobs.delete(m.id); this.give(p, 'log', 2); } return; }
    const s = this.st.structs.get(c.id); if (!s || !this.near(p, s.x, s.z, 9)) return; const d = BUILD[s.t]; if (d.hidden || s.s.ever) return this.toast('Leave it be', p.id); if (s.s.inv?.some(Boolean)) return this.toast('Empty it first', p.id, 'warn');
    if (d.kind === 'cell' && s.t !== 'roof') { let on = this.st.roofs.has(ck(cellOf(s.x), cellOf(s.z))); for (let e = 0; e < 4; e++) { const w = this.st.side(cellOf(s.x), cellOf(s.z), e); if (w && isWall(w.t)) { const o = this.st.floorAt(s.x + [0, 2, 0, -2][e], s.z + [-2, 0, 2, 0][e]); if (!o) on = true; } } if (on) return this.toast('Take down what stands on it first', p.id, 'warn'); }
    this.ruin(s, .6, p); this.fx('demolish', s.x, s.z);
  }
  private ruin(s: Struct, refund: number, p?: Player) { const d = BUILD[s.t]; if (refund) for (const [i, n] of Object.entries(d.cost)) { const k = Math.floor(n * refund + .35); if (k) { if (p) this.give(p, i, k); else this.dropItem(i, k, s.x + this.R() - .5, s.z + this.R() - .5); } } if (s.s.inv) for (const q of s.s.inv) if (q) this.dropItem(q.i, q.n, s.x + this.R() - .5, s.z + this.R() - .5, q.d); this.removeStruct(s); if (isWall(s.t)) this.st.structsNear(s.x, s.z, 1, q => { if (BUILD[q.t].kind === 'wall' && dist(q.x, q.z, s.x, s.z) < .75) setTimeout0.push(() => this.ruin(q, refund, p)); }); while (setTimeout0.length) setTimeout0.pop()!(); }
  private container(p: Player, id: string): { inv: Slotted[]; s?: Struct; m?: Mob } | null { if (id === 'i') return { inv: p.inv }; const n = +id.slice(1); if (id[0] === 's') { const s = this.st.structs.get(n); return s?.s.inv && this.near(p, s.x, s.z, 5) ? { inv: s.s.inv, s } : null; } if (id[0] === 'e') { const m = this.mobs.get(n); return m?.inv && this.near(p, m.x, m.z, 5) ? { inv: m.inv, m } : null; } return null; }
  private touched(p: Player, c: { s?: Struct; m?: Mob }) { if (c.s) { if ((c.s.t === 'backpack') && !c.s.s.inv.some(Boolean)) this.removeStruct(c.s); else this.upd(c.s); } else if (c.m) this.send({ m: 'cont', id: 'e' + c.m.id, inv: c.m.inv }); this.dirtyInv.add(p.id); }
  c_move(p: Player, c: Cmd) { // drag one slot onto another
    const A = this.container(p, String(c.a)), B = this.container(p, String(c.b)); if (!A || !B) return; const i = c.i | 0, j = c.j | 0; if (i < 0 || j < 0 || i >= A.inv.length || j >= B.inv.length || (A.inv === B.inv && i === j)) return; const s = A.inv[i], d = B.inv[j]; if (!s) return; const n = clamp(c.n ? c.n | 0 : s.n, 1, s.n), def = ITEMS[s.i];
    if (!d) { if (n === s.n) { B.inv[j] = s; A.inv[i] = null; } else { B.inv[j] = { ...s, n }; s.n -= n; } } else if (d.i === s.i && def.stack > 1) { const k = Math.min(n, def.stack - d.n); d.n += k; s.n -= k; if (!s.n) A.inv[i] = null; } else if (n === s.n) { A.inv[i] = d; B.inv[j] = s; } this.touched(p, A); if (B.inv !== A.inv) this.touched(p, B);
  }
  c_quick(p: Player, c: Cmd) { const A = this.container(p, String(c.a)), B = this.container(p, String(c.b)); if (!A || !B) return; const s = A.inv[c.i | 0]; if (!s) return; const left = add(B.inv, s.i, s.n, s.d); if (left) s.n = left; else A.inv[c.i | 0] = null; this.touched(p, A); this.touched(p, B); }
  c_stash(p: Player, c: Cmd) { const B = this.container(p, String(c.b)); if (!B) return; for (let i = HOT; i < p.inv.length; i++) { const s = p.inv[i]; if (!s) continue; if (c.same && !count(B.inv, s.i)) continue; const l = add(B.inv, s.i, s.n, s.d); if (l) s.n = l; else p.inv[i] = null; } this.touched(p, B); }
  c_loot(p: Player, c: Cmd) { const A = this.container(p, String(c.a)); if (!A) return; for (let i = 0; i < A.inv.length; i++) { const s = A.inv[i]; if (!s) continue; const l = add(p.inv, s.i, s.n, s.d); if (l) s.n = l; else A.inv[i] = null; } this.touched(p, A); }
  c_drop(p: Player, c: Cmd) { const s = p.inv[c.i | 0]; if (!s) return; const n = clamp(c.n ? c.n | 0 : s.n, 1, s.n); this.dropItem(s.i, n, p.x + Math.sin(p.r) * 1.3, p.z + Math.cos(p.r) * 1.3, s.d, p.id); s.n -= n; if (!s.n) p.inv[c.i | 0] = null; this.dirtyInv.add(p.id); this.fx('drop', p.x, p.z); }
  c_unequip(p: Player, c: Cmd) { const e = c.e as Slot; if (!EQUIP.includes(e)) return; const s = p.eq[e]; if (!s) return; if (add(p.inv, s.i, 1, s.d)) return this.toast('No room in your pack', p.id, 'warn'); p.eq[e] = null; this.dirtyInv.add(p.id); this.send({ m: 'pl', p: this.looks(p) }); }
  c_item(p: Player, c: Cmd) { // eat, drink, wear
    const i = c.i | 0, s = p.inv[i]; if (!s) return; const d = ITEMS[s.i];
    if (d.wear) { const old = p.eq[d.wear]; p.eq[d.wear] = s; p.inv[i] = old; this.dirtyInv.add(p.id); this.send({ m: 'pl', p: this.looks(p) }); this.fx('cloth', p.x, p.z); return; }
    if (!d.food && !d.water && !d.hp && !d.rest) return; if (d.food && !d.water && !d.hp && !d.rest && p.food > 97) return this.toast('You are full', p.id);
    p.food = Math.min(100, p.food + (d.food || 0)); p.water = Math.min(100, p.water + (d.water || 0)); p.hp = Math.min(100, p.hp + (d.hp || 0)); p.rest = Math.min(100, p.rest + (d.rest || 0)); p.heat = Math.max(p.heat, d.heat || 0); p.kos = Math.min(100, p.kos + (d.cozy || 0)); if (d.heat) p.warm = Math.min(100, p.warm + 6);
    if (d.risk && this.R() < d.risk) { this.hurt(p, 9, 'raw food', true); p.water = Math.max(0, p.water - 14); this.toast('Your stomach turns. Cook it next time', p.id, 'warn'); } s.n--; if (!s.n) p.inv[i] = null; this.dirtyInv.add(p.id); this.bump('ate_' + s.i); if (d.water && d.heat) this.bump('drank'); this.fx(d.water && !d.food ? 'sip' : 'eat', p.x, p.z, { p: p.id });
  }
  c_snow(p: Player) { if (this.st.floorAt(p.x, p.z)) return; p.water = Math.min(100, p.water + 7); p.warm = Math.max(0, p.warm - 5); this.fx('snow', p.x, p.z); }
  c_trade(p: Player, c: Cmd) { const t = TRADES[c.i | 0]; if (!t) return; let ok = false; for (const m of this.mobs.values()) if (m.k === 'sami' && this.near(p, m.x, m.z, 6)) ok = true; if (!ok) return; if (count(p.inv, t.give[0]) < t.give[1]) return this.toast('You do not have enough', p.id, 'warn'); take(p.inv, t.give[0], t.give[1]); this.give(p, t.get[0], t.get[1]); this.bump('trades'); this.fx('trade', p.x, p.z); }
  c_wake(p: Player) { this.wake(p); }
  private sleep(p: Player, s: Struct) { let taken = false; for (const q of this.players.values()) if (q !== p && q.sleep === s.id) taken = true; if (taken) return this.toast('Someone sleeps here', p.id); if (p.rest > 82 && !isNight(this.t)) return this.toast('You are not tired', p.id); if (p.warm < 12) return this.toast('You are too cold to sleep. Get warm first', p.id, 'warn'); for (const m of this.mobs.values()) if (m.tgt === p.id && MOBS[m.k].dmg && m.st !== 'dead' && dist(m.x, m.z, p.x, p.z) < 18) return this.toast('Not while something hunts you', p.id, 'warn'); p.sleep = s.id; p.bed = { x: p.x, z: p.z }; p.slept = this.t; p.job = null; this.send({ m: 'sleep', on: 1, x: s.x, z: s.z, r: s.r, y: s.y }, p.id); this.sleepers(); }
  wake(p: Player) { if (!p.sleep) return; const s = this.st.structs.get(p.sleep); p.sleep = 0; if (this.t - p.slept > .16) this.bump('slept'); if (s) { const [x, z] = this.st.collide(s.x + Math.cos(s.r) * 1.1, s.z - Math.sin(s.r) * 1.1, .3); p.x = x; p.z = z; } this.send({ m: 'sleep', on: 0, x: p.x, z: p.z }, p.id); this.sleepers(); }
  private sleepers() { const o = this.online().filter(p => !p.dead), n = o.filter(p => p.sleep).length; this.speed = n && n === o.length ? 14 : 1; this.send({ m: 'sleepers', n, of: o.length }); }
  private pickup(p: Player, g: Ground) { if (weight(p.inv) > this.cap(p) * 1.5) return this.toast('You cannot carry more. Build a sled', p.id, 'warn'); const left = add(p.inv, g.i, g.n, g.d); if (left === g.n) return this.toast('Your pack is full', p.id, 'warn'); this.send({ m: 'got', i: g.i, n: g.n - left }, p.id); this.bump('got_' + g.i, g.n - left); this.dirtyInv.add(p.id); if (left) { g.n = left; this.send({ m: 'it', g }); } else { this.st.items.delete(g.id); this.send({ m: 'ix', id: g.id, p: p.id }); } }

  // ---------------------------------------------------------------- damage
  hurt(p: Player, n: number, why: string, quiet = false) {
    if (p.dead || p.down || !p.on) return; if (!quiet && p.f & F.dodge) { this.fx('dodge', p.x, p.z); return; } n *= (why === 'cold' || why === 'hunger' || why === 'thirst' ? 1 : this.D.dmg) * (this.rune('algiz') && !quiet ? .8 : 1); p.hp -= n; if (!quiet) { p.hurt = this.clock; this.fx('hurt', p.x, p.z, { p: p.id, n: Math.round(n) }); if (p.sleep) this.wake(p); if (p.job) { p.job = null; this.send({ m: 'job', j: null }, p.id); } }
    if (p.hp <= 0) { p.hp = 0; p.sleep = 0; p.job = null; p.fish = null; const mates = this.online().some(q => q !== p && !q.dead && !q.down); if (mates) { p.down = 60; this.toast(`${p.name} is down! Reach them within a minute`, undefined, 'warn'); this.send({ m: 'down', why }, p.id); } else this.die(p, why); this.sleepers(); }
  }
  private die(p: Player, why: string) {
    p.dead = true; p.down = 0; this.bump('deaths'); const inv = p.inv.filter(Boolean); if (inv.length) { const s: Slotted[] = Array(32).fill(null); inv.forEach((q, i) => s[i] = q); let { x, z } = p; if (this.st.onIce(x, z) && this.world.ice(x, z, this.t) < .5) { x = p.safe.x; z = p.safe.z; } this.addStruct('backpack', x, z, p.r, { inv: s, name: p.name }); } p.inv = Array(INV).fill(null); this.dirtyInv.add(p.id);
    const perma = this.D.perma && !this.online().some(q => !q.dead); if (perma) this.over = true; this.send({ m: 'dead', why, day: dayOf(this.t), perma, stats: this.stats }, p.id); this.toast(`${p.name} was lost to ${why}`, undefined, 'warn'); for (const m of this.mobs.values()) if (m.own === p.id) m.own = undefined; this.sleepers();
  }
  private respawn(p: Player) { if (!p.dead || this.over) return; const b = p.bed || this.world.start; p.dead = false; p.x = b.x; p.z = b.z; p.hp = 65; p.warm = 70; p.food = Math.max(45, p.food); p.water = Math.max(45, p.water); p.rest = Math.max(50, p.rest); p.wet = 0; p.crack = 0; p.heat = 60; add(p.inv, 'torch', 1); add(p.inv, 'bark', 1); this.dirtyInv.add(p.id); this.send({ m: 'warp', x: p.x, z: p.z, alive: 1 }, p.id); this.sleepers(); }
  hurtMob(m: Mob, n: number, p?: Player, a = 0) {
    const d = MOBS[m.k]; if (m.st === 'dead') return; m.hp -= n; m.hit = true; this.fx('hit', m.x, m.z, { id: m.id, k: m.k, n: Math.round(n) }); if (m.st === 'sleep') { m.st = 'warn'; m.tm = 1; this.fx('roar', m.x, m.z, { k: m.k }); } if (p) m.tgt = p.id; if (m.k === 'wolf' && ['wind', 'strike', 'recover'].includes(m.st)) { m.st = 'recover'; m.tm = .75; (m as any).bit = false; m.cd = Math.max(m.cd, 1.6); } if (m.k !== 'troll') { [m.x, m.z] = this.st.move(m.x, m.z, Math.sin(a) * .35, Math.cos(a) * .35, d.r, true); }
    if (d.mood === 'flee') { m.st = 'flee'; m.tm = 6; this.alarm(m); } else if (d.mood === 'charge' && !['warn', 'wind', 'strike'].includes(m.st)) m.st = 'chase';
    if (m.hp <= 0) { m.st = 'dead'; m.an = 'die'; m.tm = 1.5; this.fx('die', m.x, m.z, { k: m.k }); this.bump('k_' + m.k); if (m.k !== 'wolf' && m.k !== 'troll') this.bump('game'); const knife = p && p.inv.some(s => s && ITEMS[s.i].tool === 'knife'); if (p) this.xp(p, 'hunt', d.xp); for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { let c = lo + Math.floor(this.R() * (hi - lo + 1)); if (knife && (i === 'meat' || i === 'hide')) c = Math.ceil(c * 1.35); for (let q = c; q > 0; q -= 3) this.dropItem(i, Math.min(3, q), m.x + (this.R() - .5) * 1.8, m.z + (this.R() - .5) * 1.8); }
      if (m.k === 'wolf') { const l = [...this.mobs.values()].filter(q => q.k === 'wolf' && q.pack === m.pack && q.st !== 'dead'); if (l.length <= (m.n || 2) / 2) for (const q of l) { q.st = 'flee'; q.tm = 20; q.n = -1; } } if (m.k === 'troll') this.toast('The troll falls. The hills are quiet.', undefined, 'rune'); }
  }
  private alarm(m: Mob) { if (m.pack) for (const q of this.mobs.values()) if (q !== m && q.pack === m.pack && q.k === m.k && q.st !== 'dead' && dist(q.x, q.z, m.x, m.z) < 26) { q.st = 'flee'; q.tm = 4 + this.R() * 2; q.tgt = m.tgt; } }

  // ---------------------------------------------------------------- simulation step
  step(dt: number) {
    if (this.over) return; this.clock += dt; this.tick++; const g = dt * this.speed, dtD = g / DAY; const t0 = this.t; this.t += dtD; this.w = weatherAt(this.seed, this.t, this.force);
    for (const f of [...this.falling]) if (this.clock >= f.at) { this.falling.splice(this.falling.indexOf(f), 1); this.land(f); }
    this.stepArrows(dt); this.stepFires(g); for (const p of this.players.values()) if (p.on && !p.dead) this.stepPlayer(p, dt, g); for (const m of [...this.mobs.values()]) this.stepMob(m, dt);
    this.slow += dt; if (this.slow >= 1) { this.slow = 0; this.second(t0); }
  }
  private stepArrows(dt: number) {
    for (const a of [...this.arrows]) { const nx = a.x + a.vx * dt, nz = a.z + a.vz * dt; let end = false, hx = nx, hz = nz, keep = .75; for (const m of this.mobs.values()) if (m.st !== 'dead' && MOBS[m.k].mood !== 'none' && segDist(m.x, m.z, a.x, a.z, nx, nz)[0] < MOBS[m.k].r + .28) { this.hurtMob(m, a.dmg * (['idle', 'eat', 'walk', 'sleep'].includes(m.st) ? 1.6 : 1), this.players.get(a.by), Math.atan2(a.vx, a.vz)); end = true; hx = m.x; hz = m.z; keep = .5; break; }
      if (!end) this.world.near((a.x + nx) / 2, (a.z + nz) / 2, 3.2, n => { const d = NODES[n.k]; if (d.block && !this.st.gone(n.id) && segDist(n.x, n.z, a.x, a.z, nx, nz)[0] < d.r * n.s) { end = true; hx = n.x - Math.sign(a.vx) * .6; hz = n.z - Math.sign(a.vz) * .6; } }); if (!end && !this.st.sight(a.x, a.z, nx, nz)) { end = true; hx = a.x; hz = a.z; } a.life -= dt; if (a.life <= 0) end = true; a.x = nx; a.z = nz; if (end) { this.arrows.splice(this.arrows.indexOf(a), 1); if (this.R() < keep) this.dropItem('arrow', 1, hx, hz); this.fx('arrowend', hx, hz); } }
  }
  private stepFires(g: number) {
    const frost = 1 + Math.max(0, -airTemp(this.seed, this.t, this.w, this.vardes) - 6) / 26;
    for (const s of this.st.structs.values()) { const d = BUILD[s.t].fire; if (!d || s.s.ever) continue; const q = s.s; if (q.lit) { const sh = this.st.shelter(s.x, s.z), open = s.t === 'campfire' || s.t === 'torchpost', ex = open ? (this.w.snow * .9 + this.w.wind * .7) * (1 - sh) : 0; q.fuel -= g * d.burn * (1 + ex) * frost * (this.rune('kenaz') ? .8 : 1); if (open && this.w.kind === 'blizzard' && this.w.wind > .7 && sh < .25 && this.R() < g / 90) { q.fuel = Math.min(q.fuel, 1); q.blown = true; } if (q.fuel <= 0) { q.fuel = 0; q.lit = false; q.emb = 100; this.upd(s); this.fx('out', s.x, s.z); } } else if (q.emb > 0) { q.emb -= g; if (q.emb <= 0) { q.emb = 0; this.upd(s); } } }
  }
  heatAt(x: number, z: number) { // warmth from fires, springs and beacons
    let h = 0; const room = this.st.roomAt(x, z); if (room?.closed) { let s = 0; for (const f of room.fires) if (f.s.lit) s += BUILD[f.t].fire!.heat * Math.min(1, .45 + (f.s.fuel || 0) / 220); h = Math.min(50, s * 1.25 / (1 + room.cells.length / 16)) * (room.openDoor ? .6 : 1); }
    this.st.structsNear(x, z, 10, s => { const d = BUILD[s.t].fire, R = d ? d.r * 1.5 : 9; if ((d && s.s.lit) || (s.t === 'varde' && s.s.lit)) { const k = 1 - dist(s.x, s.z, x, z) / R; if (k > 0) h = Math.max(h, (d ? d.heat * Math.min(1, .45 + (s.s.fuel || 0) / 120) : 44) * Math.pow(k, .7)); } }); const sp = this.world.poi('spring'), ds = dist(sp.x, sp.z, x, z); if (ds < 9) h = Math.max(h, 40 * (1 - ds / 9) + 14); return h;
  }
  private stepPlayer(p: Player, dt: number, g: number) {
    const D = this.D, run = !!(p.f & F.run) && p.a !== 'idle', w = this.world; if (p.down) { p.down -= dt; if (p.down <= 0) this.die(p, 'their wounds'); return; }
    const onIce = this.st.onIce(p.x, p.z); if (onIce) this.stepIce(p, dt, run); else { p.crack = Math.max(0, p.crack - dt); if (w.height(p.x, p.z) > .1) p.safe = { x: p.x, z: p.z }; }
    // environment
    const sh = this.st.shelter(p.x, p.z), room = this.st.roomAt(p.x, p.z), alt = Math.max(0, this.st.ground(p.x, p.z) - 4), air = airTemp(this.seed, this.t, this.w, this.vardes) - alt * .12, heat = this.heatAt(p.x, p.z), wet = p.wet / 100;
    let cl = 13.5; for (const e of EQUIP) { const s = p.eq[e]; if (s) { cl += ITEMS[s.i].warm! - (e === 'body' ? 3 : 0); } } cl *= 1 - wet * .55; const hi = p.inv[p.h]?.i; let x = cl + heat + p.kos * .045 + this.lvl(p, 'endure') * .4 + (this.rune('isaz') ? 4 : 0) + (p.heat > 0 ? 8 : 0) + (run ? 4 : 0) + (hi === 'torch' ? 4 : hi === 'heartlamp' ? 18 : 0) + (room?.closed ? 6 : 0) - wet * 13;
    if (p.sleep) x += this.st.structs.get(p.sleep)?.t === 'bed' ? 10 : 7; for (const q of this.players.values()) if (q !== p && q.on && !q.dead && dist(q.x, q.z, p.x, p.z) < 2.6) { x += 3; break; } const chill = this.w.wind * 10 * (1 - sh); const felt = air - chill + x; p.felt = lerp(p.felt, felt, Math.min(1, g * .8)); p.air = air + (room?.closed ? 6 + heat : 0); p.shel = sh;
    const d = p.felt - 8; p.warm = clamp(p.warm + (d > 0 ? Math.min(2.4, d * .06) : d * .0165 * D.cold) * g, 0, 100); p.heat = Math.max(0, p.heat - g); p.wet = clamp(p.wet - g * (heat > 12 ? 1.6 : .1) + (this.w.snow > .3 && sh < .3 && !heat ? this.w.snow * .07 * g : 0), 0, 100);
    const z = p.sleep ? .38 : 1, act = run ? 1.5 : 1; p.food = clamp(p.food - .092 * g * z * act * D.drain * (p.warm < 35 ? 1.3 : 1), 0, 100); p.water = clamp(p.water - .115 * g * z * act * D.drain, 0, 100);
    if (p.sleep) { const bed = this.st.structs.get(p.sleep)?.t === 'bed'; p.rest = Math.min(100, p.rest + (bed ? .72 : .5) * g); p.hp = Math.min(100, p.hp + .06 * g); const h = hourOf(this.t); if ((p.rest >= 99 && h > 6.8 && h < 21) || p.warm < 10 || p.food <= 0 || p.water <= 0) { this.toast(p.warm < 10 ? 'You wake shaking. The fire is out' : p.food <= 0 ? 'Hunger wakes you' : p.water <= 0 ? 'Thirst wakes you' : 'You wake rested', p.id); this.wake(p); } } else p.rest = clamp(p.rest - .083 * g * D.drain * (run ? 1.3 : 1), 0, 100);
    const kt = room?.closed && room.fires.some(f => f.s.lit) ? room.kos : 0; p.kos = clamp(p.kos + (kt > p.kos ? 1.1 : -.035) * g, 0, 100);
    const ms = this.maxStam(p), over = weight(p.inv) > this.cap(p); if (run) { p.stam = Math.max(0, p.stam - dt * (p.f & F.ski ? 4.5 : 8.5) * (this.rune('raidho') ? .8 : 1) * (over ? 1.8 : 1)); this.tickXp(p, dt); } else p.stam = Math.min(ms, p.stam + dt * (p.a === 'idle' || p.a === 'sit' ? 15 : 9) * (over ? .6 : 1)); p.stam = Math.min(p.stam, ms);
    if (p.warm <= 0) this.hurt(p, 1.0 * g, 'the cold', true); if (p.food <= 0) this.hurt(p, .28 * g, 'hunger', true); if (p.water <= 0) this.hurt(p, .38 * g, 'thirst', true); if (p.hp > 0 && p.warm > 30 && p.food > 25 && p.water > 20 && this.clock - p.hurt > 5) p.hp = Math.min(100, p.hp + .2 * (1 + p.kos / 45) * g);
    if (hi === 'torch') { const s = p.inv[p.h]!; s.d = (s.d ?? 240) - g * (1 + this.w.snow * (1 - sh)); if (s.d <= 0) this.wear(p, 1); }
    if (p.job) { const r = RECIPES.find(q => q.id === p.job!.r)!; p.job.t += dt * (1 + this.lvl(p, 'build') * .05); if (p.job.t >= r.t) this.finishCraft(p); }
    if (p.fish && !p.fish.t && this.clock >= p.fish.at) { p.fish.t = this.clock; this.send({ m: 'fish', st: 'bite' }, p.id); }
    if (this.tick % 2 === 0) for (const i of this.st.items.values()) if (Math.abs(i.x - p.x) < 1.15 && Math.abs(i.z - p.z) < 1.15 && !(i.by === p.id && this.clock - (i.at || 0) < 4) && !p.sleep && p.inv.some(s => !s || s.i === i.i) && weight(p.inv) + ITEMS[i.i].kg <= this.cap(p)) this.pickup(p, i);
    this.warn(p);
  }
  private xpAcc = 0; private tickXp(p: Player, dt: number) { this.xpAcc += dt; if (this.xpAcc > 6) { this.xpAcc = 0; this.xp(p, 'endure', 1.2); } }
  private warn(p: Player) { const W: [string, boolean, string][] = [['cold', p.warm < 28, 'You are freezing. Find fire or shelter'], ['food', p.food < 22, 'You are starving'], ['water', p.water < 22, 'Your mouth is dry. Melt snow at a fire'], ['rest', p.rest < 16, 'You can barely stand. Sleep soon'], ['wet', p.wet > 60, 'Soaked through. Dry off by a fire, now']]; for (const [k, on, x] of W) { if (on && !(p.warned[k] > this.clock)) { p.warned[k] = this.clock + 70; this.toast(x, p.id, 'warn'); } if (!on && p.warned[k] > this.clock + 2 && (k !== 'wet' ? (p as any)[k === 'cold' ? 'warm' : k] > 45 : p.wet < 20)) p.warned[k] = 0; } }
  private stepIce(p: Player, dt: number, run: boolean) {
    const th = this.world.ice(p.x, p.z, this.t); let hole = false; this.st.structsNear(p.x, p.z, .35, s => { if (s.t === 'icehole') hole = true; }); const load = (p.f & F.ski ? .42 : 1) * (run ? 1.12 : 1) * (.82 + Math.min(.5, weight(p.inv) / 160)); if (th > load && !hole) { p.crack = Math.max(0, p.crack - dt * .7); return; }
    const was = p.crack; p.crack += dt * clamp((load - th) * 1.5 + .25, .25, 3) + (th < .12 ? 1 : 0); for (const c of [.15, .5, .8]) if (was < c && p.crack >= c) { this.fx('crack', p.x, p.z, { n: c }); if (c === .15) this.toast('The ice groans under you', p.id, 'warn'); }
    if (p.crack >= 1) { p.crack = 0; p.wet = 100; p.warm = Math.max(5, p.warm - 38); this.fx('splash', p.x, p.z); this.hurt(p, 10, 'the fjord', true); p.x = p.safe.x; p.z = p.safe.z; for (const m of this.mobs.values()) if (m.own === p.id) m.own = undefined; if (!p.dead && !p.down) { this.send({ m: 'warp', x: p.x, z: p.z, splash: 1 }, p.id); this.toast('You went through! Drag yourself to a fire before you freeze', p.id, 'warn'); } }
  }

  // ---------------------------------------------------------------- creatures
  private feared(x: number, z: number) { let r = 0; this.st.structsNear(x, z, 9, s => { const d = BUILD[s.t].fire; if ((d && s.s.lit && dist(s.x, s.z, x, z) < d.r + .8) || (s.t === 'varde' && s.s.lit)) r = 1; }); return r; }
  private walkTo(m: Mob, tx: number, tz: number, sp: number, dt: number) {
    const d = MOBS[m.k]; let a = Math.atan2(tx - m.x, tz - m.z); if (m.turn > 0) { m.turn -= dt; a += (m.id % 2 ? 1 : -1) * 1.25; } m.r = turn(m.r, a, dt * (m.k === 'troll' ? 3 : 7)); const s = sp * dt * (Math.abs(wrapPi(m.r - a)) > 1.6 ? .35 : 1), ox = m.x, oz = m.z; const nx = m.x + Math.sin(m.r) * s, nz = m.z + Math.cos(m.r) * s;
    if (this.world.isWater(nx, nz) && this.world.ice(nx, nz, this.t) < .8 && m.k !== 'sled') { m.turn = .8; m.r += .5; return; } [m.x, m.z] = this.st.move(m.x, m.z, Math.sin(m.r) * s, Math.cos(m.r) * s, d.r, true); if (dist(ox, oz, m.x, m.z) < s * .35 && m.turn <= 0) m.turn = .5 + this.R() * .5;
  }
  private target(m: Mob, r: number): Player | null { let b: Player | null = null, bd = r; for (const p of this.players.values()) if (p.on && !p.dead && !p.down) { const d = dist(p.x, p.z, m.x, m.z); if (d < bd) { bd = d; b = p; } } return b; }
  private stepMob(m: Mob, dt: number) {
    const d = MOBS[m.k]; m.tm -= dt; m.cd -= dt;
    if (m.k === 'sled') { const p = m.own ? this.players.get(m.own) : null; if (p && !p.dead) { const l = dist(p.x, p.z, m.x, m.z); if (l > 14) m.own = undefined; else if (l > 1.9) { const a = Math.atan2(p.x - m.x, p.z - m.z); m.r = a; const k = l - 1.9; [m.x, m.z] = this.st.move(m.x, m.z, Math.sin(a) * k, Math.cos(a) * k, .28, true); } } return; }
    if (m.k === 'sami') { if (m.tm < 0) m.an = 'idle'; const p = this.target(m, 9); if (p) m.r = turn(m.r, Math.atan2(p.x - m.x, p.z - m.z), dt * 3); return; }
    if (m.st === 'dead') { if (m.tm < 0) this.mobs.delete(m.id); return; }
    const pl = this.target(m, 95); if (!pl) { if (!m.keep) this.mobs.delete(m.id); return; }
    if (m.k === 'nisse') { m.an = 'walk'; this.walkTo(m, m.tx, m.tz, d.walk, dt); if (m.tm < 0 || dist(pl.x, pl.z, m.x, m.z) < d.sight) { this.fx('poof', m.x, m.z); this.mobs.delete(m.id); } return; }
    if (m.st === 'sleep') { m.an = 'idle'; if (dist(pl.x, pl.z, m.x, m.z) < (pl.f & F.run ? 9 : 4.5)) { m.st = 'warn'; m.tm = 1.3; m.tgt = pl.id; this.fx('roar', m.x, m.z, { k: m.k }); } return; }
    if (d.mood === 'flee') return this.stepPrey(m, dt, pl); if (m.k === 'wolf') return this.stepWolf(m, dt); if (m.k === 'troll') return this.stepTroll(m, dt); this.stepCharger(m, dt, pl);
  }
  private wander(m: Mob, dt: number, r: number) { if (m.tm < 0) { if (m.st === 'walk' || this.R() < .45) { m.st = this.R() < .6 ? 'eat' : 'idle'; m.tm = 2 + this.R() * 5; } else { m.st = 'walk'; const a = this.R() * 6.3, q = 3 + this.R() * r; m.tx = m.hx + Math.sin(a) * q; m.tz = m.hz + Math.cos(a) * q; m.tm = 7; } } if (m.st === 'walk') { m.an = 'walk'; this.walkTo(m, m.tx, m.tz, MOBS[m.k].walk, dt); if (dist(m.x, m.z, m.tx, m.tz) < 1) m.tm = -1; } else m.an = m.st === 'eat' ? 'eat' : 'idle'; }
  private noise(p: Player) { return (p.f & F.run ? 1.45 : p.f & F.sneak ? .5 : p.a === 'idle' ? .7 : .95) * (isNight(this.t) ? .85 : 1) * (1 - this.w.snow * .35); }
  private stepPrey(m: Mob, dt: number, p: Player) {
    const d = MOBS[m.k], l = dist(p.x, p.z, m.x, m.z); if (m.st === 'flee') { m.an = 'run'; const q = this.players.get(m.tgt) || p, a = Math.atan2(m.x - q.x, m.z - q.z) + Math.sin(this.clock * 1.7 + m.id) * .5; this.walkTo(m, m.x + Math.sin(a) * 9, m.z + Math.cos(a) * 9, d.run, dt); if (m.tm < 0) { if (dist(q.x, q.z, m.x, m.z) < d.sight * 2) m.tm = 1.5; else { m.st = 'idle'; m.tm = 2; m.hx = m.k === 'reindeer' ? lerp(m.x, m.hx, .5) : m.x; m.hz = m.k === 'reindeer' ? lerp(m.z, m.hz, .5) : m.z; } } return; }
    if (l < d.sight * this.noise(p)) { m.st = 'flee'; m.tm = 4 + this.R() * 2; m.tgt = p.id; this.alarm(m); return; } this.wander(m, dt, m.k === 'reindeer' ? 16 : 10);
  }
  private strike(m: Mob, dt: number, p: Player | undefined) { // shared wind-up and lunge. returns true while busy
    const d = MOBS[m.k]; if (m.st === 'wind') { m.an = 'attack'; if (p) m.r = turn(m.r, Math.atan2(p.x - m.x, p.z - m.z), dt * (m.k === 'troll' ? 1.4 : 4)); if (m.tm < 0) { m.st = 'strike'; m.tm = m.k === 'troll' ? .15 : .32; m.hit = false; if (m.k === 'troll') { this.smash(m); m.tx = .1; } } return true; }
    if (m.st === 'strike') { if (m.k !== 'troll') { const s = (m.k === 'wolf' ? 8.5 : 9.5) * dt;[m.x, m.z] = this.st.move(m.x, m.z, Math.sin(m.r) * s, Math.cos(m.r) * s, d.r, true); if (!(m as any).bit) for (const q of this.players.values()) if (q.on && !q.dead && !q.down) { const l = dist(q.x, q.z, m.x, m.z); if (l < d.reach * .72 + .3 && Math.abs(wrapPi(Math.atan2(q.x - m.x, q.z - m.z) - m.r)) < 1.2 && this.st.sight(m.x, m.z, q.x, q.z)) { (m as any).bit = true; this.hurt(q, d.dmg * (.85 + this.R() * .3), d.name === 'Wolf' ? 'wolves' : `a ${d.name.toLowerCase()}`); } } } if (m.tm < 0) { (m as any).bit = false; m.st = 'recover'; m.tm = m.k === 'troll' ? .8 : m.k === 'wolf' ? .9 : .5; m.cd = d.cd * (.8 + this.R() * .6); } return true; }
    if (m.st === 'recover') { m.an = m.k === 'troll' ? 'attack' : 'walk'; if (m.tm < 0) m.st = m.k === 'wolf' ? 'circle' : 'chase'; return true; } return false;
  }
  private stepWolf(m: Mob, dt: number) {
    const d = MOBS.wolf, p = this.players.get(m.tgt); if (m.st === 'flee') { m.an = 'run'; const q = p || this.target(m, 99); if (q) { const a = Math.atan2(m.x - q.x, m.z - q.z); this.walkTo(m, m.x + Math.sin(a) * 9, m.z + Math.cos(a) * 9, d.run, dt); } if (m.tm < 0) { if (m.n === -1 || daylight(this.t) > .5) this.mobs.delete(m.id); else { m.st = 'circle'; } } return; }
    if (m.st === 'howl') { m.an = 'howl'; if (m.tm < 0) m.st = 'circle'; return; } if (!p || p.dead || p.down || !p.on) { const q = this.target(m, 60); if (q) m.tgt = q.id; else { m.st = 'flee'; m.tm = 8; m.n = -1; } return; } if (this.strike(m, dt, p)) return;
    const l = dist(p.x, p.z, m.x, m.z), yule = Math.floor(this.t) === JUL; if (yule || (daylight(this.t) > .45 && this.R() < dt * .1)) { m.st = 'flee'; m.tm = 14; m.n = -1; return; } const torch = p.inv[p.h]?.i === 'torch', safe = this.st.roomAt(p.x, p.z)?.closed || this.feared(p.x, p.z), R = safe ? 10 : torch ? 6 : 4.8;
    if (safe) { m.hx = (m.hx > 1e5 ? m.hx : 1e5) + dt; if (m.hx > 1e5 + 55) { m.st = 'flee'; m.tm = 10; m.n = -1; return; } } else m.hx = 0;
    if (l > R + 7) { m.an = 'run'; this.walkTo(m, p.x, p.z, d.run * .92, dt); return; } const busy = [...this.mobs.values()].filter(q => q.k === 'wolf' && q !== m && q.tgt === p.id && (q.st === 'wind' || q.st === 'strike')).length;
    if (!safe && m.cd < 0 && !busy && l < 6.4 && this.R() < dt * (torch ? .45 : 1.9) && this.st.sight(m.x, m.z, p.x, p.z)) { m.st = 'wind'; m.tm = d.wind; this.fx('growl', m.x, m.z); for (const q of this.mobs.values()) if (q.k === 'wolf' && q !== m && q.tgt === p.id) q.cd = Math.max(q.cd, 1.5); return; } const a = Math.atan2(m.x - p.x, m.z - p.z) + (m.id % 2 ? .6 : -.6), tx = p.x + Math.sin(a) * R, tz = p.z + Math.cos(a) * R; m.an = l > R + 2 ? 'run' : 'walk'; this.walkTo(m, tx, tz, l > R + 2 ? d.run * .8 : 2.7, dt); if (this.feared(m.x, m.z)) { const b = Math.atan2(m.x - p.x, m.z - p.z); this.walkTo(m, m.x + Math.sin(b) * 5, m.z + Math.cos(b) * 5, d.run, dt); }
  }
  private stepCharger(m: Mob, dt: number, near: Player) {
    const d = MOBS[m.k]; if (m.st === 'warn') { m.an = 'howl'; const p = this.players.get(m.tgt); if (p) m.r = turn(m.r, Math.atan2(p.x - m.x, p.z - m.z), dt * 5); if (m.tm < 0) m.st = 'chase'; return; } const p = this.players.get(m.tgt); if (this.strike(m, dt, p)) return;
    if (m.st === 'chase') { if (!p || p.dead || p.down || !p.on) { m.st = 'idle'; m.tm = 2; m.tgt = ''; return; } const l = dist(p.x, p.z, m.x, m.z); if (l > 30 || (this.feared(p.x, p.z) && m.k !== 'bear')) { m.st = 'idle'; m.tm = 3; m.tgt = ''; m.hx = m.x; m.hz = m.z; return; } if (l < d.reach + 1.4 && m.cd < 0) { m.st = 'wind'; m.tm = d.wind; this.fx('growl', m.x, m.z, { k: m.k }); return; } m.an = m.cd > 0 && l < 4 ? 'walk' : 'run'; this.walkTo(m, p.x, p.z, m.cd > 0 && l < 4 ? d.walk : d.run, dt); return; }
    if (dist(near.x, near.z, m.x, m.z) < d.sight * this.noise(near) && !(m.k === 'moose' && this.st.roomAt(near.x, near.z)?.closed)) { m.st = 'warn'; m.tm = m.k === 'moose' ? 1.6 : 1.1; m.tgt = near.id; this.fx('roar', m.x, m.z, { k: m.k }); return; } this.wander(m, dt, 12);
  }
  private stepTroll(m: Mob, dt: number) {
    const d = MOBS.troll, h = hourOf(this.t); if (h > 7.2 && h < 17) { this.fx('petrify', m.x, m.z); this.toast('Morning. The troll stops mid-stride and is stone.', undefined, 'rune'); this.addStruct('trollstone', m.x, m.z, m.r); this.dropItem('iron', 2, m.x + 1.5, m.z); this.mobs.delete(m.id); return; }
    if (m.st === 'warn') { m.an = 'roar'; if (m.tm < 0) m.st = 'chase'; return; } let p = this.players.get(m.tgt); if (!p || p.dead || p.down || !p.on) { const q = this.target(m, 80); m.tgt = q?.id || ''; p = q || undefined; if (!p) return; } if (this.strike(m, dt, p)) return; const l = dist(p.x, p.z, m.x, m.z), fear = this.feared(m.x, m.z);
    // firelight holds it at the edge until its courage builds for a single charge
    if (this.feared(p.x, p.z) && l < 16 && (m.n || 0) <= 9) { m.tx = m.tx > 0 && m.tx < 60 ? m.tx + dt : .1; if (m.tx < 24) { const a = Math.atan2(m.x - p.x, m.z - p.z) + .35; m.an = 'walk'; if (l < 9.5) this.walkTo(m, p.x + Math.sin(a) * 12, p.z + Math.cos(a) * 12, d.walk, dt); else if (l > 13) this.walkTo(m, p.x, p.z, d.walk, dt); else { const b = a + .5; this.walkTo(m, p.x + Math.sin(b) * 11, p.z + Math.cos(b) * 11, d.walk * .7, dt); } if (Math.floor(m.tx) === 23 && Math.floor(m.tx - dt) === 22) { m.st = 'warn'; m.tm = 1.6; this.fx('roar', m.x, m.z, { k: 'troll' }); } if (this.tick % 9 === 0) this.fx('stomp', m.x, m.z); return; } } else if (l > 20) m.tx = 0;
    m.hx = m.hx > 1e5 ? m.hx + dt : 1e5; if (m.hx > 1e5 + 115 && (m.n || 0) < 50) { m.n = 99; this.toast('The troll turns back toward the hills.', undefined, 'info'); }
    if ((m.n || 0) > 9) { m.an = 'walk'; const a = Math.atan2(m.x - p.x, m.z - p.z); this.walkTo(m, m.x + Math.sin(a) * 9, m.z + Math.cos(a) * 9, d.run, dt); if (l > 60) this.mobs.delete(m.id); return; } let block: Struct | null = null, bd = 2.6; this.st.structsNear(m.x + Math.sin(m.r) * 1.6, m.z + Math.cos(m.r) * 1.6, 2.6, s => { const k = BUILD[s.t]; if (k.noburn || k.kind === 'cell' || (k.kind === 'free' && (!k.box || k.box[0] < .2))) return; const q = dist(s.x, s.z, m.x, m.z); if (q < bd + .6 && q < 3) { bd = q; block = s; } });
    if (m.cd < 0 && (l < d.reach || (block && m.turn > 0))) { m.st = 'wind'; m.tm = d.wind; this.fx('growl', m.x, m.z, { k: 'troll' }); return; } m.an = 'walk'; if (l > 2) this.walkTo(m, p.x, p.z, (l > 16 ? d.run : d.walk) * (fear ? .75 : 1), dt); if (this.tick % 7 === 0) this.fx('stomp', m.x, m.z);
  }
  private smash(m: Mob) { const x = m.x + Math.sin(m.r) * 2.2, z = m.z + Math.cos(m.r) * 2.2; this.fx('smash', x, z); for (const q of this.online()) if (!q.dead && dist(q.x, q.z, x, z) < 2) this.hurt(q, MOBS.troll.dmg, 'a troll'); const l: Struct[] = []; this.st.structsNear(x, z, 1.9, s => { if (!BUILD[s.t].noburn && !BUILD[s.t].hidden && !s.s.ever && !(BUILD[s.t].kind === 'cell' && s.t !== 'roof')) l.push(s); }); for (const s of l.slice(0, 4)) { s.hp -= 110; m.n = (m.n || 0) + .5; if (s.hp <= 0) { m.n += .5; this.fx('demolish', s.x, s.z); this.ruin(s, .4); } else this.upd(s); } }

  // ---------------------------------------------------------------- once a second
  private second(t0: number) {
    const on = this.online().filter(p => !p.dead), R = this.R; if (!on.length) return; const p = on[Math.floor(R() * on.length)], day = this.t, night = isNight(this.t), h = hourOf(this.t);
    if (this.tick % 60 < 10) for (const s of this.st.structs.values()) if (BUILD[s.t].fire && s.s.lit && !s.s.ever) this.send({ m: 'fuel', id: s.id, f: Math.round(s.s.fuel) });
    const cnt = (k: string, r = 80) => { let n = 0; for (const m of this.mobs.values()) if (m.k === k && m.st !== 'dead' && dist(m.x, m.z, p.x, p.z) < r) n++; return n; };
    const spot = (a: number, b: number): [number, number] | null => { for (let i = 0; i < 12; i++) { const q = R() * 6.283, d = a + R() * (b - a), x = p.x + Math.sin(q) * d, z = p.z + Math.cos(q) * d; if (Math.abs(x) > 360 || Math.abs(z) > 360 || this.world.height(x, z) < .4 || this.world.slope(x, z) > .8 || this.st.floorAt(x, z)) continue; if (on.some(o => dist(o.x, o.z, x, z) < a * .8)) continue; return this.st.collide(x, z, .6); } return null; };
    if (R() < .07 && cnt('hare') < 3) { const s = spot(34, 60); if (s) this.spawn('hare', ...s); } if (R() < .02 && cnt('fox') < 1) { const s = spot(38, 60); if (s) this.spawn('fox', ...s); }
    if (day > 5 && R() < .004 && cnt('reindeer', 95) < 2) { const s = spot(60, 80); if (s) { const id = this.next; for (let i = 0; i < 3; i++) this.spawn('reindeer', s[0] + i * 2, s[1] + R() * 3, { pack: id }); } }
    // wolves: nights from day 2, bolder as the season deepens
    if (night && day > 1.5 && Math.floor(day) !== JUL && this.speed === 1 && !cnt('wolf', 95) && !cnt('troll', 120) && this.t > (this.flags.wolf || 0) && R() < .012 + Math.min(.02, day * .0016)) { const s = spot(48, 66); if (s) { const n = Math.min(5, 2 + Math.floor(day / 4) + (on.length > 1 ? 1 : 0)), id = this.next; for (let i = 0; i < n; i++) this.spawn('wolf', s[0] + R() * 4, s[1] + R() * 4, { pack: id, tgt: p.id, st: i ? 'circle' : 'howl', tm: 2.4, n }); this.flags.wolf = this.t + .34; this.fx('howl', s[0], s[1]); this.toast('Wolves. Get to a fire', p.id, 'warn'); } }
    // the troll
    for (const n of TROLL_NIGHTS) { const k = 'troll' + n; if (!this.flags[k] && this.t > n + .82 && this.t < n + 1.05) { this.flags[k] = 1; const s = spot(55, 75); if (s) { this.spawn('troll', ...s, { tgt: p.id, st: 'warn', tm: 1.8, tx: 0, hp: MOBS.troll.hp + 170 * (on.length - 1) }); this.fx('roar', s[0], s[1], { k: 'troll' }); this.toast('Something vast is walking out there. It fears fire and morning.', undefined, 'warn'); for (const q of on) if (q.sleep) this.wake(q); } } if (!this.flags['omen' + n] && this.t > n + .55 && this.t < n + .8) { this.flags['omen' + n] = 1; this.toast('The ground trembles. Gather wood tonight.', undefined, 'warn'); this.fx('rumble', p.x, p.z); } }
    const st = stormIn(this.seed, this.t), si = Math.floor((this.t + Math.max(0, st) / 24) * 5); if (st > 0 && st < 4 && this.stormTold !== si && !this.force) { this.stormTold = si; this.toast('The wind is turning. A storm is close', undefined, 'storm'); }
    if (Math.floor(t0) !== Math.floor(this.t)) this.newDay(); if (h > 2 && h < 5 && !this.flags['nisse' + Math.floor(day)]) this.nisse(Math.floor(day));
    for (const [id, n] of this.st.nodes) if (n.gone !== undefined && this.t > n.gone) { const q = this.world.nodes[id]; if (on.some(o => dist(o.x, o.z, q.x, q.z) < 45) || this.st.floorAt(q.x, q.z)) continue; let built = false; this.st.structsNear(q.x, q.z, 3.5, s => { if (!BUILD[s.t].hidden) built = true; }); if (built) { n.gone = this.t + 3; continue; } this.st.nodes.delete(id); this.send({ m: 'node', id, d: null }); }
    for (const s of [...this.st.structs.values()]) { if (s.t === 'icehole' && this.t > s.s.die) this.removeStruct(s); if (s.t === 'snare' && !s.s.full && this.t - (s.s.at || 0) > .25 && R() < .0022 && !on.some(o => dist(o.x, o.z, s.x, s.z) < 14)) { s.s.full = true; s.s.at = this.t; this.upd(s); } }
    if (this.speed > 1) for (const s of this.st.structs.values()) if (s.t === 'snare' && !s.s.full && this.t - (s.s.at || 0) > .25 && R() < .03) { s.s.full = true; s.s.at = this.t; this.upd(s); }
    if (this.st.items.size > 400) { const [k] = this.st.items.keys(); this.st.items.delete(k); this.send({ m: 'ix', id: k }); }
    if (!this.won && this.t >= SUN_DAY) { this.won = true; this.force = null; this.send({ m: 'win', vardes: this.vardes, stats: this.stats, runes: this.runes.length, lore: this.lore.length }); }
    this.checkGoals(on);
  }
  private newDay() { const d = Math.floor(this.t), alive = [...this.mobs.values()]; this.send({ m: 'day', d: d + 1 }); if (d === JUL) this.toast('Julaften. The wolves keep the peace tonight. Light a tree, set out porridge.', undefined, 'rune'); if (d % 4 === 0 && alive.filter(m => m.k === 'reindeer').length < 6) this.herds(); if (d % 4 === 2 && alive.filter(m => m.k === 'moose').length < 2) this.spawn('moose', -30, 30, { keep: true }); }
  private nisse(d: number) {
    this.flags['nisse' + d] = 1; const jul = d === JUL + 1 || d === JUL; let trees = 0; for (const s of [...this.st.structs.values()]) { if (s.t === 'yuletree' && jul && !this.flags.jul) { trees++; for (let i = 0; i < Math.max(1, this.online().length); i++) this.addStruct('gift', s.x + Math.sin(i * 2 + 1) * 1.1, s.z + Math.cos(i * 2 + 1) * 1.1, i); } if (s.t === 'porridge' && s.s.full && !this.online().some(p => !p.sleep && dist(p.x, p.z, s.x, s.z) < 7)) { const { x, z } = s; this.removeStruct(s); this.addStruct('gift', x, z, 0); const a = this.R() * 6; this.spawn('nisse', x + 1, z + 1, { tx: x + Math.sin(a) * 40, tz: z + Math.cos(a) * 40, tm: 14 }); this.fx('nisse', x, z); this.bump('nisse'); if (this.stats.nisse < 9) this.toast('A small sound outside, like a chuckle', undefined, 'info'); } } if (trees) this.flags.jul = 1;
  }
  private checkGoals(on: Player[]) {
    const S = this.stats, cloth = (p: Player) => EQUIP.reduce((a, e) => a + (p.eq[e] ? ITEMS[p.eq[e]!.i].warm! : 0), 0), rooms = () => this.st.allRooms().filter(r => r.closed && r.doors.length);
    const T: Record<string, () => boolean> = { gather: () => (S.got_stick || 0) >= 4 && (S.got_stone || 0) >= 4, axe: () => !!(S.c_stoneaxe || S.c_ironaxe), fell: () => !!S.trees, fire: () => !!S.campfire, drink: () => !!S.drank, room: () => rooms().length > 0, sleep: () => !!S.slept, bench: () => !!S.b_workbench, hunt: () => !!S.game, clothes: () => on.some(p => cloth(p) >= 12), hearth: () => rooms().some(r => r.fires.some(f => f.t !== 'torchpost' && f.t !== 'campfire')), kos: () => rooms().some(r => r.kos >= 40), ailu: () => !!S.ailu, varde: () => this.vardes >= 1, iron: () => !!S.irontool, vardes: () => this.vardes >= 4, sun: () => this.won };
    for (const g of GOALS) if (!this.goals.includes(g.id) && T[g.id]()) { this.goals.push(g.id); this.send({ m: 'goal', id: g.id, done: this.goals }); for (const p of on) this.xp(p, 'endure', 6); }
  }

  // ---------------------------------------------------------------- snapshots
  snapshot() {
    const ps = this.online(), p = ps.map(q => [q.id, r2(q.x), r2(q.z), r2(q.r), q.sleep ? 'sleep' : q.down ? 'downed' : q.dead ? 'dead' : q.job ? 'kneel' : q.a, q.inv[q.h]?.i || '', q.f, Math.ceil(q.hp), Math.round(q.warm), Math.round(q.food), Math.round(q.water), Math.round(q.rest), Math.round(q.stam), Math.round(q.wet), Math.round(q.kos), Math.round(q.felt), Math.round(q.air), r1(q.shel), Math.ceil(q.down), Math.min(3, count(q.inv, 'log')), q.heat > 0 ? 1 : 0, Math.round(this.maxStam(q)), r1(q.crack)]);
    const e: any[] = []; for (const m of this.mobs.values()) { let d = 1e9; for (const q of ps) d = Math.min(d, dist(q.x, q.z, m.x, m.z)); if (d < 72) e.push([d, [m.id, m.k, r2(m.x), r2(m.z), r2(m.r), m.k === 'sled' ? m.own || '' : m.an, r2(Math.max(0, m.hp / MOBS[m.k].hp))]]); } e.sort((a, b) => a[0] - b[0]); return { t: +this.t.toFixed(6), v: this.speed, k: this.force, p, e: e.slice(0, 34).map(q => q[1]) };
  }
  save() { return { v: 1, seed: this.seed, diff: this.diff, t: this.t, next: this.next, nodes: [...this.st.nodes].map(([k, n]) => [k, n.gone !== undefined ? { gone: n.gone } : { hp: n.hp }]), structs: [...this.st.structs.values()], items: [...this.st.items.values()], mobs: [...this.mobs.values()].filter(m => m.keep && m.st !== 'dead'), players: [...this.players.values()], goals: this.goals, stats: this.stats, lore: this.lore, runes: this.runes, won: this.won, flags: this.flags, over: this.over }; }
  private load(s: any) { this.t = s.t; this.next = s.next; this.st.nodes = new Map(s.nodes); for (const q of s.structs) this.st.add(q); for (const g of s.items) { delete g.at; delete g.by; this.st.items.set(g.id, g); } for (const m of s.mobs) { m.own = undefined; m.cd = 0; if (!['sleep', 'idle'].includes(m.st)) m.st = 'idle'; this.mobs.set(m.id, m); } for (const p of s.players) { p.on = false; p.sleep = 0; p.cd = 0; p.hurt = 0; p.warned = {}; p.job = null; p.fish = null; if (p.down) { p.down = 0; p.hp = Math.max(p.hp, 20); } this.players.set(p.id, p); } this.goals = s.goals; this.stats = s.stats; this.lore = s.lore; this.runes = s.runes; this.won = s.won; this.flags = s.flags || {}; this.over = !!s.over; }
}
const setTimeout0: (() => void)[] = [];
void FLOOR_TOP; void yaw;
