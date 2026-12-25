/** What an item is worth once its improvements are counted. */
import { ITEMS, MODS, type ItemDef } from './data.ts';
import type { Slotted } from './state.ts';
export interface Gear { def: ItemDef; dmg: number; power: number; dur: number; reach: number; stam: number; spd: number; bleed: number; troll: number; draw: number; guard: number; warm: number; dry: number; carry: number; armor: number; sneak: number; knock: number }
export function gear(s: Slotted): Gear | null {
  if (!s || !ITEMS[s.i]) return null; const d = ITEMS[s.i], g: Gear = { def: d, dmg: d.dmg || 0, power: d.power || 0, dur: d.dur || 0, reach: d.reach || 0, stam: 1, spd: d.spd || (d.tool === 'pick' ? .6 : .48), bleed: 0, troll: d.troll || 1, draw: d.draw || .8, guard: d.guard || 0, warm: d.warm || 0, dry: d.dry || 0, carry: 0, armor: d.armor || 0, sneak: d.sneak || 0, knock: d.knock || 0 };
  for (const u of s.u || []) { const m = MODS[u]; if (!m) continue; for (const k of ['dmg', 'power', 'dur', 'stam', 'spd', 'troll', 'draw'] as const) if (m[k]) g[k] *= m[k]!; for (const k of ['reach', 'bleed', 'guard', 'warm', 'dry', 'carry', 'armor', 'sneak', 'knock'] as const) if (m[k]) g[k] += m[k]!; }
  if (g.dur) g.dur = Math.round(g.dur); return g;
}
/** what kind of thing an improvement sees: the tool class, or the place a garment is worn */
export const classOf = (i: string) => ITEMS[i]?.tool || ITEMS[i]?.wear || '';
export const modsFor = (s: Slotted) => s ? Object.entries(MODS).filter(([, m]) => m.on.includes(classOf(s.i)) && ITEMS[s.i].stack === 1 && s.i !== 'heartlamp') : [];
