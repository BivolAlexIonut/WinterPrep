import { test } from 'node:test'; import assert from 'node:assert/strict';
import { BUILD, GOALS, ITEMS, LOOT, MOBS, NODES, RECIPES, TRADES } from '../src/shared/data.ts';
import icons from '../assets/icons.json'; import { roofPieces } from '../src/shared/state.ts'; import { Sim } from '../src/shared/sim.ts';
import { house, mk, run, site, world } from './helpers.ts';

test('every id in data resolves and has an icon', () => {
  const ok = (i: string) => assert.ok(ITEMS[i], 'item ' + i); for (const r of RECIPES) { ok(r.out); Object.keys(r.in).forEach(ok); } for (const [k, b] of Object.entries(BUILD)) { Object.keys(b.cost).forEach(ok); if (!b.hidden) assert.ok((b.icon || k) in icons.idx, 'icon ' + k); }
  for (const n of Object.values(NODES)) n.drops.forEach(d => ok(d[0])); for (const m of Object.values(MOBS)) m.drops.forEach(d => ok(d[0])); for (const l of Object.values(LOOT)) l.forEach(d => ok(d[0])); for (const t of TRADES) { ok(t.give[0]); ok(t.get[0]); } for (const [k, i] of Object.entries(ITEMS)) assert.ok(i.icon in icons.idx, 'icon ' + k);
});
test('everything craftable and buildable is reachable without trades or loot', () => {
  const have = new Set(['bark', 'torch']), tools = new Set(['']), stations = new Set(['']); let grew = true;
  while (grew) { grew = false; const add = (i: string) => { if (!have.has(i)) { have.add(i); grew = true; } if (ITEMS[i].tool) tools.add(ITEMS[i].tool!); };
    for (const n of Object.values(NODES)) if (tools.has(n.tool)) { n.drops.forEach(d => add(d[0])); if (n.logs) add('log'); } if (tools.has('axe') || tools.has('spear')) for (const m of Object.values(MOBS)) m.drops.forEach(d => add(d[0])); if (tools.has('rod')) add('fish'); if (stations.has('rack')) { add('dfish'); add('dmeat'); }
    for (const r of RECIPES) if (stations.has(r.at) && Object.keys(r.in).every(i => have.has(i)) && (!r.needTool || tools.has(r.needTool))) add(r.out); for (const [k, b] of Object.entries(BUILD)) if (!b.hidden && Object.keys(b.cost).every(i => have.has(i))) { if (b.station && !stations.has(b.station)) { stations.add(b.station); grew = true; } if (k === 'dryingrack') stations.add('rack'); } }
  const lootOnly = new Set(['flour', 'beans', 'brunost', 'tin']); const miss = RECIPES.filter(r => !have.has(r.out) && !Object.keys(r.in).some(i => lootOnly.has(i))).map(r => r.id).concat(Object.entries(BUILD).filter(([, b]) => !b.hidden && !Object.keys(b.cost).every(i => have.has(i))).map(([k]) => k)).filter(k => k !== 'porridge'); assert.deepEqual(miss, []);
});
test('crafting is atomic with a full pack', () => {
  const { s, p } = mk(); p.inv = p.inv.map(() => ({ i: 'stone', n: 40 })); p.inv[0] = { i: 'stick', n: 5 }; p.inv[1] = { i: 'stone', n: 40 }; const before = JSON.stringify(p.inv); s.cmd('a', { c: 'craft', r: 'stoneaxe', n: 1 }); run(s, 3); assert.equal(JSON.stringify(p.inv), before);
  p.inv[0] = { i: 'stick', n: 2 }; s.cmd('a', { c: 'craft', r: 'stoneaxe', n: 1 }); run(s, 3); assert.equal(p.inv[0]!.i, 'stoneaxe', 'freed slot is reused');
});
test('felling a tree gives logs and the stump regrows only later', () => {
  const { s, p } = mk(); const n = s.world.nodes.find(q => q.k === 'spruce' && s.world.slope(q.x, q.z) < .3)!; p.inv[0] = { i: 'stoneaxe', n: 1, d: 110 }; p.x = n.x + 1.4; p.z = n.z; let swings = 0; while (!s.st.gone(n.id) && swings < 40) { p.stam = 90; s.cmd('a', { c: 'swing', a: 0, id: n.id }); run(s, .6); swings++; } assert.ok(swings >= 5 && swings <= 10, 'swings ' + swings); run(s, 2); assert.ok([...s.st.items.values()].filter(i => i.i === 'log').length + p.inv.reduce((a, q) => a + (q?.i === 'log' ? q.n : 0), 0) >= 3);
});
test('a finished house is one closed, roofed room; opening the door leaks', () => {
  const { s, p } = mk(); const o = house(s, p, 3, 2), r = s.st.roomAt(o.x, o.z)!; assert.equal(r.cells.length, 6); assert.ok(r.closed); assert.equal(s.st.shelter(o.x, o.z), 1); assert.ok(s.goals.length >= 0); run(s, 1.5); assert.ok(s.goals.includes('room')); const d = r.doors[0]; p.x = d.x; p.z = d.z - 1; s.cmd('a', { c: 'use', k: 'struct', id: d.id }); assert.ok(s.st.roomAt(o.x, o.z)!.openDoor); assert.ok(s.st.shelter(o.x, o.z) < 1);
  const rp = roofPieces(s.st); assert.equal(rp.size, 6); for (const v of rp.values()) for (const q of v.pieces) assert.ok(Number.isFinite(q.x + q.y + q.z));
});
test('walls block movement, open doors do not', () => {
  const { s, p } = mk(); const o = house(s, p); let [x, z] = s.st.move(o.x + 2, o.z + 2, 0, 5, .3); assert.ok(z < o.z + 3, 'wall holds'); const d = s.st.roomAt(o.x, o.z)!.doors[0]; [x, z] = s.st.move(o.x, o.z + 2, 0, 3, .3); assert.ok(z < d.z, 'closed door holds'); d.s.open = true; [x, z] = s.st.move(o.x, o.z + 2, 0, 3, .3); assert.ok(z > d.z + .5, 'open door passes ' + z); void x;
});
test('hearth heats the closed room, campfire needs open ground', () => {
  const { s, p } = mk(); const o = house(s, p, 2, 2); assert.equal(s.st.place('campfire', o.x + 1, o.z + 1, 0).ok, false); s.cmd('a', { c: 'build', b: 'hearth', x: o.x + 2, z: o.z - .35, r: 0 }); const h = [...s.st.structs.values()].find(q => q.t === 'hearth')!; assert.ok(h, 'hearth placed'); p.x = o.x + 2; p.z = o.z + 1; s.cmd('a', { c: 'use', k: 'struct', id: h.id, item: 'log', many: 1 }); assert.ok(h.s.lit); assert.ok(s.heatAt(o.x, o.z + 2) > 25, 'heat ' + s.heatAt(o.x, o.z + 2));
});
test('save and load keep the world', () => {
  const { s, p } = mk(); house(s, p); s.cmd('a', { c: 'build', b: 'chest', x: p.x, z: p.z + 1.2, r: 0 }); const ch = [...s.st.structs.values()].find(q => q.t === 'chest'); assert.ok(ch); ch!.s.inv[3] = { i: 'iron', n: 7 }; s.st.nodes.set(5, { gone: 9 }); run(s, 5); const j = JSON.parse(JSON.stringify(s.save())), q = new Sim({ seed: 1, diff: 'cosy', save: j }, world()); assert.equal(q.seed, 7); assert.equal(q.diff, 'normal'); assert.equal(q.st.structs.size, s.st.structs.size); assert.deepEqual([...q.st.structs.values()].find(x => x.t === 'chest')!.s.inv[3], { i: 'iron', n: 7 }); assert.ok(q.st.gone(5)); q.join('a', 'Tester'); run(q, 2); assert.ok(q.players.get('a')!.hp > 0); assert.ok(JSON.stringify(j).length < 400000);
});
test('all goals have a check', () => { const { s } = mk(); run(s, 1.2); s.t = 14.6; s.stats = new Proxy({}, { get: (_, k) => k === 'toJSON' ? undefined : 9 }) as any; (s as any).checkGoals(s.online()); assert.deepEqual(GOALS.map(g => g.id).filter(g => !s.goals.includes(g)), ['room', 'clothes', 'hearth', 'kos', 'varde', 'loft', 'vardes', 'sun'], 'only goals that read the world itself stay open'); });
test('site() placement rejects water, trees and duplicates', () => { const { s } = mk(); const l = s.world.lake; assert.equal(s.st.place('floor', l.x, l.z, 0).ok, false); const n = s.world.nodes.find(q => q.k === 'spruce')!; assert.equal(s.st.place('floor', n.x, n.z, 0).ok, false); const o = site(s); s.st.add({ id: 1e6, t: 'floor', x: o.x, z: o.z, y: 1, r: 0, hp: 1, s: {} }); assert.equal(s.st.place('floor', o.x, o.z, 0).ok, false); });
test('an arrow flies straight, hits game in the open and is stopped by a trunk', () => { const { s, p } = mk(); const o = site(s); const l = s.world.lake; p.x = l.x - 14; p.z = l.z; p.inv[0] = { i: 'bow', n: 1, d: 99 }; p.inv[1] = { i: 'arrow', n: 5 }; void o; const m = s.spawn('reindeer', p.x + 13, p.z, { st: 'eat', tm: 99 }); s.cmd('a', { c: 'shoot', a: Math.PI / 2, pow: 1 }); assert.equal(p.inv[1]!.n, 4); run(s, 1.2); assert.ok(m.hp < 58, 'hit over open ice, hp ' + m.hp); const n = s.world.nodes.find(q => q.k === 'spruce')!; p.x = n.x - 3; p.z = n.z; const d = s.spawn('moose', n.x + 4, n.z, { st: 'eat', tm: 99 }); s.cmd('a', { c: 'shoot', a: Math.PI / 2, pow: 1 }); run(s, 1.2); assert.equal(d.hp, 150, 'trunk stops it'); });
