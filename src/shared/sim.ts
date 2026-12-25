/** The authoritative game. No rendering, no DOM: runs in a browser tab (solo or
 *  hosting) and in Node (dedicated co-op server) from the same code. */
import { BUILD, EQUIP, GOALS, ITEMS, LOOT, MOBS, MODS, NODES, PAGES, PAINTS, RECIPES, UPG, RUNES, SKILLS, TRADES, skillLevel, type ItemDef, type Skill, type Slot } from './data.ts';
import { DAY, JUL, START_T, SUN_DAY, TROLL_NIGHTS, airTemp, dayOf, daylight, hourOf, isNight, stormIn, weatherAt, type Kind, type Weather } from './calendar.ts';
import { clamp, dist, lerp, r1, r2, rng, segDist, turn, wrapPi, type Rng } from './util.ts';
import { classOf, gear, type Gear } from './gear.ts'; import { RAW, Wild } from './wild.ts';
import { World, type Node } from './world.ts';
import { STEP, WorldState, fits, isDoor, isWall, lvl, maxHp, upMul, upSum, ups, yaw, type Ground, type Slotted, type Struct } from './state.ts';

export const INV = 24, HOT = 8;
export type Msg = { m: string; to?: string;[k: string]: any };
export type Cmd = { c: string;[k: string]: any };
export const F = { run: 1, ski: 2, dodge: 4, aim: 8, sneak: 16 };
export interface Player {
  id: string; name: string; color: number; hair: number; x: number; z: number; /** height of the feet, for upper floors */ y: number; vx?: number; vz?: number; seen?: number; /** clock time until which spruce balm hides their scent */ balm: number; r: number; a: string; h: number; f: number; on: boolean;
  hp: number; warm: number; food: number; water: number; rest: number; stam: number; wet: number; kos: number; heat: number;
  inv: Slotted[]; eq: Record<Slot, Slotted>; skills: Record<Skill, number>; bed: { x: number; z: number; y?: number } | null; sleep: number; /** which place in a shared bed */ lie?: number; down: number; dead: boolean;
  felt: number; air: number; shel: number; crack: number; safe: { x: number; z: number }; cd: number; job: { r: string; t: number; n: number; sp: number; fine: number } | null; fish: { id: number; at: number; t: number } | null; hurt: number; slept: number; warned: Record<string, number>; stats: Record<string, number>;
}
export interface Mob { id: number; k: string; x: number; z: number; r: number; hp: number; st: string; tm: number; tx: number; tz: number; tgt: string; cd: number; an: string; pack: number; hx: number; hz: number; turn: number; keep?: boolean; inv?: Slotted[]; own?: string; n?: number; hit?: boolean;
  /** steering: speed, turning speed, feeler timer, preferred side, bend, time spent stuck */
  v?: number; w?: number; probe?: number; side?: number; bend?: number; stuck?: number; hits?: number; move?: boolean; rest?: boolean; slot?: number; nt?: number;
  /** how alert it is, what it is eating, how full it is, its home range, height when flying, seconds it will bleed */
  since?: number; aw?: number; food?: number; full?: number; range?: number; alt?: number; bleed?: number; bit?: boolean }
export interface Options { seed: number; diff: 'cosy' | 'normal' | 'fimbul'; save?: any }
const DIFF = { cosy: { cold: .6, dmg: .55, drain: .7, perma: false }, normal: { cold: 1, dmg: 1, drain: 1, perma: false }, fimbul: { cold: 1.3, dmg: 1.45, drain: 1.2, perma: true } };
const add = (inv: Slotted[], i: string, n: number, d?: number, u?: string[], may?: (i: string) => boolean) => {
  const def = ITEMS[i]; if (!def || (may && !may(i))) return n;
  if (def.stack > 1) for (const s of inv) if (s && s.i === i && s.n < def.stack) { const k = Math.min(n, def.stack - s.n); s.n += k; n -= k; if (!n) return 0; }
  for (let j = 0; j < inv.length && n > 0; j++) if (!inv[j]) { const k = Math.min(n, def.stack); inv[j] = { i, n: k, ...(def.dur ? { d: d ?? def.dur } : {}), ...(u?.length ? { u } : {}) }; n -= k; }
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
  private out: Msg[] = []; private falling: { id: number; a: number; at: number; x: number; z: number; by: string }[] = []; private arrows: { x: number; z: number; vx: number; vz: number; life: number; dmg: number; by: string; y: number; i: string; burn: number; k: Gear }[] = [];
  wild = new Wild(this); tick = 0; clock = 0; private slow = 0; speed = 1; private dirtyInv = new Set<string>(); private stormTold = -1;

  constructor(o: Options, world?: World) {
    this.seed = o.save?.seed ?? o.seed; this.diff = o.save?.diff ?? o.diff; this.world = world && world.seed === this.seed ? world : new World(this.seed); this.st = new WorldState(this.world); this.R = rng(this.seed ^ Date.now());
    if (o.save) this.load(o.save); else this.populate(); this.w = weatherAt(this.seed, this.t);
  }
  get D() { return DIFF[this.diff]; }
  get vardes() { let n = 0; for (const s of this.st.structs.values()) if (s.t === 'varde' && s.s.lit) n++; return n; }
  // ---------------------------------------------------------------- messaging
  emit(m: Msg) { this.out.push(m); }
  private send(m: Msg, to?: string) { if (to) m.to = to; this.out.push(m); }
  drain() { for (const id of this.dirtyInv) { const p = this.players.get(id); if (p) this.send({ m: 'inv', inv: p.inv, eq: p.eq, kg: r1(weight(p.inv)), cap: this.cap(p) }, id); } this.dirtyInv.clear(); const o = this.out; this.out = []; return o; }
  toast(x: string, to?: string, k = '') { this.send({ m: 'toast', x, k }, to); }
  fx(k: string, x: number, z: number, e: Record<string, any> = {}) { this.send({ m: 'fx', k, x: r2(x), z: r2(z), ...e }); }
  upd(s: Struct) { this.st.version++; this.send({ m: 'st', s }); }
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
    const den = P('den'); this.spawn('bear', den.x + Math.sin(den.rot) * 2.6, den.z + Math.cos(den.rot) * 2.6, { r: den.rot, st: 'sleep', keep: true }); this.wild.settle();
  }
  private loot(table: string, slots: number) { const inv: Slotted[] = Array(slots).fill(null); for (const [i, a, b, p] of LOOT[table]) if (this.R() < p) add(inv, i, a + Math.floor(this.R() * (b - a + 1))); return inv; }
  spawn(k: string, x: number, z: number, e: Partial<Mob> = {}): Mob { const m: Mob = { id: this.next++, k, x, z, r: this.R() * 6, hp: MOBS[k].hp, st: 'idle', tm: this.R() * 3, tx: x, tz: z, tgt: '', cd: 0, an: 'idle', pack: 0, hx: x, hz: z, turn: 0, ...e }; this.mobs.set(m.id, m); return m; }
  addStruct(t: string, x: number, z: number, r: number, s: any = {}, quiet = false, at?: { y: number; l: number }) { const d = BUILD[t], y = at ? at.y : d.kind === 'free' ? this.st.ground(x, z) : 0; const o: Struct = { id: this.next++, t, x: r2(x), z: r2(z), y: r2(y), r, hp: d.hp, ...(at?.l ? { l: at.l } : {}), s }; this.st.add(o); if (!quiet) this.send({ m: 'st', s: o }); return o; }
  private removeStruct(s: Struct) { this.st.remove(s.id); this.send({ m: 'sx', id: s.id }); for (const p of this.players.values()) if (p.sleep === s.id) this.wake(p); }
  dropItem(i: string, n: number, x: number, z: number, d?: number, by?: string, u?: string[], y?: number) { if (n <= 0) return; const up = y !== undefined && y > this.st.ground(x, z) + .5 ? r2(this.st.stand(x, z, y)) : 0, g: Ground = { id: this.next++, i, n, x: r2(x), z: r2(z), ...(d !== undefined ? { d } : {}), ...(u?.length ? { u } : {}), ...(up ? { y: up } : {}), ...(by ? { by, at: this.clock } : {}) }; this.st.items.set(g.id, g); this.send({ m: 'it', g }); }

  join(id: string, name: string, color = 0, hair = 0) {
    let p = this.players.get(id); const s = this.world.start;
    if (!p) { const a = this.players.size * 1.3; p = { id, name, color, hair, x: s.x + Math.cos(a) * 1.5, z: s.z + Math.sin(a) * 1.5, y: 0, balm: 0, r: Math.PI / 2, a: 'idle', h: 0, f: 0, on: true, hp: 100, warm: 88, food: 78, water: 72, rest: 96, stam: 100, wet: 0, kos: 0, heat: 0, inv: Array(INV).fill(null), eq: { head: null, body: null, hands: null, feet: null, off: null, neck: null }, skills: { wood: 0, hunt: 0, fish: 0, build: 0, endure: 0 }, bed: null, sleep: 0, down: 0, dead: false, felt: 0, air: 0, shel: 0, crack: 0, safe: { ...s }, cd: 0, job: null, fish: null, hurt: 0, slept: 0, warned: {}, stats: {} }; this.players.set(id, p); p.inv[HOT - 1] = { i: 'torch', n: 1, d: ITEMS.torch.dur }; p.inv[HOT] = { i: 'bark', n: 2 }; }
    p.y = this.st.stand(p.x, p.z, p.y || 0); p.on = true; p.name = name; p.color = color; p.hair = hair; p.a = 'idle'; p.job = null; p.fish = null;
    this.send({ m: 'init', you: id, seed: this.seed, diff: this.diff, t: this.t, force: this.force, nodes: [...this.st.nodes], structs: [...this.st.structs.values()], items: [...this.st.items.values()], players: [...this.players.values()].map(q => this.looks(q)), goals: this.goals, lore: this.lore, runes: this.runes, skills: p.skills, won: this.won, at: [p.x, p.z, p.y], h: p.h, dead: p.dead }, id);
    this.send({ m: 'pl', p: this.looks(p) }); this.dirtyInv.add(id); for (const m of this.mobs.values()) if (m.k === 'dog' && m.n === hashId(id)) m.own = id; this.toast(`${name} is here`, undefined, 'join'); this.sleepers(); return p;
  }
  leave(id: string) { const p = this.players.get(id); if (!p || !p.on) return; p.on = false; p.sleep = 0; p.job = null; for (const m of this.mobs.values()) if (m.own === id && m.k !== 'dog') m.own = undefined; this.send({ m: 'pl', p: this.looks(p) }); this.toast(`${p.name} left`, undefined, 'join'); this.sleepers(); }
  online() { return [...this.players.values()].filter(p => p.on); }
  /** unreliable per-client movement report */
  state(id: string, s: { x: number; z: number; r: number; a: string; h: number; f: number; y?: number }) {
    const p = this.players.get(id); if (!p || p.dead || p.down || p.sleep || !isFinite(s.x) || !isFinite(s.z)) return; if (dist(p.x, p.z, s.x, s.z) > 14) return;
    if (p.job && dist(p.x, p.z, s.x, s.z) > .5) { p.job = null; this.send({ m: 'job', j: null }, id); } if (p.fish && dist(p.x, p.z, s.x, s.z) > .6) { p.fish = null; this.send({ m: 'fish', st: 'end' }, id); }
    const el = this.clock - (p.seen ?? -9); if (el > .05) { const k = el < 1 ? 1 / el : 0; p.vx = clamp((s.x - p.x) * k, -9, 9); p.vz = clamp((s.z - p.z) * k, -9, 9); p.seen = this.clock; } const from = isFinite(s.y!) && Math.abs(s.y! - p.y) < 3 ? s.y! : p.y; p.y = this.st.stand(s.x, s.z, from); p.x = s.x; p.z = s.z; p.r = s.r; p.a = String(s.a).slice(0, 10); p.h = clamp(s.h | 0, 0, HOT - 1); p.f = s.f | 0;
  }
  // ---------------------------------------------------------------- helpers
  lvl(p: Player, k: Skill) { return skillLevel(p.skills[k]); }
  xp(p: Player, k: Skill, n: number) { const a = this.lvl(p, k); p.skills[k] += n * (1 + p.kos / 200); const b = this.lvl(p, k); if (b > a) { this.toast(`${SKILLS[k].name} ${b}. ${SKILLS[k].per}`, p.id, 'skill'); this.fx('level', p.x, p.z, { p: p.id }); } this.send({ m: 'skills', s: p.skills }, p.id); }
  rune(id: string) { return this.runes.includes(id); }
  cap(p: Player) { return 60 + (this.rune('uruz') ? 15 : 0) + this.worn(p, 'carry'); }
  /** total of one property over everything worn */
  worn(p: Player, k: 'carry' | 'sneak' | 'armor' | 'dry' | 'warm') { let v = 0; for (const e of EQUIP) if (p.eq[e]) v += gear(p.eq[e])![k]; return v; }
  private charm(p: Player, k: 'luck' | 'might') { return ITEMS[p.eq.neck?.i || '']?.[k] || 0; }
  maxStam(p: Player) { return (70 + p.kos * .35 + this.lvl(p, 'endure') * 4) * (p.rest < 20 ? .5 : p.rest < 45 ? .8 : 1) + (p.food > 50 ? 20 : 0); }
  held(p: Player): ItemDef | null { const s = p.inv[p.h]; return s ? ITEMS[s.i] : null; }
  give(p: Player, i: string, n: number, d?: number, force = false, u?: string[]) { const w = weight(p.inv), left = !force && w > this.cap(p) * 1.5 ? n : add(p.inv, i, n, d, u); if (left) { this.dropItem(i, left, p.x + (this.R() - .5), p.z + (this.R() - .5), d, p.id, u, p.y); this.toast('Your pack is full', p.id, 'warn'); } if (left < n) this.send({ m: 'got', i, n: n - left }, p.id); this.dirtyInv.add(p.id); this.bump('got_' + i, n); }
  bump(k: string, n = 1) { this.stats[k] = (this.stats[k] || 0) + n; }
  private wear(p: Player, n = 1) { const s = p.inv[p.h]; if (!s || s.d === undefined) return; s.d -= n; if (s.d <= 0) { const nm = ITEMS[s.i].name; s.n--; if (s.n <= 0) p.inv[p.h] = null; else { s.d = ITEMS[s.i].dur; delete s.u; } this.toast(`${nm} ${s.i === 'torch' ? 'burned out' : 'broke'}`, p.id, 'warn'); this.fx('break', p.x, p.z); this.dirtyInv.add(p.id); } else if (n >= 1) this.dirtyInv.add(p.id); }
  /** the player's pack plus nearby storage */
  private stores(p: Player): { inv: Slotted[]; s?: Struct; m?: Mob }[] { const l: { inv: Slotted[]; s?: Struct; m?: Mob }[] = [{ inv: p.inv }]; this.st.structsNear(p.x, p.z, 14, s => { if (s.s.inv && s.t !== 'crate' && s.t !== 'backpack') l.push({ inv: s.s.inv, s }); }); for (const m of this.mobs.values()) if (m.inv && dist(m.x, m.z, p.x, p.z) < 14) l.push({ inv: m.inv, m }); return l; }
  private has(p: Player, cost: Record<string, number>) { const l = this.stores(p); return Object.entries(cost).every(([i, n]) => l.reduce((a, s) => a + count(s.inv, i), 0) >= n); }
  private pay(p: Player, cost: Record<string, number>) { const l = this.stores(p); for (const [i, n0] of Object.entries(cost)) { let n = n0; for (const s of l) { if (!n) break; const b = n; n = take(s.inv, i, n); if (n !== b) { if (s.s) this.upd(s.s); if (s.m) this.send({ m: 'cont', id: 'e' + s.m.id, inv: s.m.inv }); } } } this.dirtyInv.add(p.id); }
  /** the best working station of this kind in reach; `up` asks for an improvement it must have */
  bench(p: Player, at: string, up?: string): Struct | null { let b: Struct | null = null, bs = 0; this.st.structsNear(p.x, p.z, 4.8, s => { const d = BUILD[s.t]; if (d.station !== at || (at === 'fire' && !s.s.lit) || Math.abs(s.y - p.y) > 1.6 || (up && !ups(s).includes(up))) return; const k = upMul(s, 'speed') + (ups(s).some(u => UPG[u]?.kind === 'fine') ? .1 : 0); if (k > bs) { bs = k; b = s; } }); return b; }
  station(p: Player, at: string, up?: string) { if (!at) return true; if (this.bench(p, at, up)) return true; if (up) return false; let ok = false; if (at === 'fire') this.st.structsNear(p.x, p.z, 7, s => { if (s.t === 'varde' && s.s.lit) ok = true; }); return ok; }
  private near(p: Player, x: number, z: number, r = 3.4) { return dist(p.x, p.z, x, z) <= r; }

  // ---------------------------------------------------------------- commands
  cmd(id: string, c: Cmd) {
    const p = this.players.get(id); if (!p || !c) return; if (c.c === 'chat') { const x = String(c.x || '').slice(0, 160).trim(); if (x) this.send({ m: 'chat', id, name: p.name, x }); return; } if (c.c === 'ping') { if (isFinite(c.x) && isFinite(c.z)) this.send({ m: 'ping', id, x: +c.x, z: +c.z }); return; }
    if (c.c === 'respawn') return this.respawn(p); if (p.dead || p.down) return; if (p.sleep && c.c !== 'wake') return; const f = (this as any)['c_' + c.c]; if (typeof f === 'function') f.call(this, p, c);
  }
  c_swing(p: Player, c: Cmd) {
    if (this.clock < p.cd - .08) return; const held = p.inv[p.h], G = gear(held), def = this.held(p), tool = def?.tool, reach = (tool === 'spear' ? 3.1 : tool === 'sword' ? 2.35 : 2.15) + (G?.reach && def?.reach ? G.reach - 2.15 : G?.reach || 0), arc = tool === 'spear' ? .5 : def?.sweep ? 1.35 : 1.15, a = +c.a || 0; p.cd = this.clock + (G?.spd ?? .48);
    const cost = (tool === 'axe' || tool === 'pick' ? 4.2 : 5) * (def?.spd && def.spd > .7 ? 1.7 : 1) * (G?.stam ?? 1); const tired = p.stam < cost; p.stam = Math.max(0, p.stam - cost);
    const hits: [number, Mob][] = []; for (const m of this.mobs.values()) { if (m.st === 'dead' || MOBS[m.k].mood === 'none' || m.st === 'fly' || Math.abs(this.st.ground(m.x, m.z) - p.y) > 1.7) continue; const d = dist(p.x, p.z, m.x, m.z) - MOBS[m.k].r; if (d < reach && Math.abs(wrapPi(Math.atan2(m.x - p.x, m.z - p.z) - a)) < arc + (d < .5 ? .6 : 0)) hits.push([d, m]); } hits.sort((x, y) => x[0] - y[0]);
    if (hits.length) { hits.slice(0, def?.sweep || 1).forEach(([, m], i) => { let dm = (G?.dmg || 4) * (1 + this.lvl(p, 'hunt') * .06 + this.charm(p, 'might')) * (tired ? .5 : 1) * (.9 + this.R() * .2) * (this.rune('uruz') ? 1.1 : 1) * (i ? .7 : 1); if (m.k === 'troll') dm *= tool === 'torch' ? 4 : G?.troll ?? 1; if (def?.sea && MOBS[m.k].sea) dm *= def.sea; if (['idle', 'eat', 'walk'].includes(m.st) && (m.aw || 0) < .5 && MOBS[m.k].brain !== 'pack') dm *= 1.7; if (G?.bleed && m.k !== 'troll') m.bleed = Math.max(m.bleed || 0, G.bleed); this.hurtMob(m, dm, p, a, G?.knock); if (tool === 'torch' && m.k !== 'troll' && m.k !== 'polarbear') { m.st = 'flee'; m.tm = 2.5; if (m.k === 'wolf') { m.st = 'pack'; m.cd = 5; this.wild.shaken(m, .12); } } }); if (def?.dur) this.wear(p); return; }
    if (c.sid) { const s = this.st.structs.get(c.sid); if (s && this.near(p, s.x, s.z, 4) && tool === 'hammer') { const mx = maxHp(s, this.lvl(p, 'build')); if (s.hp < mx) { s.hp = Math.min(mx, s.hp + 45); this.fx('hammer', s.x, s.z); this.upd(s); this.wear(p); this.xp(p, 'build', .5); } } return; }
    const n = this.world.nodes[c.id]; if (!n || this.st.gone(n.id) || !this.near(p, n.x, n.z, 2.9 + NODES[n.k].r)) return; const d = NODES[n.k];
    if (d.tool && tool !== d.tool) { this.fx('thud', n.x, n.z); if (!p.warned['tool' + d.tool] || this.clock - p.warned['tool' + d.tool] > 6) { p.warned['tool' + d.tool] = this.clock; this.toast(d.tool === 'axe' ? 'You need an axe for this' : 'You need a pick for this', p.id, 'warn'); } return; }
    let pw = (G?.power || 5) * (1 + this.lvl(p, d.skill) * .07) * (tired ? .55 : 1) * (this.rune('uruz') ? 1.1 : 1); const cur = this.st.nodes.get(n.id), e: any = cur || {};
    if (d.tree && e.last && e.last !== p.id && this.clock - e.lt < 3) { pw *= 1.6; this.fx('rhythm', n.x, n.z); } e.last = p.id; e.lt = this.clock;
    e.hp = (e.hp ?? d.hp * n.s) - pw; this.st.nodes.set(n.id, e); this.wear(p); this.fx(d.tree ? 'chop' : 'mine', n.x, n.z, { id: n.id, a, k: n.k }); this.xp(p, d.skill, .6);
    if (e.hp <= 0) this.breakNode(n, p); else this.send({ m: 'node', id: n.id, d: { hp: r1(e.hp) } });
  }
  private breakNode(n: Node, p: Player) {
    const d = NODES[n.k]; this.st.nodes.set(n.id, { gone: this.t + d.respawn }); this.send({ m: 'node', id: n.id, d: { gone: this.t + d.respawn } }); this.xp(p, d.skill, d.tree ? 6 : 4); this.bump('n_' + n.k); if (d.tree) this.bump('trees');
    if (d.tree) { const a = Math.atan2(n.x - p.x, n.z - p.z) + (this.R() - .5) * .5; this.send({ m: 'fall', id: n.id, a: r2(a) }); this.falling.push({ id: n.id, a, at: this.clock + 1.55, x: n.x, z: n.z, by: p.id }); }
    else for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { const c = lo + Math.floor(this.R() * (hi - lo + 1)); if (d.tool) for (let q = c; q > 0; q -= 4) this.dropItem(i, Math.min(4, q), n.x + (this.R() - .5) * 2.4, n.z + (this.R() - .5) * 2.4); else this.give(p, i, c + (d.skill === 'fish' && this.R() < this.lvl(p, 'fish') * .06 ? 1 : 0) + (this.R() < this.charm(p, 'luck') ? 1 : 0)); }
  }
  private land(f: { id: number; a: number; x: number; z: number; by: string }) {
    const n = this.world.nodes[f.id], d = NODES[n.k], L = 5.5 * n.s, sx = Math.sin(f.a), sz = Math.cos(f.a); this.fx('crash', f.x + sx * L * .6, f.z + sz * L * .6, { a: f.a });
    for (const m of this.mobs.values()) if (m.st !== 'dead' && m.st !== 'fly' && MOBS[m.k].mood !== 'none' && segDist(m.x, m.z, f.x, f.z, f.x + sx * L, f.z + sz * L)[0] < 1) this.hurtMob(m, 70, this.players.get(f.by), f.a);
    for (const p of this.online()) if (!p.dead && segDist(p.x, p.z, f.x + sx, f.z + sz, f.x + sx * L, f.z + sz * L)[0] < .75) this.hurt(p, 28, 'a falling tree');
    for (let i = 0; i < (d.logs || 0); i++) { const k = 1.4 + i * 1.7; this.dropItem('log', 1, f.x + sx * k, f.z + sz * k); }
    for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { const k = 1 + this.R() * L * .8; this.dropItem(i, lo + Math.floor(this.R() * (hi - lo + 1)), f.x + sx * k + (this.R() - .5) * 1.6, f.z + sz * k + (this.R() - .5) * 1.6); }
  }
  c_shoot(p: Player, c: Cmd) {
    const s = p.inv[p.h], G = gear(s), t = G?.def.tool; if (!s || !G || !['bow', 'crossbow', 'throw'].includes(t!) || this.clock < p.cd - .1) return; const a = +c.a || 0, ammo = t === 'throw' ? s.i : G.def.ammo!.find(i => count(p.inv, i)); if (!ammo) return this.toast(t === 'crossbow' ? 'No bolts' : s.i === 'sling' ? 'No stones' : 'No arrows', p.id, 'warn');
    const pow = t === 'bow' ? clamp(+c.pow || 0, .25, 1) : 1, A = ITEMS[ammo]; take(p.inv, ammo, 1); this.dirtyInv.add(p.id); p.cd = this.clock + (t === 'crossbow' ? G.spd * G.draw : t === 'throw' ? .55 : .4); p.stam = Math.max(0, p.stam - 5 * G.stam);
    const v = t === 'throw' ? 15 : t === 'crossbow' ? 40 : 14 + 18 * pow + (s.i === 'longbow' ? 5 : 0), life = t === 'throw' ? .75 : .35 + .6 * pow; this.arrows.push({ x: p.x + Math.sin(a) * .5, z: p.z + Math.cos(a) * .5, y: p.y, vx: Math.sin(a) * v, vz: Math.cos(a) * v, life, dmg: G.dmg * (A.mul ?? 1) * (.35 + .65 * pow) * (1 + this.lvl(p, 'hunt') * .06 + this.charm(p, 'might')), by: p.id, i: ammo, burn: A.burn || 0, k: G }); this.fx('arrow', p.x, p.z, { a: r2(a), v, l: life, i: ammo, y: r2(p.y) }); if (t !== 'throw') this.wear(p);
  }
  c_use(p: Player, c: Cmd) {
    if (c.k === 'node') { const n = this.world.nodes[c.id]; if (!n || this.st.gone(n.id) || !this.near(p, n.x, n.z)) return; if (NODES[n.k].tool) return; this.fx('pick', n.x, n.z, { k: n.k }); this.breakNode(n, p); return; }
    if (c.k === 'item') { const g = this.st.items.get(c.id); if (g && this.near(p, g.x, g.z) && Math.abs((g.y ?? this.st.ground(g.x, g.z)) - p.y) < 1.8) this.pickup(p, g); return; }
    if (c.k === 'mob') {
      const m = this.mobs.get(c.id); if (!m || !this.near(p, m.x, m.z, 4)) return;
      if (m.k === 'sled') { if (c.alt) { const l = this.stores(p); void l; this.send({ m: 'open', id: 'e' + m.id, inv: m.inv, name: 'Pulk sled' }, p.id); } else if (m.own === p.id) { m.own = undefined; this.fx('drop', m.x, m.z); } else if (!m.own) { for (const q of this.mobs.values()) if (q.k === 'sled' && q.own === p.id) q.own = undefined; m.own = p.id; this.fx('drop', m.x, m.z); } }
      if (m.k === 'dog' && (m.own === p.id || !m.own)) { m.own = p.id; m.n = hashId(p.id); if (c.alt) { m.st = m.st === 'stay' ? 'follow' : 'stay'; this.toast(m.st === 'stay' ? 'Your husky will wait here' : 'Your husky comes along', p.id, 'info'); } else { this.fx('pet', m.x, m.z); p.kos = Math.min(100, p.kos + 3); m.tm = 3; } return; }
      if (m.k === 'sami') { this.bump('ailu'); this.send({ m: 'trade', line: this.ailu() }, p.id); m.an = 'wave'; m.tm = 1.4; } return;
    }
    if (c.k === 'player') { const q = this.players.get(c.id); if (q && q.down && this.near(p, q.x, q.z)) { q.down = 0; q.hp = 30; q.warm = Math.max(q.warm, 30); this.toast(`${p.name} pulled ${q.name} back to their feet`); this.fx('revive', q.x, q.z); this.xp(p, 'endure', 15); } return; }
    if (c.k === 'ice') return this.cutHole(p, +c.x, +c.z);
    const s = this.st.structs.get(c.id); if (!s || !this.near(p, s.x, s.z, 4) || Math.abs(s.y - p.y) > 2) return; const d = BUILD[s.t];
    if (d.fire) return this.useFire(p, s, c); if (isDoor(s.t)) { s.s.open = !s.s.open; this.fx('door', s.x, s.z); this.upd(s); return; } if (d.beds) return this.sleep(p, s); if (d.rack) return this.useRack(p, s);
    switch (s.t) {
      case 'sign': { const x = String(c.x ?? '').replace(/[<>]/g, '').slice(0, 40).trim(); if (c.x !== undefined) { s.s.x = x; this.upd(s); } break; }
      case 'fishtrap': if (s.s.n > 0) { this.give(p, 'fish', s.s.n); s.s.n = 0; this.bump('game'); this.xp(p, 'fish', 6); this.upd(s); } else this.toast('Nothing yet. Fish find it in their own time', p.id); break;
      case 'icehole': this.startFish(p, s); break;
      case 'runestone': if (!this.runes.includes(s.s.rune)) { this.runes.push(s.s.rune); const r = RUNES.find(q => q.id === s.s.rune)!; this.send({ m: 'rune', id: r.id }); this.toast(`${r.name}. ${r.fx}`, undefined, 'rune'); this.fx('rune', s.x, s.z); this.dirtyInv.add(p.id); for (const q of this.online()) this.xp(q, 'endure', 20); } break;
      case 'page': if (!this.lore.includes(s.s.n)) this.lore.push(s.s.n); this.send({ m: 'lore', n: s.s.n }); this.removeStruct(s); break;
      case 'gift': { const l = this.loot('gift', 8); for (const q of l) if (q) this.give(p, q.i, q.n, q.d); this.fx('gift', s.x, s.z); this.removeStruct(s); break; }
      case 'varde': this.useVarde(p, s); break;
      case 'snare': if (s.s.full) { s.s.full = false; s.s.at = this.t; this.give(p, 'meat', 1); this.give(p, 'hide', 1); this.bump('game'); this.xp(p, 'hunt', 8); this.upd(s); } else this.toast('Empty. Hares move at night, far from noise', p.id); break;
      case 'barometer': { const h = stormIn(this.seed, this.t); this.toast(h < 0 ? 'High pressure. No storm within the day.' : h === 0 ? 'The needle lies on the floor. This is the storm.' : `Falling. Storm in about ${Math.max(1, Math.round(h))} hours.`, p.id, 'info'); break; }
      case 'fiddle': this.fx('music', s.x, s.z, { p: p.id }); for (const q of this.online()) if (this.near(q, s.x, s.z, 10)) q.kos = Math.min(100, q.kos + 12); break;
      default: if (s.s.inv) this.send({ m: 'open', id: 's' + s.id, inv: s.s.inv, name: d.name, only: d.acceptName || '' }, p.id);
    }
  }
  private ailu() {
    const h = stormIn(this.seed, this.t), d = dayOf(this.t), L = ['Come in from the wind. Sit. What have you to trade?', 'The herd knows before we do. When they turn their tails to the west, find a roof.', 'Skis, friend. A man on foot in deep snow is a man standing still.', 'Do not cross new ice on foot. Dark ice is thin ice.', 'There are four varder on the heights. My grandfather saw them all burning, once.', 'The big one in the hills walks when there is no sun. Stone and fire, that is what it understands.', 'You smell of smoke. Good. That means you are alive.'];
    if (h > 0 && h < 14) return `Weather is coming. ${Math.round(h)} hours, no more. Be under a roof.`; if (TROLL_NIGHTS.includes(d - 1)) return 'Stay near a big fire tonight. The ground has been talking.'; if (d === JUL + 1) return 'Good yule. Tonight even the wolves keep the peace.'; return L[d % L.length];
  }
  private useFire(p: Player, s: Struct, c: Cmd) {
    const d = { ...BUILD[s.t].fire!, max: BUILD[s.t].fire!.max * upMul(s, 'max') }, st = s.s;
    if (st.ever) return; if (c.kettle) { if (!ups(s).includes('kettle') || !st.lit) return; const n = Math.min(4, Math.floor((this.t - (st.ket ?? this.t - .2)) * 24 / 1.5)); if (n < 1) return this.toast('The kettle is still melting snow', p.id); st.ket = this.t; this.give(p, 'water', n); this.fx('sip', s.x, s.z); return this.upd(s); } let item: string | undefined = c.item; const l = this.stores(p);
    if (!item) for (const i of ['firewood', 'stick', 'log', 'coal', 'blubber', 'plank', 'resin', 'tallow']) if (l.some(q => count(q.inv, i))) { item = i; break; }
    const lit = () => { if (st.lit) return true; if ((st.emb || 0) > 0) { st.lit = true; st.emb = 0; this.fx('ignite', s.x, s.z); return true; } if ((st.fuel || 0) <= 0) return false; const t = p.inv[p.h]?.i; const tinder = t === 'torch' ? '' : ['bark', 'resin', 'tallow'].find(i => l.some(q => count(q.inv, i))); if (tinder === undefined) { this.toast('You need tinder: birch bark or resin, or a burning torch', p.id, 'warn'); return false; } if (tinder) this.pay(p, { [tinder]: 1 }); st.lit = true; st.ket = this.t; this.fx('ignite', s.x, s.z); this.bump('fires'); if (s.t === 'campfire') this.bump('campfire'); return true; };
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
    let n = 0; const big = BUILD[s.t].rack || 8, sp = upMul(s, 'speed') * (s.t === 'smokehouse' ? 2 : 1); while (h.length < big) { const i = count(p.inv, 'fish') ? 'fish' : count(p.inv, 'meat') ? 'meat' : ''; if (!i) break; take(p.inv, i, 1); h.push({ i, t: this.t + .8 / sp }); n++; } if (n) { this.dirtyInv.add(p.id); this.fx('drop', s.x, s.z); this.upd(s); } else this.toast(h.length ? `Drying. Ready in ${Math.max(1, Math.round((h[0].t - this.t) * 24))} hours` : 'Bring raw meat or fish', p.id);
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
  c_craft(p: Player, c: Cmd) { const r = RECIPES.find(q => q.id === c.r); if (!r) return; if (!this.canCraft(p, r.id, true)) return; const b = r.at ? this.bench(p, r.at, r.up) : null, sp = b ? upMul(b, 'speed') : 1; p.job = { r: r.id, t: 0, n: clamp(c.n | 0, 1, 20), sp, fine: b && ups(b).some(u => UPG[u]?.kind === 'fine') ? 1.22 : 1 }; this.send({ m: 'job', j: { r: r.id, d: r.t / sp, n: p.job.n } }, p.id); }
  c_stop(p: Player) { p.job = null; p.fish = null; this.send({ m: 'job', j: null }, p.id); }
  private canCraft(p: Player, id: string, tell = false) {
    const r = RECIPES.find(q => q.id === id)!; const no = (x: string) => { if (tell) this.toast(x, p.id, 'warn'); return false; };
    if (!this.station(p, r.at)) return no(r.at === 'loom' ? 'You need a loom' : r.at === 'fire' ? 'You need a burning fire' : `You need a ${r.at === 'chop' ? 'chopping block' : r.at}`); if (r.up && !this.station(p, r.at, r.up)) return no(`Needs the improvement: ${UPG[r.up].name}`); if (r.needTool && !p.inv.some(s => s && ITEMS[s.i].tool === r.needTool)) return no(`You need an ${r.needTool}`); if (!this.has(p, r.in)) return no('Missing materials');
    const t = p.inv.map(s => s ? { ...s } : null); for (const [i, n] of Object.entries(r.in)) take(t, i, n); if (add(t, r.out, r.n)) return no('No room in your pack'); return true;
  }
  private finishCraft(p: Player) {
    const j = p.job!, r = RECIPES.find(q => q.id === j.r)!; if (!this.canCraft(p, r.id, true)) { p.job = null; this.send({ m: 'job', j: null }, p.id); return; } this.pay(p, r.in); let n = r.n; if (r.cat === 'Food' && this.R() < this.lvl(p, 'fish') * .05) n++; this.give(p, r.out, n, ITEMS[r.out].dur ? Math.round(ITEMS[r.out].dur! * j.fine) : undefined, true); this.bump('c_' + r.out, n); this.xp(p, r.cat === 'Food' ? 'fish' : 'build', r.cat === 'Food' ? 3 : 2.5); this.fx('craft', p.x, p.z, { i: r.out });
    if (r.at === 'forge' && r.cat !== 'Materials' && r.out !== 'lantern') this.bump('irontool'); j.n--; j.t = 0; if (j.n <= 0 || !this.canCraft(p, r.id)) p.job = null; this.send({ m: 'job', j: p.job ? { r: r.id, d: r.t / j.sp, n: p.job.n } : null }, p.id);
  }
  c_build(p: Player, c: Cmd) {
    const d = BUILD[c.b]; if (!d || d.hidden || !this.near(p, +c.x, +c.z, 9)) return; const pl = this.st.place(c.b, +c.x, +c.z, Math.round(((+c.r || 0) % 8 + 8) % 8 * 3) / 3, clamp(c.l | 0, 0, 2)); if (!pl.ok) return this.toast(pl.why || 'Cannot build here', p.id, 'warn'); if (!this.has(p, d.cost)) return this.toast('Missing materials', p.id, 'warn');
    if (d.kind === 'free' && d.box![0] > .1) for (const q of this.online()) if (Math.abs(q.y - pl.y) < 1.5 && dist(q.x, q.z, pl.x, pl.z) < Math.min(...d.box!) * .8 + .1) return this.toast('Someone is standing there', p.id, 'warn');
    this.pay(p, d.cost); this.bump('b_' + c.b); this.xp(p, 'build', 3); this.fx('build', pl.x, pl.z, { b: c.b, y: r2(pl.y) }); for (const id of pl.rm || []) { const o = this.st.structs.get(id); if (o) this.ruin(o, 1, p, true); }
    if (d.kind === 'entity') { this.spawn('sled', pl.x, pl.z, { r: pl.r, inv: Array(20).fill(null), keep: true }); return; }
    const s: any = {}; if (d.inv) s.inv = Array(d.inv).fill(null); if (d.fire) { s.fuel = 0; s.lit = false; } if (c.b === 'porridge') s.full = true; if (c.b === 'snare' || c.b === 'fishtrap') { s.at = this.t; s.n = 0; } if (d.paint && c.p > 0 && c.p < PAINTS.length) s.c = c.p | 0; if (d.trim && c.p2 > 0 && c.p2 < PAINTS.length) s.c2 = c.p2 | 0; const o = this.addStruct(c.b, pl.x, pl.z, pl.r, s, true, { y: pl.y, l: pl.l }); o.hp = maxHp(o, this.lvl(p, 'build')); this.send({ m: 'st', s: o }); this.st.version++;
    if (d.kind === 'edge' || d.kind === 'cell') for (const q of this.online()) { const [x, z] = this.st.collide(q.x, q.z, .3, false, q.y); if (dist(x, z, q.x, q.z) > .05) { q.x = x; q.z = z; this.send({ m: 'warp', x, z, soft: 1 }, q.id); } }
  }
  c_demolish(p: Player, c: Cmd) {
    if (c.k === 'mob') { const m = this.mobs.get(c.id); if (m?.k === 'sled' && this.near(p, m.x, m.z, 5)) { if (m.inv!.some(Boolean)) return this.toast('Empty it first', p.id, 'warn'); this.mobs.delete(m.id); this.give(p, 'log', 2); } return; }
    const s = this.st.structs.get(c.id); if (!s || !this.near(p, s.x, s.z, 9)) return; const d = BUILD[s.t]; if (d.hidden || s.s.ever) return this.toast('Leave it be', p.id); if (s.s.inv?.some(Boolean)) return this.toast('Empty it first', p.id, 'warn');
    if (this.st.orphans(s).some(o => BUILD[o.t].kind !== 'wall')) return this.toast('Take down what stands on it first', p.id, 'warn'); this.ruin(s, .6, p); this.fx('demolish', s.x, s.z, { y: r2(s.y) });
  }
  private refund(s: Struct, k: number, p?: Player) { const pay = (cost: Record<string, number>, k: number) => { for (const [i, n] of Object.entries(cost)) { const q = Math.floor(n * k + (k < 1 ? .35 : 0)); if (q > 0) { if (p) this.give(p, i, q); else this.dropItem(i, q, s.x + this.R() - .5, s.z + this.R() - .5, undefined, undefined, undefined, s.y); } } }; pay(BUILD[s.t].cost, k); for (const u of ups(s)) if (UPG[u]) pay(UPG[u].cost, k * .6); }
  /** remove a piece, and let whatever it carried come down with it */
  private ruin(s: Struct, refund: number, p?: Player, swap = false) { if (!this.st.structs.has(s.id)) return; const l = swap ? [] : this.st.orphans(s); if (refund) this.refund(s, refund, p); if (s.s.inv) for (const q of s.s.inv) if (q) this.dropItem(q.i, q.n, s.x + this.R() - .5, s.z + this.R() - .5, q.d, undefined, q.u, s.y); this.removeStruct(s); for (const o of l) { if (!p) this.fx('demolish', o.x, o.z, { y: r2(o.y) }); this.ruin(o, refund, p); } }
  /** a beast or a troll hits a building */
  batter(s: Struct, n: number, m: Mob) { if (ups(s).includes('spikes')) this.hurtMob(m, 26, undefined, m.r + Math.PI); s.hp -= n; this.fx('thud', s.x, s.z); if (s.hp <= 0) { this.fx('demolish', s.x, s.z); this.ruin(s, .4); return true; } this.upd(s); return false; }

  // ---------------------------------------------------------------- improving, painting, mending
  /** the pieces an "everything in this house" order touches */
  private alike(s: Struct): Struct[] { const f = this.st, r = f.roomAt(s.x + .3, s.z + .3, s.y) || f.roomAt(s.x - .3, s.z - .3, s.y), k = BUILD[s.t].kind; if (k === 'free' || k === 'wall') return [s]; const cells = r ? r.cells : null, l: Struct[] = []; for (const q of f.structs.values()) if ((q.t === s.t || (isWall(q.t) && isWall(s.t))) && dist(q.x, q.z, s.x, s.z) < 26 && (!cells || cells.some(c => Math.abs(Math.floor(c % (1 << 20) / 1024) - 512 + .5 - q.x / 2) <= .55 && Math.abs(c % 1024 - 512 + .5 - q.z / 2) <= .55))) l.push(q); return l; }
  private improve(p: Player, s: Struct, u: string): string { const U = UPG[u], have = ups(s); if (!U || !U.for.includes(s.t)) return 'That does not fit here'; if (have.includes(u)) return 'Already done'; if (U.need && !have.includes(U.need)) return `Needs ${UPG[U.need].name.toLowerCase()} first`; if (!this.has(p, U.cost)) return 'Missing materials'; this.pay(p, U.cost); const was = maxHp(s); s.s.up = [...have.filter(o => UPG[o].slot !== U.slot || o === U.need), u]; s.hp = s.hp * maxHp(s) / was; if (U.inv && s.s.inv) s.s.inv.push(...Array(U.inv).fill(null)); this.upd(s); return ''; }
  c_upgrade(p: Player, c: Cmd) {
    const s = this.st.structs.get(c.id), u = String(c.u); if (!s || !this.near(p, s.x, s.z, 9) || BUILD[s.t].hidden) return; const l = c.all ? this.alike(s).filter(q => UPG[u]?.for.includes(q.t) && !ups(q).includes(u)).sort((a, b) => dist(a.x, a.z, p.x, p.z) - dist(b.x, b.z, p.x, p.z)) : [s]; let n = 0, why = ''; for (const q of l) { why = this.improve(p, q, u); if (why) break; n++; } if (n) { this.fx('build', s.x, s.z, { b: s.t, y: r2(s.y) }); this.xp(p, 'build', 4 * n); this.bump('upgraded', n); if (n > 1) this.toast(`${UPG[u].name}: ${n} pieces`, p.id, 'good'); } if (why && (!n || why !== 'Already done')) this.toast(n ? `${n} done. ${why} for the rest` : why, p.id, 'warn');
  }
  c_paint(p: Player, c: Cmd) { const s = this.st.structs.get(c.id), k = c.col | 0; if (!s || !this.near(p, s.x, s.z, 9) || !BUILD[s.t].paint || k < 0 || k >= PAINTS.length) return; const f = c.part === 2 ? 'c2' : 'c'; for (const q of c.all ? this.alike(s) : [s]) if ((f === 'c' ? BUILD[q.t].paint : BUILD[q.t].trim) && (q.s[f] || 0) !== k) { if (k) q.s[f] = k; else delete q.s[f]; this.upd(q); } this.bump('painted'); this.fx('paint', s.x, s.z, { c: k, y: r2(s.y) }); }
  c_mend(p: Player, c: Cmd) { const s = this.st.structs.get(c.id); if (!s || !this.near(p, s.x, s.z, 9)) return; const l = (c.all ? this.alike(s) : [s]).filter(q => q.hp < maxHp(q)); if (!l.length) return this.toast('Nothing to mend', p.id); let n = 0; for (const q of l) { const cost: Record<string, number> = q.t === 'wall_stone' ? { stone: 2 } : { stick: 2 }; if (!this.has(p, cost)) { this.toast('Mending takes sticks, or stone for stone', p.id, 'warn'); break; } this.pay(p, cost); q.hp = maxHp(q, this.lvl(p, 'build')); this.upd(q); n++; } if (n) { this.fx('hammer', s.x, s.z); this.xp(p, 'build', n); } }
  /** fit an improvement to something you carry or wear */
  c_mod(p: Player, c: Cmd) {
    const M = MODS[c.u], e = c.e as Slot, s = c.e ? p.eq[e] : p.inv[c.i | 0]; if (!M || !s || !M.on.includes(classOf(s.i))) return; const no = (x: string) => this.toast(x, p.id, 'warn'); if (!this.station(p, M.at)) return no(`You need a ${M.at}`); if (M.up && !this.station(p, M.at, M.up)) return no(`Needs the improvement: ${UPG[M.up].name}`); if (s.u?.includes(c.u)) return no('Already done'); if (!this.has(p, M.cost)) return no('Missing materials');
    this.pay(p, M.cost); const was = gear(s)!.dur; s.u = [...(s.u || []).filter(o => MODS[o]?.slot !== M.slot), c.u]; const now = gear(s)!.dur; if (s.d !== undefined && now !== was) s.d = Math.max(1, s.d + now - was); this.dirtyInv.add(p.id); this.bump('modded'); this.xp(p, 'build', 6); this.fx('craft', p.x, p.z, { i: s.i }); this.toast(`${ITEMS[s.i].name}: ${M.name.toLowerCase()}`, p.id, 'good');
  }
  /** a grindstone gives worn tools their life back */
  c_whet(p: Player, c: Cmd) { const s = c.e ? p.eq[c.e as Slot] : p.inv[c.i | 0], g = gear(s); if (!s || !g?.dur || s.d === undefined || s.i === 'torch') return; if (!this.station(p, 'grind')) return this.toast('You need a grindstone', p.id, 'warn'); if (s.d >= g.dur) return this.toast('Good as new already', p.id); const n = Math.max(1, Math.ceil((1 - s.d / g.dur) * 4)); if (!this.has(p, { stone: n })) return this.toast(`Takes ${n} stones`, p.id, 'warn'); this.pay(p, { stone: n }); s.d = g.dur; this.dirtyInv.add(p.id); this.fx('grind', p.x, p.z); }
  private container(p: Player, id: string): { inv: Slotted[]; s?: Struct; m?: Mob } | null { if (id === 'i') return { inv: p.inv }; const n = +id.slice(1); if (id[0] === 's') { const s = this.st.structs.get(n); return s?.s.inv && this.near(p, s.x, s.z, 5) ? { inv: s.s.inv, s } : null; } if (id[0] === 'e') { const m = this.mobs.get(n); return m?.inv && this.near(p, m.x, m.z, 5) ? { inv: m.inv, m } : null; } return null; }
  private mayHold(p: Player, c: { s?: Struct }, i: string) { if (!c.s || fits(c.s.t, i)) return true; this.toast(`${BUILD[c.s.t].acceptName} only`, p.id, 'warn'); return false; }
  private touched(p: Player, c: { s?: Struct; m?: Mob }) { if (c.s) { if ((c.s.t === 'backpack') && !c.s.s.inv.some(Boolean)) this.removeStruct(c.s); else this.upd(c.s); } else if (c.m) this.send({ m: 'cont', id: 'e' + c.m.id, inv: c.m.inv }); this.dirtyInv.add(p.id); }
  c_move(p: Player, c: Cmd) { // drag one slot onto another
    const A = this.container(p, String(c.a)), B = this.container(p, String(c.b)); if (!A || !B) return; const i = c.i | 0, j = c.j | 0; if (i < 0 || j < 0 || i >= A.inv.length || j >= B.inv.length || (A.inv === B.inv && i === j)) return; const s = A.inv[i], d = B.inv[j]; if (!s || !this.mayHold(p, B, s.i) || (d && d.i !== s.i && !this.mayHold(p, A, d.i))) return; const n = clamp(c.n ? c.n | 0 : s.n, 1, s.n), def = ITEMS[s.i];
    if (!d) { if (n === s.n) { B.inv[j] = s; A.inv[i] = null; } else { B.inv[j] = { ...s, n }; s.n -= n; } } else if (d.i === s.i && def.stack > 1) { const k = Math.min(n, def.stack - d.n); d.n += k; s.n -= k; if (!s.n) A.inv[i] = null; } else if (n === s.n) { A.inv[i] = d; B.inv[j] = s; } this.touched(p, A); if (B.inv !== A.inv) this.touched(p, B);
  }
  c_quick(p: Player, c: Cmd) { const A = this.container(p, String(c.a)), B = this.container(p, String(c.b)); if (!A || !B) return; const s = A.inv[c.i | 0]; if (!s || !this.mayHold(p, B, s.i)) return; const left = add(B.inv, s.i, s.n, s.d, s.u); if (left) s.n = left; else A.inv[c.i | 0] = null; this.touched(p, A); this.touched(p, B); }
  c_stash(p: Player, c: Cmd) { const B = this.container(p, String(c.b)); if (!B) return; for (let i = HOT; i < p.inv.length; i++) { const s = p.inv[i]; if (!s) continue; if ((c.same && !count(B.inv, s.i)) || (B.s && !fits(B.s.t, s.i))) continue; const l = add(B.inv, s.i, s.n, s.d, s.u); if (l) s.n = l; else p.inv[i] = null; } this.touched(p, B); }
  c_loot(p: Player, c: Cmd) { const A = this.container(p, String(c.a)); if (!A) return; for (let i = 0; i < A.inv.length; i++) { const s = A.inv[i]; if (!s) continue; const l = add(p.inv, s.i, s.n, s.d, s.u); if (l) s.n = l; else A.inv[i] = null; } this.touched(p, A); }
  c_drop(p: Player, c: Cmd) { const s = p.inv[c.i | 0]; if (!s) return; const n = clamp(c.n ? c.n | 0 : s.n, 1, s.n); this.dropItem(s.i, n, p.x + Math.sin(p.r) * 1.3, p.z + Math.cos(p.r) * 1.3, s.d, p.id, s.u, p.y); s.n -= n; if (!s.n) p.inv[c.i | 0] = null; this.dirtyInv.add(p.id); this.fx('drop', p.x, p.z); }
  c_unequip(p: Player, c: Cmd) { const e = c.e as Slot; if (!EQUIP.includes(e)) return; const s = p.eq[e]; if (!s) return; if (add(p.inv, s.i, 1, s.d, s.u)) return this.toast('No room in your pack', p.id, 'warn'); p.eq[e] = null; this.dirtyInv.add(p.id); this.send({ m: 'pl', p: this.looks(p) }); }
  c_item(p: Player, c: Cmd) { // eat, drink, wear
    const i = c.i | 0, s = p.inv[i]; if (!s) return; const d = ITEMS[s.i];
    if (d.wear) { const old = p.eq[d.wear]; p.eq[d.wear] = s; p.inv[i] = old; this.dirtyInv.add(p.id); this.send({ m: 'pl', p: this.looks(p) }); this.fx('cloth', p.x, p.z); return; }
    if (d.balm) { p.balm = this.clock + 260; s.n--; if (!s.n) p.inv[i] = null; this.dirtyInv.add(p.id); this.fx('cloth', p.x, p.z); return this.toast('You smell of resin and moss. Noses will pass you by for a while', p.id, 'good'); }
    if (!d.food && !d.water && !d.hp && !d.rest) return; if (d.food && !d.water && !d.hp && !d.rest && p.food > 97) return this.toast('You are full', p.id);
    p.food = Math.min(100, p.food + (d.food || 0)); p.water = Math.min(100, p.water + (d.water || 0)); p.hp = Math.min(100, p.hp + (d.hp || 0)); p.rest = Math.min(100, p.rest + (d.rest || 0)); p.heat = Math.max(p.heat, d.heat || 0); p.kos = Math.min(100, p.kos + (d.cozy || 0)); if (d.heat) p.warm = Math.min(100, p.warm + 6);
    if (d.risk && this.R() < d.risk) { this.hurt(p, 9, 'raw food', true); p.water = Math.max(0, p.water - 14); this.toast('Your stomach turns. Cook it next time', p.id, 'warn'); } s.n--; if (!s.n) p.inv[i] = null; this.dirtyInv.add(p.id); this.bump('ate_' + s.i); if (d.water && d.heat) this.bump('drank'); this.fx(d.water && !d.food ? 'sip' : 'eat', p.x, p.z, { p: p.id });
  }
  c_snow(p: Player) { if (this.st.floorAt(p.x, p.z)) return; p.water = Math.min(100, p.water + 7); p.warm = Math.max(0, p.warm - 5); this.fx('snow', p.x, p.z); }
  c_trade(p: Player, c: Cmd) { const t = TRADES[c.i | 0]; if (!t) return; let ok = false; for (const m of this.mobs.values()) if (m.k === 'sami' && this.near(p, m.x, m.z, 6)) ok = true; if (!ok) return; if (count(p.inv, t.give[0]) < t.give[1]) return this.toast('You do not have enough', p.id, 'warn'); take(p.inv, t.give[0], t.give[1]); if (t.get[0] === 'dog') { this.dirtyInv.add(p.id); const m = this.spawn('dog', p.x + 1.5, p.z + 1, { own: p.id, n: hashId(p.id), st: 'follow', keep: true }); this.fx('bark', m.x, m.z); this.toast('A husky of your own. E to pet it, F to tell it to stay', p.id, 'good'); } else this.give(p, t.get[0], t.get[1]); this.bump('trades'); this.fx('trade', p.x, p.z); }
  c_wake(p: Player) { this.wake(p); }
  private sleep(p: Player, s: Struct) {
    const d = BUILD[s.t], used = new Set<number>(); for (const q of this.players.values()) if (q !== p && q.sleep === s.id) used.add(q.lie || 0); const n = d.beds!.findIndex((_, i) => !used.has(i)); if (n < 0) return this.toast('Someone sleeps here', p.id); if (p.rest > 82 && !isNight(this.t)) return this.toast('You are not tired', p.id); if (p.warm < 12) return this.toast('You are too cold to sleep. Get warm first', p.id, 'warn'); for (const m of this.mobs.values()) if (m.tgt === p.id && MOBS[m.k].dmg && !['dead', 'idle', 'eat', 'walk'].includes(m.st) && dist(m.x, m.z, p.x, p.z) < 18) return this.toast('Not while something hunts you', p.id, 'warn');
    const [a, b, h] = d.beds![n], x = s.x + a * Math.cos(s.r) + b * Math.sin(s.r), z = s.z - a * Math.sin(s.r) + b * Math.cos(s.r); p.sleep = s.id; p.lie = n; p.bed = { x: p.x, z: p.z, y: p.y }; p.slept = this.t; p.job = null; p.x = x; p.z = z; p.y = s.y; this.send({ m: 'sleep', on: 1, x, z, r: s.r, y: r2(s.y + (d.lie || 0) + (h || 0)) }, p.id); this.sleepers();
  }
  wake(p: Player) { if (!p.sleep) return; const s = this.st.structs.get(p.sleep); p.sleep = 0; if (this.t - p.slept > .16) this.bump('slept'); if (s) { const w = (BUILD[s.t].box![0] || .4) + .5; let o: [number, number] | null = null; for (const [a, b] of [[w, 0], [-w, 0], [w, .7], [-w, .7], [0, 1.5], [w, -.7], [-w, -.7]]) { const x = s.x + a * Math.cos(s.r) + b * Math.sin(s.r), z = s.z - a * Math.sin(s.r) + b * Math.cos(s.r), [cx, cz] = this.st.collide(x, z, .3, false, s.y); if (dist(cx, cz, x, z) < .06 && this.st.sight(s.x, s.z, x, z, s.y) && Math.abs(this.st.stand(x, z, s.y) - s.y) < .4) { o = [x, z]; break; } } if (o) [p.x, p.z] = o; else if (p.bed) { p.x = p.bed.x; p.z = p.bed.z; } p.y = this.st.stand(p.x, p.z, s.y); } this.send({ m: 'sleep', on: 0, x: p.x, z: p.z, y: p.y }, p.id); this.sleepers(); }
  private sleepers() { const o = this.online().filter(p => !p.dead), n = o.filter(p => p.sleep).length; this.speed = n && n === o.length ? 14 : 1; this.send({ m: 'sleepers', n, of: o.length }); }
  private pickup(p: Player, g: Ground) { if (weight(p.inv) > this.cap(p) * 1.5) return this.toast('You cannot carry more. Build a sled', p.id, 'warn'); const left = add(p.inv, g.i, g.n, g.d, g.u); if (left === g.n) return this.toast('Your pack is full', p.id, 'warn'); this.send({ m: 'got', i: g.i, n: g.n - left }, p.id); this.bump('got_' + g.i, g.n - left); this.dirtyInv.add(p.id); if (left) { g.n = left; this.send({ m: 'it', g }); } else { this.st.items.delete(g.id); this.send({ m: 'ix', id: g.id, p: p.id }); } }

  // ---------------------------------------------------------------- damage
  hurt(p: Player, n: number, why: string, quiet = false, m?: Mob) {
    if (p.dead || p.down || !p.on) return; if (!quiet && p.f & F.dodge) { this.fx('dodge', p.x, p.z); return; } n *= (why === 'cold' || why === 'hunger' || why === 'thirst' ? 1 : this.D.dmg) * (this.rune('algiz') && !quiet ? .8 : 1); if (!quiet) { n *= 1 - Math.min(.5, this.worn(p, 'armor')); const sh = p.eq.off, g = gear(sh); if (sh && g && m && Math.abs(wrapPi(Math.atan2(m.x - p.x, m.z - p.z) - p.r)) < 1.25) { n *= 1 - Math.min(.75, g.guard); sh.d = (sh.d ?? g.dur) - 6; this.fx('block', p.x, p.z); if (sh.d <= 0) { p.eq.off = null; this.toast(`${g.def.name} splinters`, p.id, 'warn'); this.send({ m: 'pl', p: this.looks(p) }); } this.dirtyInv.add(p.id); } } p.hp -= n; if (!quiet) { p.hurt = this.clock; this.fx('hurt', p.x, p.z, { p: p.id, n: Math.round(n) }); if (p.sleep) this.wake(p); if (p.job) { p.job = null; this.send({ m: 'job', j: null }, p.id); } }
    if (p.hp <= 0) { p.hp = 0; p.sleep = 0; p.job = null; p.fish = null; const mates = this.online().some(q => q !== p && !q.dead && !q.down); if (mates) { p.down = 60; this.toast(`${p.name} is down! Reach them within a minute`, undefined, 'warn'); this.send({ m: 'down', why }, p.id); } else this.die(p, why); this.sleepers(); }
  }
  private die(p: Player, why: string) {
    p.dead = true; p.down = 0; this.bump('deaths'); const inv = p.inv.filter(Boolean); if (inv.length) { const s: Slotted[] = Array(32).fill(null); inv.forEach((q, i) => s[i] = q); let { x, z } = p; if (this.st.onIce(x, z) && this.world.ice(x, z, this.t) < .5) { x = p.safe.x; z = p.safe.z; } const y = this.st.stand(x, z, p.y); this.addStruct('backpack', x, z, p.r, { inv: s, name: p.name }, false, { y, l: this.st.level(x, z, y) }); } p.inv = Array(INV).fill(null); this.dirtyInv.add(p.id);
    const perma = this.D.perma && !this.online().some(q => !q.dead); if (perma) this.over = true; this.send({ m: 'dead', why, day: dayOf(this.t), perma, stats: this.stats }, p.id); this.toast(`${p.name} was lost to ${why}`, undefined, 'warn'); for (const m of this.mobs.values()) if (m.own === p.id && m.k !== 'dog') m.own = undefined; this.sleepers();
  }
  private respawn(p: Player) { if (!p.dead || this.over) return; const b = p.bed || this.world.start; p.dead = false; p.x = b.x; p.z = b.z; p.y = this.st.stand(b.x, b.z, (b as any).y ?? 0); p.hp = 65; p.warm = 70; p.food = Math.max(45, p.food); p.water = Math.max(45, p.water); p.rest = Math.max(50, p.rest); p.wet = 0; p.crack = 0; p.heat = 60; add(p.inv, 'torch', 1); add(p.inv, 'bark', 1); this.dirtyInv.add(p.id); this.send({ m: 'warp', x: p.x, z: p.z, y: p.y, alive: 1 }, p.id); this.sleepers(); }
  hurtMob(m: Mob, n: number, p?: Player, a = 0, knock = 0) {
    const d = MOBS[m.k]; if (m.st === 'dead') return; if (m.k === 'dog') { m.hp -= n; if (m.hp <= 0) { m.hp = 1; m.st = 'hurt'; m.tm = 45; } return; } m.hp -= n; m.hit = true; this.fx('hit', m.x, m.z, { id: m.id, k: m.k, n: Math.round(n) }); if (m.st === 'sleep') { m.st = 'warn'; m.tm = 1; this.fx('roar', m.x, m.z, { k: m.k }); } if (p) m.tgt = p.id; m.aw = 1.2;
    if (d.brain === 'pack' && ['wind', 'strike', 'recover', 'charge'].includes(m.st)) { m.st = 'recover'; m.tm = .75; m.bit = false; m.cd = Math.max(m.cd, 1.6); } this.wild.shaken(m, d.brain === 'pack' ? .08 : 0); if (m.k !== 'troll' || knock > 1) { const k = (.35 + knock) * Math.min(1, .5 / d.r + .3); [m.x, m.z] = this.st.move(m.x, m.z, Math.sin(a) * k, Math.cos(a) * k, d.r, true); m.v = 0; }
    if (d.mood === 'flee') { m.st = d.brain === 'bird' ? 'fly' : 'flee'; m.tm = 6; this.alarm(m); } else if (d.mood === 'charge' && !['warn', 'wind', 'strike', 'recover'].includes(m.st)) { m.st = 'chase'; m.tm = 9; }
    if (m.hp <= 0) { m.st = 'dead'; m.an = 'die'; m.tm = 1.5; this.fx('die', m.x, m.z, { k: m.k }); this.bump('k_' + m.k); if (d.brain !== 'pack' && m.k !== 'troll') this.bump('game'); this.wild.died(m); this.wild.lost(m); const knife = p && p.inv.some(s => s && ITEMS[s.i].tool === 'knife'); if (p) this.xp(p, 'hunt', d.xp); for (const [i, lo, hi, ch] of d.drops) if (this.R() < (ch ?? 1)) { let c = lo + Math.floor(this.R() * (hi - lo + 1)); if (knife && (i === 'meat' || i === 'hide')) c = Math.ceil(c * 1.35); for (let q = c; q > 0; q -= 3) this.dropItem(i, Math.min(3, q), m.x + (this.R() - .5) * 1.8, m.z + (this.R() - .5) * 1.8); }
      if (m.k === 'troll') this.toast('The troll falls. The hills are quiet.', undefined, 'rune'); }
  }
  private alarm(m: Mob) { if (m.pack) for (const q of this.mobs.values()) if (q !== m && q.pack === m.pack && q.k === m.k && q.st !== 'dead' && dist(q.x, q.z, m.x, m.z) < 26) { q.st = 'flee'; q.tm = 4 + this.R() * 2; q.tgt = m.tgt; } }

  // ---------------------------------------------------------------- simulation step
  step(dt: number) {
    if (this.over) return; this.clock += dt; this.tick++; const g = dt * this.speed, dtD = g / DAY; const t0 = this.t; this.t += dtD; this.w = weatherAt(this.seed, this.t, this.force);
    for (const f of [...this.falling]) if (this.clock >= f.at) { this.falling.splice(this.falling.indexOf(f), 1); this.land(f); }
    this.stepArrows(dt); this.stepFires(g); for (const p of this.players.values()) if (p.on && !p.dead) this.stepPlayer(p, dt, g); this.wild.tick(dt); for (const m of [...this.mobs.values()]) this.stepMob(m, dt);
    this.slow += dt; if (this.slow >= 1) { this.slow = 0; this.second(t0); }
  }
  private stepArrows(dt: number) {
    for (const a of [...this.arrows]) { const nx = a.x + a.vx * dt, nz = a.z + a.vz * dt; let end = false, hx = nx, hz = nz, keep = a.i === 'snowball' || a.burn ? 0 : a.i === 'throwaxe' ? 1 : .75; for (const m of this.mobs.values()) if (m.st !== 'dead' && (m.alt || 0) < 3 && MOBS[m.k].mood !== 'none' && segDist(m.x, m.z, a.x, a.z, nx, nz)[0] < MOBS[m.k].r + .28) { let n = a.dmg * (['idle', 'eat', 'walk', 'sleep'].includes(m.st) ? 1.6 : 1); if (m.k === 'troll') n = n * a.k.troll + a.burn * 2; else n += a.burn; if (a.k.bleed) m.bleed = a.k.bleed; this.hurtMob(m, n, this.players.get(a.by), Math.atan2(a.vx, a.vz)); if (a.burn) this.fx('ignite', m.x, m.z); end = true; hx = m.x; hz = m.z; if (keep < 1) keep *= .65; break; }
      if (!end && a.i === 'snowball') for (const q of this.online()) if (q.id !== a.by && Math.abs(q.y - a.y) < 1.5 && segDist(q.x, q.z, a.x, a.z, nx, nz)[0] < .5) { this.fx('poofsnow', q.x, q.z); q.kos = Math.min(100, q.kos + 2); end = true; hx = q.x; hz = q.z; break; }
      if (!end) this.world.near((a.x + nx) / 2, (a.z + nz) / 2, 3.2, n => { const d = NODES[n.k]; if (d.block && !this.st.gone(n.id) && segDist(n.x, n.z, a.x, a.z, nx, nz)[0] < d.r * n.s) { end = true; hx = n.x - Math.sign(a.vx) * .6; hz = n.z - Math.sign(a.vz) * .6; } }); if (!end && !this.st.sight(a.x, a.z, nx, nz, a.y)) { end = true; hx = a.x; hz = a.z; } a.life -= dt; if (a.life <= 0) end = true; a.x = nx; a.z = nz; if (end) { this.arrows.splice(this.arrows.indexOf(a), 1); if (this.R() < keep) this.dropItem(a.i, 1, hx, hz); this.fx(a.i === 'snowball' ? 'poofsnow' : 'arrowend', hx, hz); } }
  }
  private stepFires(g: number) {
    const frost = 1 + Math.max(0, -airTemp(this.seed, this.t, this.w, this.vardes) - 6) / 26;
    for (const s of this.st.structs.values()) { const d = BUILD[s.t].fire; if (!d || s.s.ever) continue; const q = s.s; if (q.lit) { const sh = this.st.shelter(s.x, s.z, s.y), open = s.t === 'campfire' || s.t === 'torchpost', calm = upMul(s, 'calm'), ex = open ? (this.w.snow * .9 + this.w.wind * .7) * (1 - sh) * calm : 0; q.fuel -= g * d.burn * upMul(s, 'burn') * (1 + ex) * frost * (this.rune('kenaz') ? .8 : 1); if (open && this.w.kind === 'blizzard' && this.w.wind > .7 && sh < .25 && calm > .5 && this.R() < g / 90) { q.fuel = Math.min(q.fuel, 1); q.blown = true; } if (q.fuel <= 0) { q.fuel = 0; q.lit = false; q.emb = 100; if (ups(s).includes('soapstone')) q.res = 420; this.upd(s); this.fx('out', s.x, s.z); } } else if (q.emb > 0 || q.res > 0) { if (q.res > 0) q.res -= g; if (q.emb > 0) { q.emb -= g; if (q.emb <= 0) { q.emb = 0; this.upd(s); } } } }
  }
  /** how strongly a fire gives heat right now, 0 when cold */
  private glow(s: Struct, half: number) { const d = BUILD[s.t].fire!; return s.s.lit ? d.heat * upMul(s, 'heat') * Math.min(1, .45 + (s.s.fuel || 0) / half) : s.s.res > 0 ? d.heat * .5 * Math.min(1, s.s.res / 160) : 0; }
  heatAt(x: number, z: number, y?: number) { // warmth from fires, springs and beacons
    let h = 0; const at = y ?? this.st.ground(x, z), room = this.st.roomAt(x, z, y); if (room?.closed) { let s = 0; for (const f of room.fires) s += this.glow(f, 220); h = Math.min(56, s * 1.25 * (1 + room.ins * .7) / (1 + room.cells.length / 16)) * (room.openDoor ? .6 : 1); }
    this.st.structsNear(x, z, 12, s => { const d = BUILD[s.t].fire, lit = s.t === 'varde' && s.s.lit; if ((!d && !lit) || Math.abs(s.y - at) > 2) return; const R = d ? d.r * upMul(s, 'r') * 1.5 : 9, q = d ? this.glow(s, 120) : 44, k = 1 - dist(s.x, s.z, x, z) / R; if (k > 0 && q) h = Math.max(h, q * Math.pow(k, .7)); }); const sp = this.world.poi('spring'), ds = dist(sp.x, sp.z, x, z); if (ds < 9) h = Math.max(h, 40 * (1 - ds / 9) + 14); return h;
  }
  private stepPlayer(p: Player, dt: number, g: number) {
    const D = this.D, run = !!(p.f & F.run) && p.a !== 'idle', w = this.world; if (p.down) { p.down -= dt; if (p.down <= 0) this.die(p, 'their wounds'); return; }
    const onIce = this.st.onIce(p.x, p.z); if (onIce) this.stepIce(p, dt, run); else { p.crack = Math.max(0, p.crack - dt); if (w.height(p.x, p.z) > .1) p.safe = { x: p.x, z: p.z }; }
    // environment
    const sh = this.st.shelter(p.x, p.z, p.y), room = this.st.roomAt(p.x, p.z, p.y), alt = Math.max(0, this.st.ground(p.x, p.z) - 4), air = airTemp(this.seed, this.t, this.w, this.vardes) - alt * .12, heat = this.heatAt(p.x, p.z, p.y), wet = p.wet / 100, seat = p.a.startsWith('sit') ? this.seatOf(p) : null, bath = !!(seat && BUILD[seat.t].seat!.bath && heat > 10);
    let cl = 13.5 + this.worn(p, 'warm') - (p.eq.body ? 3 : 0); cl *= 1 - wet * .55; const hi = p.inv[p.h]?.i; let x = cl + heat + p.kos * .045 + this.lvl(p, 'endure') * .4 + (this.rune('isaz') ? 4 : 0) + (p.heat > 0 ? 8 : 0) + (run ? 4 : 0) + (hi === 'torch' ? 4 : hi === 'heartlamp' ? 18 : 0) + (room?.closed ? 6 + room.ins * 16 : 0) - wet * 13 + (bath ? 24 : 0);
    const lair = p.sleep ? this.st.structs.get(p.sleep) : null, soft = !!lair && lair.t !== 'bedroll'; if (lair) x += (soft ? 10 : 7) + (ups(lair).includes('furs') ? UPG.furs.heat! : 0); for (const q of this.players.values()) if (q !== p && q.on && !q.dead && dist(q.x, q.z, p.x, p.z) < 2.6) { x += 3; break; } const chill = this.w.wind * 10 * (1 - sh); const felt = air - chill + x; p.felt = lerp(p.felt, felt, Math.min(1, g * .8)); p.air = air + (room?.closed ? 6 + heat : 0); p.shel = sh;
    const d = p.felt - 8; p.warm = clamp(p.warm + (d > 0 ? Math.min(2.4, d * .06) : d * .0165 * D.cold) * g, 0, 100); p.heat = Math.max(0, p.heat - g); p.wet = clamp(p.wet - g * (bath ? 20 : heat > 12 ? 1.6 : .1) + (this.w.snow > .3 && sh < .3 && !heat ? this.w.snow * .07 * g * (1 - Math.min(.9, this.worn(p, 'dry'))) : 0), 0, 100); if (bath) { p.balm = Math.max(p.balm, this.clock + 120); p.kos = Math.min(100, p.kos + .5 * g); }
    const z = p.sleep ? .38 : 1, act = run ? 1.5 : 1; p.food = clamp(p.food - .092 * g * z * act * D.drain * (p.warm < 35 ? 1.3 : 1), 0, 100); p.water = clamp(p.water - .115 * g * z * act * D.drain, 0, 100);
    if (lair) { p.rest = Math.min(100, p.rest + (lair.t === 'doublebed' ? .84 : soft ? .72 : .5) * upMul(lair, 'speed') * g); p.hp = Math.min(100, p.hp + .06 * g); const h = hourOf(this.t); if ((p.rest >= 99 && h > 6.8 && h < 21) || p.warm < 10 || p.food <= 0 || p.water <= 0) { this.toast(p.warm < 10 ? 'You wake shaking. The fire is out' : p.food <= 0 ? 'Hunger wakes you' : p.water <= 0 ? 'Thirst wakes you' : 'You wake rested', p.id); this.wake(p); } } else p.rest = clamp(p.rest - .083 * g * D.drain * (run ? 1.3 : seat ? .35 : 1), 0, 100);
    const kt = room?.closed && room.fires.some(f => f.s.lit) ? room.kos : 0; p.kos = clamp(p.kos + (kt > p.kos ? 1.1 : -.035) * g, 0, 100);
    const ms = this.maxStam(p), over = weight(p.inv) > this.cap(p); if (run) { p.stam = Math.max(0, p.stam - dt * (p.f & F.ski ? 4.5 : 8.5) * (this.rune('raidho') ? .8 : 1) * (over ? 1.8 : 1)); this.tickXp(p, dt); } else p.stam = Math.min(ms, p.stam + dt * (p.a === 'idle' || seat ? 15 : 9) * (over ? .6 : 1)); p.stam = Math.min(p.stam, ms);
    if (p.warm <= 0) this.hurt(p, 1.0 * g, 'the cold', true); if (p.food <= 0) this.hurt(p, .28 * g, 'hunger', true); if (p.water <= 0) this.hurt(p, .38 * g, 'thirst', true); if (p.hp > 0 && p.warm > 30 && p.food > 25 && p.water > 20 && this.clock - p.hurt > 5) p.hp = Math.min(100, p.hp + .2 * (1 + p.kos / 45) * g);
    if (hi === 'torch') { const s = p.inv[p.h]!; s.d = (s.d ?? 240) - g * (1 + this.w.snow * (1 - sh)); if (s.d <= 0) this.wear(p, 1); }
    if (p.job) { const r = RECIPES.find(q => q.id === p.job!.r)!; p.job.t += dt * p.job.sp * (1 + this.lvl(p, 'build') * .05); if (p.job.t >= r.t) this.finishCraft(p); }
    if (p.fish && !p.fish.t && this.clock >= p.fish.at) { p.fish.t = this.clock; this.send({ m: 'fish', st: 'bite' }, p.id); }
    if (this.tick % 2 === 0) for (const i of this.st.items.values()) if (Math.abs(i.x - p.x) < 1.15 && Math.abs(i.z - p.z) < 1.15 && (!i.y || Math.abs(i.y - p.y) < 1) && !(i.by === p.id && this.clock - (i.at || 0) < 4) && !p.sleep && p.inv.some(s => !s || s.i === i.i) && weight(p.inv) + ITEMS[i.i].kg <= this.cap(p)) this.pickup(p, i);
    this.warn(p);
  }
  /** the seat someone is on */
  seatOf(p: { x: number; z: number; y: number }): Struct | null { let b: Struct | null = null, bd = 1.1; this.st.structsNear(p.x, p.z, 1.2, s => { if (!BUILD[s.t].seat || Math.abs(s.y - p.y) > .8) return; const d = dist(s.x, s.z, p.x, p.z); if (d < bd) { bd = d; b = s; } }); return b; }
  private xpAcc = 0; private tickXp(p: Player, dt: number) { this.xpAcc += dt; if (this.xpAcc > 6) { this.xpAcc = 0; this.xp(p, 'endure', 1.2); } }
  private warn(p: Player) { const W: [string, boolean, string][] = [['cold', p.warm < 28, 'You are freezing. Find fire or shelter'], ['food', p.food < 22, 'You are starving'], ['water', p.water < 22, 'Your mouth is dry. Melt snow at a fire'], ['rest', p.rest < 16, 'You can barely stand. Sleep soon'], ['wet', p.wet > 60, 'Soaked through. Dry off by a fire, now']]; for (const [k, on, x] of W) { if (on && !(p.warned[k] > this.clock)) { p.warned[k] = this.clock + 70; this.toast(x, p.id, 'warn'); } if (!on && p.warned[k] > this.clock + 2 && (k !== 'wet' ? (p as any)[k === 'cold' ? 'warm' : k] > 45 : p.wet < 20)) p.warned[k] = 0; } }
  private stepIce(p: Player, dt: number, run: boolean) {
    const th = this.world.ice(p.x, p.z, this.t); let hole = false; this.st.structsNear(p.x, p.z, .35, s => { if (s.t === 'icehole') hole = true; }); const load = (p.f & F.ski ? .42 : 1) * (run ? 1.12 : 1) * (.82 + Math.min(.5, weight(p.inv) / 160)); if (th > load && !hole) { p.crack = Math.max(0, p.crack - dt * .7); return; }
    const was = p.crack; p.crack += dt * clamp((load - th) * 1.5 + .25, .25, 3) + (th < .12 ? 1 : 0); for (const c of [.15, .5, .8]) if (was < c && p.crack >= c) { this.fx('crack', p.x, p.z, { n: c }); if (c === .15) this.toast('The ice groans under you', p.id, 'warn'); }
    if (p.crack >= 1) { p.crack = 0; p.wet = 100; p.warm = Math.max(5, p.warm - 38); this.fx('splash', p.x, p.z); this.hurt(p, 10, 'the fjord', true); p.x = p.safe.x; p.z = p.safe.z; for (const m of this.mobs.values()) if (m.own === p.id && m.k === 'sled') m.own = undefined; if (!p.dead && !p.down) { this.send({ m: 'warp', x: p.x, z: p.z, splash: 1 }, p.id); this.toast('You went through! Drag yourself to a fire before you freeze', p.id, 'warn'); } }
  }

  // ---------------------------------------------------------------- creatures
  target(m: Mob, r: number): Player | null { let b: Player | null = null, bd = r; for (const p of this.players.values()) if (p.on && !p.dead && !p.down) { const d = dist(p.x, p.z, m.x, m.z); if (d < bd) { bd = d; b = p; } } return b; }
  noise(p: Player) { return (p.f & F.run ? 1.45 : p.f & F.sneak ? .5 : p.a === 'idle' || p.a.startsWith('sit') ? .7 : .95) * (isNight(this.t) ? .85 : 1) * (1 - this.w.snow * .35); }
  private stepMob(m: Mob, dt: number) {
    m.tm -= dt; m.cd -= dt;
    if (m.k === 'sled') { const p = m.own ? this.players.get(m.own) : null; if (p && !p.dead) { const l = dist(p.x, p.z, m.x, m.z); if (l > 14) m.own = undefined; else if (l > 1.9 && p.y < this.st.ground(p.x, p.z) + 1) { const a = Math.atan2(p.x - m.x, p.z - m.z); m.r = a; const k = l - 1.9; [m.x, m.z] = this.st.move(m.x, m.z, Math.sin(a) * k, Math.cos(a) * k, .28, true); } } return; }
    if (m.k === 'sami') { if (m.tm < 0) m.an = 'idle'; const p = this.target(m, 9); if (p) m.r = turn(m.r, Math.atan2(p.x - m.x, p.z - m.z), dt * 3); return; }
    if (m.k === 'nisse') { const pl = this.target(m, 95); if (!pl || m.tm < 0 || dist(pl.x, pl.z, m.x, m.z) < MOBS.nisse.sight) { this.fx('poof', m.x, m.z); this.mobs.delete(m.id); return; } this.wild.drive(m, m.tx, m.tz, MOBS.nisse.walk, dt); m.an = 'walk'; return; }
    this.wild.step(m, dt);
  }
  smash(m: Mob) { const x = m.x + Math.sin(m.r) * 2.2, z = m.z + Math.cos(m.r) * 2.2; this.fx('smash', x, z); for (const q of this.online()) if (!q.dead && q.y < this.st.ground(m.x, m.z) + 2.6 && dist(q.x, q.z, x, z) < 2) this.hurt(q, MOBS.troll.dmg, 'a troll', false, m); const l: Struct[] = []; this.st.structsNear(x, z, 1.9, s => { if (!lvl(s) && !BUILD[s.t].noburn && !BUILD[s.t].hidden && !s.s.ever && BUILD[s.t].kind !== 'stair' && !(BUILD[s.t].kind === 'cell' && s.t !== 'roof')) l.push(s); }); l.sort((a, b) => dist(a.x, a.z, x, z) - dist(b.x, b.z, x, z)); for (const s of l.slice(0, 4)) { m.n = (m.n || 0) + .5; if (this.batter(s, 110, m)) m.n += .5; if (m.st === 'dead') return; } }

  // ---------------------------------------------------------------- once a second
  private second(t0: number) {
    const on = this.online().filter(p => !p.dead), R = this.R; if (!on.length) return; const p = on[Math.floor(R() * on.length)], day = this.t, h = hourOf(this.t);
    if (this.tick % 60 < 10) for (const s of this.st.structs.values()) if (BUILD[s.t].fire && s.s.lit && !s.s.ever) this.send({ m: 'fuel', id: s.id, f: Math.round(s.s.fuel) });
    const spot = (a: number, b: number): [number, number] | null => { for (let i = 0; i < 12; i++) { const q = R() * 6.283, d = a + R() * (b - a), x = p.x + Math.sin(q) * d, z = p.z + Math.cos(q) * d; if (Math.abs(x) > 360 || Math.abs(z) > 360 || this.world.height(x, z) < .4 || this.world.slope(x, z) > .8 || this.st.floorAt(x, z)) continue; if (on.some(o => dist(o.x, o.z, x, z) < a * .8)) continue; return this.st.collide(x, z, .6); } return null; };
    this.wild.second(on);
    // the troll
    for (const n of TROLL_NIGHTS) { const k = 'troll' + n; if (!this.flags[k] && this.t > n + .82 && this.t < n + 1.05) { this.flags[k] = 1; const s = spot(55, 75); if (s) { this.spawn('troll', ...s, { tgt: p.id, st: 'warn', tm: 1.8, tx: 0, hp: MOBS.troll.hp + 170 * (on.length - 1) }); this.fx('roar', s[0], s[1], { k: 'troll' }); this.toast('Something vast is walking out there. It fears fire and morning.', undefined, 'warn'); for (const q of on) if (q.sleep) this.wake(q); } } if (!this.flags['omen' + n] && this.t > n + .55 && this.t < n + .8) { this.flags['omen' + n] = 1; this.toast('The ground trembles. Gather wood tonight.', undefined, 'warn'); this.fx('rumble', p.x, p.z); } }
    const st = stormIn(this.seed, this.t), si = Math.floor((this.t + Math.max(0, st) / 24) * 5); if (st > 0 && st < 4 && this.stormTold !== si && !this.force) { this.stormTold = si; this.toast('The wind is turning. A storm is close', undefined, 'storm'); }
    if (Math.floor(t0) !== Math.floor(this.t)) this.newDay(); if (h > 2 && h < 5 && !this.flags['nisse' + Math.floor(day)]) this.nisse(Math.floor(day));
    for (const [id, n] of this.st.nodes) if (n.gone !== undefined && this.t > n.gone) { const q = this.world.nodes[id]; if (on.some(o => dist(o.x, o.z, q.x, q.z) < 45) || this.st.floorAt(q.x, q.z)) continue; let built = false; this.st.structsNear(q.x, q.z, 3.5, s => { if (!BUILD[s.t].hidden) built = true; }); if (built) { n.gone = this.t + 3; continue; } this.st.nodes.delete(id); this.send({ m: 'node', id, d: null }); }
    for (const s of [...this.st.structs.values()]) { if (s.t === 'icehole' && this.t > s.s.die) this.removeStruct(s); if (s.t === 'fishtrap' && s.s.n < 3 && this.t - s.s.at > .3) { s.s.at = this.t + R() * .25; s.s.n++; this.upd(s); } if (s.t === 'snare' && !s.s.full && this.t - (s.s.at || 0) > .25 && R() < .0022 * upMul(s, 'speed') && !on.some(o => dist(o.x, o.z, s.x, s.z) < 14)) { s.s.full = true; s.s.at = this.t; this.upd(s); } }
    if (this.speed > 1) for (const s of this.st.structs.values()) if (s.t === 'snare' && !s.s.full && this.t - (s.s.at || 0) > .25 && R() < .03 * upMul(s, 'speed')) { s.s.full = true; s.s.at = this.t; this.upd(s); }
    if (this.st.items.size > 400) { const [k] = this.st.items.keys(); this.st.items.delete(k); this.send({ m: 'ix', id: k }); }
    if (!this.won && this.t >= SUN_DAY) { this.won = true; this.force = null; this.send({ m: 'win', vardes: this.vardes, stats: this.stats, runes: this.runes.length, lore: this.lore.length }); }
    this.checkGoals(on);
  }
  private newDay() { const d = Math.floor(this.t); this.send({ m: 'day', d: d + 1 }); this.wild.newDay(); if (d === JUL) this.toast('Julaften. The wolves keep the peace tonight. Light a tree, set out porridge.', undefined, 'rune'); }
  private nisse(d: number) {
    this.flags['nisse' + d] = 1; const jul = d === JUL + 1 || d === JUL; let trees = 0; for (const s of [...this.st.structs.values()]) { if (s.t === 'yuletree' && jul && !this.flags.jul) { trees++; for (let i = 0; i < Math.max(1, this.online().length); i++) this.addStruct('gift', s.x + Math.sin(i * 2 + 1) * 1.1, s.z + Math.cos(i * 2 + 1) * 1.1, i); } if (s.t === 'porridge' && s.s.full && !this.online().some(p => !p.sleep && dist(p.x, p.z, s.x, s.z) < 7)) { const { x, z } = s; this.removeStruct(s); this.addStruct('gift', x, z, 0); const a = this.R() * 6; this.spawn('nisse', x + 1, z + 1, { tx: x + Math.sin(a) * 40, tz: z + Math.cos(a) * 40, tm: 14 }); this.fx('nisse', x, z); this.bump('nisse'); if (this.stats.nisse < 9) this.toast('A small sound outside, like a chuckle', undefined, 'info'); } } if (trees) this.flags.jul = 1;
  }
  private checkGoals(on: Player[]) {
    const S = this.stats, cloth = (p: Player) => EQUIP.reduce((a, e) => a + (p.eq[e] ? gear(p.eq[e])!.warm : 0), 0), rooms = () => this.st.allRooms().filter(r => r.closed && r.doors.length);
    const T: Record<string, () => boolean> = { gather: () => (S.got_stick || 0) >= 4 && (S.got_stone || 0) >= 4, axe: () => !!(S.c_stoneaxe || S.c_ironaxe), fell: () => !!S.trees, fire: () => !!S.campfire, drink: () => !!S.drank, room: () => rooms().length > 0, sleep: () => !!S.slept, bench: () => !!S.b_workbench, hunt: () => !!S.game, clothes: () => on.some(p => cloth(p) >= 12), hearth: () => rooms().some(r => r.fires.some(f => f.t !== 'torchpost' && f.t !== 'campfire')), kos: () => rooms().some(r => r.kos >= 40), ailu: () => !!S.ailu, varde: () => this.vardes >= 1, iron: () => !!S.irontool, upgrade: () => !!S.upgraded, gear: () => !!S.modded, loft: () => [...this.st.floors.values()].some(f => lvl(f) > 0), vardes: () => this.vardes >= 4, sun: () => this.won };
    for (const g of GOALS) if (!this.goals.includes(g.id) && T[g.id]()) { this.goals.push(g.id); this.send({ m: 'goal', id: g.id, done: this.goals }); for (const p of on) this.xp(p, 'endure', 6); }
  }

  // ---------------------------------------------------------------- snapshots
  snapshot() {
    const ps = this.online(), p = ps.map(q => [q.id, r2(q.x), r2(q.z), r2(q.r), q.sleep ? 'sleep' : q.down ? 'downed' : q.dead ? 'dead' : q.job ? 'kneel' : q.a, q.inv[q.h]?.i || '', q.f, Math.ceil(q.hp), Math.round(q.warm), Math.round(q.food), Math.round(q.water), Math.round(q.rest), Math.round(q.stam), Math.round(q.wet), Math.round(q.kos), Math.round(q.felt), Math.round(q.air), r1(q.shel), Math.ceil(q.down), Math.min(3, count(q.inv, 'log')), q.heat > 0 ? 1 : 0, Math.round(this.maxStam(q)), r1(q.crack), r2(q.y + (q.sleep ? this.bedY(q) : 0)), r1(this.wild.scent(q)), q.balm > this.clock ? 1 : 0]);
    const e: any[] = []; for (const m of this.mobs.values()) { let d = 1e9; for (const q of ps) d = Math.min(d, dist(q.x, q.z, m.x, m.z)); if (d < 72) e.push([d, [m.id, m.k, r2(m.x), r2(m.z), r2(m.r), m.k === 'sled' ? m.own || '' : m.an, r2(Math.max(0, m.hp / MOBS[m.k].hp)), ...(m.alt ? [r1(m.alt)] : m.k === 'dog' ? [0, m.own || ''] : [])]]); } e.sort((a, b) => a[0] - b[0]); return { t: +this.t.toFixed(6), v: this.speed, k: this.force, p, e: e.slice(0, 34).map(q => q[1]) };
  }
  private bedY(p: Player) { const s = this.st.structs.get(p.sleep), d = s && BUILD[s.t]; return d ? (d.lie || 0) + (d.beds![p.lie || 0]?.[2] || 0) : 0; }
  save() { return { v: 2, ranges: this.wild.ranges.map(r => ({ ...r, live: [], wait: 0 })), seed: this.seed, diff: this.diff, t: this.t, next: this.next, nodes: [...this.st.nodes].map(([k, n]) => [k, n.gone !== undefined ? { gone: n.gone } : { hp: n.hp }]), structs: [...this.st.structs.values()], items: [...this.st.items.values()], mobs: [...this.mobs.values()].filter(m => m.keep && m.st !== 'dead'), players: [...this.players.values()], goals: this.goals, stats: this.stats, lore: this.lore, runes: this.runes, won: this.won, flags: this.flags, over: this.over }; }
  private load(s: any) { this.t = s.t; this.next = s.next; this.st.nodes = new Map(s.nodes); for (const q of s.structs) { if (q.t === 'woodpile' && q.s.inv) { const l = q.s.inv.filter((o: any) => o && !fits('woodpile', o.i)); if (l.length) { q.s.inv = q.s.inv.map((o: any) => l.includes(o) ? null : o); for (const o of l) s.items.push({ id: this.next++, i: o.i, n: o.n, x: q.x + this.R() - .5, z: q.z + 1 + this.R() * .5, ...(o.d !== undefined ? { d: o.d } : {}) }); } } this.st.add(q); } for (const g of s.items) { delete g.at; delete g.by; this.st.items.set(g.id, g); } if (s.ranges) this.wild.ranges = s.ranges; else { this.wild.settle(); s.mobs = s.mobs.filter((m: any) => m.k === 'sled' || m.k === 'sami' || (m.k === 'bear' && m.st === 'sleep')); } for (const m of s.mobs) { m.own = undefined; m.cd = 0; m.probe = m.stuck = 0; if (m.k === 'dog') { m.st = m.st === 'stay' ? 'stay' : 'follow'; this.mobs.set(m.id, m); continue; } if (!['sleep', 'idle'].includes(m.st)) m.st = 'idle'; this.mobs.set(m.id, m); } for (const p of s.players) { p.on = false; p.sleep = 0; p.cd = 0; p.y ??= this.st.ground(p.x, p.z); p.balm = 0; p.seen = undefined; p.eq.off ??= null; p.eq.neck ??= null; p.hurt = 0; p.warned = {}; p.job = null; p.fish = null; if (p.down) { p.down = 0; p.hp = Math.max(p.hp, 20); } this.players.set(p.id, p); } this.goals = s.goals; this.stats = s.stats; this.lore = s.lore; this.runes = s.runes; this.won = s.won; this.flags = s.flags || {}; this.over = !!s.over; }
}
/** a short stable number for a player id, so a dog knows its owner after a save */
function hashId(id: string) { let h = 7; for (const c of id) h = (h * 31 + c.charCodeAt(0)) | 0; return h; }
void RAW; void STEP; void upSum; void yaw;
