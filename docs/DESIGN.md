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
| **Kos** | Furniture and decoration score a room. Sitting there with a fire lit gives stamina, healing and cold resistance that you carry outside. | Decorating is a strategy |
| **Food** | Berries, snares, bow hunting, ice fishing with a tension minigame, drying rack, stews, coffee. | Several playstyles |
| **Weather** | Clear, cloud, snow, frost fog, blizzard, northern lights. Storms are announced and a barometer predicts them. | Warned, never cheated |
| **Skills** | Woodcraft, Hunting, Foraging, Building, Endurance grow through use. | Steady progress |

## Creatures
- **Hare, fox, reindeer** flee from noise. Walk softly, or use a bow.
- **Moose and bear** warn first, then charge.
- **Wolves** hunt at night in packs. They stay out of firelight, take turns, and crouch before they leap. Hitting one staggers it. Kill half and the rest run.
- **The troll** walks on the nights of days 6, 9 and 12. It breaks walls. A strong fire holds it at the edge of the light between charges, and torches hurt it most. Morning turns it to stone.
- **The nisse** leaves a gift if you set out porridge and leave it alone.
- **Day 8 is julaften.** Wolves keep the peace, and a yule tree brings presents.

## The valley (about 0.6 km²)
Fjord shore, birch bog, pine and deep spruce forest, a lake and river, high fells and a southern plain. Landmarks: a rorbu, an abandoned farm, a stave church, Áilu's Sami camp (trade and advice), the old mine, a bear den, a hot spring, burial mounds, the ice-locked *DS Havørna*, five runestones with permanent gifts, and eight torn pages that tell the story and hint at the rules.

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
- Resolution drops in small steps when frames take over 21 ms and returns when there is room. Players can switch this off.
- Shaders are compiled behind the loading screen, not during play.

## Balance
`npm run balance -- <seed> <cosy|normal|fimbul>` runs an autopilot that plays the whole winter through ordinary commands. Current target: a careful player usually wins on Nordic with damage to repair, and an unprepared one dies around the first troll night.
