# Mørketid

A co-op survival game set in a Norwegian winter. Fell trees, build and furnish a log cabin, keep the fire alive, and be there when the sun comes back on day 15.

Top-down 3D in the browser: three.js and TypeScript, with every model, rig, animation and icon generated in Blender by the scripts in `tools/blender`.

## Download

Get `Morketid.zip` from the [releases page](https://github.com/BivolAlexIonut/WinterPrep/releases) once one is published, or build it with `npm install` and `npm run package`. Unzip it and double-click `Morketid.html`. Solo play needs no install.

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

## Controls
| Key | Action | Key | Action |
|---|---|---|---|
| WASD, Shift | Move, run | Tab | Pack and crafting |
| Mouse | Aim and use the held item | B, R | Build, turn the piece |
| E, F | Interact, second action | M, J | Map, journal |
| Space | Dodge | X | Skis on or off |
| 1 to 8 | Hotbar | Q, right-drag, wheel | Camera |
| C | Walk softly | Delete | Dismantle what you point at |

Touch controls appear automatically on phones and tablets.

## For developers
| Command | What it does |
|---|---|
| `npm run dev` | Unminified build with source maps, then the server |
| `npm test` | Rules, survival, networking and asset tests |
| `npm run typecheck` | TypeScript check |
| `npm run balance -- 7 normal` | An autopilot plays a whole winter |
| `npm run package` | Build `release/Morketid.zip` (needs the `zip` command) |
| `npm run assets` | Rebuild all art. Needs Python 3.13 with `pip install bpy pillow` |

- `src/shared`: world, rules and simulation, used by both browser and server
- `src/client`: rendering, input, interface, audio, networking
- `src/server`: the co-op server
- `tools/blender`: the art, as code
- [docs/DESIGN.md](docs/DESIGN.md): how the game is meant to work
