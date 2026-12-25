/** Mutable world state mirrored on host and clients: nodes, structures, ground items.
 *  Owns collision, rooms and build-placement rules so prediction and authority match. */
import { BUILD, ITEMS, NODES, UPG } from './data.ts';
import { clamp, dist } from './util.ts';
import { HALF, World } from './world.ts';

/** u: improvements fitted to this very item */
/** c: dyes on a garment, [main, trim, pattern] */
export type Slotted = { i: string; n: number; d?: number; u?: string[]; c?: [number, number, number] } | null;
export interface Struct { id: number; t: string; x: number; z: number; y: number; r: number; hp: number; /** storey, 0 when absent */ l?: number; /** s.up improvements, s.c paint, s.v who placed it well */ s: Record<string, any> }
export interface Ground { id: number; i: string; n: number; d?: number; u?: string[]; c?: [number, number, number]; /** height, when not on the ground */ y?: number; x: number; z: number; by?: string; at?: number }
export interface Room { id: number; cells: number[]; closed: boolean; kos: number; fires: Struct[]; doors: Struct[]; openDoor: boolean; x: number; z: number; /** 0 bare logs .. about .6 lined, boarded and turfed */ ins: number }
export const CELL = 2, FLOOR_TOP = .15, STOREY = 2.45, STOREYS = 3, STEP = .65;
const LV = 1 << 20;
export const ck = (cx: number, cz: number, l = 0) => l * LV + (cx + 512) * 1024 + (cz + 512);
/** cell x, cell z, storey */
export const unck = (k: number): [number, number, number] => [Math.floor(k % LV / 1024) - 512, k % 1024 - 512, Math.floor(k / LV)];
export const lvl = (s: { l?: number }) => s.l || 0;
export const cellOf = (v: number) => Math.floor(v / CELL);
const ekey = (cx: number, cz: number, v: number, l = 0) => ck(cx, cz, l) * 2 + v;
const DX = [0, 1, 0, -1], DZ = [-1, 0, 1, 0];
const SEALS = new Set(['wall', 'wall_door', 'wall_window', 'wall_stone', 'wall_glass']);
export const isWall = (t: string) => SEALS.has(t);
/** carries the storey above */
export const holds = (t: string) => SEALS.has(t) || t === 'wall_arch';
export const isDoor = (t: string) => t === 'wall_door' || t === 'gate';
export const ups = (s: Struct) => (s.s.up || []) as string[];
export const upSum = (s: Struct, k: 'ins' | 'kos' | 'inv') => ups(s).reduce((a, u) => a + (UPG[u]?.[k] || 0), 0);
export const upMul = (s: Struct, k: 'hp' | 'burn' | 'heat' | 'r' | 'max' | 'speed' | 'calm') => ups(s).reduce((a, u) => a * (UPG[u]?.[k] ?? 1), 1);
export const maxHp = (s: Struct) => BUILD[s.t].hp * upMul(s, 'hp');
/** may this item go into that container? */
export function fits(t: string, i: string) { const a = BUILD[t]?.accept, d = ITEMS[i]; if (!a || !d) return true; if (Array.isArray(a)) return a.includes(i); return a === 'food' ? !!(d.food || d.water || ['flour', 'beans', 'chaga'].includes(i)) : a === 'wear' ? !!d.wear : !!(d.tool || d.mul || d.wear === 'off'); }
/** model yaw for a stored rotation */
export const yaw = (s: { t: string; r: number }) => ['edge', 'stair'].includes(BUILD[s.t]?.kind) ? s.r * Math.PI / 2 : s.r;

function obbPush(px: number, pz: number, r: number, cx: number, cz: number, a: number, hx: number, hz: number): [number, number] | null {
  const c = Math.cos(a), s = Math.sin(a), dx = px - cx, dz = pz - cz, lx = dx * c - dz * s, lz = dx * s + dz * c;
  const qx = clamp(lx, -hx, hx), qz = clamp(lz, -hz, hz); let ox = lx - qx, oz = lz - qz; const d = Math.hypot(ox, oz);
  if (d >= r) return null;
  if (d > 1e-5) { const k = (r - d) / d; ox *= k; oz *= k; }
  else { const ex = hx - Math.abs(lx), ez = hz - Math.abs(lz); if (ex < ez) { ox = Math.sign(lx || 1) * (ex + r); oz = 0; } else { ox = 0; oz = Math.sign(lz || 1) * (ez + r); } }
  return [ox * c + oz * s, -ox * s + oz * c];
}
function corners(x: number, z: number, a: number, hx: number, hz: number) { const c = Math.cos(a), s = Math.sin(a); return [[hx, hz], [-hx, hz], [-hx, -hz], [hx, -hz]].map(([u, v]) => [x + u * c + v * s, z - u * s + v * c]); }
function sat(A: number[][], B: number[][]) {
  for (const P of [A, B]) for (let i = 0; i < 2; i++) { const nx = P[i + 1][1] - P[i][1], nz = P[i][0] - P[i + 1][0]; let a0 = 1e9, a1 = -1e9, b0 = 1e9, b1 = -1e9; for (const p of A) { const d = p[0] * nx + p[1] * nz; a0 = Math.min(a0, d); a1 = Math.max(a1, d); } for (const p of B) { const d = p[0] * nx + p[1] * nz; b0 = Math.min(b0, d); b1 = Math.max(b1, d); } if (a1 <= b0 + 1e-4 || b1 <= a0 + 1e-4) return false; }
  return true;
}
export interface Placed { x: number; z: number; y: number; r: number; l: number; ok: boolean; why?: string; /** pieces that give way to this one */ rm?: number[] }

export class WorldState {
  /** nodes that differ from pristine: hp left, or gone with the time they return */
  nodes = new Map<number, { hp?: number; gone?: number }>();
  structs = new Map<number, Struct>();
  items = new Map<number, Ground>();
  floors = new Map<number, Struct>(); roofs = new Map<number, Struct>(); edges = new Map<number, Struct>(); stairs = new Map<number, Struct>();
  private sb = new Map<number, Struct[]>(); version = 0; private roomV = -1; private rooms = new Map<number, Room>(); roomList: Room[] = [];
  constructor(public world: World) {}

  gone(id: number) { return this.nodes.get(id)?.gone !== undefined; }
  // ---- structures
  private key(x: number, z: number) { return (Math.floor((x + HALF) / 4) << 9) | Math.floor((z + HALF) / 4); }
  add(s: Struct) {
    this.structs.set(s.id, s); const k = this.key(s.x, s.z); (this.sb.get(k) || this.sb.set(k, []).get(k)!).push(s); const d = BUILD[s.t];
    if (d.kind === 'cell') (s.t === 'roof' ? this.roofs : this.floors).set(ck(cellOf(s.x), cellOf(s.z), lvl(s)), s); if (d.kind === 'stair') this.stairs.set(ck(cellOf(s.x), cellOf(s.z), lvl(s)), s);
    if (d.kind === 'edge') this.edges.set(this.edgeKey(s), s); this.version++;
  }
  remove(id: number) {
    const s = this.structs.get(id); if (!s) return; this.structs.delete(id); const l = this.sb.get(this.key(s.x, s.z)); if (l) l.splice(l.indexOf(s), 1); const d = BUILD[s.t];
    if (d.kind === 'cell') (s.t === 'roof' ? this.roofs : this.floors).delete(ck(cellOf(s.x), cellOf(s.z), lvl(s))); if (d.kind === 'stair') this.stairs.delete(ck(cellOf(s.x), cellOf(s.z), lvl(s))); if (d.kind === 'edge') this.edges.delete(this.edgeKey(s)); this.version++; return s;
  }
  private edgeKey(s: Struct) { return s.r === 0 ? ekey(cellOf(s.x), Math.round(s.z / CELL), 0, lvl(s)) : ekey(Math.round(s.x / CELL), cellOf(s.z), 1, lvl(s)); }
  /** edge on side 0 N, 1 E, 2 S, 3 W of a cell */
  side(cx: number, cz: number, k: number, l = 0) { return this.edges.get(k === 0 ? ekey(cx, cz, 0, l) : k === 2 ? ekey(cx, cz + 1, 0, l) : k === 3 ? ekey(cx, cz, 1, l) : ekey(cx + 1, cz, 1, l)); }
  structsNear(x: number, z: number, r: number, fn: (s: Struct) => void) {
    const a = Math.floor((x - r + HALF) / 4), b = Math.floor((x + r + HALF) / 4), c = Math.floor((z - r + HALF) / 4), d = Math.floor((z + r + HALF) / 4);
    for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) { const l = this.sb.get((i << 9) | j); if (l) for (const s of l) if (dist(s.x, s.z, x, z) <= r) fn(s); }
  }
  floorAt(x: number, z: number, l = 0) { return this.floors.get(ck(cellOf(x), cellOf(z), l)); }
  /** a stairwell counts as part of the storey it leads to */
  open(cx: number, cz: number, l: number) { return l > 0 && this.stairs.has(ck(cx, cz, l - 1)); }
  /** height on a staircase at this point */
  ramp(s: Struct, x: number, z: number) { const a = yaw(s); return s.y + clamp(((x - s.x) * Math.sin(a) + (z - s.z) * Math.cos(a)) / 2 + .5) * STOREY; }
  /** which storey someone at height y stands on; upper half of a staircase belongs upstairs */
  level(x: number, z: number, y: number) { const cx = cellOf(x), cz = cellOf(z); for (let l = STOREYS - 1; l > 0; l--) { const f = this.floors.get(ck(cx, cz, l)); if (f && f.y + FLOOR_TOP <= y + STEP) return l; const s = this.stairs.get(ck(cx, cz, l - 1)); if (s && y > s.y + STOREY * .55) return l; } return 0; }
  /** roof tile or upper floor over your head, or undefined under the sky */
  roofAt(x: number, z: number, y?: number) { const cx = cellOf(x), cz = cellOf(z), l0 = y === undefined ? 0 : this.level(x, z, y); for (let l = l0; l < STOREYS; l++) { const r = this.roofs.get(ck(cx, cz, l)) || this.floors.get(ck(cx, cz, l + 1)); if (r) return r; } return undefined; }
  /** height you would stand at here, coming from height y: the highest surface within a step up */
  stand(x: number, z: number, y: number) {
    const cx = cellOf(x), cz = cellOf(z); let best = -1e9; for (let l = 0; l < STOREYS; l++) { const k = ck(cx, cz, l), f = this.floors.get(k), s = this.stairs.get(k); if (f) { const h = f.y + FLOOR_TOP; if (h <= y + STEP && h > best) best = h; } if (s) { const h = this.ramp(s, x, z); if (h <= y + STEP && h > best) best = h; } }
    return best > -1e8 ? best : this.ground(x, z);
  }
  /** on boards of any storey, or on stairs */
  decked(x: number, z: number, y: number) { const l = this.level(x, z, y), k = ck(cellOf(x), cellOf(z), l); return this.floors.has(k) || this.climbing(x, z, y); }
  climbing(x: number, z: number, y: number) { for (let l = 0; l < STOREYS - 1; l++) { const s = this.stairs.get(ck(cellOf(x), cellOf(z), l)); if (s && Math.abs(this.ramp(s, x, z) - y) < .5) return true; } return false; }
  /** standing on something built above the ground floor (and it is still there) */
  private aloft(x: number, z: number, y: number) { return y > this.ground(x, z) + .3 && this.stand(x, z, y) > y - .5; }
  /** the solid flank of a staircase, or a drop from an upper storey */
  private barred(x: number, z: number, y: number, up: boolean) { const cx = cellOf(x), cz = cellOf(z); for (let l = 0; l < STOREYS - 1; l++) { const s = this.stairs.get(ck(cx, cz, l)); if (s && y > s.y - .4) { const h = this.ramp(s, x, z); if (h > y + STEP && y < s.y + STOREY - .3) return true; } } return up && this.stand(x, z, y) < y - .8; }
  ground(x: number, z: number) { const f = this.floorAt(x, z); if (f) return f.y + FLOOR_TOP; const b = this.world.poi('bridge'); if (dist(x, z, b.x, b.z) < 6.4) { const c = Math.cos(b.rot), s = Math.sin(b.rot), lx = (x - b.x) * c - (z - b.z) * s, lz = (x - b.x) * s + (z - b.z) * c; if (Math.abs(lx) < 1 && Math.abs(lz) < 6) { const h = this.world.surface(x, z), e = Math.abs(lz) - 4.05; return e <= 0 ? Math.max(b.y + .34, h) : Math.max(h, b.y + .34 - e * .56); } } return this.world.surface(x, z); }
  onIce(x: number, z: number) { return this.world.isWater(x, z) && this.ground(x, z) < .05; }

  // ---- collision
  collide(x: number, z: number, r: number, mob = false, y = this.ground(x, z)): [number, number] {
    const w = this.world; const L = HALF - 14; x = clamp(x, -L, L); z = clamp(z, -L, L);
    for (let pass = 0; pass < 2; pass++) {
      w.near(x, z, r + 2.2, n => { const d = NODES[n.k]; if (!d.block || this.gone(n.id)) return; const rr = d.r * n.s + r, dx = x - n.x, dz = z - n.z, q = dx * dx + dz * dz; if (q < rr * rr && q > 1e-8) { const l = Math.sqrt(q), k = (rr - l) / l; x += dx * k; z += dz * k; } });
      for (const p of w.pois) if (p.boxes && Math.abs(p.x - x) < 14 && Math.abs(p.z - z) < 14) for (const b of p.boxes) { const c = Math.cos(p.rot), s = Math.sin(p.rot), o = obbPush(x, z, r, p.x + b[2] * c + b[3] * s, p.z - b[2] * s + b[3] * c, p.rot, b[0], b[1]); if (o) { x += o[0]; z += o[1]; } }
      this.structsNear(x, z, r + 2.6, s => {
        const d = BUILD[s.t]; let o: [number, number] | null = null; if (s.y > y + 1.5 || s.y + (d.kind === 'edge' ? 2.3 : 1.1) < y + .15) return;
        if (d.kind === 'edge') {
          const a = yaw(s);
          if (isDoor(s.t) || s.t === 'wall_arch') { const c = Math.cos(a), q = Math.sin(a); for (const e of s.s.open || s.t === 'wall_arch' ? [-.8, .8] : [-.8, 0, .8]) { o = obbPush(x, z, r, s.x + e * c, s.z - e * q, a, e ? .27 : .55, .14); if (o) { x += o[0]; z += o[1]; } } return; }
          o = obbPush(x, z, r, s.x, s.z, a, 1.04, s.t === 'fence' || s.t === 'railing' ? .08 : .15);
        } else if (d.kind === 'free' && d.box && d.box[0] > .05) o = obbPush(x, z, r, s.x, s.z, s.r, d.box[0], d.box[1]);
        if (o) { x += o[0]; z += o[1]; }
      });
    }
    return [x, z];
  }
  /** move with sliding; steep slopes and floor edges block */
  move(x: number, z: number, dx: number, dz: number, r: number, mob = false, y0?: number): [number, number, number] {
    const n = Math.max(1, Math.ceil(Math.hypot(dx, dz) / .22)); let y = y0 ?? this.ground(x, z);
    for (let i = 0; i < n; i++) {
      let [nx, nz] = this.collide(x + dx / n, z + dz / n, r, mob, y); const up = this.aloft(x, z, y);
      if (this.barred(nx, nz, y, up)) { if (!this.barred(nx, z, y, up)) nz = z; else if (!this.barred(x, nz, y, up)) nx = x; else break; }
      const h0 = y, h1 = this.stand(nx, nz, y), l = Math.hypot(nx - x, nz - z);
      if (l > 1e-4 && !up && !this.floorAt(nx, nz) && !this.floorAt(x, z) && (h1 - h0) / l > 1.25) { // too steep: slide along contour
        const gx = this.ground(x + .3, z) - this.ground(x - .3, z), gz = this.ground(x, z + .3) - this.ground(x, z - .3), g = Math.hypot(gx, gz) || 1, k = ((nx - x) * gx + (nz - z) * gz) / g; nx -= gx / g * k; nz -= gz / g * k;
        [nx, nz] = this.collide(nx, nz, r, mob, y); if ((this.ground(nx, nz) - h0) / (Math.hypot(nx - x, nz - z) || 1) > 1.3) break;
      }
      x = nx; z = nz; y = this.stand(x, z, y);
    }
    return [x, z, y];
  }
  /** is the straight line clear of walls? */
  sight(ax: number, az: number, bx: number, bz: number, y = this.ground(ax, az)) {
    const n = Math.ceil(dist(ax, az, bx, bz) / .5); for (let i = 1; i < n; i++) { const x = ax + (bx - ax) * i / n, z = az + (bz - az) * i / n; let hit = false; this.structsNear(x, z, 1.2, s => { if (s.y < y + 1.6 && s.y + 2.2 > y + .6 && (isWall(s.t) || s.t === 'palisade' || s.t === 'gate') && !(isDoor(s.t) && s.s.open) && obbPush(x, z, .05, s.x, s.z, yaw(s), 1, .15)) hit = true; }); if (hit) return false; } return true;
  }

  // ---- rooms
  private buildRooms() {
    this.roomV = this.version; this.rooms.clear(); this.roomList = []; const seen = new Set<number>(), here = (x: number, z: number, l: number) => this.floors.has(ck(x, z, l)) || this.open(x, z, l);
    for (const [k0, f0] of this.floors) {
      if (seen.has(k0)) continue; const room: Room = { id: f0.id, cells: [], closed: true, kos: 0, fires: [], doors: [], openDoor: false, x: 0, z: 0, ins: 0 }, q = [unck(k0)]; seen.add(k0); let ins = 0, faces = 0;
      const go = (x: number, z: number, l: number) => { const k = ck(x, z, l); if (!seen.has(k)) { seen.add(k); q.push([x, z, l]); } };
      while (q.length) {
        const [cx, cz, l] = q.pop()!, k = ck(cx, cz, l), f = this.floors.get(k); room.cells.push(k); room.x += cx * 2 + 1; room.z += cz * 2 + 1;
        const over = this.roofs.get(k); if (this.stairs.has(k)) go(cx, cz, l + 1); else if (over) { ins += upSum(over, 'ins'); faces++; } else if (!this.floors.has(ck(cx, cz, l + 1))) room.closed = false;
        if (f) { if (l === 0) { ins += upSum(f, 'ins'); faces++; } room.kos += Math.min(1, upSum(f, 'kos')); } else go(cx, cz, l - 1);
        for (let e = 0; e < 4; e++) {
          const s = this.side(cx, cz, e, l), nx = cx + DX[e], nz = cz + DZ[e]; if (s && isWall(s.t)) { if (s.t === 'wall_door' && !room.doors.includes(s)) { room.doors.push(s); if (s.s.open) room.openDoor = true; } if (!here(nx, nz, l)) { ins += upSum(s, 'ins') + (s.t === 'wall_glass' ? -.08 : 0); faces++; } room.kos += upSum(s, 'kos') * .5; continue; }
          if (!here(nx, nz, l)) { room.closed = false; continue; } go(nx, nz, l);
        }
      }
      room.ins = clamp(ins / Math.max(1, faces) * 1.9, 0, .7); room.x /= room.cells.length; room.z /= room.cells.length; if (room.cells.length > 160) room.closed = false; this.roomList.push(room); for (const k of room.cells) this.rooms.set(k, room);
    }
    const count = new Map<Room, Map<string, number>>();
    for (const s of this.structs.values()) {
      const d = BUILD[s.t], l = lvl(s), own = upSum(s, 'kos'); if (d.kind === 'cell' || d.kind === 'stair') continue; let x = s.x, z = s.z; if (d.kind === 'wall') { x += Math.sin(s.r) * .3; z += Math.cos(s.r) * .3; }
      const add = (r?: Room) => { if (!r) return; if (d.fire && !r.fires.includes(s)) r.fires.push(s); if (d.kos) { const c = count.get(r) || count.set(r, new Map()).get(r)!; const n = c.get(s.t) || 0; c.set(s.t, n + 1); r.kos += (d.kos + (d.kind === 'edge' ? 0 : own) + (s.s.c && d.kind !== 'edge' ? 1 : 0)) * [1, .4, .2, .1][Math.min(n, 3)]; } };
      if (d.kind === 'edge') { if (d.kos) { const a = this.rooms.get(ck(cellOf(x + (s.r ? .5 : 0)), cellOf(z + (s.r ? 0 : .5)), l)), b = this.rooms.get(ck(cellOf(x - (s.r ? .5 : 0)), cellOf(z - (s.r ? 0 : .5)), l)); add(a); if (b !== a) add(b); } } else add(this.rooms.get(ck(cellOf(x), cellOf(z), l)));
    }
    for (const r of this.roomList) r.kos = Math.min(100, Math.round(r.kos));
  }
  roomAt(x: number, z: number, y?: number) { if (this.roomV !== this.version) this.buildRooms(); return this.rooms.get(ck(cellOf(x), cellOf(z), y === undefined ? 0 : this.level(x, z, y))); }
  allRooms() { if (this.roomV !== this.version) this.buildRooms(); return this.roomList; }
  /** 0 open air .. 1 closed room */
  shelter(x: number, z: number, y?: number) { for (const p of this.world.pois) if (p.shelter && dist(p.x, p.z, x, z) < p.shelter) return .92; const r = this.roomAt(x, z, y); if (r?.closed) return r.openDoor ? .8 : 1; const l = y === undefined ? 0 : this.level(x, z, y); let v = this.roofAt(x, z, y) ? .45 : 0; let walls = 0; this.structsNear(x, z, 2.6, s => { if (lvl(s) === l && (isWall(s.t) || s.t === 'palisade' || s.t === 'gate')) walls++; }); v += Math.min(.3, walls * .1); return Math.min(.75, v); }
  /** can an upper floor rest here? walls or posts of the storey below, at most two tiles away through finished floor */
  supported(cx: number, cz: number, l: number) {
    const bears = (x: number, z: number) => { for (let e = 0; e < 4; e++) { const w = this.side(x, z, e, l - 1); if (w && holds(w.t)) return true; } let p = false; this.structsNear(x * 2 + 1, z * 2 + 1, 1.5, s => { if (s.t === 'post' && lvl(s) === l - 1 && Math.abs(s.x - x * 2 - 1) <= 1.05 && Math.abs(s.z - z * 2 - 1) <= 1.05) p = true; }); return p; };
    const q: [number, number, number][] = [[cx, cz, 0]], seen = new Set([ck(cx, cz)]); while (q.length) { const [x, z, d] = q.shift()!; if (bears(x, z)) return true; if (d < 2) for (let e = 0; e < 4; e++) { const a = x + DX[e], b = z + DZ[e], k = ck(a, b); if (!seen.has(k) && (this.floors.has(ck(a, b, l)))) { seen.add(k); q.push([a, b, d + 1]); } } } return false;
  }
  /** does this piece still rest on something? */
  private stands(s: Struct): boolean {
    const l = lvl(s), k = BUILD[s.t].kind, cx = cellOf(s.x), cz = cellOf(s.z), deck = (x: number, z: number) => this.floors.has(ck(x, z, l)), rim = (x: number, z: number) => this.open(x, z, l) && DX.some((_, e) => deck(x + DX[e], z + DZ[e]));
    if (k === 'wall') { let on = false; this.structsNear(s.x, s.z, .85, q => { if (lvl(q) === l && BUILD[q.t].kind === 'edge') on = true; }); return on; }
    if (k === 'cell' && s.t !== 'roof') return !l || this.supported(cx, cz, l); if (s.t === 'roof') return deck(cx, cz) || rim(cx, cz);
    if (k === 'edge') { const ax = s.r ? Math.round(s.x / 2) : cx, az = s.r ? cz : Math.round(s.z / 2), bx = s.r ? ax - 1 : ax, bz = s.r ? az : az - 1; return (!l && !isWall(s.t) && s.t !== 'wall_arch') || deck(ax, az) || deck(bx, bz) || rim(ax, az) || rim(bx, bz); }
    return k === 'stair' || l > 0 ? deck(cx, cz) : true;
  }
  /** everything that would hang in the air if this piece were gone */
  orphans(gone: Struct): Struct[] { const at = this.structs.get(gone.id); if (at) this.remove(gone.id); const out: Struct[] = []; for (const s of this.structs.values()) if (Math.abs(s.x - gone.x) < 7 && Math.abs(s.z - gone.z) < 7 && (lvl(s) >= lvl(gone)) && !BUILD[s.t].hidden && !this.stands(s)) out.push(s); if (at) this.add(at); return out; }

  // ---- placement (shared by ghost preview and host validation)
  place(t: string, x: number, z: number, rot: number, l = 0): Placed {
    const d = BUILD[t], w = this.world, cx = cellOf(x), cz = cellOf(z); if (t === 'loft') l = Math.min(l + 1, STOREYS - 1);
    const deck = this.floors.get(ck(cx, cz, l)), at = deck ? deck.y + FLOOR_TOP : l ? (this.floors.get(ck(cx, cz, 0))?.y ?? w.surface(x, z)) + FLOOR_TOP + l * STOREY : this.ground(x, z), bad = (why: string, p: Partial<Placed> = {}): Placed => ({ x, z, y: at, r: rot, l, ok: false, why, ...p }); if (!d) return bad('');
    const same = (s: Struct) => lvl(s) === l;
    if (d.kind === 'cell' && t === 'roof') {
      const X = cx * 2 + 1, Z = cz * 2 + 1, p = { x: X, z: Z, r: 0, l }, f = this.floors.get(ck(cx, cz, l)) || (this.open(cx, cz, l) ? { y: this.stairs.get(ck(cx, cz, l - 1))!.y + STOREY - FLOOR_TOP } : null); if (!f) return bad('A roof needs a floor beneath it', { ...p, y: w.surface(X, Z) + 2.4 + l * STOREY });
      const y = f.y + FLOOR_TOP + 2.3; if (this.roofs.has(ck(cx, cz, l))) return bad('Already roofed', { ...p, y }); if (this.floors.has(ck(cx, cz, l + 1)) || this.stairs.has(ck(cx, cz, l))) return bad('There is a storey above', { ...p, y }); let walls = false; this.structsNear(X, Z, 5.2, s => { if (holds(s.t) && same(s)) walls = true; }); return walls ? { ...p, y, ok: true } : bad('Raise a wall near by first', { ...p, y });
    }
    if (d.kind === 'cell' && l > 0) {
      const X = cx * 2 + 1, Z = cz * 2 + 1, p: any = { x: X, z: Z, r: 0, l }, below = this.floors.get(ck(cx, cz, l - 1)); let y = below ? below.y + STOREY : NaN; for (let e = 0; e < 4 && !(y === y); e++) { const f = this.floors.get(ck(cx + DX[e], cz + DZ[e], l)) || this.floors.get(ck(cx + DX[e], cz + DZ[e], l - 1)); if (f) y = f.y + (lvl(f) === l ? 0 : STOREY); }
      if (!(y === y)) return bad('Nothing to rest an upper floor on', p); p.y = y; if (deck) return bad('There is a floor here', { ...p, y: y + .05 }); if (this.open(cx, cz, l)) return bad('The stairs come up here', p); if (!this.supported(cx, cz, l)) return bad('Needs walls or a post beneath', p);
      const r = this.roofs.get(ck(cx, cz, l - 1)); return { ...p, ok: true, rm: r ? [r.id] : [] };
    }
    if (d.kind === 'cell') {
      const X = cx * 2 + 1, Z = cz * 2 + 1, p = { x: X, z: Z, r: 0, l };
      if (deck) return bad('There is a floor here', { ...p, y: deck.y + .05 });
      let lo = 1e9, hi = -1e9; for (const [a, b] of [[0, 0], [2, 0], [0, 2], [2, 2], [1, 1]]) { const h = w.height(cx * 2 + a, cz * 2 + b); lo = Math.min(lo, h); hi = Math.max(hi, h); }
      let y = hi + .06; for (let e = 0; e < 4; e++) { const f = this.floors.get(ck(cx + DX[e], cz + DZ[e])); if (f) { y = f.y; break; } }
      if (lo < .15) return bad('Not on water or ice', { ...p, y: Math.max(y, .1) }); if (hi - y > .95 || y - lo > 2.4) return bad('Too steep to join', { ...p, y });
      let why = ''; w.near(X, Z, 2.4, n => { if (NODES[n.k].block && !this.gone(n.id) && Math.abs(n.x - X) < 1 + NODES[n.k].r * .8 && Math.abs(n.z - Z) < 1 + NODES[n.k].r * .8) why = `Clear the ${NODES[n.k].name.toLowerCase()} first`; });
      for (const q of w.pois) if (q.id !== 'start' && q.flat && dist(q.x, q.z, X, Z) < Math.max(4, q.flat * .7)) why = 'Too close to ' + q.name;
      this.structsNear(X, Z, 2, s => { if (BUILD[s.t].kind === 'free' && Math.abs(s.x - X) < 1.1 && Math.abs(s.z - Z) < 1.1) why = 'Something is in the way'; });
      return why ? bad(why, { ...p, y }) : { ...p, y, ok: true };
    }
    if (d.kind === 'stair') {
      const X = cx * 2 + 1, Z = cz * 2 + 1, r = Math.round((rot % 8 + 8) % 8 / 2) % 4, p: any = { x: X, z: Z, r, l, y: deck ? deck.y + FLOOR_TOP : at }; if (!deck) return bad('Stairs stand on a floor', p); if (l >= STOREYS - 1) return bad('High enough', p); if (this.stairs.has(ck(cx, cz, l))) return bad('There are stairs here', p); if (this.open(cx, cz, l)) return bad('The stairs come up here', p);
      let why = ''; this.structsNear(X, Z, 1.6, s => { if (same(s) && BUILD[s.t].kind === 'free' && Math.abs(s.x - X) < 1.05 && Math.abs(s.z - Z) < 1.05 && !s.t.startsWith('rug')) why = 'Something is in the way'; if (lvl(s) === l + 1 && BUILD[s.t].kind === 'free' && Math.abs(s.x - X) < 1.05 && Math.abs(s.z - Z) < 1.05) why = 'Clear the floor above first'; });
      const low = this.side(cx, cz, [0, 3, 2, 1][r], l); if (low && holds(low.t) && low.t !== 'wall_arch' && !isDoor(low.t)) why = 'The lowest step needs open floor in front. Turn it with R'; const top = this.side(cx, cz, [2, 1, 0, 3][r], l + 1); if (top && isWall(top.t) && !isDoor(top.t)) why = 'A wall upstairs blocks the top step';
      if (this.stairs.has(ck(cx, cz, l + 1))) why = 'Those stairs above need this floor'; return why ? bad(why, p) : { ...p, ok: true, rm: [this.roofs.get(ck(cx, cz, l)), this.floors.get(ck(cx, cz, l + 1))].filter(Boolean).map(s => s!.id) };
    }
    if (d.kind === 'edge') {
      const fx = x / 2 - cx, fz = z / 2 - cz, ds = [fz, 1 - fx, 1 - fz, fx], k = ds.indexOf(Math.min(...ds)), r = k === 1 || k === 3 ? 1 : 0, X = k === 1 ? cx * 2 + 2 : k === 3 ? cx * 2 : cx * 2 + 1, Z = k === 0 ? cz * 2 : k === 2 ? cz * 2 + 2 : cz * 2 + 1;
      const A = this.floors.get(ck(cx, cz, l)), ox = cx + DX[k], oz = cz + DZ[k], O = this.floors.get(ck(ox, oz, l)), hole = this.open(cx, cz, l) ? this.stairs.get(ck(cx, cz, l - 1)) : this.open(ox, oz, l) ? this.stairs.get(ck(ox, oz, l - 1)) : null, f = A || O, y = f ? f.y + FLOOR_TOP : hole ? hole.y + STOREY : l ? at : w.surface(X, Z) - .05, p = { x: X, z: Z, r, y, l };
      if (this.side(cx, cz, k, l)) return bad('That side is taken', p); if (l && !f && !hole) return bad('Nothing up here to stand on', p); if ((isWall(t) || t === 'wall_arch') && !f && !hole) return bad('Walls stand on a floor', p); if (!f && !hole && w.isWater(X, Z)) return bad('Not on ice', p);
      let why = ''; const me = corners(X, Z, r * Math.PI / 2, .95, .1); if (!l) w.near(X, Z, 2.2, n => { const q = NODES[n.k]; if (q.block && !this.gone(n.id) && obbPush(n.x, n.z, q.r * .8, X, Z, r * Math.PI / 2, 1, .12)) why = `Clear the ${q.name.toLowerCase()} first`; });
      this.structsNear(X, Z, 2.6, s => { const q = BUILD[s.t]; if (same(s) && q.kind === 'free' && s.t !== 'post' && q.box && q.box[0] > .1 && sat(me, corners(s.x, s.z, s.r, q.box[0] - .06, q.box[1] - .06))) why = 'Something is in the way'; });
      if (t !== 'wall_arch') for (const [a, b, e] of [[cx, cz, k], [ox, oz, (k + 2) % 4]]) { const lo = this.stairs.get(ck(a, b, l)), up = this.stairs.get(ck(a, b, l - 1)); if (lo && [0, 3, 2, 1][lo.r] === e && !isDoor(t)) why = 'That would block the stairs'; if (l && up && [2, 1, 0, 3][up.r] === e && !isDoor(t)) why = 'That would block the stairs'; }
      return why ? bad(why, p) : { ...p, ok: true };
    }
    if (d.kind === 'wall') {
      let best: Struct | null = null, bd = 1.7; this.structsNear(x, z, 2.6, s => { if (!same(s) || !['wall', 'wall_window', 'wall_stone', 'wall_glass'].includes(s.t)) return; const n = s.r ? Math.abs(x - s.x) : Math.abs(z - s.z), a = s.r ? Math.abs(z - s.z) : Math.abs(x - s.x); if (a < 1.05 && n < bd) { bd = n; best = s; } });
      const s = best as Struct | null; if (!s) return bad('Point at a wall'); const win = s.t === 'wall_window' || s.t === 'wall_glass', sgn = (s.r ? x - s.x : z - s.z) >= 0 ? 1 : -1, along = d.window ? 0 : Math.round(clamp(s.r ? z - s.z : x - s.x, -.6, .6) * 4) / 4;
      const off = .17 + (ups(s).some(u => UPG[u]?.slot === 'inside' || UPG[u]?.slot === 'outside') ? .06 : 0), p = { l, ...(s.r ? { x: s.x + sgn * off, z: s.z + along, r: sgn * Math.PI / 2 } : { x: s.x + along, z: s.z + sgn * off, r: sgn > 0 ? 0 : Math.PI }) }; let why = d.window && !win ? 'Curtains need a window' : ''; this.structsNear(p.x, p.z, .55, q => { if (same(q) && BUILD[q.t].kind === 'wall' && Math.abs(q.r - p.r) < .1 && !BUILD[q.t].high === !d.high) why = 'Something hangs here already'; });
      return why ? bad(why, { ...p, y: s.y }) : { ...p, y: s.y, ok: true };
    }
    // free / entity
    const a = rot * Math.PI / 4, fl = deck; if (fl) { x = Math.round(x * 8) / 8; z = Math.round(z * 8) / 8; } const box = d.box || [.4, .8], y = fl ? fl.y + FLOOR_TOP : at, p = { x, z, y, r: a, l };
    if (l && !fl) return bad(this.open(cx, cz, l) ? 'Not over the stairs' : 'Nothing up here to stand on', p); if (d.onice) { if (!w.isWater(x, z) || fl) return bad('Stand it on lake or fjord ice', p); if (w.ice(x, z, 99) < .5) return bad('Never freezes here', p); } else if (w.isWater(x, z) && !fl) return bad('Not on ice', p); if (!fl && w.slope(x, z) > .75) return bad('Too steep', p); if (t === 'campfire' && fl && fl.t !== 'floor_stone') return bad('It would burn the floor. Use a stone floor or a hearth', p);
    if ((d.snowy || ['snowman', 'snowlantern', 'snare'].includes(t)) && fl) return bad('Needs snow', p); if (d.ceiling && !this.roofs.has(ck(cx, cz, l)) && !this.floors.has(ck(cx, cz, l + 1))) return bad('Hangs from a ceiling', p);
    const hx = Math.max(box[0], .12), hz = Math.max(box[1], .12), me = corners(x, z, a, hx, hz); let why = ''; if (box[0] > .05 && this.stairs.has(ck(cx, cz, l))) why = 'The stairs are here';
    if (!l) w.near(x, z, 2.4, n => { const q = NODES[n.k]; if (q.block && !this.gone(n.id) && obbPush(n.x, n.z, q.r * n.s * .9, x, z, a, hx, hz)) why = `Clear the ${q.name.toLowerCase()} first`; });
    const layer = (k: string) => k.startsWith('rug') ? 1 : BUILD[k].ceiling ? 2 : 0; this.structsNear(x, z, 3, s => { if (!same(s)) return; const q = BUILD[s.t]; if (q.kind === 'edge') { if (t !== 'post' && sat(me, corners(s.x, s.z, yaw(s), 1.02, .13))) why = 'Too close to the wall'; } else if (q.kind === 'free') { const b = q.box!; if (layer(t) !== layer(s.t)) return; if (sat(me, corners(s.x, s.z, s.r, Math.max(b[0], layer(s.t) ? .5 : .1), Math.max(b[1], layer(s.t) ? .4 : .1)))) why = 'Something is in the way'; } });
    if (l && box[0] > .05) this.structsNear(x, z, 2.4, s => { if (lvl(s) < l && (s.t === 'hearth' || s.t === 'stove') && sat(me, corners(s.x - Math.sin(s.r) * .14, s.z - Math.cos(s.r) * .14, s.r, s.t === 'hearth' ? .4 : .16, s.t === 'hearth' ? .32 : .16))) why = 'The chimney comes up here'; });
    for (const q of w.pois) if (q.boxes && !l) for (const b of q.boxes) { if (dist(q.x, q.z, x, z) < 14 && obbPush(x, z, .4, q.x, q.z, q.rot, b[0], b[1])) why = 'Something is in the way'; }
    return why ? bad(why, p) : { ...p, ok: true };
  }
}
/** Which roof piece does a tile need? Computes a tent over the contiguous roof region. */
export interface RoofPiece { model: string; x: number; y: number; z: number; r: number }
export function roofPieces(st: WorldState): Map<number, { pieces: RoofPiece[]; key: number; room: number }> {
  const out = new Map<number, { pieces: RoofPiece[]; key: number; room: number }>(), seen = new Set<number>(); let region = 0;
  for (const [k0, r0] of st.roofs) {
    if (seen.has(k0)) continue; region++; const L = lvl(r0), cells: [number, number, Struct][] = [], q: [number, number][] = [[cellOf(r0.x), cellOf(r0.z)]]; seen.add(k0);
    while (q.length) { const [cx, cz] = q.pop()!, s = st.roofs.get(ck(cx, cz, L))!; cells.push([cx, cz, s]); for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const k = ck(cx + a, cz + b, L); if (st.roofs.has(k) && !seen.has(k)) { seen.add(k); q.push([cx + a, cz + b]); } } }
    const xs = cells.map(c => c[0]), zs = cells.map(c => c[1]), w = Math.max(...xs) - Math.min(...xs) + 1, d = Math.max(...zs) - Math.min(...zs) + 1, alongX = w >= d; // ridge axis
    const has = (cx: number, cz: number) => st.roofs.has(ck(cx, cz, L)), RISE = 1.1;
    const run = (cx: number, cz: number): [number, number] => { let a = 0, b = 0; if (alongX) { while (has(cx, cz - a - 1)) a++; while (has(cx, cz + b + 1)) b++; } else { while (has(cx - a - 1, cz)) a++; while (has(cx + b + 1, cz)) b++; } return [a, b]; };
    for (const [cx, cz, s] of cells) {
      const [a, b] = run(cx, cz), pieces: RoofPiece[] = [], lvl = Math.min(a, b), y = s.y + lvl * RISE, mid = a === b, X = cx * 2 + 1, Z = cz * 2 + 1;
      // model slopes rise toward -Z (north) at r=0
      const near0 = a < b; // closer to the north/west edge: rises away from it
      const r = alongX ? (near0 ? Math.PI : 0) : (near0 ? -Math.PI / 2 : Math.PI / 2), eave = lvl === 0;
      if (mid) pieces.push({ model: eave ? 'roof_ridge_eave' : 'roof_ridge', x: X, y, z: Z, r: alongX ? 0 : Math.PI / 2 });
      else { pieces.push({ model: eave ? 'roof_eave' : 'roof_slope', x: X, y, z: Z, r }); if (Math.abs(a - b) === 1 && near0) pieces.push({ model: 'roof_cap', x: X + (alongX ? 0 : 1), y: y + RISE + .2, z: Z + (alongX ? 1 : 0), r: alongX ? 0 : Math.PI / 2 }); }
      for (const e of [-1, 1]) if (!(alongX ? has(cx + e, cz) : has(cx, cz + e))) { // gable end
        const gx = X + (alongX ? e : 0), gz = Z + (alongX ? 0 : e), gr = alongX ? (near0 ? Math.PI : 0) : r;
        for (let i = 0; i < lvl; i++) pieces.push({ model: 'gable_fill', x: gx, y: s.y + i * RISE, z: gz, r: alongX ? 0 : Math.PI / 2 });
        pieces.push({ model: mid ? 'gable_ridge' : 'gable_slope', x: gx, y, z: gz, r: mid ? (alongX ? 0 : Math.PI / 2) : gr });
        if (!mid) pieces.push({ model: 'bargeboard', x: gx + (alongX ? e * .06 : 0), y: y - .02, z: gz + (alongX ? 0 : e * .06), r: gr });
      }
      out.set(s.id, { pieces, key: region, room: st.roomAt(X, Z, s.y - 2.3)?.id ?? -region });
    }
  }
  return out;
}
