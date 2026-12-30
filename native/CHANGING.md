# Changing things

Where to go for the usual kinds of change, and what checks them.

| To change | Go to |
| --- | --- |
| How much a thing costs, weighs, warms or hurts; new items, recipes, buildings, animals | `data/game.json`. No code. `rules_test … content` tells you if something cannot be made or found. |
| A new improvement for a tool, a garment or skis | `mods` in `game.json`: `on` (what it fits), `slot` (only one per slot), `need`, `cost`, `at`, and numbers from `struct Mod` in `src/data.h`. A model called `sk_<id>` is drawn on skis by itself, a picture called `m_<id>` is used in the window. |
| A new improvement for a building, a chest or a sled | `upg` in `game.json`: `for`, `slot`, `need`, `cost`, `inv`, `glide`, `model`. |
| Clothes that do more together | `kits` in `game.json`: the pieces, how many it takes, and `fx`. |
| What a plan for the house does | `src/grow.cpp`: one list of plans (`GROWS`) and one function (`grow`). The ghost and the host both use it. |
| Warmth, hunger, sleep, water, wounds | `src/sim_body.cpp` |
| Blows, shots, tools, what E does | `src/sim_act.cpp` |
| Crafting, building, improving | `src/sim_make.cpp` |
| Slots, chests, eating, trading | `src/sim_items.cpp` |
| Weather and seasons / how deep the snow lies | `src/calendar.cpp` / `src/snow.cpp` |
| Animals / the great beasts | `src/wild.cpp` / `src/boss.cpp` |
| Movement on foot, skis and sled | `src/game.cpp` (`move`, `sledge`); the host only checks it |
| A window | `src/ui_*.cpp`, by theme; `Ui::frame` in `src/ui.cpp` says which one is open |
| Keys and hands | `src/app_hands.cpp` |
| What stands where in the picture | `src/view*.cpp`; what a frame costs is in `Pools::draw` and `Renderer::draw` in `src/render.cpp` |
| Models | `tools/rig/*.py` (Blender's Python module), then `tools/assets.mjs --pack-only` and `tools/pack.mjs` |
| How a surface looks: wood, stone, bark, snow, the kinds of ground | `tools/rig/photos.py` picks the photograph for each layer and says how strong its colour and relief are; `calm()` in `src/assets.cpp` how much of a model's own colour is left; `G_LIT_FS` and `G_GROUND_FS` in `src/shaders.h` how layers are laid on each other |
| Trees, stones, the sprigs on the trees | `tools/rig/trees.py`, `stone.py`, `sprigs.py` |
| Roofs | the shape for any plan in `src/roof.cpp`, the picture in `src/viewroof.cpp` |
| Pipes, chimneys, hoods | `flue` of a building in `game.json`: kind (1 pipe, 2 stone, 3 hood), right, front, height, width; the pieces in `tools/rig/flue.py` |
| Sounds | `data/sounds.json`, see `tools/sound/README.md` |

What the parts of a split file share is in `<name>_in.h` (`sim_in.h`, `ui_in.h`, `app_in.h`, `view_in.h`).

## Before and after

```bash
clang-format -i --style=file src/*.cpp src/*.h tests/*.cpp
```

```bash
./build/rules_test data/game.json 8 3000 growing
```

The last word picks one group: `content`, `cold`, `storms`, `growing`, `roofs`, `outfit`, `pace`, `needs`, `bosses`, `saves`, `fuzz` and more, see the end of `tests/rules_test.cpp`. Without it everything runs.

Is it slower? On a machine without a graphics card set `MORKETID_PLAIN=1` before you measure: such a machine unpacks compressed surfaces slowly, a real card does it for nothing. A script with the line `bench` prints triangles, calls and milliseconds for every part of a picture, `hitches` the longest wait for a new creature, and `rules_test … pace` the slowest step of the rules. Measure before, change one thing, measure again, and compare two pictures.

What a player's computer predicts and what the host decides must agree: a rule that both need belongs in the `rules` library (see `CMakeLists.txt`) and is called from both.
