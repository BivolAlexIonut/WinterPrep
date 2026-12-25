/** Deterministic world: terrain, water, landmarks and resource nodes from a seed. */
import { clamp, dist, fbm, hash, lerp, noise, rng, segDist, smooth } from './util.ts';
import { NODES, NODE_TYPES } from './data.ts';

export const HALF = 384, SIZE = HALF * 2, GRID = SIZE + 1;
export interface Node { id: number; k: string; x: number; z: number; y: number; r: number; s: number; v: number }
export interface Poi { id: string; name: string; model?: string; x: number; z: number; y: number; rot: number; flat: number; boxes?: [number, number, number, number][]; label?: boolean; clear?: number }

export class World {
  seed: number; h: Float32Array; nodes: Node[] = []; pois: Poi[] = []; start = { x: 0, z: 0 };
  private buckets = new Map<number, Node[]>();
  lake = { x: 74, z: 28, r: 50 };
  river: [number, number][];
  constructor(seed: number) {
    this.seed = seed;
    const j = (i: number, a: number) => (hash(i, 3, seed) - .5) * 2 * a;
    this.river = [[124, -290], [104 + j(1, 12), -205], [128 + j(2, 14), -130], [98 + j(3, 10), -60], [78, 0], [60, 62], [4 + j(4, 10), 96], [-62 + j(5, 12), 84], [-130, 108 + j(6, 10)], [-262, 104]];
    const P = (id: string, name: string, x: number, z: number, flat: number, x2: Partial<Poi> = {}): Poi => ({ id, name, x: x + j(id.length + 20, 8), z: z + j(id.length + 40, 8), y: 0, rot: 0, flat, label: true, ...x2 });
    const coast = (z: number) => this.coast(z);
    this.pois = [
      { id: 'start', name: 'Landing beach', x: coast(40) + 13, z: 40, y: 0, rot: 0, flat: 9, label: false },
      { id: 'rowboat', name: 'Rowing boat', model: 'rowboat', x: coast(47) + 4.5, z: 47, y: 0, rot: 1.2, flat: 3, boxes: [[.8, 1.9, 0, 0]], label: false },
      { id: 'rorbu', name: 'Fisherman\u2019s rorbu', model: 'rorbu', x: coast(-34) + 13, z: -34, y: 0, rot: -Math.PI / 2, flat: 9, boxes: [[2.7, 2.1, 0, .2]], label: true },
      { id: 'hjell', name: 'Stockfish racks', model: 'hjell', x: coast(-56) + 13, z: -56, y: 0, rot: .3, flat: 5, boxes: [[1.2, 2.8, 0, 0]], label: false },
      P('farm', 'Abandoned farm', 4, -62, 15, { model: 'farmhouse', rot: .25, boxes: [[3.6, 2.4, 0, 0]] }),
      P('stabbur', 'Stabbur', 21, -50, 6, { model: 'stabbur', rot: -.9, boxes: [[1.8, 1.8, 0, 0]], label: false }),
      P('church', 'Stave church', 166, 116, 14, { model: 'stavechurch', rot: -.35, boxes: [[4.4, 3.2, 0, 0]] }),
      P('lavvu', '\u00c1ilu\u2019s camp', 34, 262, 11, { model: 'lavvu', rot: .4, boxes: [[1.7, 1.7, 0, 0]] }),
      P('mine', 'Old mine', -56, -238, 11, { model: 'minegate', rot: .2, boxes: [[4.4, 2.2, 0, -2.2], [.6, .8, 0, 1.6]] }),
      P('den', 'Bear den', 246, -58, 8, { model: 'den', rot: -1.0, boxes: [[2.6, 1.7, 0, -1.0]] }),
      P('spring', 'Hot spring', 226, -226, 8, { model: 'hotspring', rot: 0 }),
      P('bridge', 'Bridge', 0, 0, 0, { model: 'footbridge', label: false }),
      { id: 'ship', name: 'DS Hav\u00f8rna', model: 'shipwreck', x: coast(172) - 66, z: 172, y: 0, rot: .5, flat: 0, boxes: [[2.7, 8.8, 0, 0]], label: true },
      P('mound', 'Burial mounds', -66, 158, 8, { model: 'mound', rot: .6, boxes: [[3.4, 2.7, 0, 0]] }),
      P('mound2', 'Burial mound', -52, 170, 6, { model: 'mound', rot: 1.9, boxes: [[3.4, 2.7, 0, 0]], label: false }),
      P('petrified', 'Troll stone', 40, -188, 5, { model: 'trollstone', rot: 2.4, boxes: [[1.1, .9, 0, 0]] }),
      P('sign1', 'Signpost', -120, 32, 3, { model: 'signpost', rot: .5, label: false }), P('sign2', 'Signpost', 12, 200, 3, { model: 'signpost', rot: 2.2, label: false }),
      P('varde1', 'South-west varde', -138, 214, 5), P('varde2', 'East varde', 268, 178, 5), P('varde3', 'North-west varde', -150, -186, 5), P('varde4', 'North varde', 150, -300, 5),
      P('rune1', 'Runestone', -46, 146, 4, { label: false }), P('rune2', 'Runestone', 196, 14, 4, { label: false }), P('rune3', 'Runestone', 10, -318, 4, { label: false }), P('rune4', 'Runestone', -138, -112, 4, { label: false }), P('rune5', 'Runestone', 128, 322, 4, { label: false }),
    ];
    for (const n of [1, 2, 3, 4]) this.poi('varde' + n).clear = 7;
    // terrain: sample coarse landmarks first so sites can be levelled
    for (const p of this.pois) p.y = p.id === 'ship' ? 0 : Math.max(.9, this.raw(p.x, p.z));
    this.h = new Float32Array(GRID * GRID);
    for (let iz = 0; iz < GRID; iz++) for (let ix = 0; ix < GRID; ix++) {
      const x = ix - HALF, z = iz - HALF; let h = this.raw(x, z);
      for (const p of this.pois) if (p.flat) { const d = dist(x, z, p.x, p.z); if (d < p.flat * 1.9) h = lerp(p.y, h, smooth(p.flat * .75, p.flat * 1.9, d)); }
      this.h[iz * GRID + ix] = h;
    }
    for (const p of this.pois) if (p.id !== 'ship') p.y = this.height(p.x, p.z);
    const b = this.poi('bridge'), [bx, bz] = [(this.river[7][0] + this.river[8][0]) / 2, (this.river[7][1] + this.river[8][1]) / 2]; b.x = bx; b.z = bz; b.y = .75; b.rot = Math.atan2(-(this.river[8][1] - this.river[7][1]), this.river[8][0] - this.river[7][0]);
    const s = this.poi('start'); this.start = { x: s.x, z: s.z };
    this.scatter();
  }
  poi(id: string) { return this.pois.find(p => p.id === id)!; }
  coast(z: number) { return -214 + 34 * noise(z * .009, 1.5, this.seed) + 12 * noise(z * .03, 7.5, this.seed); }
  riverDist(x: number, z: number) { let d = 1e9; for (let i = 0; i + 1 < this.river.length; i++) { const [a, b] = [this.river[i], this.river[i + 1]]; d = Math.min(d, segDist(x, z, a[0], a[1], b[0], b[1])[0]); } return d + noise(x * .07, z * .07, this.seed) * 1.6; }
  private raw(x: number, z: number) {
    const s = this.seed;
    let h = 3.4 + fbm(x * .012, z * .012, s, 4) * 7 + fbm(x * .05, z * .05, s + 5, 2) * 1.3;
    const ridge = 1 - Math.abs(noise(x * .013, z * .013, s + 40)), north = smooth(-150, -340, z), east = smooth(190, 350, x) * smooth(260, 60, Math.abs(z + 40));
    h += (north * 24 + east * 15) * (.45 + ridge * .75);
    for (const p of this.pois) if (p.id.startsWith('varde')) { const d = dist(x, z, p.x, p.z); if (d < 60) h += 13 * smooth(58, 8, d); }
    h = Math.max(h, .8 + .5 * noise(x * .1, z * .1, s + 9));
    // plain in the south
    const plain = smooth(225, 275, z) * smooth(-170, -110, x) * smooth(330, 250, x); h = lerp(h, 3 + fbm(x * .02, z * .02, s + 3, 2) * 2.2, plain * .85);
    // rim of the world
    const rim = Math.max(smooth(350, 384, Math.abs(z)), smooth(350, 384, x)); h += rim * 46;
    // water
    const ld = dist(x, z, this.lake.x, this.lake.z) + noise(x * .05, z * .05, s + 2) * 9; h = lerp(-2.6, h, smooth(this.lake.r - 12, this.lake.r + 14, ld));
    const cd = x - this.coast(z); h = lerp(h, .9 + cd * .05, smooth(26, 4, cd)); if (cd < 6) h = lerp(h, clamp(cd * .16 - .1, -9, 1), smooth(6, 0, cd));
    if (cd > -30) { const rd = this.riverDist(x, z); h = Math.min(h, lerp(-1.1, h, smooth(3.2, 13, rd))); }
    return h;
  }
  /** bilinear terrain height */
  height(x: number, z: number) {
    const fx = clamp(x + HALF, 0, SIZE - 1e-3), fz = clamp(z + HALF, 0, SIZE - 1e-3), ix = fx | 0, iz = fz | 0, u = fx - ix, v = fz - iz, i = iz * GRID + ix, h = this.h;
    return (h[i] * (1 - u) + h[i + 1] * u) * (1 - v) + (h[i + GRID] * (1 - u) + h[i + GRID + 1] * u) * v;
  }
  /** height of what you stand on: ground, or ice over water */
  surface(x: number, z: number) { return Math.max(0, this.height(x, z)); }
  isWater(x: number, z: number) { return this.height(x, z) < -.05; }
  slope(x: number, z: number) { return Math.hypot(this.height(x + .7, z) - this.height(x - .7, z), this.height(x, z + .7) - this.height(x, z - .7)) / 1.4; }
  /** Ice thickness at a water position. 1 carries a walker, 0 is open water. Grows through the season. */
  ice(x: number, z: number, t: number) {
    const n = noise(x * .06, z * .06, this.seed + 60), grow = Math.min(t, 11);
    if (x < -150) { const off = Math.max(0, this.coast(z) - x); return 1.25 + grow * .125 - off * .0225 + n * .2; }
    const rd = this.riverDist(x, z), ld = dist(x, z, this.lake.x, this.lake.z);
    if (ld < this.lake.r + 8) return 1.32 + grow * .06 + n * .34 - smooth(9, 0, rd) * .45;
    return 1.0 + grow * .05 + n * .32;
  }
  forest(x: number, z: number) { // 0..1 tree density
    const h = this.height(x, z), s = this.seed; let d = smooth(-.28, .42, fbm(x * .017, z * .017, s + 80, 3) + .12);
    d *= smooth(21, 13, h); d *= 1 - .93 * smooth(222, 262, z) * smooth(-170, -110, x) * smooth(330, 250, x); d *= smooth(4, 22, x - this.coast(z));
    if (x > 120 && z > -170 && z < 90) d = Math.min(1, d * 1.35 + .16);
    return clamp(d);
  }
  biome(x: number, z: number) {
    const h = this.height(x, z);
    if (h < -.05) return x < -150 ? 'The fjord' : dist(x, z, this.lake.x, this.lake.z) < this.lake.r + 12 ? 'Isvatnet lake' : 'Frozen river';
    if (h > 17) return 'High fell'; if (z > 236 && x > -150 && x < 310) return 'Southern plain'; if (x - this.coast(z) < 26) return 'Fjord shore';
    if (x > 120 && z > -170 && z < 90) return 'Deep spruce forest'; return this.forest(x, z) > .5 ? 'Forest' : 'Valley';
  }
  private scatter() {
    const R = rng(this.seed ^ 0x51ab), S = 3.6, n = Math.floor(SIZE / S); let id = 0;
    const add = (k: string, x: number, z: number, s = 1) => { const nd: Node = { id: id++, k, x, z, y: this.height(x, z), r: R() * Math.PI * 2, s, v: Math.floor(R() * 8) }; this.nodes.push(nd); const key = this.bk(x, z); (this.buckets.get(key) || this.buckets.set(key, []).get(key)!).push(nd); };
    const st = this.start;
    // hand-placed starter ring so the first minutes always work
    for (let i = 0; i < 6; i++) { const a = i * 1.05 + .4; add('sticks', st.x + 6 + Math.cos(a) * 5.5, st.z + Math.sin(a) * 6); }
    for (let i = 0; i < 4; i++) { const a = i * 1.4 + 1; add('stones', st.x + 7 + Math.cos(a) * 7.5, st.z + Math.sin(a) * 8); }
    for (let i = 0; i < 4; i++) add('reeds', st.x - 1 + R() * 4, st.z - 13 - i * 2.4);
    for (let i = 0; i < 3; i++) add('birch', st.x + 15 + R() * 5, st.z - 7 + i * 6); for (let i = 0; i < 2; i++) add('lingon', st.x + 11 + i * 4, st.z + 11 + i);
    const mine = this.poi('mine'); for (let i = 0; i < 9; i++) { const a = -.3 + i * .48; add(i % 2 ? 'iron' : 'coal', mine.x + Math.cos(a) * (15 + R() * 8), mine.z + Math.sin(a) * (14 + R() * 8)); }
    for (let cz = 0; cz < n; cz++) for (let cx = 0; cx < n; cx++) {
      const x = -HALF + (cx + .15 + R() * .7) * S, z = -HALF + (cz + .15 + R() * .7) * S, r1 = R(), r2 = R(), r3 = R(), h = this.height(x, z);
      if (Math.abs(x) > HALF - 8 || Math.abs(z) > HALF - 8) continue;
      if (h < .12) { if (h > -.25 && r1 < .3 && x > -150) add('reeds', x, z); continue; }
      const sl = this.slope(x, z); if (sl > 1.25) continue;
      let skip = dist(x, z, st.x, st.z) < 12; for (const p of this.pois) if (dist(x, z, p.x, p.z) < (p.clear ?? p.flat * .95)) skip = true; if (skip) continue;
      const f = this.forest(x, z), rd = this.riverDist(x, z), wet = smooth(24, 9, Math.min(rd, dist(x, z, this.lake.x, this.lake.z) - this.lake.r)), deep = x > 120 && z > -170 && z < 90, plain = z > 236 && x > -150 && x < 310;
      if (r1 < f * .66) {
        const b = noise(x * .02, z * .02, this.seed + 90);
        const k = r2 < .035 ? 'dead' : deep ? (r2 < .93 ? 'spruce' : 'birch') : wet > .4 || b > .28 ? (r2 < .72 ? 'birch' : 'spruce') : b < -.12 ? (r2 < .74 ? 'pine' : r2 < .9 ? 'spruce' : 'birch') : r2 < .64 ? 'spruce' : r2 < .82 ? 'pine' : 'birch';
        add(k, x, z, .82 + r3 * .4); continue;
      }
      const q = r2;
      if (h > 13 || sl > .5) { if (q < .05) add('rock', x, z, .8 + r3 * .5); else if (q < .062) add('boulder', x, z, .8 + r3 * .5); else if (q < .072) add('stones', x, z); else if (z < -170 && q < .086) add(r3 < .55 ? 'iron' : 'coal', x, z); continue; }
      if (q < .016) add('sticks', x, z); else if (q < .028) add('stones', x, z); else if (q < .038) add('rock', x, z, .7 + r3 * .4); else if (q < .041) add('boulder', x, z, .7 + r3 * .4);
      else if (q < .06 && f > .1) add('sapling', x, z, .7 + r3 * .5); else if (q < .073) add('juniper', x, z, .8 + r3 * .5); else if (q < .088 && f > .15) add('lingon', x, z, .9 + r3 * .3); else if (q < .104 && (wet > .2 || plain)) add('cloud', x, z, .9 + r3 * .3);
      else if (q < .112 && f > .25) add('chaga', x, z); else if (plain && q < .13) add('reeds', x, z, .8); else if (wet > .5 && q < .17) add('reeds', x, z);
    }
    // later additions come after everything else so node numbers in older saves stay valid
    const Q = rng(this.seed ^ 0x7c11); for (let i = 0; i < 5200; i++) {
      const x = -HALF + 10 + Q() * (SIZE - 20), z = -HALF + 10 + Q() * (SIZE - 20), a = Q(), b = Q(), h = this.height(x, z), cd = x - this.coast(z); if (h < .15 || this.slope(x, z) > 1) continue; let skip = false; for (const p of this.pois) if (dist(x, z, p.x, p.z) < (p.clear ?? p.flat * .95)) skip = true; this.near(x, z, 1.6, () => { skip = true; }); if (skip) continue; const f = this.forest(x, z);
      const k = cd > -2 && cd < 9 ? (a < .5 ? 'driftwood' : a < .62 ? 'amber' : '') : h > 12 ? (a < .07 ? 'bones' : a < .2 ? 'moss' : '') : f > .5 ? (a < .2 ? 'moss' : a < .21 ? 'bones' : '') : a < .1 ? 'rosehip' : a < .115 ? 'bones' : ''; if (k) add(k, x, z, .85 + b * .35);
    }
  }
  private bk(x: number, z: number) { return (Math.floor((x + HALF) / 16) << 8) | Math.floor((z + HALF) / 16); }
  near(x: number, z: number, r: number, fn: (n: Node) => void) {
    const a = Math.floor((x - r + HALF) / 16), b = Math.floor((x + r + HALF) / 16), c = Math.floor((z - r + HALF) / 16), d = Math.floor((z + r + HALF) / 16), rr = r * r;
    for (let i = Math.max(0, a); i <= b; i++) for (let j = Math.max(0, c); j <= d; j++) { const l = this.buckets.get((i << 8) | j); if (l) for (const n of l) if ((n.x - x) ** 2 + (n.z - z) ** 2 <= rr) fn(n); }
  }
}
export const nodeModel = (n: Node) => { const m = NODES[n.k].models; return n.k === 'lingon' || n.k === 'cloud' ? m[0] : m[n.v % m.length]; };
export { NODE_TYPES };
