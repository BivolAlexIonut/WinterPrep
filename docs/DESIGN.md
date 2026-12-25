# Mørketid: design

A top-down 3D, open-world survival game for 1 to 8 players, set at 69° north. *Mørketid* is the Norwegian word for the weeks when the sun does not rise.

## The idea
The calendar is the antagonist. You land in late October. The noon sun sinks a little every day, is gone from day 6, and returns at **noon on day 15**. Everything you do is preparation for the dark in the middle.

- **Win:** be alive when the sun returns. Light all four *varder* (real Norwegian signal beacons) and a ship answers.
- **Afterwards:** the world stays open for as long as you like.
- One day is 10 minutes. Sleeping runs time 14 times faster, so a full winter takes about 2 hours.

## Core loop
1. Gather, chop, haul.
2. Build and heat a home.
3. Eat, drink, dress warmer.
4. Travel further for better tools, warmth and beacons.
5. Get home before dark.

## Systems
| System | How it works | Why it is fun |
|---|---|---|
| **Cold** | One number, "feels like": air temperature, wind, wetness, clothes, fire, shelter, movement and nearby friends. Below 8° you lose warmth, above it you gain. | One readable number, many ways to change it |
| **Fire** | Needs tinder, eats fuel, burns faster in frost and storms, leaves embers that relight. Closed rooms heat as a whole. | The chore that structures every day |
| **Trees** | Fall away from you, crush what is under them, leave real logs to carry. Two axes on one tree work faster. | Physical, a bit dangerous, better together |
| **Hauling** | Logs show on your back. A pulk sled carries 20 stacks. | Planning routes |
| **Snow** | Deep snow is slow. Your own footprints pack into fast trails until snow fills them. | You draw your own roads |
| **Skis** | Fast, faster downhill, and spread your weight on ice. | Travel becomes a pleasure |
| **Ice** | Thickness is simulated and grows all season. It groans, cracks, then breaks. | Opens the fjord and the shipwreck late |
| **Houses** | 2 m tiles, notched log walls, doors, windows. Turf roofs shape their own ridges and gables, and lift away when you step inside. | Fast to build, looks right |
| **Storeys** | Up to three. A stairwell joins floors into one room, so heat rises. Upper floors need a wall or post within two tiles, and fall when it is gone. | The house keeps growing with you |
| **Improvements** | Every piece has slots (inside, outside, frame, foot...) and one improvement per slot. One order can treat the whole house. Tools and clothes have slots of their own. | Old things stay worth caring for |
| **Paint** | Free, two coats: body and trim. Models carry a mask, so logs, frames and fabric recolour without new meshes. | Your house, not the default house |
| **Kos** | Furniture and decoration score a room. Sitting there with a fire lit gives stamina, healing and cold resistance that you carry outside. | Decorating is a strategy |
| **Food** | Berries, snares, bow hunting, ice fishing with a tension minigame, drying rack, stews, coffee. | Several playstyles |
| **Weather** | Clear, cloud, snow, frost fog, blizzard, northern lights. Storms are announced and a barometer predicts them. | Warned, never cheated |
| **Survivors** | Ten, in `src/shared/heroes.ts`. A survivor is a set of numbers (chop, hunger, scent...) plus a few flags, so rules read one total through `fxOf`. | Another winter plays differently |
| **Skill points** | All work earns experience. Each point costs a little more. Five branches, deeper skills open after 2, 4, 6 and 10 points. Skills use the same numbers as survivors. | You decide what the work taught you |
| **Clothes** | Main dye, trim dye and pattern are stored on the garment. Models carry a paint mask, the shader draws the pattern. | Recognise friends from above |
| **Compass** | An item. Without it there is only the map. Marks: home, pins, friends, lost pack. | Going far feels safe |
| **Falling** | Dropping more than 4.5 m down something too steep to walk hurts, 7 m on skis. | Cliffs are terrain, not scenery |

## Creatures
**Where they are.** Each kind has home ranges placed from the seed with a handful of animals. A range wakes only when someone comes near, never more than seven animals at once, with quiet minutes in between. Kills are counted, and an emptied range takes days to recover. After a long quiet spell a shy herd drifts toward people. Difficulty scales how often animals appear, and when and how keenly wolves come: from the first evening on Nordic and Fimbul, the second on Koselig.

**What they notice.** Sight, noise and scent fill one awareness meter: calm, alert (head up, looking at you), then flight or attack. Scent rides the wind, so approach from downwind. Raw meat, fish and wounds make you smell stronger. Spruce balm and a hot bath hide you. Your trail in the snow keeps your scent until it ages or snow covers it.

**How they move.** Heading, turning and pace change gradually, feelers bend the path round obstacles, and the gait shown follows the real speed. A clip plays for at least a third of a second. `tests/wild.test.ts` measures this.

- **Hare, foxes, roe deer, reindeer, stoat, ptarmigan, raven** flee. Foxes and ravens steal unguarded food.
- **Moose, musk ox, bear, walrus** warn first, then charge, and give up if you leave.
- **Seals and otters** slip into their hole. Harpoons are made for them.
- **Lynx** avoids you. **Wolverine** robs drying racks and stands its ground.
- **Wolves** come up your scent in single file, fan out, and hold a loose ring. One or two attack at a time, from behind if they can, then run through and out. The pack shares one courage value: fire, walls, torches and losses lower it, wounds and meat raise it. At zero they leave. Meat on the snow distracts them.
- **The polar bear** arrives with the ice from day 5. It does not circle, and it claws at walls, so strong walls matter.
- **The husky** (from Áilu) follows, warns of what it smells, and bites back. It can be hurt but not killed.
- **The troll** walks on the nights of days 6, 9 and 12. It breaks walls. A strong fire holds it at the edge of the light between charges, and torches hurt it most. Morning turns it to stone.
- **The nisse** leaves a gift if you set out porridge and leave it alone.
- **Day 8 is julaften.** Wolves keep the peace, and a yule tree brings presents.

## The valley (about 0.6 km²)
Every new winter gets a new seed (`src/shared/worldgen.ts`). The order is: water first (coast, fjord arms, lake, tarn, river), then rock (warped noise, ridges, terraced cliffs, a rim), then landmarks that each score places for themselves, then trails by cheapest path, cut into the slope, then plants by height, wetness and shelter. A check walks the finished valley from the beach; if a landmark cannot be reached, other sites are drawn. Saves from before 1.3 keep the first valley (`gen` 1).

Fjord shore, birch bog, pine and deep spruce forest, a lake, a tarn and a river, cliffs, high fells with a glacier, and a plateau. Landmarks: a rorbu, a lighthouse, a mountain dairy, a stone ring, three overhangs that keep out the storm, an abandoned farm, a stave church, Áilu's Sami camp (trade and advice), the old mine, a bear den, a hot spring, burial mounds, the ice-locked *DS Havørna*, five runestones with permanent gifts, and eight torn pages that tell the story and hint at the rules.

## Co-op
The simulation in `src/shared` has no graphics code. It runs in the browser for solo, in a host's browser on a shared claude.ai page, or in Node. Players predict their own movement; everything else is decided by the host. Friends share warmth by standing close, revive each other within a minute, and must all sleep to skip the night.

## Look
- **Models** are Blender scripts: eased edges, area-weighted normals, baked ambient occlusion and metric UVs. People and animals are sculpted from blended volumes, so joints bend softly.
- **Materials** come from one sheet of 19 procedural tiles (bark, wood, knit, fur, stone and so on). Each face picks a tile, which keeps the whole scene to a few shaders.
- **Foliage** uses sprigs modelled and rendered in Blender as alpha cards. Fur is drawn in 5 to 9 thin shells, fewer when the camera is far.
- **Snow, wind, northern lights and the see-through cone** are applied in the shaders, so they react live.

## Performance rules
- Only trees inside the camera's view, plus those casting shadows into it, are drawn.
- Everything static is instanced. Budget: under 200 draw calls and 700k triangles in the worst scene on Medium.
- Frames are capped at 60 by default (Settings), 20 behind a menu and 15 when another window is in front.
- Trees keep half their sprigs beyond about 15 m. Fur layers are instances of one patch of skin. Animals are unpacked when the first of their kind comes near.
- Icons share one blob address. Menus count nearby storage once, not once per recipe.
- Resolution drops in small steps when frames take over 21 ms and returns when there is room. Players can switch this off.
- Shaders are compiled behind the loading screen, not during play.

## Balance
`npm run balance -- <seed> <cosy|normal|fimbul>` runs an autopilot that plays the whole winter through ordinary commands. Current target: a careful player usually wins on Nordic with damage to repair, and an unprepared one dies around the first troll night.
