# Mørketid

A co-op survival game set in a Norwegian winter. Fell trees, build and furnish a log cabin, keep the fire alive, and be there when the sun comes back on day 15.

Top-down 3D in the browser: three.js and TypeScript, with every model, rig, animation and icon generated in Blender by the scripts in `tools/blender`.

## Download
**The game as it is now (2.13, C++):** one program, `Morketid.exe`, for Windows 10 and 11 with a graphics card that knows OpenGL 3.3. Take it from the [releases page](https://github.com/BivolAlexIonut/WinterPrep/releases). For the very latest build, open the newest green run of [C++ version](https://github.com/BivolAlexIonut/WinterPrep/actions/workflows/native.yml?query=branch%3Amain+is%3Asuccess), scroll down to **Artifacts** and take **Morketid-Cpp-Windows** (GitHub asks you to be signed in). Unzip it and double-click.

**The browser version (1.3):** the rest of this section.

**Windows:** `Morketid.exe` is a single file. Double-click it, no install needed. It plays solo, hosts camps and joins friends by address. Build it with `npm run exe`.

The file is not code-signed, so Windows SmartScreen warns the first time: choose **More info**, then **Run anyway**.

**Any system:** `npm run package` makes `release/Morketid.zip` with a browser version and a co-op server.

### C++ version

`native/` is where the game is developed now (2.13): C++ with SDL3, OpenGL and Jolt Physics, no browser inside, one program of about 110 MB. On top of the 1.3 game it has expeditions with tents and camp stoves, more weapons, a crew to rescue, errands, events, twenty-one great beasts called by ritual and eleven that roam, some of them as big as hills, lakes one can swim in for as long as one stands the cold, mires, rock, old pasture and burnt forest under the snow, twenty-five more kinds of animal whose tracks can be followed, snow that piles up in storms, has to be dug and sinks again in the thaw, a homestead with beds under glass, hens, goats, a mill, a water saw, a charcoal kiln, stoves that feed themselves and water in the house, a dog sled behind your own huskies, houses that stand on hillsides on walls and steps of stone they lay themselves, copper, tin, silver, soapstone, clay and flint in the rocks and the old ways of working them into cups, bowls, blades and jewellery, a book where every animal you bring down and every thing there is has its own page, ice that breaks under you and lets you climb out, game that bleeds, fires you tend and cook over with your own hands, and hunters that come for the blood or for the meat on your rack, sound made from recordings of the real things and music played by recorded instruments ([who recorded them](native/CREDITS-AUDIO.md), [who photographed the surfaces](native/CREDITS-TEXTURES.md)), saunas you sit in and throw water in, a quiver that holds as many arrows as you can make, clothes in ten layers that do more when they belong together, skis with waxed soles, steel edges and jumps, sleds and chests that are made larger, whole rooms, storeys, towers and verandas added to a house that already stands under roofs that always meet, chimneys, pipes and hoods that build themselves over every fire, fences with gates, chests and crates that bear the names you give them, a mouse pointer of bone and a mitten that takes hold of things, wood, stone, bark and ground made from photographs ([Poly Haven](https://polyhaven.com), CC0), axes and hammers that fly back to your hand, a saga book, runes, tempering and engraving at the forge, a skill web, several saves and an interactive tutorial. It is built by the *C++ version* workflow, see [native/README.md](native/README.md). It keeps its own saves, so both versions can be installed side by side.

## Playing together (co-op)

This is for the C++ version, `Morketid.exe`. Up to twelve friends can connect to one camp. Everybody needs **the same version** of the game.

One computer keeps the winter: the **host**. The others connect to it. You can host in two ways.

### 1. Host while you play

1. The host starts the game and opens a winter, new or old.
2. Press **Esc**, then **Open the camp to friends**. The game shows the address, for example `192.168.1.20`.
3. Friends start the game. **On the same home network** the camp appears by itself on their title screen, under *Join a friend's camp*: click it.
4. If it does not appear, they type the address in the box there and press **Join**.
5. Everybody chooses a survivor, and the game begins in the same valley.

When the host leaves, the camp closes for everyone. The winter is saved on the host's computer, with everybody's things in it. While the camp is open the game does not pause, and going back to an earlier moment is switched off.

### 2. Host a server without playing

The same program can keep a camp open with no window and no graphics. Press the Windows key, type `cmd`, press Enter, go to the folder where the game is and type:

```bat
Morketid.exe --serve "Our winter"
```

A black window opens and lists the addresses. Leave it open. Anybody can come and go, you too: on the server's own computer join `127.0.0.1`. Time stands still while nobody is there.

It uses the same shelf as the game. A name that exists opens that winter, a new name begins a new one, so you can move a winter you already play onto the server. Do not open the same winter in the game while its server runs.

| Option | Meaning |
|---|---|
| `--port 24900` | Use another port. Friends then type `address:24900` |
| `--diff cosy` | `cosy`, `normal` or `fimbul` (new winters only) |
| `--seed 7` | Choose the valley (new winters only) |

In the black window you can type `who`, `save`, `say Supper is ready` and `stop`. It also saves by itself every minute and when somebody leaves.

### Over the internet

Home addresses such as `192.168.…` only work inside your home. Choose one:

- **The easy way: Tailscale.** Everybody installs [Tailscale](https://tailscale.com/download) (it is free for this) and signs in. The host shares their computer with the friends from the Tailscale admin page. Friends type the host's Tailscale address, it starts with `100.`. Nothing to set on the router. Radmin VPN and ZeroTier work the same way.
- **Port forwarding.** In your router, forward **TCP port 24816** to the host's computer. Friends type your public address (search the web for "what is my ip"). This does not work if your provider shares one address between several homes. Then use Tailscale.

### When it does not connect

| What you see | What to do |
|---|---|
| Windows asks about the firewall | Allow **private networks**. If you pressed Cancel: Windows Security → Firewall → *Allow an app* → `Morketid.exe` |
| *The camp did not answer* | Check that the camp is open, the address is right, and the firewall lets it through |
| *This camp runs another version of the game* | Everybody takes the same `Morketid.exe` |
| *You are already in this camp* | Each player needs their own computer, or their own folder: `Morketid.exe --dir second` |
| The address ends in `:24817` | The usual port was taken. Type the number too |

## Play from source

You need [Node.js](https://nodejs.org) 20 or newer.

```bash
npm install
```

```bash
npm start
```

Open http://localhost:8080. **Start a new winter** plays solo and saves in your browser. **Join the camp here** enters the server's shared world.

### Co-op in the browser version
Start the server on one computer. It prints an address for friends on the same network. They open it, type a name and press **Join the camp here**. The world is saved to `saves/world.json`.

To play over the internet, forward the port or run the server on any host that supports Node and WebSockets.

| Option | Meaning |
|---|---|
| `npm start -- --port 9000` | Use another port |
| `npm start -- --diff cosy` | `cosy`, `normal` or `fimbul` (new worlds only) |
| `npm start -- --new` | Begin a new world. **This replaces the saved one** |
| `npm start -- --seed 7` | Choose the valley (new worlds only) |

## What is in it
- **Ten survivors.** A giant smith, a tiny messenger, a lighthouse keeper, a cook, a seer, a girl raised by wolves and more. Each is built differently, starts with other things, and has real strengths and a real weakness.
- **A new valley every winter.** Fjord arms, massifs with cliffs and ledges, a glacier, a lake and river, a high plateau. Every landmark has a trail to it. Type a valley number to share one with a friend.
- **Skill points.** Whatever you do earns experience. Spend the points in five branches with 35 skills, and take them back once a day.
- **Your own clothes.** Twenty dyes, a trim colour and eight knitted patterns for hats, coats, mittens, boots, scarf and pack.
- **Compass and map pins.** The dial points to home, friends, a lost pack and every place you marked.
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
| K | Skills | O | Dye clothes |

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
