# Mørketid in C++

The same game as the one in `../src`, written again in C++20 with SDL3 and OpenGL 3.3. No browser inside: one Windows program of about 25 MB.

## Build

Needs Node (to pack the assets, run `npm ci` once in the folder above), CMake 3.22+, Ninja and a C++20 compiler. SDL is fetched and built by itself.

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
| `src/world`, `state`, `sim`, `wild`, `calendar`, `data`, `host` | The rules. No window, no drawing. |
| `src/game`, `view`, `render`, `shaders.h`, `gl`, `assets` | What the player's side knows and how it is drawn. |
| `src/draw2d`, `kit`, `ui` | The interface: one draw call, buttons and windows, then the game's own windows. |
| `src/app`, `main`, `audio`, `net`, `store` | Title, sessions, input, synthesised sound, co-op over TCP, settings and saves. |
| `data/game.json` | All content tables, exported from the TypeScript version by `tools/export.mjs`. |
| `data/assets.bin` | Models, animations, textures, icons and fonts, packed from `../assets` by `tools/pack.mjs`. Not kept in git. |
| `third_party` | FDLIBM (sine and friends that give the same digits on every computer) and two stb headers. |

## Tests

- `node tests/parity.mjs build` plays the TypeScript rules and these with the same valleys, commands and dice, and compares every message. Run it after changing rules in either version.
- `morketid --script tests/smoke.txt --size 1280x720 --dir profile` plays the finished program and takes pictures. `src/script.h` lists the instructions.

Saves, settings, maps and `log.txt` are in `%APPDATA%\Morketid-cpp` on Windows and `~/.local/share/Morketid-cpp` on Linux. Saves from the browser and Electron versions cannot be opened here.

Co-op: Esc, *Open the camp to friends*. Friends on the same network see the camp on their title screen; others type the address. The port is TCP 24816.
