/** Mutable world state mirrored on host and clients: nodes, structures, ground items.
 *  Owns collision, rooms and build-placement rules so prediction and authority match. */
import { BUILD, NODES } from './data.ts';
import { clamp, dist } from './util.ts';
import { HALF, World } from './world.ts';

export type Slotted = { i: string; n: number; d?: number } | null;
export interface Struct { id: number; t: string; x: number; z: number; y: number; r: number; hp: number; s: Record<string, any> }
export interface Ground { id: number; i: string; n: number; d?: number; x: number; z: number; by?: string; at?: number }
export interface Room { id: number; cells: number[]; closed: boolean; kos: number; fires: Struct[]; doors: Struct[]; openDoor: boolean; x: number; z: number }
export const CELL = 2, FLOOR_TOP = .15;
export const ck = (cx: number, cz: number) => (cx + 512) * 1024 + (cz + 512);
export const cellOf = (v: number) => Math.floor(v / CELL);
const ekey = (cx: number, cz: number, v: number) => ck(cx, cz) * 2 + v;
export const isWall = (t: string) => t === 'wall' || t === 'wall_door' || t === 'wall_window';
/** model yaw for a stored rotation */
export const yaw = (s: { t: string; r: number }) => BUILD[s.t]?.kind === 'edge' ? s.r * Math.PI / 2 : s.r;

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
export interface Placed { x: number; z: number; y: number; r: number; ok: boolean; why?: string }

export class WorldState {
  /** nodes that differ from pristine: hp left, or gone with the time they return */
  nodes = new Map<number, { hp?: number; gone?: number }>();
  structs = new Map<number, Struct>();
  items = new Map<number, Ground>();
  floors = new Map<number, Struct>(); roofs = new Map<number, Struct>(); edges = new Map<number, Struct>();
  private sb = new Map<number, Struct[]>(); version = 0; private roomV = -1; private rooms = new Map<number, Room>(); roomList: Room[] = [];
  constructor(public world: World) {}

  gone(id: number) { return this.nodes.get(id)?.gone !== undefined; }
  // ---- structures
  private key(x: number, z: number) { return (Math.floor((x + HALF) / 4) << 9) | Math.floor((z + HALF) / 4); }
  add(s: Struct) {
    this.structs.set(s.id, s); const k = this.key(s.x, s.z); (this.sb.get(k) || this.sb.set(k, []).get(k)!).push(s); const d = BUILD[s.t];
    if (d.kind === 'cell') (s.t === 'roof' ? this.roofs : this.floors).set(ck(cellOf(s.x), cellOf(s.z)), s);
    if (d.kind === 'edge') this.edges.set(this.edgeKey(s), s); this.version++;
  }
  remove(id: number) {
    const s = this.structs.get(id); if (!s) return; this.structs.delete(id); const l = this.sb.get(this.key(s.x, s.z)); if (l) l.splice(l.indexOf(s), 1); const d = BUILD[s.t];
    if (d.kind === 'cell') (s.t === 'roof' ? this.roofs : this.floors).delete(ck(cellOf(s.x), cellOf(s.z))); if (d.kind === 'edge') this.edges.delete(this.edgeKey(s)); this.version++; return s;
  }
  private edgeKey(s: Struct) { return s.r === 0 ? ekey(cellOf(s.x), Math.round(s.z / CELL), 0) : ekey(Math.round(s.x / CELL), cellOf(s.z), 1); }
  /** edge on side 0 N, 1 E, 2 S, 3 W of a cell */
  side(cx: number, cz: number, k: number) { return this.edges.get(k === 0 ? ekey(cx, cz, 0) : k === 2 ? ekey(cx, cz + 1, 0) : k === 3 ? ekey(cx, cz, 1) : ekey(cx + 1, cz, 1)); }
  structsNear(x: number, z: number, r: number, fn: (s: Struct) => void) {
    const a = Math.floor((x - r + HALF) / 4), b = Math.floor((x + r + HALF) / 4), c = Math.floor((z - r + HALF) / 4), d = Math.floor((z + r + HALF) / 4);
    for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) { const l = this.sb.get((i << 9) | j); if (l) for (const s of l) if (dist(s.x, s.z, x, z) <= r) fn(s); }
  }
  floorAt(x: number, z: number) { return this.floors.get(ck(cellOf(x), cellOf(z))); }
  roofAt(x: number, z: number) { return this.roofs.get(ck(cellOf(x), cellOf(z))); }
  ground(x: number, z: number) { const f = this.floorAt(x, z); if (f) return f.y + FLOOR_TOP; const b = this.world.poi('bridge'); if (dist(x, z, b.x, b.z) < 4.6) { const c = Math.cos(b.rot), s = Math.sin(b.rot), lx = (x - b.x) * c - (z - b.z) * s, lz = (x - b.x) * s + (z - b.z) * c; if (Math.abs(lx) < 1 && Math.abs(lz) < 4.05) return Math.max(b.y + .34, this.world.surface(x, z)); } return this.world.surface(x, z); }
  onIce(x: number, z: number) { return this.world.isWater(x, z) && this.ground(x, z) < .05; }

  // ---- collision
  collide(x: number, z: number, r: number, mob = false): [number, number] {
    const w = this.world; const L = HALF - 14; x = clamp(x, -L, L); z = clamp(z, -L, L);
    for (let pass = 0; pass < 2; pass++) {
      w.near(x, z, r + 2.2, n => { const d = NODES[n.k]; if (!d.block || this.gone(n.id)) return; const rr = d.r * n.s + r, dx = x - n.x, dz = z - n.z, q = dx * dx + dz * dz; if (q < rr * rr && q > 1e-8) { const l = Math.sqrt(q), k = (rr - l) / l; x += dx * k; z += dz * k; } });
      for (const p of w.pois) if (p.boxes && Math.abs(p.x - x) < 14 && Math.abs(p.z - z) < 14) for (const b of p.boxes) { const c = Math.cos(p.rot), s = Math.sin(p.rot), o = obbPush(x, z, r, p.x + b[2] * c + b[3] * s, p.z - b[2] * s + b[3] * c, p.rot, b[0], b[1]); if (o) { x += o[0]; z += o[1]; } }
      this.structsNear(x, z, r + 2.6, s => {
        const d = BUILD[s.t]; let o: [number, number] | null = null;
        if (d.kind === 'edge') {
          const a = yaw(s);
          if (s.t === 'wall_door') { const c = Math.cos(a), q = Math.sin(a); for (const e of s.s.open || (mob && s.s.open) ? [-.8, .8] : [-.8, 0, .8]) { o = obbPush(x, z, r, s.x + e * c, s.z - e * q, a, e ? .27 : .55, .14); if (o) { x += o[0]; z += o[1]; } } return; }
          o = obbPush(x, z, r, s.x, s.z, a, 1.04, s.t === 'fence' ? .08 : .15);
        } else if (d.kind === 'free' && d.box && d.box[0] > .05) o = obbPush(x, z, r, s.x, s.z, s.r, d.box[0], d.box[1]);
        if (o) { x += o[0]; z += o[1]; }
      });
    }
    return [x, z];
  }
  /** move with sliding; steep slopes and floor edges block */
  move(x: number, z: number, dx: number, dz: number, r: number, mob = false): [number, number] {
    const n = Math.max(1, Math.ceil(Math.hypot(dx, dz) / .22));
    for (let i = 0; i < n; i++) {
      let [nx, nz] = this.collide(x + dx / n, z + dz / n, r, mob); const h0 = this.ground(x, z), h1 = this.ground(nx, nz), l = Math.hypot(nx - x, nz - z);
      if (l > 1e-4 && !this.floorAt(nx, nz) && !this.floorAt(x, z) && (h1 - h0) / l > 1.25) { // too steep: slide along contour
        const gx = this.ground(x + .3, z) - this.ground(x - .3, z), gz = this.ground(x, z + .3) - this.ground(x, z - .3), g = Math.hypot(gx, gz) || 1, k = ((nx - x) * gx + (nz - z) * gz) / g; nx -= gx / g * k; nz -= gz / g * k;
        [nx, nz] = this.collide(nx, nz, r, mob); if ((this.ground(nx, nz) - h0) / (Math.hypot(nx - x, nz - z) || 1) > 1.3) break;
      }
      x = nx; z = nz;
    }
    return [x, z];
  }
  /** is the straight line clear of walls? */
  sight(ax: number, az: number, bx: number, bz: number) {
    const n = Math.ceil(dist(ax, az, bx, bz) / .5); for (let i = 1; i < n; i++) { const x = ax + (bx - ax) * i / n, z = az + (bz - az) * i / n; let hit = false; this.structsNear(x, z, 1.2, s => { if ((isWall(s.t) || s.t === 'palisade') && !(s.t === 'wall_door' && s.s.open) && obbPush(x, z, .05, s.x, s.z, yaw(s), 1, .15)) hit = true; }); if (hit) return false; } return true;
  }

  // ---- rooms
  private buildRooms() {
    this.roomV = this.version; this.rooms.clear(); this.roomList = []; const seen = new Set<number>();
    for (const [k0, f0] of this.floors) {
      if (seen.has(k0)) continue; const room: Room = { id: f0.id, cells: [], closed: true, kos: 0, fires: [], doors: [], openDoor: false, x: 0, z: 0 }, q = [[cellOf(f0.x), cellOf(f0.z)]]; seen.add(k0);
      while (q.length) {
        const [cx, cz] = q.pop()!, k = ck(cx, cz); room.cells.push(k); room.x += cx * 2 + 1; room.z += cz * 2 + 1; if (!this.roofs.has(k)) room.closed = false;
        for (let e = 0; e < 4; e++) {
          const s = this.side(cx, cz, e); if (s && isWall(s.t)) { if (s.t === 'wall_door' && !room.doors.includes(s)) { room.doors.push(s); if (s.s.open) room.openDoor = true; } continue; }
          const nx = cx + [0, 1, 0, -1][e], nz = cz + [-1, 0, 1, 0][e], nk = ck(nx, nz); if (!this.floors.has(nk)) { room.closed = false; continue; } if (!seen.has(nk)) { seen.add(nk); q.push([nx, nz]); }
        }
      }
      room.x /= room.cells.length; room.z /= room.cells.length; if (room.cells.length > 80) room.closed = false; this.roomList.push(room); for (const k of room.cells) this.rooms.set(k, room);
    }
    const count = new Map<Room, Map<string, number>>();
    for (const s of this.structs.values()) {
      const d = BUILD[s.t]; if (d.kind === 'cell') continue; let x = s.x, z = s.z; if (d.kind === 'wall') { x += Math.sin(s.r) * .3; z += Math.cos(s.r) * .3; }
      const add = (r?: Room) => { if (!r) return; if (d.fire && !r.fires.includes(s)) r.fires.push(s); if (d.kos) { const c = count.get(r) || count.set(r, new Map()).get(r)!; const n = c.get(s.t) || 0; c.set(s.t, n + 1); r.kos += d.kos * [1, .4, .2, .1][Math.min(n, 3)]; } };
      if (d.kind === 'edge') { if (d.kos) { const a = this.rooms.get(ck(cellOf(x + (s.r ? .5 : 0)), cellOf(z + (s.r ? 0 : .5)))), b = this.rooms.get(ck(cellOf(x - (s.r ? .5 : 0)), cellOf(z - (s.r ? 0 : .5)))); add(a); if (b !== a) add(b); } } else add(this.rooms.get(ck(cellOf(x), cellOf(z))));
    }
    for (const r of this.roomList) r.kos = Math.min(100, Math.round(r.kos));
  }
  roomAt(x: number, z: number) { if (this.roomV !== this.version) this.buildRooms(); return this.rooms.get(ck(cellOf(x), cellOf(z))); }
  allRooms() { if (this.roomV !== this.version) this.buildRooms(); return this.roomList; }
  /** 0 open air .. 1 closed room */
  shelter(x: number, z: number) { const r = this.roomAt(x, z); if (r?.closed) return r.openDoor ? .8 : 1; let v = this.roofAt(x, z) ? .45 : 0; let walls = 0; this.structsNear(x, z, 2.6, s => { if (isWall(s.t) || s.t === 'palisade') walls++; }); v += Math.min(.3, walls * .1); return Math.min(.75, v); }

  // ---- placement (shared by ghost preview and host validation)
  place(t: string, x: number, z: number, rot: number): Placed {
    const d = BUILD[t], w = this.world, bad = (why: string, p: Partial<Placed> = {}): Placed => ({ x, z, y: this.ground(x, z), r: rot, ok: false, why, ...p }); if (!d) return bad('');
    const cx = cellOf(x), cz = cellOf(z);
    if (d.kind === 'cell') {
      const X = cx * 2 + 1, Z = cz * 2 + 1, p = { x: X, z: Z, r: 0 };
      if (t === 'roof') { const f = this.floors.get(ck(cx, cz)); if (!f) return bad('A roof needs a floor beneath it', { ...p, y: w.surface(X, Z) + 2.4 }); const y = f.y + FLOOR_TOP + 2.3; if (this.roofs.has(ck(cx, cz))) return bad('Already roofed', { ...p, y }); let walls = false; this.structsNear(X, Z, 5.2, s => { if (isWall(s.t)) walls = true; }); return walls ? { ...p, y, ok: true } : bad('Raise a wall near by first', { ...p, y }); }
      if (this.floors.has(ck(cx, cz))) return bad('There is a floor here', { ...p, y: this.floors.get(ck(cx, cz))!.y + .05 });
      let lo = 1e9, hi = -1e9; for (const [a, b] of [[0, 0], [2, 0], [0, 2], [2, 2], [1, 1]]) { const h = w.height(cx * 2 + a, cz * 2 + b); lo = Math.min(lo, h); hi = Math.max(hi, h); }
      let y = hi + .06; for (let e = 0; e < 4; e++) { const f = this.floors.get(ck(cx + [0, 1, 0, -1][e], cz + [-1, 0, 1, 0][e])); if (f) { y = f.y; break; } }
      if (lo < .15) return bad('Not on water or ice', { ...p, y: Math.max(y, .1) }); if (hi - y > .95 || y - lo > 2.4) return bad('Too steep to join', { ...p, y });
      let why = ''; w.near(X, Z, 2.4, n => { if (NODES[n.k].block && !this.gone(n.id) && Math.abs(n.x - X) < 1 + NODES[n.k].r * .8 && Math.abs(n.z - Z) < 1 + NODES[n.k].r * .8) why = `Clear the ${NODES[n.k].name.toLowerCase()} first`; });
      for (const q of w.pois) if (q.id !== 'start' && q.flat && dist(q.x, q.z, X, Z) < Math.max(4, q.flat * .7)) why = 'Too close to ' + q.name;
      this.structsNear(X, Z, 2, s => { if (BUILD[s.t].kind === 'free' && Math.abs(s.x - X) < 1.1 && Math.abs(s.z - Z) < 1.1) why = 'Something is in the way'; });
      return why ? bad(why, { ...p, y }) : { ...p, y, ok: true };
    }
    if (d.kind === 'edge') {
      const fx = x / 2 - cx, fz = z / 2 - cz, ds = [fz, 1 - fx, 1 - fz, fx], k = ds.indexOf(Math.min(...ds)), r = k === 1 || k === 3 ? 1 : 0, X = k === 1 ? cx * 2 + 2 : k === 3 ? cx * 2 : cx * 2 + 1, Z = k === 0 ? cz * 2 : k === 2 ? cz * 2 + 2 : cz * 2 + 1;
      const A = this.floors.get(ck(cx, cz)), B = this.floors.get(ck(cx + (k === 1 ? 1 : k === 3 ? -1 : 0), cz + (k === 0 ? -1 : k === 2 ? 1 : 0))), f = A || B, y = f ? f.y + FLOOR_TOP : w.surface(X, Z) - .05, p = { x: X, z: Z, r, y };
      if (this.side(cx, cz, k)) return bad('That side is taken', p); if (isWall(t) && !f) return bad('Walls stand on a floor', p); if (!f && w.isWater(X, Z)) return bad('Not on ice', p);
      let why = ''; const me = corners(X, Z, r * Math.PI / 2, .95, .1); w.near(X, Z, 2.2, n => { const q = NODES[n.k]; if (q.block && !this.gone(n.id) && obbPush(n.x, n.z, q.r * .8, X, Z, r * Math.PI / 2, 1, .12)) why = `Clear the ${q.name.toLowerCase()} first`; });
      this.structsNear(X, Z, 2.6, s => { const q = BUILD[s.t]; if (q.kind === 'free' && q.box && q.box[0] > .1 && sat(me, corners(s.x, s.z, s.r, q.box[0] - .06, q.box[1] - .06))) why = 'Something is in the way'; });
      return why ? bad(why, p) : { ...p, ok: true };
    }
    if (d.kind === 'wall') {
      let best: Struct | null = null, bd = 1.7; this.structsNear(x, z, 2.6, s => { if (s.t !== 'wall' && s.t !== 'wall_window') return; const n = s.r ? Math.abs(x - s.x) : Math.abs(z - s.z), a = s.r ? Math.abs(z - s.z) : Math.abs(x - s.x); if (a < 1.05 && n < bd) { bd = n; best = s; } });
      const s = best as Struct | null; if (!s) return bad('Point at a wall'); const sgn = (s.r ? x - s.x : z - s.z) >= 0 ? 1 : -1, along = Math.round(clamp(s.r ? z - s.z : x - s.x, -.6, .6) * 4) / 4;
      const p = s.r ? { x: s.x + sgn * .17, z: s.z + along, r: sgn * Math.PI / 2 } : { x: s.x + along, z: s.z + sgn * .17, r: sgn > 0 ? 0 : Math.PI }; let why = ''; this.structsNear(p.x, p.z, .55, q => { if (BUILD[q.t].kind === 'wall' && Math.abs(q.r - p.r) < .1) why = 'Something hangs here already'; });
      return why ? bad(why, { ...p, y: s.y }) : { ...p, y: s.y, ok: true };
    }
    // free / entity
    const a = rot * Math.PI / 4, fl = this.floorAt(x, z); if (fl) { x = Math.round(x * 8) / 8; z = Math.round(z * 8) / 8; } const box = d.box || [.4, .8], y = this.ground(x, z), p = { x, z, y, r: a };
    if (w.isWater(x, z) && !fl) return bad('Not on ice', p); if (!fl && w.slope(x, z) > .75) return bad('Too steep', p); if (t === 'campfire' && fl && fl.t !== 'floor_stone') return bad('It would burn the floor. Use a stone floor or a hearth', p);
    if (['snowman', 'snowlantern', 'snare'].includes(t) && fl) return bad('Needs snow', p);
    const hx = Math.max(box[0], .12), hz = Math.max(box[1], .12), me = corners(x, z, a, hx, hz); let why = '';
    w.near(x, z, 2.4, n => { const q = NODES[n.k]; if (q.block && !this.gone(n.id) && obbPush(n.x, n.z, q.r * n.s * .9, x, z, a, hx, hz)) why = `Clear the ${q.name.toLowerCase()} first`; });
    this.structsNear(x, z, 3, s => { const q = BUILD[s.t]; if (q.kind === 'edge') { if (sat(me, corners(s.x, s.z, yaw(s), 1.02, .13))) why = 'Too close to the wall'; } else if (q.kind === 'free') { const flat = (k: string) => k.startsWith('rug'), b = q.box!; if (flat(t) !== flat(s.t)) return; if (sat(me, corners(s.x, s.z, s.r, Math.max(b[0], flat(s.t) ? .5 : .1), Math.max(b[1], flat(s.t) ? .4 : .1)))) why = 'Something is in the way'; } });
    for (const q of w.pois) if (q.boxes) for (const b of q.boxes) { if (dist(q.x, q.z, x, z) < 14 && obbPush(x, z, .4, q.x, q.z, q.rot, b[0], b[1])) why = 'Something is in the way'; }
    return why ? bad(why, p) : { ...p, ok: true };
  }
}
/** Which roof piece does a tile need? Computes a tent over the contiguous roof region. */
export interface RoofPiece { model: string; x: number; y: number; z: number; r: number }
export function roofPieces(st: WorldState): Map<number, { pieces: RoofPiece[]; key: number; room: number }> {
  const out = new Map<number, { pieces: RoofPiece[]; key: number; room: number }>(), seen = new Set<number>(); let region = 0;
  for (const [k0, r0] of st.roofs) {
    if (seen.has(k0)) continue; region++; const cells: [number, number, Struct][] = [], q: [number, number][] = [[cellOf(r0.x), cellOf(r0.z)]]; seen.add(k0);
    while (q.length) { const [cx, cz] = q.pop()!, s = st.roofs.get(ck(cx, cz))!; cells.push([cx, cz, s]); for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const k = ck(cx + a, cz + b); if (st.roofs.has(k) && !seen.has(k)) { seen.add(k); q.push([cx + a, cz + b]); } } }
    const xs = cells.map(c => c[0]), zs = cells.map(c => c[1]), w = Math.max(...xs) - Math.min(...xs) + 1, d = Math.max(...zs) - Math.min(...zs) + 1, alongX = w >= d; // ridge axis
    const has = (cx: number, cz: number) => st.roofs.has(ck(cx, cz)), RISE = 1.1;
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
      out.set(s.id, { pieces, key: region, room: st.roomAt(X, Z)?.id ?? -region });
    }
  }
  return out;
}
