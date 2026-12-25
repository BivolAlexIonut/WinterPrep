/** Writes the game's tables (items, recipes, pieces, animals, survivors, skills, texts) for the C++ version,
 *  so both versions read the same data. Run with: node native/tools/export.mjs */
import * as D from '../../src/shared/data.ts'; import * as H from '../../src/shared/heroes.ts'; import fs from 'node:fs';
const out = { items: D.ITEMS, recipes: D.RECIPES, build: D.BUILD, cats: D.BUILD_CATS, nodes: D.NODES, mobs: D.MOBS, troll: D.TROLL, loot: D.LOOT, trades: D.TRADES, runes: D.RUNES, pages: D.PAGES, goals: D.GOALS, colors: D.PLAYER_COLORS, upg: D.UPG, mods: D.MODS, paints: D.PAINTS, habitats: D.HABITATS,
  heroes: H.HEROES, plain: H.PLAIN, branches: H.BRANCHES, perks: H.PERKS, dyes: H.DYES, patterns: H.PATTERNS, hairs: H.HAIRS };
fs.writeFileSync('native/data/game.json', JSON.stringify(out)); console.log('native/data/game.json', fs.statSync('native/data/game.json').size);
