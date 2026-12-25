/** The mountain valley generator (worlds made from version 1.3 on).
 *
 *  Everything comes from the seed: which side the fjord lies on and how its arms cut inland, the lake, tarn
 *  and river, the massifs with their cliffs and ledges, the high plateau, and where every landmark stands.
 *  Trails are routed over the finished terrain and cut into it, so every landmark can be reached on foot. */
import { GRID, HALF, SIZE, clamp, dist, fbm, lerp, noise, rng, segDist, smooth, type Rng } from './util.ts';
import { NODES } from './data.ts';
import type { Poi, World } from './world.ts';

type Pt = [number, number];
/** 2 m working grid */
const C = 2, M = SIZE / C + 1, at = (i: number, j: number) => j * M + i, gx = (i: number) => i * C - HALF;
const NAMES_A = ['Skarv', 'Ulve', 'Orn', 'Rein', 'Is', 'Storm', 'Raud', 'Trolle', 'Ravne', 'Bjorne', 'Kvit', 'Sval', 'Hauke', 'Mork'], NAMES_B = ['dalen', 'fjord', 'vik', 'heim', 'botn', 'nes', 'skaret', 'lia'];
export const valleyName = (seed: number) => { const R = rng(seed ^ 0x55aa); return (NAMES_A[Math.floor(R() * NAMES_A.length)] + NAMES_B[Math.floor(R() * NAMES_B.length)]).replace('Orn', '\u00d8rn').replace('Bjorne', 'Bj\u00f8rne').replace('Mork', 'M\u00f8rk'); };

export interface Lay { flip: 1 | -1; coast: (z: number) => number; arms: { p: Pt[]; w: number }[]; river: Pt[]; lake: { x: number; z: number; r: number }; tarn: { x: number; z: number; r: number }; plain: { x: number; z: number; r: number } }
const polyDist = (x: number, z: number, p: Pt[]): [number, number] => { let d = 1e9, t = 0; for (let i = 0; i + 1 < p.length; i++) { const [e, u] = segDist(x, z, p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]); if (e < d) { d = e; t = (i + u) / (p.length - 1); } } return [d, t]; };

/** where the water goes, before there is any land */
export function layout(seed: number): Lay {
  const R = rng(seed ^ 0x9e3779), flip = R() < .5 ? 1 : -1 as 1 | -1, k = 32 + R() * 22, bend = R() * 50;
  const coast = (z: number) => -196 + k * noise(z * .0065, 1.5 + bend, seed) + 14 * noise(z * .027, 7.5, seed), arms: Lay['arms'] = [], n = R() < .55 ? 2 : 1, first = R() < .5 ? 1 : -1;
  for (let a = 0; a < n; a++) { const z0 = (a ? -first : first) * (95 + R() * 135), len = 120 + R() * (a ? 70 : 130), p: Pt[] = [[coast(z0) - 30, z0]]; let d = (R() - .5) * .7; for (let i = 1; i <= 5; i++) { d += (R() - .5) * .8; d = clamp(d, -.85, .85); p.push([p[i - 1][0] + Math.cos(d) * (len + 30) / 5, p[i - 1][1] + Math.sin(d) * (len + 30) / 5]); } arms.push({ p, w: 20 + R() * 12 }); }
  const away = (x: number, z: number) => Math.min(x - coast(z), ...arms.map(a => polyDist(x, z, a.p)[0] - a.w)); const seek = (f: () => { x: number; z: number; r: number }, ok: (q: { x: number; z: number; r: number }) => number) => { let b = f(), bs = -1e9; for (let i = 0; i < 60; i++) { const q = f(), s = ok(q); if (s > bs) { bs = s; b = q; } } return b; };
  const lake = seek(() => ({ x: -40 + R() * 190, z: -140 + R() * 280, r: 36 + R() * 22 }), q => Math.min(0, away(q.x, q.z) - q.r - 45) + R() * 8);
  const plain = seek(() => ({ x: 20 + R() * 230, z: (R() < .5 ? -1 : 1) * (150 + R() * 115), r: 74 + R() * 20 }), q => Math.min(0, away(q.x, q.z) - 95) + Math.min(0, dist(q.x, q.z, lake.x, lake.z) - lake.r - q.r - 25) * 1.5 + R() * 20);
  const tarn = seek(() => ({ x: -60 + R() * 330, z: -250 + R() * 500, r: 15 + R() * 12 }), q => Math.min(0, away(q.x, q.z) - 60) + Math.min(0, dist(q.x, q.z, lake.x, lake.z) - 125) + Math.min(0, dist(q.x, q.z, plain.x, plain.z) - plain.r - 30) + R() * 8);
  // the river rises in the far mountains, rests in the lake and finds the nearest arm of the fjord
  const src: Pt = [334, clamp(lake.z + (plain.z > 0 ? -1 : 1) * (60 + R() * 150), -300, 300)], heads: Pt[] = [...arms.map(a => a.p[a.p.length - 1]), [coast(lake.z + 30) - 12, lake.z + (R() - .5) * 90] as Pt].sort((a, b) => dist(a[0], a[1], lake.x, lake.z) - dist(b[0], b[1], lake.x, lake.z)), end = heads[0], river: Pt[] = [], L: Pt = [lake.x, lake.z];
  const run = (a: Pt, b: Pt, n: number, amp: number) => { const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1; for (let i = 0; i < n; i++) { const t = i / n, o = Math.sin(t * Math.PI) * (R() - .5) * 2 * amp; river.push([a[0] + dx * t - dz / l * o, a[1] + dz * t + dx / l * o]); } }; run(src, L, 6, 46); run(L, end, 4, 24); river.push(end);
  return { flip, coast, arms, river, lake, tarn, plain };
}
/** all geometry is worked out with the fjord in the west, then mirrored */
export function fields(seed: number, y: Lay) {
  const sea = (u: number, z: number) => { let d = u - y.coast(z); for (const a of y.arms) { const [e, t] = polyDist(u, z, a.p); d = Math.min(d, e - lerp(a.w, 7, t * t)); } return d + noise(u * .045, z * .045, seed + 3) * 4; };
  const riv = (u: number, z: number) => polyDist(u, z, y.river)[0] + noise(u * .07, z * .07, seed) * 1.6, pool = (q: { x: number; z: number; r: number }, u: number, z: number) => dist(u, z, q.x, q.z) - q.r + noise(u * .05, z * .05, seed + 2) * 8; return { sea, riv, pool };
}

export function generate(w: World, attempt = 0) {
  const seed = w.seed, ta = rng(seed ^ 0x7177)() * 6.283, co = Math.cos(ta), si = Math.sin(ta), y = w.lay!, F = fields(seed, y), R = rng((seed ^ 0x1f35) + attempt * 7919), H = new Float32Array(M * M), SEA = new Float32Array(M * M), RIV = new Float32Array(M * M), MT = new Float32Array(M * M), P = y.plain;
  // ---- 1. rock and water
  for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) {
    const x = gx(i), z = gx(j), u = x * y.flip, q = at(i, j), cd = SEA[q] = F.sea(u, z), rd = RIV[q] = F.riv(u, z), ld = F.pool(y.lake, u, z), td = F.pool(y.tarn, u, z), pd = dist(u, z, P.x, P.z) - P.r + noise(u * .024, z * .024, seed + 22) * 26;
    // the noise lattice is turned and bent, or ranges would line up with the edges of the map
    const wx = x + noise(x * .0113 + 3.1, z * .0113, seed + 31) * 34 + noise(x * .031, z * .031 + 7.7, seed + 32) * 9, wz = z + noise(x * .0113, z * .0113 + 9.4, seed + 33) * 34 + noise(x * .031 + 5.2, z * .031, seed + 34) * 9, X = wx * co - wz * si, Z = wx * si + wz * co, wild = noise(X * .011, Z * .011, seed + 21);
    // valleys stay open near water, but here and there the wall comes right down to it
    const keep = Math.min(smooth(5, 34 + 40 * clamp(.5 - wild), cd), smooth(7, 26 + 46 * clamp(.55 + wild), rd), smooth(5, 58, ld), smooth(4, 44, td), smooth(-6, 58, pd)), rim = Math.max(smooth(306, 384, Math.abs(z) + wild * 34), smooth(296, 384, u + wild * 34)), low = fbm(X * .0058, Z * .0058, seed + 11, 3) * 1.5;
    const m = MT[q] = clamp((low + .16 + smooth(-40, 330, u) * .34 + rim * .9) * 1.15) * keep, rg = 1 - Math.abs(noise(X * .0125, Z * .0125, seed + 40)), rg2 = 1 - Math.abs(noise(X * .031, Z * .031, seed + 41));
    let h = Math.max(1, 3.6 + fbm(X * .012, Z * .012, seed, 4) * 8.5 + fbm(X * .05, Z * .05, seed + 5, 2) * 1.2); h = lerp(h, 4.6 + fbm(x * .02, z * .02, seed + 3, 2) * 2.4, smooth(26, -10, pd)); h += Math.pow(m, 1.3) * (17 + 40 * rg * rg + 11 * rg2) + rim * keep * 14;
    h += Math.pow(Math.max(0, noise(X * .043, Z * .043, seed + 70) - .22), 2) * 26 * keep; // rocky knolls among the trees
    const cliff = smooth(-.12, .22, noise(X * .0085, Z * .0085, seed + 60)) * smooth(5, 11, h) * smooth(.04, .16, m); if (cliff > 0) { const st = 7.5 + 3.5 * noise(X * .004, Z * .004, seed + 61), b = (h + noise(X * .03, Z * .03, seed + 62) * 2.6) / st, f = b - Math.floor(b); h = lerp(h, (Math.floor(b) + smooth(.66, .98, f) + f * .16 - .08) * st, cliff * .92); }
    h = lerp(-2.6, h, smooth(-9, 13, ld)); h = lerp(-2.2, h, smooth(-7, 9, td)); const bw = 6 + 18 * clamp(.5 + wild); h = lerp(h, .9 + cd * .05, smooth(bw, 3, cd)); if (cd < 6) h = lerp(h, clamp(cd * .16 - .1, -9, 1), smooth(6, 0, cd)); if (cd > -30) h = Math.min(h, lerp(-1.1, h, smooth(3, 12.5, rd))); H[q] = h;
  }
  const hh = (x: number, z: number) => { const a = clamp((x + HALF) / C, 0, M - 1.001), b = clamp((z + HALF) / C, 0, M - 1.001), i = a | 0, j = b | 0, s = a - i, t = b - j, q = at(i, j); return (H[q] * (1 - s) + H[q + 1] * s) * (1 - t) + (H[q + M] * (1 - s) + H[q + M + 1] * s) * t; }, field = (A: Float32Array, x: number, z: number) => A[at(clamp(Math.round((x + HALF) / C), 0, M - 1), clamp(Math.round((z + HALF) / C), 0, M - 1))];
  const rough = (x: number, z: number, r: number) => { const c = hh(x, z); let m = 0; for (let i = 0; i < 8; i++) { const a = i * .785; m = Math.max(m, Math.abs(hh(x + Math.sin(a) * r, z + Math.cos(a) * r) - c)); } return m; };

  // ---- 2. landmarks: each looks for a place that suits it, away from the others
  const pois: Poi[] = w.pois = [], put = (id: string, name: string, x: number, z: number, flat: number, o: Partial<Poi> = {}) => { const p: Poi = { id, name, x, z, y: 0, rot: 0, flat, label: true, ...o }; pois.push(p); return p; };
  const seek = (ok: (x: number, z: number) => number, sep = 60, box = 318, tries = 900): Pt => { let b: Pt = [0, 0], bs = -1e9; for (let i = 0; i < tries; i++) { const x = (R() * 2 - 1) * box, z = (R() * 2 - 1) * box; let s = ok(x, z); if (s <= -1e8) continue; for (const p of pois) { const d = dist(p.x, p.z, x, z) - sep; if (d < 0) s += d * 1.6; } if (s > bs) { bs = s; b = [x, z]; } } return b; };
  const land = (x: number, z: number, r: number) => field(SEA, x, z) > r && field(RIV, x, z) > r && hh(x, z) > .7 && Math.abs(F.pool(y.lake, x * y.flip, z)) > r * .5 && F.pool(y.lake, x * y.flip, z) > r && F.pool(y.tarn, x * y.flip, z) > r;
  // the beach: gentle shore with room behind it
  const S = seek((x, z) => { const cd = field(SEA, x, z); if (cd < 9 || cd > 17 || field(RIV, x, z) < 34 || Math.abs(z) > 230) return -1e9; let t = 0; for (const r of [10, 20, 34]) t += rough(x, z, r); return -t * 1.6 - Math.abs(cd - 13); }, 0, 330, 2600), toSea = (x: number, z: number) => { let b = 0, bs = 1e9; for (let i = 0; i < 24; i++) { const a = i * .2618, d = field(SEA, x + Math.sin(a) * 14, z + Math.cos(a) * 14); if (d < bs) { bs = d; b = a; } } return b; };
  put('start', 'Landing beach', S[0], S[1], 9, { label: false }); w.start = { x: S[0], z: S[1] }; const sa = toSea(S[0], S[1]), side = sa + 1.35; put('rowboat', 'Rowing boat', S[0] + Math.sin(sa) * 6 + Math.sin(side) * 7, S[1] + Math.cos(sa) * 6 + Math.cos(side) * 7, 3, { model: 'rowboat', rot: sa + 1.2, boxes: [[.8, 1.9, 0, 0]], label: false });
  const fromS = (x: number, z: number, a: number, b: number) => { const d = dist(x, z, S[0], S[1]); return d < a ? (d - a) * .7 : d > b ? (b - d) * .4 : 0; }, shoreSite = (a: number, b: number, sep = 26) => seek((x, z) => { const cd = field(SEA, x, z); return cd < 9 || cd > 19 || field(RIV, x, z) < 20 ? -1e9 : -rough(x, z, 8) * 3 + fromS(x, z, a, b); }, sep, 330, 1600);
  { const [x, z] = shoreSite(55, 95); put('rorbu', 'Fisherman\u2019s rorbu', x, z, 9, { model: 'rorbu', rot: toSea(x, z), boxes: [[2.7, 2.1, 0, .2]] }); const [a, b] = shoreSite(70, 130, 24); put('hjell', 'Stockfish racks', a, b, 5, { model: 'hjell', rot: toSea(a, b) + .3, boxes: [[1.2, 2.8, 0, 0]], label: false }); }
  put('lavvu', '\u00c1ilu\u2019s camp', P.x * y.flip + (R() - .5) * 30, P.z + (R() - .5) * 30, 11, { model: 'lavvu', rot: R() * 6.28, boxes: [[1.7, 1.7, 0, 0]] });
  { const [x, z] = seek((x, z) => land(x, z, 24) && hh(x, z) < 15 ? -rough(x, z, 15) * 4 + fromS(x, z, 90, 190) : -1e9); const f = put('farm', 'Abandoned farm', x, z, 15, { model: 'farmhouse', rot: R() * 6.28, boxes: [[3.6, 2.4, 0, 0]] }), a = f.rot + 1.2; put('stabbur', 'Stabbur', x + Math.sin(a) * 19, z + Math.cos(a) * 19, 6, { model: 'stabbur', rot: f.rot - 1.1, boxes: [[1.8, 1.8, 0, 0]], label: false }); }
  { const [x, z] = seek((x, z) => land(x, z, 24) && hh(x, z) < 26 ? -rough(x, z, 14) * 3 + fromS(x, z, 210, 420) : -1e9, 95); put('church', 'Stave church', x, z, 14, { model: 'stavechurch', rot: R() * 6.28, boxes: [[4.4, 3.2, 0, 0]] }); }
  /** foot of a rock wall: level in front, steep behind; the front faces downhill */
  const wall = (a: number, b: number, sep: number, hi = 34): [number, number, number] => { let rot = 0; const p = seek((x, z) => { if (!land(x, z, 14) || hh(x, z) > hi) return -1e9; const c = hh(x, z); let up = 0, ua = 0; for (let i = 0; i < 12; i++) { const q = i * .5236, d = hh(x + Math.sin(q) * 9, z + Math.cos(q) * 9) - c; if (d > up) { up = d; ua = q; } } const f = Math.abs(hh(x - Math.sin(ua) * 9, z - Math.cos(ua) * 9) - c); return Math.min(up, 9) * 2 - f * 3 + fromS(x, z, a, b); }, sep), c = hh(...p); let up = -9; for (let i = 0; i < 24; i++) { const q = i * .2618, d = hh(p[0] + Math.sin(q) * 9, p[1] + Math.cos(q) * 9) - c; if (d > up) { up = d; rot = q + Math.PI; } } return [p[0], p[1], rot]; };
  { const [x, z, r] = wall(170, 420, 90); put('mine', 'Old mine', x, z, 11, { model: 'minegate', rot: r, boxes: [[4.4, 2.2, 0, -2.2], [.6, .8, 0, 1.6]] }); } { const [x, z, r] = wall(150, 420, 80, 24); put('den', 'Bear den', x, z, 8, { model: 'den', rot: r, boxes: [[2.6, 1.7, 0, -1]] }); }
  for (let i = 1; i <= 3; i++) { const [x, z, r] = wall(i === 1 ? 70 : 130, i === 1 ? 170 : 420, 70); put('cave' + i, 'Overhang', x, z, 6, { model: 'cave', rot: r, boxes: [[3.3, .8, 0, -2.5], [.75, 1.7, 2.75, -.4], [.75, 1.7, -2.75, -.4]], shelter: 2.6 }); }
  { const [x, z] = seek((x, z) => land(x, z, 20) && hh(x, z) > 9 ? -rough(x, z, 8) * 3 + fromS(x, z, 220, 460) + Math.min(10, hh(x, z) * .4) : -1e9, 80); put('spring', 'Hot spring', x, z, 8, { model: 'hotspring' }); }
  // summits: the best height in each quarter of the map
  [['varde1', 'South-west varde', -1, 1], ['varde2', 'South-east varde', 1, 1], ['varde3', 'North-west varde', -1, -1], ['varde4', 'North-east varde', 1, -1]].forEach(([id, name, a, b]) => { const [x, z] = seek((x, z) => x * +a < 24 || z * +b < 24 || !land(x, z, 12) || Math.abs(x) > 306 || Math.abs(z) > 306 ? -1e9 : Math.min(34, hh(x, z)) * 1.7 - rough(x, z, 6) * 1.5 + Math.min(0, dist(x, z, S[0], S[1]) - 110) * .3, 75, 306, 2200); put(id as string, name as string, x, z, 5, { clear: 7 }); });
  { const [x, z] = seek((x, z) => land(x, z, 22) ? -rough(x, z, 9) * 4 + fromS(x, z, 120, 330) : -1e9, 62); put('mound', 'Burial mounds', x, z, 8, { model: 'mound', rot: .6, boxes: [[3.4, 2.7, 0, 0]] }); const a = R() * 6.28; put('mound2', 'Burial mound', x + Math.sin(a) * 18, z + Math.cos(a) * 18, 6, { model: 'mound', rot: 1.9, boxes: [[3.4, 2.7, 0, 0]], label: false }); }
  { const [x, z] = seek((x, z) => land(x, z, 14) && hh(x, z) > 8 ? -rough(x, z, 5) * 3 + fromS(x, z, 170, 430) : -1e9, 55); put('petrified', 'Troll stone', x, z, 5, { model: 'trollstone', rot: 2.4, boxes: [[1.1, .9, 0, 0]] }); }
  { const [x, z] = seek((x, z) => land(x, z, 20) && hh(x, z) > 12 && hh(x, z) < 34 ? -rough(x, z, 9) * 3 + fromS(x, z, 140, 400) : -1e9, 70); put('seter', 'Mountain dairy', x, z, 9, { model: 'seter', rot: R() * 6.28, boxes: [[2.5, 1.9, 0, 0]] }); }
  { const [x, z] = seek((x, z) => land(x, z, 16) ? -rough(x, z, 9) * 4 + Math.min(12, hh(x, z)) * .5 + fromS(x, z, 160, 430) : -1e9, 65); put('circle', 'Stone ring', x, z, 9, { model: 'stonering' }); }
  { const [x, z] = shoreSite(120, 330, 60); put('light', 'Lighthouse', x, z, 6, { model: 'lighthouse', rot: toSea(x, z), boxes: [[1.5, 1.5, 0, 0]] }); }
  { let b: Pt = [S[0] + Math.sin(sa) * 80, S[1] + Math.cos(sa) * 80], bs = -1e9; for (let i = 0; i < 700; i++) { const x = (R() * 2 - 1) * 336, z = (R() * 2 - 1) * 300, cd = field(SEA, x, z); if (cd > -50 || cd < -84) continue; const s = -Math.abs(cd + 64) + fromS(x, z, 90, 220); if (s > bs) { bs = s; b = [x, z]; } } put('ship', 'DS Hav\u00f8rna', b[0], b[1], 0, { model: 'shipwreck', rot: R() * 6.28, boxes: [[2.7, 8.8, 0, 0]] }); }
  for (let i = 1; i <= 5; i++) { const [x, z] = seek((x, z) => land(x, z, 12) ? -rough(x, z, 4) * 3 + fromS(x, z, 80 + i * 20, 460) : -1e9, 72); put('rune' + i, 'Runestone', x, z, 4, { label: false }); }

  // ---- 3. level the sites
  for (const p of pois) { p.y = p.id === 'ship' ? 0 : Math.max(.9, hh(p.x, p.z)); if (!p.flat) continue; const r = p.flat * 2, i0 = Math.floor((p.x - r + HALF) / C), i1 = Math.ceil((p.x + r + HALF) / C), j0 = Math.floor((p.z - r + HALF) / C), j1 = Math.ceil((p.z + r + HALF) / C); for (let j = Math.max(0, j0); j <= Math.min(M - 1, j1); j++) for (let i = Math.max(0, i0); i <= Math.min(M - 1, i1); i++) { const d = dist(gx(i), gx(j), p.x, p.z), q = at(i, j); if (d < r && SEA[q] > -2) H[q] = lerp(p.y, H[q], smooth(p.flat * .85, r, d)); } }

  // ---- 4. trails: cheapest way from the beach to everything, then cut into the slope
  const T = 4, N = SIZE / T + 1, cost = new Float64Array(N * N).fill(1e9), from = new Int32Array(N * N).fill(-1), th = new Float32Array(N * N); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) th[j * N + i] = H[at(i * 2, j * 2)];
  const cell = (x: number, z: number) => clamp(Math.round((z + HALF) / T), 0, N - 1) * N + clamp(Math.round((x + HALF) / T), 0, N - 1), heap: [number, number][] = [], push = (c: number, k: number) => { let i = heap.push([c, k]) - 1; while (i) { const p = (i - 1) >> 1; if (heap[p][0] <= heap[i][0]) break; [heap[p], heap[i]] = [heap[i], heap[p]]; i = p; } }, pop = () => { const r = heap[0], l = heap.pop()!; if (heap.length) { heap[0] = l; let i = 0; for (;;) { let c = i * 2 + 1; if (c >= heap.length) break; if (c + 1 < heap.length && heap[c + 1][0] < heap[c][0]) c++; if (heap[i][0] <= heap[c][0]) break; [heap[c], heap[i]] = [heap[i], heap[c]]; i = c; } } return r; };
  const s0 = cell(S[0], S[1]); cost[s0] = 0; push(0, s0); while (heap.length) { const [c, k] = pop(); if (c > cost[k]) continue; const i = k % N, j = (k / N) | 0; for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) { if ((!a && !b) || i + a < 3 || j + b < 3 || i + a > N - 4 || j + b > N - 4) continue; const n = k + b * N + a, l = a && b ? 5.657 : 4, g = Math.abs(th[n] - th[k]) / l, wet = th[n] < .2 ? (field(SEA, (i + a) * T - HALF, (j + b) * T - HALF) < 2 ? 9 : 2.2) : 0, e = c + l * (1 + g * g * 26 + (g > .9 ? 12 : 0) + wet); if (e < cost[n]) { cost[n] = e; from[n] = k; push(e, n); } } }
  const tw = new Float32Array(M * M), ty = new Float32Array(M * M), major = new Set(['farm', 'church', 'mine', 'lavvu', 'seter', 'rorbu', 'light', 'varde1', 'varde2', 'varde3', 'varde4']); w.trails = []; let bridge: { x: number; z: number; a: number } | null = null;
  for (const p of pois) {
    if (p.id === 'start' || p.id === 'ship') continue; const big = major.has(p.id); let k = cell(p.x, p.z), pts: Pt[] = [[p.x, p.z]], guard = 0; while (k !== s0 && from[k] >= 0 && guard++ < 900) { k = from[k]; pts.push([(k % N) * T - HALF, ((k / N) | 0) * T - HALF]); } for (let q = 0; q < 2; q++) pts = pts.map((a, i) => !i || i === pts.length - 1 ? a : [(pts[i - 1][0] + a[0] * 2 + pts[i + 1][0]) / 4, (pts[i - 1][1] + a[1] * 2 + pts[i + 1][1]) / 4]);
    const line: [number, number, number][] = []; for (let i = 0; i + 1 < pts.length; i++) for (let t = 0; t < 3; t++) { const x = lerp(pts[i][0], pts[i + 1][0], t / 3), z = lerp(pts[i][1], pts[i + 1][1], t / 3); line.push([x, z, hh(x, z)]); } for (let q = 0; q < 70; q++) for (let i = 1; i + 1 < line.length; i++) if (line[i][2] > .35) line[i][2] = Math.max(.4, line[i][2] * .4 + (line[i - 1][2] + line[i + 1][2]) * .3); if (big) w.trails.push(pts);
    for (const [x, z, h] of line) { if (big && !bridge && Math.abs(polyDist(x * y.flip, z, y.river)[0]) < 1.4 && field(SEA, x, z) > 16 && F.pool(y.lake, x * y.flip, z) > 14) { const [, t] = polyDist(x * y.flip, z, y.river), n = y.river.length - 1, i = Math.min(n - 1, Math.floor(t * n)), a = y.river[i], b = y.river[i + 1]; bridge = { x, z, a: Math.atan2(-(b[1] - a[1]), (b[0] - a[0]) * y.flip) }; } if (h < .4 || hh(x, z) < .3) continue; const rr = big ? 6 : 5, i0 = Math.floor((x - rr + HALF) / C), j0 = Math.floor((z - rr + HALF) / C); for (let j = Math.max(0, j0); j <= Math.min(M - 1, j0 + rr + 1); j++) for (let i = Math.max(0, i0); i <= Math.min(M - 1, i0 + rr + 1); i++) { const d = dist(gx(i), gx(j), x, z), v = smooth(rr, 1.9, d), q = at(i, j); if (v > tw[q]) { tw[q] = v; ty[q] = h; } } }
  }
  for (let q = 0; q < H.length; q++) if (tw[q] > 0 && H[q] > .3) H[q] = lerp(H[q], ty[q], tw[q]);
  { const b = bridge || { x: y.river[3][0] * y.flip, z: y.river[3][1], a: 0 }, c = Math.cos(b.a), s = Math.sin(b.a); put('bridge', 'Bridge', b.x, b.z, 0, { model: 'footbridge', label: false, rot: b.a }); for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) { const dx = gx(i) - b.x, dz = gx(j) - b.z; if (Math.abs(dx) > 13 || Math.abs(dz) > 13) continue; const lx = dx * c - dz * s, lz = Math.abs(dx * s + dz * c), q = at(i, j); if (Math.abs(lx) < 4 && lz > 3.1 && lz < 12) H[q] = lerp(H[q], Math.max(H[q], .85), smooth(4, 2, Math.abs(lx))); } }
  // signposts where the trails leave the farm and the church road
  w.trails.slice(0, 2).forEach((t, i) => { const p = t[Math.floor(t.length * (i ? .5 : .6))] || S; put('sign' + (i + 1), 'Signpost', p[0] + 2.4, p[1] + 1.4, 2, { model: 'signpost', rot: R() * 6.28, label: false }); });

  // ---- 5. fine grid with small unevenness, off the trails
  const G = w.h = new Float32Array(GRID * GRID); for (let j = 0; j < GRID; j++) for (let i = 0; i < GRID; i++) { const x = i - HALF, z = j - HALF; let h = hh(x, z); if (h > 1.2) { const t = field(tw, x, z), m = field(MT, x, z); h += (noise(x * .19, z * .19, seed + 90) * .22 + noise(x * .47, z * .47, seed + 91) * .1 * (1 + m * 2.5)) * (1 - t) * smooth(1.2, 2.6, h); } G[j * GRID + i] = h; }
  for (const p of pois) if (p.id !== 'ship') p.y = p.id === 'bridge' ? .75 : w.height(p.x, p.z); w.poi('mound2').y = w.height(w.poi('mound2').x, w.poi('mound2').z);
  if (attempt < 8 && !sound(w)) return generate(w, attempt + 1);
  w.seaF = SEA; w.rivF = RIV; w.trailF = tw; w.rockF = MT; cover(w); scatter(w, R);
}
/** every landmark can be walked to from the beach, and no two stand in each other's yard; if not, other sites are drawn */
function sound(w: World) {
  const N = 384, seen = new Uint8Array(N * N), c = (x: number, z: number) => Math.floor((z + HALF) / 2) * N + Math.floor((x + HALF) / 2), q = [c(w.start.x, w.start.z)], S = new Float32Array(N * N); for (let k = 0; k < S.length; k++) S[k] = Math.max(0, w.height((k % N) * 2 - HALF + 1, ((k / N) | 0) * 2 - HALF + 1)); seen[q[0]] = 1;
  while (q.length) { const k = q.pop()!, i = k % N, j = (k / N) | 0; for (const n of [i < N - 7 ? k + 1 : -1, i > 6 ? k - 1 : -1, j < N - 7 ? k + N : -1, j > 6 ? k - N : -1]) if (n >= 0 && !seen[n] && S[n] - S[k] < 1.9) { seen[n] = 1; q.push(n); } }
  for (const p of w.pois) { let ok = false; for (let a = 0; a < 6.3 && !ok; a += .5) for (const r of [2, 5]) if (seen[c(clamp(p.x + Math.sin(a) * r, -380, 380), clamp(p.z + Math.cos(a) * r, -380, 380))]) { ok = true; break; } if (!ok && p.id !== 'ship') return false; if (p.flat > 4 && p.label) for (const o of w.pois) if (o !== p && o.flat > 4 && o.label && dist(o.x, o.z, p.x, p.z) < (o.flat + p.flat) * .85) return false; }
  return true;
}
/** what lies on the ground, for the renderer: forest floor, heath, scree, and trail (low half) or glacier (high half) */
function cover(w: World) {
  const N = 384, D = w.cover = new Uint8Array(N * N * 4), s = w.seed; for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
    const x = (i + .5) * 2 - HALF, z = (j + .5) * 2 - HALF, h = w.height(x, z), q = (j * N + i) * 4; if (h < -.3) continue; const f = w.forest(x, z), sl = w.slope(x, z), wind = noise(x * .035, z * .035, s + 120), t = w.field(w.trailF!, x, z);
    D[q] = clamp(f * 1.25 - .25) * 255; D[q + 1] = clamp(smooth(.05, .5, wind) * (1 - f) * smooth(30, 16, h) * smooth(1.2, 3, h)) * 255; D[q + 2] = clamp(smooth(.42, .8, sl) * .7 + smooth(.25, .6, noise(x * .05, z * .05, s + 121)) * smooth(12, 24, h) + smooth(9, 1, w.sea(x, z)) * smooth(-1, 2, w.sea(x, z)) * .8) * 255; const ice = smooth(38, 46, h) * smooth(-.1, .3, noise(x * .012, z * .012, s + 122)) * smooth(.75, .4, sl); D[q + 3] = ice > .25 ? 128 + ice * 127 : clamp(t) * 120;
  }
}
/** plants, stone and driftwood, by altitude, wetness and shelter */
function scatter(w: World, _R: Rng) {
  const seed = w.seed, R = rng(seed ^ 0x51ab), S = 3.3, n = Math.floor(SIZE / S), st = w.start, add = (k: string, x: number, z: number, s = 1) => w.plant(k, x, z, s, R), P = w.lay!.plain, F = w.lay!.flip;
  const inland = (() => { let b = 0, bs = -1; for (let i = 0; i < 16; i++) { const a = i * .3927, d = w.sea(st.x + Math.sin(a) * 18, st.z + Math.cos(a) * 18); if (d > bs) { bs = d; b = a; } } return b; })(), I = (f: number, u: number): Pt => [st.x + Math.sin(inland) * f + Math.cos(inland) * u, st.z + Math.cos(inland) * f - Math.sin(inland) * u];
  for (let i = 0; i < 6; i++) add('sticks', ...I(6 + Math.cos(i * 1.05) * 5, Math.sin(i * 1.05) * 7)); for (let i = 0; i < 4; i++) add('stones', ...I(8 + Math.cos(i * 1.4 + 1) * 6, Math.sin(i * 1.4 + 1) * 9)); for (let i = 0; i < 4; i++) add('reeds', ...I(1 + R() * 4, -12 - i * 2.2)); for (let i = 0; i < 3; i++) add('birch', ...I(16 + R() * 5, -8 + i * 7)); for (let i = 0; i < 2; i++) add('lingon', ...I(12 + i * 4, 11 + i));
  for (let i = 0, n = 0; i < 60 && n < 11; i++) { const [x, z] = I(21 + R() * 26, -20 + R() * 40); if (w.height(x, z) < 1 || w.slope(x, z) > 1 || w.sea(x, z) < 12 || w.pois.some(p => p.id !== 'start' && dist(x, z, p.x, p.z) < p.flat + 3)) continue; add(n % 4 === 3 ? 'pine' : n % 4 === 2 ? 'birch' : 'spruce', x, z, .8 + R() * .3); n++; }
  const mine = w.poi('mine'); for (let i = 0; i < 10; i++) { const a = mine.rot - 1.3 + i * .29; add(i % 2 ? 'iron' : 'coal', mine.x + Math.sin(a) * (14 + R() * 8), mine.z + Math.cos(a) * (14 + R() * 8)); }
  for (let cz = 0; cz < n; cz++) for (let cx = 0; cx < n; cx++) {
    const x = -HALF + (cx + .12 + R() * .76) * S, z = -HALF + (cz + .12 + R() * .76) * S, r1 = R(), r2 = R(), r3 = R(), h = w.height(x, z); if (Math.abs(x) > HALF - 8 || Math.abs(z) > HALF - 8) continue; const cd = w.sea(x, z); if (h < .12) { if (h > -.25 && r1 < .3 && cd > 6) add('reeds', x, z); continue; }
    const sl = w.slope(x, z), t = w.field(w.trailF!, x, z); if (sl > 1.35 || t > .42) continue; let skip = dist(x, z, st.x, st.z) < 12; for (const p of w.pois) if (dist(x, z, p.x, p.z) < (p.clear ?? p.flat * .95)) skip = true; if (skip) continue;
    const f = w.forest(x, z), rd = w.riverDist(x, z), wet = smooth(24, 8, Math.min(rd, w.pool(x, z))), b = noise(x * .013, z * .013, seed + 90), old = noise(x * .02, z * .02, seed + 95) > .3, belt = smooth(13, 20, h), pd = dist(x * F, z, P.x, P.z) - P.r;
    if (r1 < f * .74) {
      const k = r2 < .03 ? 'dead' : r2 < .05 ? 'windfall' : belt > .5 ? (r2 < .74 ? 'birch' : 'spruce') : wet > .45 ? (r2 < .8 ? 'birch' : 'spruce') : b > .12 ? (r2 < .9 ? 'spruce' : 'birch') : b < -.14 ? (r2 < .84 ? 'pine' : r2 < .93 ? 'birch' : 'spruce') : r2 < .5 ? 'spruce' : r2 < .8 ? 'pine' : 'birch';
      add(k, x, z, (belt > .5 ? .55 : old ? 1.02 : .8) + r3 * (belt > .5 ? .25 : .42)); continue;
    }
    const q = r2, high = h > 17; if (high || sl > .55) { if (q < .055) add('rock', x, z, .8 + r3 * .7); else if (q < .073) add('boulder', x, z, .8 + r3 * .6); else if (q < .082 && sl < .9) add('crag', x, z, .8 + r3 * .7); else if (q < .094) add('stones', x, z); else if (h > 13 && q < .107) add(r3 < .55 ? 'iron' : 'coal', x, z); else if (h > 24 && q < .118) add('iceblock', x, z, .7 + r3 * .8); else if (h < 30 && q < .17) add('scrub', x, z, .8 + r3 * .5); else if (q < .18) add('moss', x, z); else if (q < .186) add('bones', x, z); continue; }
    if (cd < 9) { if (q < .11) add('driftwood', x, z); else if (q < .135) add('amber', x, z); else if (q < .2) add('stones', x, z); else if (q < .24) add('rock', x, z, .6 + r3 * .4); continue; }
    if (q < .016) add('sticks', x, z); else if (q < .027) add('stones', x, z); else if (q < .037) add('rock', x, z, .7 + r3 * .4); else if (q < .042) add('boulder', x, z, .7 + r3 * .5); else if (q < .06 && f > .1) add('sapling', x, z, .7 + r3 * .5); else if (q < .074) add('juniper', x, z, .8 + r3 * .5); else if (q < .09 && f > .15) add('lingon', x, z, .9 + r3 * .3); else if (q < .108 && (wet > .2 || pd < 10)) add('cloud', x, z, .9 + r3 * .3); else if (q < .116 && f > .25) add('chaga', x, z); else if (pd < 0 && q < .16) add(r3 < .5 ? 'scrub' : 'reeds', x, z, .8); else if (wet > .5 && q < .17) add('reeds', x, z); else if (f > .4 && q < .135) add('moss', x, z); else if (f < .3 && q < .14) add(r3 < .5 ? 'rosehip' : 'scrub', x, z); else if (q > .994) add('windfall', x, z);
  }
  void NODES;
}
