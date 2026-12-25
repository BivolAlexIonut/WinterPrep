# Mørketid

A co-op survival game set in a Norwegian winter. Fell trees, build and furnish a log cabin, keep the fire alive, and be there when the sun comes back on day 15.

Top-down 3D in the browser: three.js and TypeScript, with every model, rig, animation and icon generated in Blender by the scripts in `tools/blender`.

## Download
**Windows:** `Morketid.exe` is a single file. Double-click it, no install needed. It plays solo, hosts camps and joins friends by address. Look for it on the [releases page](https://github.com/BivolAlexIonut/WinterPrep/releases) once one is published, or build it with `npm run exe`.

The file is not code-signed, so Windows SmartScreen warns the first time: choose **More info**, then **Run anyway**.

**Any system:** `npm run package` makes `release/Morketid.zip` with a browser version and a co-op server.

## Play from source

You need [Node.js](https://nodejs.org) 20 or newer.

```bash
npm install
```

```bash
npm start
```

Open http://localhost:8080. **Start a new winter** plays solo and saves in your browser. **Join the camp here** enters the server's shared world.

### Co-op
Start the server on one computer. It prints an address for friends on the same network. They open it, type a name and press **Join the camp here**. The world is saved to `saves/world.json`.

To play over the internet, forward the port or run the server on any host that supports Node and WebSockets.

| Option | Meaning |
|---|---|
| `npm start -- --port 9000` | Use another port |
| `npm start -- --diff cosy` | `cosy`, `normal` or `fimbul` (new worlds only) |
| `npm start -- --new` | Begin a new world. **This replaces the saved one** |
| `npm start -- --seed 7` | Choose the valley (new worlds only) |

## What is in it
- **Houses with storeys.** Stairs, upper floors, balconies, stone walls, tall windows, archways. Fourteen paints for walls, trim and most furniture, and a sign to name your camp.
- **Improvements.** Moss, wool or hide inside the walls, boards, shingles or stone outside, braces and iron bands. An oven, kettle and damper for the hearth. A vise, anvil and bellows for the workshop. Edges, grips, runes and linings for weapons and clothes.
- **Storage with a purpose.** Woodpile, stone bin, larder, weapon rack, wardrobe, and crates that take anything.
- **Wildlife that lives somewhere.** Twenty kinds, each with a few home ranges that empty when hunted and recover slowly. They smell you on the wind, and wolves follow your trail.
- **A husky**, if you have eight dried meats to trade.

## Controls
| Key | Action | Key | Action |
|---|---|---|---|
| WASD, Shift | Move, run | Tab | Pack and crafting |
| Mouse | Aim and use the held item | B, R | Build, turn the piece |
| E, F | Interact, second action | M, J | Map, journal |
| Space | Dodge | X | Skis on or off |
| 1 to 8 | Hotbar | Q, right-drag, wheel | Camera |
| C | Walk softly | Delete | Dismantle what you point at |
| U | Improve, paint or mend what you point at | P, T | While building: paint, storey above |

Touch controls appear automatically on phones and tablets.

## For developers
| Command | What it does |
|---|---|
| `npm run dev` | Unminified build with source maps, then the server |
| `npm test` | Rules, survival, networking and asset tests |
| `npm run typecheck` | TypeScript check |
| `npm run balance -- 7 normal` | An autopilot plays a whole winter |
| `npm run exe` | Build `release/Morketid.exe` (downloads Electron the first time) |
| `npm run package` | Build `release/Morketid.zip` (needs the `zip` command) |
| `npm run assets` | Rebuild all art. Needs Python 3.13 with `pip install bpy pillow numpy scipy scikit-image` |

- `src/shared`: world, rules and simulation, used by both browser and server
- `src/client`: rendering, input, interface, audio, networking
- `src/server`: the co-op server
- `desktop`: the Windows app shell
- `tools/blender`: the art, as code
- [docs/DESIGN.md](docs/DESIGN.md): how the game is meant to work
