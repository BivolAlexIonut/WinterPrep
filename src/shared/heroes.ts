/** Who you are and what you have learned: ten survivors, the skill trees, and the dyes for clothes.
 *  Survivors and skills speak the same language, a handful of numbers that the rules read through
 *  `fxOf`. Percentages are fractions (.12 is 12% more), the rest are plain amounts. */
export type Fx = 'hp' | 'stam' | 'speed' | 'carry' | 'chop' | 'mine' | 'melee' | 'bow' | 'log' | 'ore' | 'wear' | 'fuel' | 'hunger' | 'tired' | 'cold' | 'chill' | 'food' | 'extra' | 'portion' | 'fish' | 'craft' | 'bhp' | 'cost' | 'upg' | 'refund' | 'room' | 'scent' | 'sneak' | 'loot' | 'keep' | 'trap' | 'guard' | 'heal' | 'trade' | 'kos' | 'heavy' | 'learn';
export type Flag = 'notinder' | 'fell' | 'alpha' | 'stomach' | 'feast' | 'mend' | 'wind' | 'kin' | 'sight';
export type Fxs = Partial<Record<Fx, number>>;
export interface Hero {
  name: string; title: string; story: string; good: string[]; bad: string[]; fx: Fxs; flags?: Flag[]; kit: [string, number][];
  /** build: width and height against an average adult, and the size of the head */
  w: number; h: number; head: number;
  /** body parts drawn: face, hair (hidden under hats), always-on hair, own hat, own coat */
  look: { face: string; hair: string; tail?: string; hat?: string; coat: string; beard?: string; mitt?: string; boot?: string; scarf?: boolean };
  /** natural hair colour, and the coat's own dyes */
  hc: string; col: number;
}
const H = (name: string, title: string, story: string, good: string[], bad: string[], fx: Fxs, flags: Flag[], kit: [string, number][], w: number, h: number, head: number, look: Hero['look'], hc: string, col: number): Hero => ({ name, title, story, good, bad, fx, flags, kit, w, h, head, look, hc, col });
export const HEROES: Record<string, Hero> = {
  astrid: H('Astrid', 'The Woodcutter', 'Has felled more spruce than the wind. Talks to the trees first.', ['Chops 50% harder', '35% chance of an extra log', 'Axes last longer'], ['Gets hungry 10% faster'], { chop: .5, log: .35, wear: .25, hunger: .1 }, [], [['stoneaxe', 1], ['stick', 4]], 1.04, 1.06, .97, { face: 'face_astrid', hair: 'hair_astrid', tail: 'tail_astrid', coat: 'coat_astrid', scarf: false }, 'd9b26a', 1),
  bjorn: H('Bj\u00f8rn', 'The Giant', 'A smith from the inner valleys. Doorways are a matter of opinion.', ['150 health', 'Carries 30 kg more', 'Hits 25% harder up close'], ['Eats 40% more', 'Walks 7% slower'], { hp: 50, carry: 30, melee: .25, hunger: .4, speed: -.07, heavy: .2 }, [], [['hammer', 1], ['iron', 1]], 1.22, 1.17, .92, { face: 'face_bjorn', hair: 'hair_bjorn', tail: 'tail_bjorn', coat: 'coat_bjorn', scarf: false }, 'b0532a', 2),
  tuva: H('Tuva', 'The Messenger', 'Small, quick, and never late with the post. Not once.', ['Moves 12% faster', '30 more stamina', 'Light on thin ice'], ['75 health', 'Carries 15 kg less'], { speed: .12, stam: 30, hp: -25, carry: -15, heavy: -.3 }, [], [['stick', 4], ['brunost', 2]], .88, .85, 1.12, { face: 'face_tuva', hair: 'hair_tuva', tail: 'tail_tuva', hat: 'hat_tuva', coat: 'coat_tuva' }, '7a4a2c', 3),
  halvard: H('Old Halvard', 'The Lighthouse Keeper', 'Forty winters alone with a flame. It never went out.', ['Fuel he feeds burns 40% longer', 'Lights fires without tinder', 'Begins with a lantern'], ['25 less stamina', 'Tires 10% faster'], { fuel: .4, stam: -25, tired: .1 }, ['notinder'], [['lantern', 1], ['tallow', 3]], .96, .97, 1, { face: 'face_halvard', hair: 'hair_halvard', beard: 'beard_halvard', hat: 'hat_halvard', coat: 'coat_halvard', scarf: false }, 'e6e3dc', 4),
  sigrid: H('Sigrid', 'The Cook', 'Can make a feast of a boot, and once did.', ['Food fills 35% more', '30% chance of an extra portion', 'Hot meals also warm friends'], ['Hits 15% softer'], { food: .35, portion: .3, melee: -.15, bow: -.15, kos: .2 }, ['feast'], [['flour', 2], ['tin', 2], ['tallow', 1]], 1.17, .93, 1.05, { face: 'face_sigrid', hair: 'hair_sigrid', tail: 'tail_sigrid', hat: 'hat_sigrid', coat: 'coat_sigrid', scarf: false }, '8a5a34', 5),
  runa: H('Runa', 'The Seer', 'She knew you would pick her.', ['Learns skills 25% faster', 'Sees tomorrow\u2019s weather', 'Runestones show on her map'], ['Feels the cold more (\u22123\u00b0)', '85 health'], { learn: .25, cold: -3, hp: -15 }, ['sight'], [['amber', 2], ['bark', 4]], .93, 1.0, 1, { face: 'face_runa', hair: 'hair_runa', tail: 'tail_runa', hat: 'hat_runa', coat: 'coat_runa', scarf: false }, 'cfd3da', 6),
  eirik: H('Eirik', 'The Hunter', 'You will not hear him. Neither did the moose.', ['Arrows hit 35% harder', 'Leaves 40% less scent, moves quietly', '30% more meat and hide'], ['Chops and mines 20% weaker'], { bow: .35, scent: -.4, sneak: .2, loot: .3, chop: -.2, mine: -.2 }, [], [['bow', 1], ['arrow', 10]], .95, 1.03, .98, { face: 'face_eirik', hair: 'hair_eirik', beard: 'beard_eirik', hat: 'hat_eirik', coat: 'coat_eirik', scarf: false }, '4a3527', 7),
  magnus: H('Magnus', 'The Shipwright', 'Built eleven boats. Nine of them float.', ['Building costs 25% less', 'What he builds is 30% sturdier', 'Mending is free'], ['His pipe carries: 30% more scent'], { cost: .25, bhp: .3, craft: .2, scent: .3 }, ['mend'], [['hammer', 1], ['plank', 4]], 1.1, 1.0, 1, { face: 'face_magnus', hair: 'hair_magnus', beard: 'beard_magnus', hat: 'hat_magnus', coat: 'coat_magnus', scarf: false }, '9a948a', 8),
  ylva: H('Ylva', 'The Wolf Child', 'The pack raised her. The parish tried, later.', ['Wolves leave her be until she strikes first', 'Can eat raw meat', 'Runs 5% faster, sneaks well'], ['Traders ask half as much again', 'Little patience: crafts 15% slower'], { speed: .05, sneak: .15, trade: .5, craft: -.15 }, ['kin', 'stomach'], [['spear', 1], ['meat', 2]], .92, .9, 1.06, { face: 'face_ylva', hair: 'hair_ylva', tail: 'tail_ylva', hat: 'hat_ylva', coat: 'coat_ylva', scarf: false }, '3b3230', 9),
  roald: H('Roald', 'The Polar Explorer', 'Turned back ninety miles from the pole. Still annoyed.', ['Feels the cold less (+6\u00b0)', 'Begins with skis', 'Ice holds him better'], ['Needs 20% more food and water', 'Hits 10% softer'], { cold: 6, hunger: .2, melee: -.1, heavy: -.25 }, [], [['skis', 1], ['dfish', 2]], 1.02, 1.02, 1, { face: 'face_roald', hair: 'hair_roald', beard: 'beard_roald', hat: 'hat_roald', coat: 'coat_roald', scarf: false }, 'b98a52', 10),
};
export const HERO_IDS = Object.keys(HEROES);
/** saves from before there were survivors to choose from */
export const PLAIN: Hero = H('Survivor', '', '', [], [], {}, [], [], 1, 1, 1, { face: 'base', hair: 'hair', coat: 'coat_anorak' }, '6b4630', 0);
export const heroOf = (id?: string) => HEROES[id || ''] || PLAIN;

export type Branch = 'wood' | 'hunt' | 'food' | 'build' | 'endure';
export const BRANCHES: Record<Branch, { name: string; about: string }> = {
  wood: { name: 'Woodcraft', about: 'Axe, pick and flame' }, hunt: { name: 'Hunting', about: 'Tooth, nose and arrow' }, food: { name: 'Hearth', about: 'Pot, line and berry' }, build: { name: 'Building', about: 'Hammer and home' }, endure: { name: 'Endurance', about: 'Body against winter' },
};
export interface Perk { b: Branch; name: string; text: string; max: number; /** points already spent in the branch */ need: number; fx?: Fxs; flag?: Flag; i: string }
const K = (b: Branch, name: string, text: string, max: number, need: number, i: string, fx?: Fxs, flag?: Flag): Perk => ({ b, name, text, max, need, i, fx, flag });
export const PERKS: Record<string, Perk> = {
  swing: K('wood', 'Strong swing', '+12% chopping and mining power', 5, 0, 'ironaxe', { chop: .12, mine: .12 }),
  timber: K('wood', 'Clean timber', '+20% chance of an extra log from a tree', 3, 2, 'log', { log: .2 }),
  edge: K('wood', 'Keen edge', 'Tools and weapons wear 15% slower', 3, 2, 'stone', { wear: .15 }),
  tinder: K('wood', 'Fire striker', 'Light fires without any tinder', 1, 4, 'torch', undefined, 'notinder'),
  ember: K('wood', 'Slow embers', 'Fuel you add burns 12% longer', 3, 4, 'coal', { fuel: .12 }),
  vein: K('wood', 'Follow the vein', '+25% chance of extra stone, ore and coal', 3, 6, 'ore', { ore: .25 }),
  blow: K('wood', 'One clean blow', 'One swing in eight fells a tree outright', 1, 10, 'steelaxe', undefined, 'fell'),
  eye: K('hunt', 'Steady eye', '+8% damage with every weapon', 5, 0, 'spear', { melee: .08, bow: .08 }),
  soft: K('hunt', 'Soft steps', 'Quieter by 12%, and 12% less scent', 3, 2, 'leather', { sneak: .12, scent: -.12 }),
  dress: K('hunt', 'Nothing wasted', '+20% meat and hide', 3, 2, 'hide', { loot: .2 }),
  fletch: K('hunt', 'Fletcher', '+15% chance to get an arrow back whole', 2, 4, 'arrow', { keep: .15 }),
  snare: K('hunt', 'Trapper', '+40% chance of a second catch in traps', 2, 4, 'rope', { trap: .4 }),
  brave: K('hunt', 'Stand your ground', 'Animals and trolls hurt you 8% less', 3, 6, 'woodshield', { guard: .08 }),
  alpha: K('hunt', 'Alpha', 'Your blows break a wolf pack\u2019s courage twice as fast', 1, 10, 'pelt', undefined, 'alpha'),
  forage: K('food', 'Forager', '+10% chance of extra when picking, drying and fishing', 5, 0, 'lingon', { extra: .1 }),
  cook: K('food', 'Good cook', 'Food you eat fills 10% more', 3, 2, 'stew', { food: .1 }),
  portion: K('food', 'One more bowl', '+12% chance of an extra portion when cooking', 3, 2, 'fishsoup', { portion: .12 }),
  angler: K('food', 'Angler', 'Fish bite 14% sooner and run bigger', 3, 4, 'fish', { fish: .14 }),
  small: K('food', 'Winter stomach', 'Hunger and thirst come 7% slower', 3, 4, 'water', { hunger: -.07 }),
  gut: K('food', 'Iron gut', 'Raw food never makes you ill', 1, 6, 'meat', undefined, 'stomach'),
  feast: K('food', 'Feast', 'Hot meals heal 8 and warm everyone near you', 1, 10, 'coffee', undefined, 'feast'),
  hammer: K('build', 'Steady hammer', 'Craft 7% faster, build 6% sturdier', 5, 0, 'hammer', { craft: .07, bhp: .06 }),
  thrift: K('build', 'Thrift', 'Building costs 8% less', 3, 2, 'plank', { cost: .08 }),
  recover: K('build', 'Pull the nails', 'Get 15% more back when taking things down', 2, 2, 'nails', { refund: .15 }),
  snug: K('build', 'Snug rooms', '+1.5\u00b0 inside any closed room', 3, 4, 'moss', { room: 1.5 }),
  tinker: K('build', 'Tinkerer', 'Improvements cost 12% less', 3, 4, 'steel', { upg: .12 }),
  hygge: K('build', 'A lived-in house', 'Kos rises 25% faster', 2, 6, 'cloth', { kos: .25 }),
  mend: K('build', 'Master builder', 'Mending costs nothing', 1, 10, 'iron', undefined, 'mend'),
  lungs: K('endure', 'Deep lungs', '+6 stamina', 5, 0, 'skis', { stam: 6 }),
  blood: K('endure', 'Northern blood', 'Feel 1\u00b0 warmer, always', 5, 0, 'mittens', { cold: 1 }),
  back: K('endure', 'Broad back', 'Carry 7 kg more', 3, 2, 'rope', { carry: 7 }),
  legs: K('endure', 'Long stride', 'Move 3% faster', 3, 4, 'hideboots', { speed: .03 }),
  tough: K('endure', 'Tough', '+10 health', 3, 4, 'bearcloak', { hp: 10 }),
  heal: K('endure', 'Quick to heal', 'Wounds close 25% faster', 2, 6, 'bandage', { heal: .25 }),
  wind: K('endure', 'Second wind', 'Once a day, a killing blow leaves you standing', 1, 10, 'coffee', undefined, 'wind'),
};
export type Perks = Record<string, number>;
/** total points earned at this much experience; each one costs a little more than the last */
export const pointsAt = (xp: number) => Math.floor((-22 + Math.sqrt(484 + 16 * Math.max(0, xp))) / 8 + 1e-9);
export const xpFor = (n: number) => 22 * n + 4 * n * n;
export const spent = (k: Perks, b?: Branch) => Object.entries(k).reduce((a, [i, n]) => a + (PERKS[i] && (!b || PERKS[i].b === b) ? n : 0), 0);
export const canLearn = (k: Perks, xp: number, id: string): string => { const p = PERKS[id]; if (!p) return 'Unknown'; if ((k[id] || 0) >= p.max) return 'Mastered'; if (spent(k, p.b) < p.need) return `Spend ${p.need} points in ${BRANCHES[p.b].name} first`; return pointsAt(xp) > spent(k) ? '' : 'No points to spend'; };
export interface Powers { fx: Fxs; flags: Set<Flag> }
export function powers(ch: string | undefined, k: Perks): Powers { const h = heroOf(ch), fx: Fxs = { ...h.fx }, flags = new Set<Flag>(h.flags || []); for (const [i, n] of Object.entries(k)) { const p = PERKS[i]; if (!p || !n) continue; for (const [f, v] of Object.entries(p.fx || {})) fx[f as Fx] = (fx[f as Fx] || 0) + v * n; if (p.flag) flags.add(p.flag); } return { fx, flags }; }

// ---------------------------------------------------------------- clothes
/** textile dyes; 0 leaves the garment as it was made */
export const DYES: [string, string][] = [['As made', ''], ['Madder red', '9c2f2a'], ['Lingon', 'c2413f'], ['Rust', 'a9562c'], ['Ochre', 'cf9438'], ['Birch leaf', 'c9b458'], ['Moss', '5f6d38'], ['Spruce', '2f5140'], ['Lichen', '8fa287'], ['Fjord', '2c6470'], ['Woad blue', '34608f'], ['Midnight', '232f4d'], ['Heather', '7a5480'], ['Cloudberry', 'e0813a'], ['Rose', 'cb8088'], ['Bark', '5a4030'], ['Oatmeal', 'c9b48f'], ['Snow', 'ece8de'], ['Granite', '7a8088'], ['Coal', '2a2a2e']];
export const PATTERNS = ['Plain', 'Stripes', 'Tartan', 'Zigzag', 'Diamonds', 'Lice knit', 'Selbu star', 'Nordic bands'];
/** main colour, trim colour, pattern (drawn in the trim colour) */
export type Dye = [number, number, number];
export const WARDROBE = ['head', 'body', 'hands', 'feet', 'scarf', 'pack'] as const; export type Worn = typeof WARDROBE[number];
export const HAIRS: [string, string][] = [['Natural', ''], ['Raven', '2b2320'], ['Chestnut', '6b4630'], ['Copper', 'a34a2a'], ['Wheat', 'c99a55'], ['Flaxen', 'e6d2a2'], ['Ash', 'b9b4ab'], ['Snow', 'f0eee8']];
export const cleanDye = (v: any): Dye | null => { if (!Array.isArray(v)) return null; const n = (a: any, m: number) => { a = a | 0; return a >= 0 && a < m ? a : 0; }; const d: Dye = [n(v[0], DYES.length), n(v[1], DYES.length), n(v[2], PATTERNS.length)]; return d[0] || d[1] || d[2] ? d : null; };
/** a price after savings; nothing ever becomes free */
export const cut = (cost: Record<string, number>, k: number) => k <= 0 ? cost : Object.fromEntries(Object.entries(cost).map(([i, n]) => [i, Math.max(1, Math.round(n * (1 - Math.min(.6, k)) - .01))]));
