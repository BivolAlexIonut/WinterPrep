# Mørketid in C++

Mørketid as it is developed now, in C++20 with SDL3, OpenGL 3.3 and Jolt Physics. No browser inside: one Windows program of about 40 MB. It grew out of the TypeScript version in `../src`, which stays as it was at 1.3.

## Build

Needs Node (to pack the assets, run `npm ci` once in the folder above), CMake 3.22+, Ninja and a C++20 compiler. SDL and Jolt are fetched and built by themselves.

```bash
cmake -G Ninja -B build && cmake --build build && ./build/morketid
```

The Windows program is made on Linux with `g++-mingw-w64-x86-64-posix`:

```bash
cmake -G Ninja -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake-mingw.cmake && cmake --build build-win
```

## Where things are

| Files | What they do |
| --- | --- |
| `src/world`, `state`, `sim`, `sim_act`, `sim_make`, `sim_items`, `sim_body`, `grow`, `wild`, `calendar`, `data`, `host` | The rules. No window, no drawing. The host's world is one class in five files: one step, what hands do, making, carrying, the body. |
| `src/camp` | The lost crew, errands, things that happen, the three old beasts. |
| `src/boss` | The great beasts: ritual, moves, phases, what they throw and leave. All of it from the `bosses` entries in `game.json`. |
| `src/physics` | Loose things, falling trees and limp bodies, moved by Jolt. Only looks: the rules never wait for it. |
| `src/actor` | Bodies: gaits that follow the speed, arms in layers, feet on the real ground, hair and tails that trail. |
| `src/game`, `view`, `render`, `shaders.h`, `gl`, `assets` | What the player's side knows and how it is drawn. |
| `src/draw2d`, `kit`, `ui`, `ui_*`, `guide` | The interface: one draw call, buttons and windows, the game's own windows by theme, the lessons. |
| `src/snow`, `winter` | How deep the snow lies, digging, melting, breaking ice, wounds, and who comes for them. |
| `src/hearth`, `viewfire`, `ui_fire` | Cooking by hand: how food browns and pots stick, what hangs over a fire, the close look with its little signs. |
| `src/viewland`, `legs` | Rings on water, tracks in the snow, what lies on each kind of ground; beasts that walk on many legs. |
| `src/home`, `viewhome` | The homestead: beds, sheds, mills, kilns, water in the house, feeding fires; dogs in harness and the sled. What each thing makes is in `game.json` (`work`, `herd`, `crops`). |
| `src/pointer`, `tools/rig/cursors.py` | The mouse pointer: an arrowhead of bone, a mitten that points or holds, and the tool that suits what lies under it. Drawn by the system, so it never lags. |
| `src/birds` | Birds: flocks that fly in, settle, feed, flutter, go up and settle again. |
| `src/trace.h` | Where friends and animals were, and when: evens out a line that hiccups. |
| `src/ui_need` | Search, what is still missing for a thing, where it comes from (read from the same tables the rules use), the rucksack page. |
| `src/ui_book` | The Book of the Valley: a page for every animal, written when the first is brought down, and one for every thing, with search. `View::show` turns the subject on the page. |
| `src/ui_saga`, `gear`, `viewboss` | The saga book and the forge; parts and runes seen on every weapon; beasts, warnings on the snow and the anvil close-up. |
| `src/audio` | Plays recorded takes from the bank: what a cue is made of (`data/sounds.json`), where it stands, what is in the way, how the place answers, beds of wind and fire, music in layers. |
| `assets/sounds`, `tools/sound` | The recordings, cut and levelled, and the workshop they came from. Who made them: `CREDITS-AUDIO.md`. |
| `src/app`, `title`, `main`, `net`, `serve`, `store` | Sessions, input, title and saves, co-op over TCP, the server without a window, settings. |
| `data/game.json` | All content: items, recipes, buildings, animals, skills, crew, errands. Edit it by hand. |
| `assets` | Models only this version has: people and animals on new skeletons, camping, new weapons. Made by `tools/rig` with Blender's Python module, packed by `tools/assets.mjs`. |
| `data/assets.bin` | Everything from `assets` and `../assets` in one file, packed by `tools/pack.mjs`. Not kept in git. |
| `third_party` | FDLIBM (sine and friends that give the same digits on every computer) and two stb headers. |

To change something, start in [CHANGING.md](CHANGING.md).

## Tests

- `rules_test data/game.json 12 4000` plays the rules without a window: is everything obtainable, do needs last as they should, do the crew find their beds, does a save come back the same, and does anything break under thousands of random orders.
- `morketid --script tests/smoke.txt --size 1280x720 --dir profile` (then `again.txt`, `crafts.txt`, `farm.txt`, `book.txt`, `north.txt`, `house.txt`, `roofs.txt`, `names.txt`, `wild.txt`; `join.txt` beside a running server) plays the finished program and takes pictures. `src/script.h` lists the instructions.

Saves, settings, maps and `log.txt` are in `%APPDATA%\Morketid-cpp` on Windows and `~/.local/share/Morketid-cpp` on Linux. Each winter is `w-<id>.json` with its map and picture beside it, and up to six autosaves `w-<id>.a0.json`…; `worlds.json` is the list. A winter from version 2.0 is taken over at the first start. Saves from the browser and Electron versions cannot be opened here.

Co-op: Esc, *Open the camp to friends*. Friends on the same network see the camp on their title screen; others type the address. The port is TCP 24816. `Morketid.exe --serve "Our winter" [--port n] [--seed n] [--diff cosy|normal|fimbul]` keeps a camp open without a window (`src/serve`). The whole guide is in the [main README](../README.md#playing-together-co-op).
