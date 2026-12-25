/** All game content as data: items, recipes, build pieces, nodes, creatures, loot, lore, goals. */
import { HABITATS, MODS, MORE_BUILD, MORE_ITEMS, MORE_MOBS, MORE_NODES, MORE_RECIPES, PAINTS, UPG, WOODY, type Mod, type Upg } from './more.ts';
export { HABITATS, MODS, PAINTS, UPG, WOODY, type Mod, type Upg };
export type Slot = 'head' | 'body' | 'hands' | 'feet' | 'off' | 'neck';
export const EQUIP: Slot[] = ['head', 'body', 'hands', 'feet', 'off', 'neck'];
export interface ItemDef {
  name: string; icon: string; kg: number; stack: number; desc?: string;
  tool?: 'axe' | 'pick' | 'knife' | 'hammer' | 'spear' | 'bow' | 'torch' | 'rod' | 'lantern' | 'club' | 'sword' | 'maul' | 'crossbow' | 'throw';
  power?: number; dmg?: number; dur?: number;
  wear?: Slot; warm?: number; look?: string;
  food?: number; water?: number; heat?: number; rest?: number; hp?: number; cozy?: number; risk?: number; fuel?: number; balm?: number;
  /** weapons: seconds per swing, reach in m, how many it can hit, bonus against trolls and sea animals, knock-back, draw time, accepted ammunition, ammunition strength and burn */
  spd?: number; reach?: number; sweep?: number; troll?: number; sea?: number; knock?: number; draw?: number; ammo?: string[]; mul?: number; burn?: number;
  /** worn: share of a frontal blow stopped, damage stopped, share of wet kept off, stealth, luck, strength */
  guard?: number; armor?: number; dry?: number; sneak?: number; luck?: number; might?: number;
}
const I = (name: string, icon: string, kg: number, stack: number, x: Partial<ItemDef> = {}): ItemDef => ({ name, icon, kg, stack, ...x });
export const ITEMS: Record<string, ItemDef> = {
  stick: I('Stick', 'i_stick', .3, 40, { fuel: 15, desc: 'Kindling, handles, arrows.' }),
  log: I('Log', 'i_log', 5, 12, { fuel: 120, desc: 'Heavy. Shown on your back as you haul it. A sled carries far more.' }),
  firewood: I('Firewood', 'i_firewood', 1.2, 30, { fuel: 52, desc: 'Split wood burns longest per kilo.' }),
  plank: I('Plank', 'i_plank', 1.5, 30, { fuel: 50 }),
  stone: I('Stone', 'i_stone', 1, 40),
  fiber: I('Dry reeds', 'i_fiber', .1, 40, { fuel: 6, desc: 'Cordage, thatch and stuffing.' }),
  bark: I('Birch bark', 'i_bark', .1, 40, { fuel: 12, desc: 'Burns even when wet. Needed to light a fire.' }),
  resin: I('Spruce resin', 'i_resin', .2, 30, { fuel: 45, desc: 'Sticky, slow-burning. Torches and beacons.' }),
  ore: I('Bog iron', 'i_ore', 2, 20), coal: I('Coal', 'i_coal', 1, 30, { fuel: 190, desc: 'Burns hot and long.' }),
  iron: I('Iron bar', 'i_iron', 2, 20), nails: I('Nails', 'i_nails', .1, 60),
  hide: I('Hide', 'i_hide', 1.2, 20), pelt: I('Thick pelt', 'i_pelt', 1.5, 20, { desc: 'Wolf, fox or bear. The warmest there is.' }),
  antler: I('Antler', 'i_antler', 1.5, 10), tallow: I('Tallow', 'i_tallow', .4, 20, { fuel: 60 }),
  cloth: I('Wool cloth', 'i_cloth', .4, 30), rope: I('Rope', 'i_rope', .5, 20),
  trollheart: I('Troll heart', 'i_troll', 3, 3, { desc: 'Still warm. It will never cool.' }),
  // tools
  stoneaxe: I('Stone axe', 'i_stoneaxe', 1.5, 1, { tool: 'axe', power: 10, dmg: 11, dur: 110 }),
  ironaxe: I('Iron axe', 'i_ironaxe', 2, 1, { tool: 'axe', power: 20, dmg: 20, dur: 420 }),
  pick: I('Stone pick', 'i_pick', 2, 1, { tool: 'pick', power: 10, dmg: 9, dur: 90 }),
  ironpick: I('Iron pick', 'i_ironpick', 2.5, 1, { tool: 'pick', power: 20, dmg: 14, dur: 380 }),
  knife: I('Knife', 'i_knife', .4, 1, { tool: 'knife', dmg: 9, dur: 220, desc: 'Carry it to get more meat and hide from game.' }),
  spear: I('Spear', 'i_spear', 1.4, 1, { tool: 'spear', dmg: 19, dur: 90, desc: 'Long reach. Keeps wolves off you.' }),
  ironspear: I('Iron spear', 'i_ironspear', 1.9, 1, { tool: 'spear', dmg: 34, dur: 320 }),
  bow: I('Hunting bow', 'i_bow', 1, 1, { tool: 'bow', dmg: 30, dur: 160, draw: .8, ammo: ['firearrow', 'ironarrow', 'bonearrow', 'arrow'], desc: 'Hold to draw, release to loose.' }),
  arrow: I('Arrow', 'i_arrow', .06, 40),
  hammer: I('Hammer', 'i_hammer', 1.2, 1, { tool: 'hammer', dmg: 8, dur: 400, desc: 'Repairs and dismantles buildings.' }),
  rod: I('Ice-fishing rod', 'i_rod', .7, 1, { tool: 'rod', dmg: 2, dur: 60, desc: 'Cut a hole in lake or fjord ice, then fish it.' }),
  torch: I('Torch', 'i_torch', .6, 5, { tool: 'torch', dmg: 7, dur: 240, desc: 'Light, a little warmth, and wolves hate it.' }),
  lantern: I('Lantern', 'i_lantern', 1, 1, { tool: 'lantern', dmg: 3, dur: 1500, desc: 'Steady light that storms cannot put out.' }),
  heartlamp: I('Heart lantern', 'i_lantern', 2, 1, { tool: 'lantern', dmg: 3, dur: 0, desc: 'A troll heart in a lantern. It warms whoever holds it, for ever.' }),
  skis: I('Skis', 'i_skis', 2.5, 1, { desc: 'Press X on snow or ice. Fast, and spreads your weight on thin ice.' }),
  // clothing
  woolhat: I('Wool hat', 'i_woolhat', .2, 1, { wear: 'head', warm: 2.5, look: 'hat_wool' }),
  furhat: I('Fur hat', 'i_furhat', .5, 1, { wear: 'head', warm: 5, look: 'hat_fur' }),
  sweater: I('Lusekofte sweater', 'i_sweater', 1, 1, { wear: 'body', warm: 7, look: 'coat_sweater', cozy: 5 }),
  hidecoat: I('Reindeer coat', 'i_hidecoat', 3, 1, { wear: 'body', warm: 12, look: 'coat_hide' }),
  bearcloak: I('Bear cloak', 'i_bearcloak', 5, 1, { wear: 'body', warm: 17, look: 'coat_bear' }),
  mittens: I('Selbu mittens', 'i_mittens', .2, 1, { wear: 'hands', warm: 2, look: 'mitt_wool' }),
  furmitts: I('Fur mitts', 'i_furmitts', .4, 1, { wear: 'hands', warm: 4, look: 'mitt_fur' }),
  hideboots: I('Hide boots', 'i_hideboots', 1.4, 1, { wear: 'feet', warm: 5, look: 'boot_hide' }),
  // food and drink. heat = seconds of inner warmth
  lingon: I('Lingonberries', 'i_lingon', .1, 40, { food: 5, water: 3 }),
  cloudberry: I('Cloudberries', 'i_cloud', .1, 40, { food: 8, water: 4, hp: 2, desc: 'Gold of the bog.' }),
  chaga: I('Chaga', 'i_chaga', .3, 20, { desc: 'Birch fungus. Steep it for a dark, healing tea.' }),
  meat: I('Raw meat', 'i_meat', .8, 20, { food: 9, risk: .5, desc: 'Cook it first.' }),
  cmeat: I('Roast meat', 'i_cmeat', .6, 20, { food: 34, hp: 4, heat: 25 }),
  dmeat: I('Dried meat', 'i_dmeat', .25, 40, { food: 28, desc: 'Light and keeps for ever.' }),
  fish: I('Raw fish', 'i_fish', .8, 20, { food: 8, risk: .35 }),
  cfish: I('Fried fish', 'i_cfish', .6, 20, { food: 28, hp: 3, heat: 20 }),
  dfish: I('Stockfish', 'i_dfish', .2, 40, { food: 25, desc: 'Torrfisk. The old currency of the north.' }),
  stew: I('Farikal stew', 'i_stew', .8, 10, { food: 62, water: 22, hp: 12, heat: 150, cozy: 8 }),
  fishsoup: I('Fish soup', 'i_fishsoup', .8, 10, { food: 52, water: 34, hp: 10, heat: 130, cozy: 8 }),
  porridge: I('Porridge', 'i_porridge', .6, 10, { food: 38, water: 12, heat: 100, cozy: 6, desc: 'Leave a bowl outside your door at night. Someone may be grateful.' }),
  water: I('Hot water', 'i_water', .4, 10, { water: 42, heat: 25 }),
  tea: I('Lingonberry tea', 'i_tea', .4, 10, { water: 45, food: 5, heat: 110, cozy: 4 }),
  chagatea: I('Chaga tea', 'i_chagatea', .4, 10, { water: 45, hp: 32, heat: 90 }),
  coffee: I('Boiled coffee', 'i_coffee', .4, 10, { water: 28, rest: 38, heat: 90, cozy: 5 }),
  beans: I('Coffee beans', 'i_beans', .2, 20), flour: I('Flour', 'i_flour', 1, 20),
  bread: I('Flatbread', 'i_bread', .4, 20, { food: 26 }), brunost: I('Brunost', 'i_brunost', .4, 20, { food: 26, hp: 5, cozy: 6, desc: 'Brown cheese. Morale in block form.' }),
  tin: I('Tinned mackerel', 'i_tin', .5, 20, { food: 30, water: 6 }),
  ...MORE_ITEMS,
};

export interface Recipe { id: string; out: string; n: number; in: Record<string, number>; at: '' | 'workbench' | 'fire' | 'forge' | 'chop' | 'loom'; t: number; cat: string; needTool?: string; /** station improvement it depends on */ up?: string }
const R = (out: string, n: number, inp: Record<string, number>, at: Recipe['at'], cat: string, t = 1, id = out, needTool?: string): Recipe => ({ id, out, n, in: inp, at, cat, t, needTool });
export const RECIPES: Recipe[] = [
  R('stoneaxe', 1, { stick: 2, stone: 2 }, '', 'Tools', 1.5), R('pick', 1, { stick: 2, stone: 3 }, '', 'Tools', 1.5), R('spear', 1, { stick: 3, stone: 1, fiber: 2 }, '', 'Weapons', 1.5),
  R('torch', 1, { stick: 1, bark: 1, resin: 1 }, '', 'Tools'), R('firewood', 3, { log: 1 }, '', 'Materials', 1.4, 'split', 'axe'), R('rope', 1, { fiber: 4 }, '', 'Materials'),
  R('hammer', 1, { stick: 1, stone: 2, fiber: 1 }, '', 'Tools'),
  R('firewood', 6, { log: 1 }, 'chop', 'Materials', 1, 'splitblock', 'axe'),
  R('plank', 3, { log: 1 }, 'workbench', 'Materials', 1.2), R('knife', 1, { stone: 2, hide: 1, stick: 1 }, 'workbench', 'Weapons', 2), R('bow', 1, { stick: 4, rope: 2 }, 'workbench', 'Weapons', 2.5),
  R('arrow', 6, { stick: 2, stone: 1, fiber: 1 }, 'workbench', 'Weapons'), R('rod', 1, { stick: 3, rope: 1 }, 'workbench', 'Tools', 1.5), R('skis', 1, { plank: 4, hide: 1, resin: 1 }, 'workbench', 'Tools', 3),
  R('cloth', 1, { fiber: 6 }, 'workbench', 'Materials', 1.6),
  R('woolhat', 1, { cloth: 2 }, 'workbench', 'Clothing', 2), R('mittens', 1, { cloth: 2 }, 'workbench', 'Clothing', 2), R('sweater', 1, { cloth: 5 }, 'workbench', 'Clothing', 3),
  R('hidecoat', 1, { hide: 5, rope: 1 }, 'workbench', 'Clothing', 4), R('hideboots', 1, { hide: 3, fiber: 3 }, 'workbench', 'Clothing', 3), R('furhat', 1, { pelt: 1, hide: 1 }, 'workbench', 'Clothing', 3),
  R('furmitts', 1, { pelt: 1, hide: 1 }, 'workbench', 'Clothing', 3), R('bearcloak', 1, { pelt: 5, hide: 2, rope: 2 }, 'workbench', 'Clothing', 5),
  R('iron', 1, { ore: 2, coal: 1 }, 'forge', 'Materials', 2.5), R('nails', 10, { iron: 1 }, 'forge', 'Materials', 1.2), R('ironaxe', 1, { iron: 2, plank: 1 }, 'forge', 'Tools', 3), R('ironpick', 1, { iron: 2, plank: 1 }, 'forge', 'Tools', 3),
  R('ironspear', 1, { iron: 1, plank: 1, rope: 1 }, 'forge', 'Weapons', 3), R('lantern', 1, { iron: 1, tallow: 2 }, 'forge', 'Tools', 2.5), R('heartlamp', 1, { trollheart: 1, iron: 2 }, 'forge', 'Tools', 4),
  R('water', 1, {}, 'fire', 'Food', 1.6), R('cmeat', 1, { meat: 1 }, 'fire', 'Food', 1.6), R('cfish', 1, { fish: 1 }, 'fire', 'Food', 1.6), R('tea', 1, { lingon: 3 }, 'fire', 'Food', 1.6),
  R('chagatea', 1, { chaga: 1 }, 'fire', 'Food', 1.8), R('coffee', 1, { beans: 1 }, 'fire', 'Food', 1.8), R('stew', 1, { meat: 2, lingon: 3 }, 'fire', 'Food', 3), R('fishsoup', 1, { fish: 2, flour: 1 }, 'fire', 'Food', 3),
  R('porridge', 1, { flour: 1 }, 'fire', 'Food', 2.2), R('bread', 2, { flour: 1 }, 'fire', 'Food', 2.2), { ...R('cloth', 2, { fiber: 6 }, 'loom', 'Materials', 1.6), id: 'weave' },
  ...MORE_RECIPES,
];

/** cell = fills a 2 m tile, edge = sits on a tile edge, free = anywhere, wall = hangs on a wall */
export type Kind = 'cell' | 'edge' | 'free' | 'wall' | 'entity' | 'stair';
export interface BuildDef {
  name: string; cat: string; kind: Kind; cost: Record<string, number>; hp: number; box?: [number, number]; desc?: string;
  kos?: number; light?: number; fire?: { max: number; heat: number; r: number; burn: number }; inv?: number; station?: Recipe['at'] | 'fire' | 'grind'; ice?: boolean; indoor?: boolean; hidden?: boolean; use?: string; icon?: string; noburn?: boolean;
  /** takes paint; what a container accepts; places to sit [side, forward] and their height; places to lie [side, forward, up] */
  paint?: boolean; /** what the second coat of paint covers */ trim?: string; accept?: string[] | 'food' | 'gear' | 'wear'; acceptName?: string; seat?: { h: number; at: [number, number][]; lean?: number; bath?: number; rock?: number }; beds?: [number, number, number?][]; lie?: number;
  rack?: number; onice?: boolean; window?: boolean; high?: boolean; ceiling?: boolean; snowy?: boolean;
}
const B = (name: string, cat: string, kind: Kind, cost: Record<string, number>, x: Partial<BuildDef> = {}): BuildDef => ({ name, cat, kind, cost, hp: 100, ...x });
export const BUILD: Record<string, BuildDef> = {
  floor: B('Log floor', 'House', 'cell', { log: 1, stick: 2 }, { hp: 160, desc: 'Everything starts here. Levels itself and joins its neighbours.' }),
  floor_stone: B('Stone floor', 'House', 'cell', { stone: 6 }, { hp: 300 }),
  wall: B('Log wall', 'House', 'edge', { log: 2 }, { hp: 220, desc: 'Notched laft logs. Four sides and a roof keep the wind out.' }),
  wall_door: B('Door', 'House', 'edge', { log: 2, stick: 2 }, { hp: 180, use: 'Open / close' }),
  wall_window: B('Window', 'House', 'edge', { log: 2, resin: 1 }, { hp: 150, kos: 2 }),
  roof: B('Turf roof', 'House', 'cell', { log: 1, fiber: 2 }, { hp: 160, icon: 'roof_eave', desc: 'Shapes its own pitch, ridge and gables. Lifts away when you step inside.' }),
  fence: B('Skigard fence', 'House', 'edge', { stick: 4 }, { hp: 70 }), palisade: B('Palisade', 'House', 'edge', { log: 2 }, { hp: 320, desc: 'Keeps wolves out. Trolls disagree.' }),
  campfire: B('Campfire', 'Fire', 'free', { stick: 4, stone: 4 }, { box: [.4, .4], fire: { max: 360, heat: 34, r: 5.5, burn: 1 }, station: 'fire', light: 1, desc: 'Cooks, warms and scares wolves. Storms eat it fast unless a wall or roof shelters it.' }),
  hearth: B('Stone hearth', 'Fire', 'free', { stone: 16, log: 1 }, { hp: 400, box: [.85, .45], fire: { max: 1200, heat: 38, r: 6, burn: 1 }, station: 'fire', light: 1, kos: 14, desc: 'Peis. Heats a whole room and burns through the night.' }),
  stove: B('Iron stove', 'Fire', 'free', { iron: 5, stone: 4 }, { hp: 500, box: [.45, .4], fire: { max: 1700, heat: 46, r: 6.5, burn: .62 }, station: 'fire', light: .8, kos: 12 }),
  torchpost: B('Torch post', 'Fire', 'free', { stick: 2, resin: 1, bark: 1 }, { box: [.1, .1], fire: { max: 700, heat: 7, r: 2.6, burn: 1 }, light: .8 }),
  workbench: B('Workbench', 'Work', 'free', { log: 4, stick: 4, stone: 2 }, { box: [.8, .4], station: 'workbench', desc: 'Planks, clothing, bows, skis.' }),
  choppingblock: B('Chopping block', 'Work', 'free', { log: 2 }, { box: [.35, .35], station: 'chop', desc: 'Twice the firewood from every log.' }),
  forge: B('Forge', 'Work', 'free', { stone: 24, log: 4, hide: 2 }, { hp: 400, box: [.8, .6], station: 'forge', light: .5, desc: 'Turns bog iron and coal into bars, and bars into better tools.' }),
  dryingrack: B('Drying rack', 'Work', 'free', { stick: 8, rope: 1 }, { box: [1, .35], use: 'Hang or take', desc: 'Hang raw meat or fish. A day of frost makes it light and lasting.' }),
  snare: B('Snare', 'Work', 'free', { stick: 2, rope: 1 }, { box: [0, 0], use: 'Check', desc: 'Set it among trees, away from camp. Hares wander in.' }),
  sled: B('Pulk sled', 'Work', 'entity', { log: 3, stick: 6, rope: 2 }, { desc: 'Pull it behind you. Holds 20 stacks and ignores your carry limit.' }),
  chest: B('Painted chest', 'Work', 'free', { log: 3, stick: 2 }, { box: [.5, .3], inv: 20, kos: 4, desc: 'Benches and building sites draw from chests within 14 m.' }),
  bedroll: B('Bedroll', 'Home', 'free', { fiber: 8, stick: 2 }, { box: [0, 0], use: 'Sleep', desc: 'A place to sleep and to wake up again. Needs a fire near by.' }),
  bed: B('Box bed', 'Home', 'free', { plank: 5, cloth: 3 }, { box: [.5, .95], use: 'Sleep', kos: 10, desc: 'Deep sleep: rest returns faster.' }),
  table: B('Table', 'Home', 'free', { plank: 4 }, { box: [.7, .38], kos: 6 }), chair: B('Chair', 'Home', 'free', { plank: 2 }, { box: [.2, .2], kos: 3, use: 'Sit' }), bench: B('Birch bench', 'Home', 'free', { log: 2 }, { box: [.7, .15], kos: 3, use: 'Sit' }),
  rockingchair: B('Rocking chair', 'Home', 'free', { plank: 4, hide: 1 }, { box: [.24, .3], kos: 9, use: 'Sit' }), cupboard: B('Rosemaling cupboard', 'Home', 'free', { plank: 7, lingon: 4 }, { box: [.55, .27], kos: 13, inv: 16 }),
  bookshelf: B('Bookshelf', 'Home', 'free', { plank: 6 }, { box: [.55, .18], kos: 9 }), barrel: B('Barrel', 'Home', 'free', { plank: 4, iron: 1 }, { box: [.33, .33], kos: 3, inv: 12 }),
  rug: B('Selbu rug', 'Home', 'free', { cloth: 4 }, { box: [0, 0], kos: 9 }), rug_hide: B('Reindeer skin', 'Home', 'free', { hide: 2 }, { box: [0, 0], kos: 6 }), rug_bear: B('Bear rug', 'Home', 'free', { pelt: 3 }, { box: [0, 0], kos: 14 }),
  fiddle: B('Hardanger fiddle', 'Home', 'free', { plank: 3, resin: 2, fiber: 4 }, { box: [.15, .15], kos: 10, use: 'Play', desc: 'Music. Everyone near by grows cosier.' }), spinningwheel: B('Spinning wheel', 'Home', 'free', { plank: 5, rope: 1 }, { box: [.4, .15], kos: 8 }),
  skirack: B('Ski rack', 'Home', 'free', { plank: 3, stick: 2 }, { box: [.5, .12], kos: 5 }), woodpile: B('Woodpile', 'Home', 'free', { log: 3 }, { box: [.85, .28], kos: 5, inv: 24, desc: 'Good-looking storage for logs and firewood.' }),
  shelf: B('Wall shelf', 'Wall', 'wall', { plank: 2 }, { kos: 6 }), antlers: B('Antler trophy', 'Wall', 'wall', { antler: 1, plank: 1 }, { kos: 8 }), painting: B('Fjord painting', 'Wall', 'wall', { plank: 1, cloth: 1, lingon: 3 }, { kos: 9 }),
  banner: B('Woven banner', 'Wall', 'wall', { cloth: 3 }, { kos: 7 }), wreath: B('Wreath', 'Wall', 'wall', { stick: 3, lingon: 5 }, { kos: 6 }), starlamp: B('Advent star', 'Wall', 'wall', { cloth: 1, tallow: 1 }, { kos: 8, light: .5 }), barometer: B('Barometer', 'Wall', 'wall', { iron: 1, plank: 1 }, { kos: 5, use: 'Read', desc: 'Tells you when the next storm is due.' }),
  candle: B('Candles', 'Light', 'free', { tallow: 1 }, { box: [0, 0], kos: 6, light: .4 }), lantern: B('Floor lantern', 'Light', 'free', { iron: 1, tallow: 1 }, { box: [0, 0], kos: 5, light: .6 }), lanternpost: B('Lantern post', 'Light', 'free', { log: 1, iron: 1, tallow: 1 }, { box: [.1, .1], kos: 3, light: .7 }),
  snowlantern: B('Snow lantern', 'Light', 'free', { tallow: 1 }, { box: [.3, .3], kos: 8, light: .55, desc: 'Snowballs stacked around a flame. A tradition on dark evenings.' }),
  yuletree: B('Yule tree', 'Light', 'free', { log: 1, tallow: 3, lingon: 6 }, { box: [.4, .4], kos: 18, light: .6, desc: 'Have one standing on the eighth night.' }), snowman: B('Snowman', 'Light', 'free', { stick: 2, coal: 1 }, { box: [.35, .35], kos: 6 }),
  porridge: B('Bowl for the nisse', 'Light', 'free', { porridge: 1 }, { box: [0, 0], kos: 2, desc: 'Set it outside before night, and then leave it alone.' }),
  // placed by the world, never by hand
  icehole: B('Ice hole', '', 'free', {}, { hidden: true, ice: true, box: [0, 0], use: 'Fish' }), crate: B('Crate', '', 'free', {}, { hidden: true, box: [.4, .4], inv: 10, use: 'Search', hp: 60 }), backpack: B('Lost pack', '', 'free', {}, { hidden: true, box: [0, 0], inv: 32, use: 'Search', noburn: true }),
  gift: B('Gift', '', 'free', {}, { hidden: true, box: [.2, .2], use: 'Open' }), varde: B('Varde beacon', '', 'free', {}, { hidden: true, box: [1.2, 1.2], use: 'Beacon', noburn: true }), runestone: B('Runestone', '', 'free', {}, { hidden: true, box: [.7, .3], use: 'Read', noburn: true }),
  page: B('Torn page', '', 'free', {}, { hidden: true, box: [0, 0], use: 'Read', noburn: true }), trollstone: B('Troll, turned to stone', '', 'free', {}, { hidden: true, box: [1, .8], noburn: true }),
  ...MORE_BUILD,
};
for (const k of ['floor', 'wall', 'wall_door', 'wall_window', 'roof', 'fence', 'chest', 'table', 'chair', 'rockingchair', 'cupboard', 'bookshelf', 'rug', 'bed', 'barrel', 'banner', 'spinningwheel', 'skirack', 'shelf']) BUILD[k].paint = true;
for (const [k, t] of [['wall_door', 'Door and frame'], ['wall_window', 'Frame'], ['wall_glass', 'Frame'], ['wall_arch', 'Frame'], ['roof', 'Gable boards'], ['stairs', 'Railings'], ['railing', 'Posts'], ['post', 'Bands'], ['cupboard', 'Edges']]) BUILD[k].trim = t;
Object.assign(BUILD.chair, { seat: { h: .42, at: [[0, 0]] } }); Object.assign(BUILD.bench, { seat: { h: .44, at: [[-.38, 0], [.38, 0]] } }); Object.assign(BUILD.rockingchair, { seat: { h: .46, at: [[0, .02]], lean: 1, rock: 1 } }); Object.assign(BUILD.bed, { lie: .42, beds: [[0, 0]] }); Object.assign(BUILD.bedroll, { lie: .16, beds: [[0, 0]] });
Object.assign(BUILD.woodpile, { accept: WOODY, acceptName: 'Wood', cat: 'Work', desc: 'Logs, firewood, planks, sticks and bark. Nothing else fits a woodpile.' }); BUILD.dryingrack.rack = 8;
export const BUILD_CATS = ['House', 'Fire', 'Work', 'Home', 'Wall', 'Light'];

export interface NodeDef { hp: number; tool: '' | 'axe' | 'pick'; r: number; drops: [string, number, number, number?][]; tree?: boolean; logs?: number; respawn: number; models: string[]; name: string; skill: Skill; block?: boolean }
export const NODES: Record<string, NodeDef> = {
  spruce: { name: 'Spruce', hp: 60, tool: 'axe', r: .32, tree: true, logs: 3, drops: [['stick', 1, 3], ['resin', 1, 1, .45]], respawn: 6, models: ['spruce1', 'spruce2', 'spruce3'], skill: 'wood', block: true },
  pine: { name: 'Pine', hp: 60, tool: 'axe', r: .3, tree: true, logs: 3, drops: [['stick', 1, 3], ['resin', 1, 2, .6]], respawn: 6, models: ['pine1', 'pine2'], skill: 'wood', block: true },
  birch: { name: 'Birch', hp: 40, tool: 'axe', r: .22, tree: true, logs: 2, drops: [['stick', 1, 2], ['bark', 2, 4]], respawn: 5, models: ['birch1', 'birch2'], skill: 'wood', block: true },
  dead: { name: 'Dead pine', hp: 30, tool: 'axe', r: .26, tree: true, logs: 0, drops: [['firewood', 4, 7], ['stick', 2, 4]], respawn: 9, models: ['deadtree'], skill: 'wood', block: true },
  sapling: { name: 'Young spruce', hp: 1, tool: '', r: 0, drops: [['stick', 2, 3]], respawn: 3, models: ['sapling'], skill: 'wood' },
  juniper: { name: 'Juniper', hp: 1, tool: '', r: .25, drops: [['stick', 2, 4], ['fiber', 1, 2]], respawn: 3, models: ['bush_juniper'], skill: 'wood' },
  lingon: { name: 'Lingonberry', hp: 1, tool: '', r: 0, drops: [['lingon', 3, 6]], respawn: 3, models: ['bush_lingon', 'bush_lingon_e'], skill: 'fish' },
  cloud: { name: 'Cloudberry', hp: 1, tool: '', r: 0, drops: [['cloudberry', 2, 5]], respawn: 4, models: ['bush_cloud', 'bush_cloud_e'], skill: 'fish' },
  reeds: { name: 'Dry reeds', hp: 1, tool: '', r: 0, drops: [['fiber', 4, 7]], respawn: 2, models: ['reeds'], skill: 'build' },
  sticks: { name: 'Branches', hp: 1, tool: '', r: 0, drops: [['stick', 2, 4]], respawn: 1.5, models: ['pick_stick'], skill: 'wood' },
  stones: { name: 'Loose stones', hp: 1, tool: '', r: 0, drops: [['stone', 2, 4]], respawn: 2, models: ['pick_stone'], skill: 'build' },
  chaga: { name: 'Chaga', hp: 1, tool: '', r: 0, drops: [['chaga', 1, 2], ['bark', 1, 2]], respawn: 5, models: ['mushroom_chaga'], skill: 'fish' },
  rock: { name: 'Rock', hp: 50, tool: 'pick', r: .68, drops: [['stone', 5, 9]], respawn: 6, models: ['rock1', 'rock2'], skill: 'build', block: true },
  boulder: { name: 'Boulder', hp: 160, tool: 'pick', r: 1.45, drops: [['stone', 16, 24]], respawn: 12, models: ['boulder'], skill: 'build', block: true },
  iron: { name: 'Bog iron', hp: 70, tool: 'pick', r: .75, drops: [['ore', 3, 5], ['stone', 1, 3]], respawn: 6, models: ['rock_iron'], skill: 'build', block: true },
  coal: { name: 'Coal seam', hp: 60, tool: 'pick', r: .75, drops: [['coal', 3, 6], ['stone', 1, 2]], respawn: 6, models: ['rock_coal'], skill: 'build', block: true },
  ...MORE_NODES,
};
export const NODE_TYPES = Object.keys(NODES);

export interface MobDef { name: string; hp: number; r: number; walk: number; run: number; trot?: number; dmg: number; reach: number; sight: number; /** metres it can wind you from when the wind is right */ nose?: number; drops: [string, number, number, number?][]; mood: 'flee' | 'hunt' | 'charge' | 'none'; wind: number; cd: number; xp: number; brain?: 'prey' | 'pack' | 'hunter' | 'guard' | 'shy' | 'raider' | 'seal' | 'bird' | 'troll' | 'dog'; herd?: boolean; raid?: boolean; sea?: boolean }
export const MOBS: Record<string, MobDef> = {
  hare: { name: 'Mountain hare', hp: 12, r: .22, walk: 1.2, run: 7.4, dmg: 0, reach: 0, sight: 9, drops: [['meat', 1, 1], ['hide', 1, 1, .5]], mood: 'flee', wind: 0, cd: 0, xp: 6 },
  fox: { name: 'Fox', hp: 24, r: .3, walk: 1.5, run: 6.8, dmg: 0, reach: 0, sight: 11, drops: [['pelt', 1, 1], ['meat', 1, 1, .5]], mood: 'flee', wind: 0, cd: 0, xp: 10 },
  reindeer: { name: 'Reindeer', hp: 58, r: .55, walk: 1.2, run: 7, dmg: 0, reach: 0, sight: 13, drops: [['meat', 4, 6], ['hide', 2, 3], ['antler', 1, 1, .5], ['tallow', 1, 2]], mood: 'flee', wind: 0, cd: 0, xp: 22 },
  moose: { name: 'Moose', hp: 150, r: .8, walk: 1.1, run: 6.2, dmg: 26, reach: 2.3, sight: 6.5, drops: [['meat', 8, 12], ['hide', 4, 6], ['antler', 1, 2], ['tallow', 2, 4]], mood: 'charge', wind: .55, cd: 1.9, xp: 50 },
  wolf: { name: 'Wolf', hp: 46, r: .42, walk: 1.8, run: 6.3, dmg: 9, reach: 1.75, sight: 24, drops: [['pelt', 1, 1], ['meat', 1, 2]], mood: 'hunt', wind: .5, cd: 2.3, xp: 24 },
  bear: { name: 'Brown bear', hp: 260, r: .85, walk: 1.2, run: 5.9, dmg: 32, reach: 2.4, sight: 9, drops: [['pelt', 4, 5], ['meat', 8, 10], ['tallow', 4, 6]], mood: 'charge', wind: .6, cd: 2, xp: 90 },
  troll: { name: 'Troll', hp: 480, r: 1.1, walk: 2.5, run: 3.3, dmg: 36, reach: 3.3, sight: 60, drops: [['trollheart', 1, 1], ['stone', 10, 16], ['iron', 2, 4]], mood: 'hunt', wind: .85, cd: 2.6, xp: 260 },
  sled: { name: 'Pulk sled', hp: 200, r: .5, walk: 0, run: 0, dmg: 0, reach: 0, sight: 0, drops: [], mood: 'none', wind: 0, cd: 0, xp: 0 },
  nisse: { name: 'Nisse', hp: 1, r: .2, walk: 1.6, run: 4, dmg: 0, reach: 0, sight: 7, drops: [], mood: 'none', wind: 0, cd: 0, xp: 0 },
  sami: { name: 'Ailu', hp: 1, r: .35, walk: 0, run: 0, dmg: 0, reach: 0, sight: 0, drops: [], mood: 'none', wind: 0, cd: 0, xp: 0 },
};
Object.assign(MOBS, MORE_MOBS); MOBS.sami.name = '\u00c1ilu';
for (const [k, trot, nose, brain, x] of [['hare', 2.6, 14, 'prey', {}], ['fox', 3, 26, 'prey', { raid: true }], ['reindeer', 3, 32, 'prey', { herd: true }], ['moose', 2.8, 24, 'guard', {}], ['wolf', 3.6, 95, 'pack', { raid: true }], ['bear', 2.8, 70, 'guard', { raid: true }], ['troll', 2.6, 90, 'troll', {}]] as const) Object.assign(MOBS[k], { trot, nose, brain, ...x });
for (const [k, n] of [['reindeer', 3], ['moose', 5], ['wolf', 2], ['bear', 5], ['fox', 1]] as const) MOBS[k].drops.push(['bone', 1, n]);

/** the troll gives up after this much destruction */
export const TROLL = { rage: 9 };
export type Skill = 'wood' | 'hunt' | 'fish' | 'build' | 'endure';
export const SKILLS: Record<Skill, { name: string; per: string }> = {
  wood: { name: 'Woodcraft', per: '+7% chopping power per level' }, hunt: { name: 'Hunting', per: '+6% damage per level' }, fish: { name: 'Foraging and food', per: '+6% chance of extra food per level' },
  build: { name: 'Building', per: '+8% mining and sturdier structures per level' }, endure: { name: 'Endurance', per: '+4 stamina and +0.4\u00b0 cold resistance per level' },
};
export const skillLevel = (xp: number) => Math.min(12, Math.floor(Math.sqrt(xp / 14)));
export const skillNext = (lvl: number) => 14 * (lvl + 1) ** 2;

export const LOOT: Record<string, [string, number, number, number][]> = {
  start: [['tin', 2, 2, 1], ['bark', 4, 4, 1], ['cloth', 1, 1, 1], ['stick', 3, 3, 1]],
  hut: [['cloth', 2, 4, 1], ['beans', 1, 3, .8], ['rope', 1, 2, .8], ['tin', 1, 3, .8], ['flour', 1, 2, .6], ['bandage', 1, 2, .4], ['feather', 3, 6, .3], ['nails', 5, 10, .4], ['knife', 1, 1, .35]],
  farm: [['flour', 2, 4, 1], ['cloth', 2, 4, .8], ['brunost', 1, 3, .8], ['beans', 1, 3, .6], ['tallow', 2, 4, .7], ['rope', 1, 2, .5], ['woolhat', 1, 1, .25], ['mittens', 1, 1, .25]],
  church: [['tallow', 4, 7, 1], ['cloth', 3, 5, .9], ['iron', 1, 2, .7], ['brunost', 1, 2, .4], ['amber', 1, 1, .4], ['glass', 1, 3, .5]],
  ship: [['iron', 3, 6, 1], ['coal', 6, 12, 1], ['tin', 3, 6, .9], ['glass', 2, 5, .8], ['steel', 1, 2, .35], ['beans', 2, 5, .8], ['rope', 2, 4, .8], ['cloth', 3, 6, .7], ['lantern', 1, 1, .5]],
  mine: [['coal', 5, 9, 1], ['iron', 1, 3, .8], ['ore', 3, 6, .8], ['nails', 6, 12, .5], ['ironpick', 1, 1, .3]],
  gift: [['brunost', 1, 2, .7], ['cloth', 2, 5, .7], ['beans', 2, 4, .6], ['iron', 1, 2, .5], ['mittens', 1, 1, .3], ['woolhat', 1, 1, .3], ['arrow', 6, 12, .5], ['flour', 2, 3, .7], ['tallow', 2, 4, .6]],
};
export interface Trade { give: [string, number]; get: [string, number] }
export const TRADES: Trade[] = [
  { give: ['dfish', 4], get: ['beans', 3] }, { give: ['dmeat', 4], get: ['flour', 4] }, { give: ['antler', 1], get: ['cloth', 5] }, { give: ['pelt', 2], get: ['skis', 1] }, { give: ['pelt', 1], get: ['mittens', 1] },
  { give: ['antler', 2], get: ['knife', 1] }, { give: ['cloudberry', 10], get: ['iron', 2] }, { give: ['iron', 4], get: ['hidecoat', 1] }, { give: ['coal', 8], get: ['tallow', 6] },
  { give: ['dmeat', 8], get: ['dog', 1] }, { give: ['whitepelt', 1], get: ['steel', 2] }, { give: ['tusk', 1], get: ['iron', 5] }, { give: ['amber', 2], get: ['ironshield', 1] }, { give: ['blubber', 5], get: ['beans', 4] }, { give: ['feather', 12], get: ['cloth', 3] }, { give: ['leather', 4], get: ['longbow', 1] },
];
export const RUNES = [
  { id: 'kenaz', glyph: '\u16b2', name: 'Kenaz, the torch', fx: 'Your fires burn a quarter longer.' }, { id: 'uruz', glyph: '\u16a2', name: 'Uruz, the aurochs', fx: 'Carry 15 kg more and strike 10% harder.' },
  { id: 'algiz', glyph: '\u16c9', name: 'Algiz, the shield', fx: 'All wounds are a fifth lighter.' }, { id: 'isaz', glyph: '\u16c1', name: 'Isaz, the ice', fx: 'The cold bites 4\u00b0 less.' }, { id: 'raidho', glyph: '\u16b1', name: 'Raidho, the road', fx: 'You travel 8% faster and tire less.' },
];
export const PAGES: { title: string; text: string }[] = [
  { title: 'Last steamer', text: 'The Hav\u00f8rna should have rounded the point on Tuesday. We lit lamps on the quay. On Thursday the ice had her, black against the fjord, and no one could reach her. When the frost has bitten for a week or so, a careful man on skis might.' },
  { title: 'The farm ledger', text: 'Sold: two cows, all the hay. Kept: flour in the stabbur. Mother still sets porridge on the step each night for the nisse. I laughed at her, until the morning there was a parcel where the bowl had been.' },
  { title: 'A hunter\u2019s advice', text: 'Wolves come in the dark and they come in numbers. They will not cross firelight, and a torch in the hand makes them think twice. Put a tree at your back. Kill two and the rest lose heart.' },
  { title: 'From the parish book', text: 'Four varder stand on the heights, as they have since the leidang. When one was lit the next would answer, and the whole coast knew. Eight logs and two lumps of resin apiece. It is said the winter itself draws back from them.' },
  { title: 'Foreman\u2019s note', text: 'Iron and coal in the same hill, God is good. Something else in the hill too. The men hear it walk on the sixth night, the ninth, the twelfth. It fears daylight, so in the dark time it fears nothing.' },
  { title: 'Child\u2019s drawing, with text', text: 'THIS IS THE TROLL. THIS IS PAPA. THIS IS THE FIRE. The troll does not like the fire. Papa says when the clock says morning it must go home or be a stone.' },
  { title: '\u00c1ilu\u2019s map, corner torn', text: 'Hot water rises in the north-east, under the fell, where snow never lies. Warm your hands there when you cross the high ground. The herd winters on the south plain. Take one, not ten.' },
  { title: 'Unsent letter', text: 'Kj\u00e6re Anna. The sun went on Friday. It comes back, they tell me, at noon on the fifteenth day after the first snow, for a few minutes, over the south ridge. We will all go out and stand in it. I mean to be there.' },
];

export interface Goal { id: string; title: string; hint: string; xp?: number }
export const GOALS: Goal[] = [
  { id: 'gather', title: 'Gather 4 sticks and 4 stones', hint: 'Branches and loose stones lie on the snow. Press E beside them.' },
  { id: 'axe', title: 'Craft a stone axe', hint: 'Open your pack with Tab and choose Craft.' },
  { id: 'fell', title: 'Fell a tree', hint: 'Hold the axe and strike. Mind which way it falls.' },
  { id: 'fire', title: 'Light a campfire', hint: 'Press B to build, then E to light it. Birch bark is your tinder.' },
  { id: 'drink', title: 'Melt snow and drink', hint: 'Stand by the lit fire and craft hot water. Then use it.' },
  { id: 'room', title: 'Raise a closed room', hint: 'Floor, walls on every side, a door, and a roof over each tile.' },
  { id: 'sleep', title: 'Sleep through a night', hint: 'A bedroll near a burning fire is enough.' },
  { id: 'bench', title: 'Build a workbench', hint: 'It opens planks, clothing, bows and skis.' },
  { id: 'hunt', title: 'Bring down game or land a fish', hint: 'Hares and reindeer bolt when you run. Walk, or use a bow. Snares work while you sleep.' },
  { id: 'clothes', title: 'Wear 12\u00b0 of warm clothing', hint: 'Hides, cloth and pelts at the workbench. The dark time is far colder than today.' },
  { id: 'hearth', title: 'Build a hearth indoors', hint: 'It warms the whole room and lasts until morning.' },
  { id: 'kos', title: 'Reach 40 kos in one room', hint: 'Rugs, candles, painted cupboards. A cosy home makes you hardier outside it.' },
  { id: 'ailu', title: 'Visit \u00c1ilu on the southern plain', hint: 'Follow the reindeer south. His fire never goes out.' },
  { id: 'varde', title: 'Light a varde', hint: 'Eight logs and two resin on a height. Each one pushes the winter back.' },
  { id: 'iron', title: 'Forge an iron tool', hint: 'Ore and coal lie by the old mine in the northern hills.' },
  { id: 'upgrade', title: 'Improve something you built', hint: 'Point at a wall, hearth or workbench and press U. Moss in the walls is a good start.' },
  { id: 'loft', title: 'Raise a second storey', hint: 'Stairs, then an upper floor on the walls you have. Climb up and go on building.' },
  { id: 'gear', title: 'Improve a weapon or a coat', hint: 'Stand by a workbench or forge, open your pack and choose Improve.' },
  { id: 'vardes', title: 'Light all four varder', hint: 'When all four answer each other, the coast will know someone lived.' },
  { id: 'sun', title: 'Live to see the sun return', hint: 'Noon on day 15.' },
];
export const PLAYER_COLORS = ['c8452f', '3f7fb5', 'd9a13a', '5a9a68', '8d62a8', 'd9d4c8'];
