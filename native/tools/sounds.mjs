// All sounds in one file: "MKSN", the length of the table, the table, then every take as it is.
// assets/sounds/<name>.<take>.ogg is a take of a sound; data/sounds.json says how loud each is and what a cue is made of.
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
const dir = new URL('../assets/sounds/', import.meta.url), table = JSON.parse(readFileSync(new URL('../data/sounds.json', import.meta.url))), blobs = [], clips = {}; let at = 0;
for (const f of readdirSync(dir).filter(f => f.endsWith('.ogg')).sort()) {
  const [name] = f.split('.'), b = readFileSync(new URL(f, dir)), c = clips[name] ??= { t: [], ...(table.clips?.[name] ?? {}) };
  if (/^(bed|m|w)_/.test(name)) { c.s = 1; if (!name.startsWith('bed_')) c.m = 1; } c.t.push([at, b.length]); blobs.push(b); at += b.length;
}
const used = new Set(Object.values(table.cues).flatMap(c => (Array.isArray(c) ? c : c.l).map(l => l.c))); for (const u of used) if (!clips[u]) console.log('no sound', u); for (const c in clips) if (!clips[c].s && !used.has(c)) console.log('nobody asks for', c);
const json = Buffer.from(JSON.stringify({ clips, cues: table.cues, credits: table.credits ?? [] })), head = Buffer.alloc(8); head.write('MKSN'); head.writeUInt32LE(json.length, 4); writeFileSync(new URL('../data/sounds.bin', import.meta.url), Buffer.concat([head, json, ...blobs]));
console.log(`sounds.bin ${(at / 1048576).toFixed(1)} MB, ${Object.keys(clips).length} sounds, ${blobs.length} takes, ${Object.keys(table.cues).length} cues`);
