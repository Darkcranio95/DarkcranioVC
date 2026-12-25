<img src="logo.png" alt="reVC logo" width="200">

# DarkcranioVC

A modded build of [reVC](https://github.com/AltronMaxX/reVC), the reverse-engineered source code of GTA Vice City.
Smarter traffic, pedestrians and police, new street events, more climbing and swimming, and longer view distances.

Based on [AltronMaxX/reVC](https://github.com/AltronMaxX/reVC), branch `miami`, commit [`774669e5`](https://github.com/AltronMaxX/reVC/commit/774669e50e487ad377e3294b0a46c7f180926219), with fixes ported from other forks. See [Sources and credits](#sources-and-credits).

You **must** own [a copy of GTA Vice City](https://store.steampowered.com/app/12110/Grand_Theft_Auto_Vice_City/).
This fork is developed and played on **Windows with D3D9**. The other platforms of reVC (OpenGL, WebGPU, Linux, FreeBSD) are still in the code, but the changes here are not tested on them.

## Contents

- [What's new in this fork](#whats-new-in-this-fork)
- [Settings](#settings)
- [Optional files](#optional-files)
- [Inherited from reVC](#inherited-from-revc)
- [Installing and building](#installing-and-building)
- [Modding](#modding)
- [Sources and credits](#sources-and-credits)
- [License](#license)

## What's new in this fork

### Traffic
- Drivers steer round obstacles, back up when there is no way through, and make room for each other.
- They know why they stand: in line at a red light they wait, behind an abandoned car they react in about a second.
- Cars take turns at junctions instead of blocking them.
- Breakdowns, traffic stops, and taxis that pull over for people hailing them.
- Tow trucks collect crashed and abandoned cars.
- 1.5x more traffic, more different car models at once, and stuck cars no longer vanish right behind you.
- Fixes for bugs in the original road code, such as cars sent to a random place or to the wrong side of the street.

### Pedestrians
- They find their way round walls, objects, cars and each other, and round whole blocks if needed.
- They look for cars before crossing, wait at red lights, and hurry when the light changes.
- Ambulance crews reach their patients, chasers no longer get stuck on walls.
- People panic, call the police as witnesses, take shelter from rain, and get out after being rammed.
- Queues at the club, a busier beach by day, crowds around crashes.

### Police
- They only know where they last saw you, and search from there.
- Break their sight for 30 seconds and one to three stars are forgotten. New clothes and another car help too.
- In a chase they follow your track or take the streets. They only drive straight at you when the way is open.
- Smarter roadblocks and officers who try to cut you off.

### Street life
- Muggings, car thefts, police chases and accidents that happen without you.
- **Crew:** hire up to 8 gang members for $500 each. They follow, fight and ride with you.
- **Hurricane:** a rare storm with strong gusts, lightning, flying litter and power cuts.
- **Turf war:** optional, off by default.

### Player
- Climb sideways along ledges and around corners, with smoother and higher climbing.
- Climb out of the water onto ledges.
- Sprint 1.5x longer, on foot and while swimming.
- A harder hit is needed to throw you off a bike, and planes and helicopters can fly higher.
- Climbing tips in the first tutorial.

### Camera, controls and screenshots
- Free camera with two styles: VC (follows like the original when you don't steer it) and SA.
- DualShock 4 and DualSense read directly, without extra software.
- Screenshot with <kbd>PrintScreen</kbd>, or by holding Share / View on a gamepad. Saved as PNG in `userfiles\screenshots`, with a postcard animation.

### Graphics
- 2.75x draw distance, with larger limits so nothing goes missing when you turn.
- Real shadows for pedestrians.
- Street lights visible from 4x as far, litter farther away.
- Better rain and water, and thinner top border in cutscenes on wide screens.
- Fix for antialiasing changes failing in fullscreen.

### Menu and interface
- Picture main menu with fades and a **Continue** entry.
- **Extras** page and a **Mods** shortcut in the options.
- Station logos on screen when you change the radio.
- Random loading screens, with a progress bar and music.
- **Hungarian** language with its own font, translated by Darkcranio95. **Not finished:** only there for debugging, not meant for playing yet.

## Settings

Everything is saved in `reVC.ini`, next to the game.

| Where | What |
|---|---|
| Options → Extras | Screen droplets, Swimming, Climbing, Police sight, Smarter AI |
| `[Features]` | `CopSight`, `SmartAI`, `Swimming`, `Climbing` |
| `[Display]` | `FreeCam`, `FreeCamStyleSA` |
| `[SmartAI]` | one switch for each AI feature, see below |

`SmartAI = 0` under `[Features]` turns all of the new AI off. Single switches in `[SmartAI]` (1 = on, 0 = off):

| Group | Switches |
|---|---|
| Traffic | `SmartDriving`, `Breakdowns`, `TrafficStops`, `TaxiPickups`, `Towing`, `Accidents`, `RoadRage`, `ScaredDrivers` |
| Pedestrians | `SmartWalking`, `Panic`, `Witnesses`, `Wounded`, `CityRoutines` |
| Police | `Intercept`, `SmartRoadblocks`, `WantedDescription` |
| Fights and crime | `AmbientCrime`, `GangBackup`, `Surround`, `Cover`, `TurfWar` (off by default) |
| Other | `Crew`, `CrewLog` (off by default), `Hurricane` |

`CrewKey` is the key for hiring (default <kbd>G</kbd>): hold it next to a gang member to hire him, tap it to make the crew wait or follow, hold it to send them away. On a gamepad: L1 + D-pad up.

**Debug menu:** <kbd>Ctrl</kbd>+<kbd>M</kbd>. The *Spawn* page starts accidents, breakdowns, traffic stops and taxi pickups, switches smart driving and walking on and off, and writes `carcheck.txt` about the cars around you. *Time & Weather* starts and stops the hurricane.

## Optional files

The game runs without these. It then falls back to the original look, or leaves the feature out. Files without a folder in `gamefiles` below are not part of the repository.

| File in the game folder | Used for |
|---|---|
| `towtruck\towtruck.dff`, `.txd`, `.col` | tow trucks (in `gamefiles/towtruck`) |
| `anim\ped.ifp` | climbing around corners (in `gamefiles/anim`) |
| `TEXT\hungarian.gxt`, `TEXT\fonts_hun.ini` | Hungarian language, unfinished, for debugging only (in `gamefiles/TEXT`) |
| `models\fonts_hun.txd` | Hungarian letters ő and ű in the game font |
| `txd\main.txd` | picture main menu |
| `txd\screenshot_frame.png` | postcard frame for screenshots |

## Inherited from reVC

These come from the projects listed under [Sources and credits](#sources-and-credits). Many can be changed in `src/core/config.h`.

- WebGPU rendering backend (Vulkan, OpenGL, Direct3D 12)
- From ViceExtended: free aim, first person mode, crouching, climbing, swimming, improved menu and input
- High-FPS physics fixes
- Widescreen support, PS2 and Xbox rendering options, rotatable camera
- XInput controllers, controller configuration menu
- No loading screens between islands, autosave after missions, skippable phone calls
- Resource Mod Loader for Windows and Linux
- Ukrainian localisation by Andrulko
- Discord Rich Presence
- Debug menu and debug camera (<kbd>Ctrl</kbd>+<kbd>B</kbd>)
- Loads models and textures from other platforms

## Installing and building

There is no ready-made build, so you compile it yourself. You need Visual Studio 2026 and the [DirectX 9 SDK (June 2010)](https://archive.org/details/dxsdk_jun10).

1. Clone the repository with its submodules. It is private, so you need access:
   ```
   git clone --recursive -b miami https://github.com/Darkcranio95/DarkcranioVC.git
   ```
2. Optional: set the environment variable `GTA_VC_RE_DIR` to your Vice City folder. The finished `reVC.exe` is then copied there.
3. Run `premake-vs2026.cmd` in the root folder.
4. Open `build/reVC.sln`, choose a **D3D9** platform and compile.
5. Copy the contents of `gamefiles` into your Vice City folder. Keep a backup of the files it replaces.
6. Start `reVC.exe`.

Run premake again whenever a new `.cpp` file is added. For OpenAL builds see [Running OpenAL build on Windows](https://github.com/AltronMaxX/reVC/wiki/Running-OpenAL-build-on-Windows), for Linux see [Building on Linux](https://github.com/AltronMaxX/reVC/wiki/Building-on-Linux).

## Modding

Put each mod in its own folder inside `modloader/`, next to the game.

- [Quick start for bundled builds](docs/en/BundledMods.md)
- [Mod Loader: installation, formats, build instructions](docs/en/ModLoader.md)
- [Experimental Legacy ASI: setup and limitations](docs/en/LegacyASI.md)
- [Results for tested mods](docs/en/ModCompatibility.md)

Models, textures, handling and scripts work mostly as in the original game. CLEO is not supported.

## Sources and credits

**This fork is built on**

| Project | What it gave |
|---|---|
| [AltronMaxX/reVC](https://github.com/AltronMaxX/reVC) | direct base of this fork |
| [GTAmodding/re3](https://github.com/GTAmodding/re3) | the original re3 / reVC project. The repository was taken down, the link may not work |
| [aap/librw](https://github.com/aap/librw) | rendering engine that replaces RenderWare |

**Code ported into this fork**

| Project | What was taken |
|---|---|
| [Ogstra/reVC](https://github.com/Ogstra/reVC) | free camera, high-FPS and frame pacing fixes, radio button fix, PlayStation controller support, fullscreen antialiasing fix |
| [Photosounder/ViceCity](https://github.com/Photosounder/ViceCity) by Michel Rouzic | staying put on moving vehicles (off by default, `PED_VEHICLE_GLUE` in `config.h`), pedestrian spawning, far-away vehicles, water, weather and vehicle fixes. Marked `rouz edit` in the code |

**Models and translation**

| Work | Author |
|---|---|
| [[MVL] Walton Tow Truck](https://libertycity.net/files/gta-vice-city/60839-mvl-walton-tow-truck.html), the tow truck model | R* (Rockstar Games) and МакМиллан, uploaded to LibertyCity by Fuze |
| Hungarian translation (unfinished) | [Darkcranio95](https://github.com/Darkcranio95) |

**Used by the base project**

| Project | What it gave |
|---|---|
| [x87/gta-extended-2025](https://github.com/x87/gta-extended-2025) (ViceExtended) | free aim, first person, crouching, climbing, swimming |
| [AltronMaxX/reVC-gamefiles](https://github.com/AltronMaxX/reVC-gamefiles) | game file fixes |
| [xiph/ogg](https://github.com/xiph/ogg), [xiph/opus](https://github.com/xiph/opus), [xiph/opusfile](https://github.com/xiph/opusfile) | audio |
| [glfw/glfw](https://github.com/glfw/glfw) | window and input in OpenGL and WebGPU builds |

[mrxenginner/reVC](https://github.com/mrxenginner/reVC) was used for comparison and testing.

## License

The authors of reVC did not give the code a license. They ask that it is only used for educational, documentation and modding purposes, not commercially, and that derivative work stays open source and gives proper credit. The same applies here.

This is an unofficial fan project, not connected to Rockstar Games or Take-Two Interactive. Please support them by buying the game.
