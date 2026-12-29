<p align="center">
  <img src="docs/images/banner.png" alt="Super Mario Odyssey, recompiled for the PS4. Unofficial fan port." width="100%">
</p>

<p align="center">
  <a href="https://github.com/iHaiDeeZ/Super-Mario-Odyssey-PS4/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/iHaiDeeZ/Super-Mario-Odyssey-PS4?label=release&color=ffc95c"></a>
  <img alt="PS4 homebrew" src="https://img.shields.io/badge/PS4-homebrew-1f5fd6">
  <img alt="Switch recomp" src="https://img.shields.io/badge/Switch-static%20recomp-e4302b">
  <img alt="Vulkan on Mesa RADV" src="https://img.shields.io/badge/Vulkan-Mesa%20RADV-d64545">
  <a href="LICENSE"><img alt="MIT" src="https://img.shields.io/badge/license-MIT-ffd28a"></a>
</p>

<h3 align="center">Super Mario Odyssey, recompiled to run natively on the PS4.</h3>

<p align="center">
  <a href="https://github.com/iHaiDeeZ/Super-Mario-Odyssey-PS4/releases/latest"><b>⬇ Get the latest release</b></a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#the-quick-menu">Quick menu</a> ·
  <a href="#faq">FAQ</a> ·
  <a href="CREDITS.md">Credits</a>
</p>

---

## Overview

This port brings the Switch version of **Super Mario Odyssey** (1.4.1) to jailbroken PS4 consoles. There's no emulator:
the game's ARM64 code is translated to C ahead of time on your PC and compiled for the PS4's CPU. Its NVN graphics are
replayed on Vulkan through Mesa's RADV driver, adapted to the PS4's AMD GPU.

It installs as one app on the home screen, with the whole game inside, and plays with a DualShock 4. **L3 + R3** opens a
quick menu for the resolution, upscaling, the frame counter and diagnostics.

**You bring your own game.** Nothing copyrighted is in this repository or its releases: no game code, art, shaders or
keys. The package you build holds code and data from your own copy, so it's for your console only.

## Highlights

**The whole game, natively**
- All three of the game's modules recompiled ahead of time for the PS4's Jaguar cores: no interpreter, no JIT.
- The hottest functions run as native routines instead of their translated code, each compared with it on random input.
- Cutscene movies (H.264) decoded on the PS4's CPU, and the game's sound through the PS4's audio output.
- The game's own saves, kept in `/data/SMOX29172/save` across updates.

**Made for the DualShock 4**
- Menus and hints show PS4 buttons, drawn into the game's own fonts and textures on your PC, or the Switch's if you
  prefer.
- Motion controls with the controller's own sensors.
- Two players, each with their own controller and PS4 user.

**Made for the PS4's hardware**
- Every shader is found in the game's files and translated on your PC, because the PS4 has no translator. Nobody has to
  play through the game first to collect them.
- Render pipelines are compiled on the PC with the PS4 driver's own compiler, and the console prepares those of an area
  while it loads.
- Files are read ahead in the order the game asks for them, kingdom by kingdom.
- One package with everything in it: nothing to copy beside it.

**Sharp and smooth**
- Drawn at the game's own size for a docked Switch, **1600x900**, or at 1280x720, and scaled to the TV's 1080p: bilinear,
  or **AMD FSR 1** with adjustable sharpness.
- Experimental frame generation after **AMD FSR 3**, off by default.
- A frame counter: frames a second, or frame times with a graph.

**When something goes wrong**
- A log for every session, plus crash and freeze reports.
- **Touchpad + R3** saves a whole frame, with everything needed to replay it on a PC.

## Status

| | |
|---|---|
| Boots, menus, cutscenes, movies, saves, sound, levels | yes |
| Frame rate (v00.08, PS4 Pro with Boost Mode, docked mode) | 59.8 fps on average over a 47-minute session; below 55 fps in 31 of its 2,814 seconds |
| Stability | no crash in the 12 logged sessions since v00.04, about four hours in all; the longest was 89 minutes, part of it idle |
| Metro Kingdom | the game's heaviest place: players reported about 45 fps with older versions. v00.08 needs about 30% less time for its drawing and 22% less for the game's code, **measured on a PC**. It hasn't been measured there on a console yet |
| Two players | works in the Linux build; not tried on a console yet |
| Motion controls | the sensors reach the game on the PS4; the single moves haven't been checked one by one |
| Not there | vibration, amiibo, online features, the Switch's album |
| Tested on | one PS4 Pro with GoldHEN; the launch-model PS4 has not been tested |

## Getting started

**You need:** a jailbroken PS4 with **GoldHEN** and room for the game twice while it installs (about 13 GB); a PC with
16 GB of memory, about 30 GB of free disk and **WSL 2** (Ubuntu) or Linux; the **OpenOrbis** toolchain (PacBrew);
**[ps4-kit](https://github.com/iHaiDeeZ/ps4-kit)**; the **.NET 10 SDK**; and your **own** copy of Super Mario Odyssey,
version **1.4.1**, already extracted.

> **Note:** the releases are source only. There's no package to download and no one-click tool: this is for people who
> are used to building ports.

1. **Extract** the ExeFS, the RomFS and the control data of your copy, and name the three folders in
   `games/mario-odyssey/game.local.toml`.
2. **Set up** ps4-kit and its graphics driver with this port's patch.
3. **Check and translate** the game's code: `nx2j doctor`, `nx2j lift`, `nx2j images`.
4. **Make the shaders** from the game's files: `nx2j shaders engine index`, `records`, `misses`, `pack`.
5. **Prepare the pipelines** from one run of the Linux build, and compile them for the PS4.
6. **Build the package:** `nx2j library ps4` and `nx2j package`.
7. **Copy it** to `/data/pkg` over FTP and install it with GoldHEN's **Package Installer**.

Every step with its commands is in **[docs/BUILDING.md](docs/BUILDING.md)**.

> **Tip:** something that's drawn for the first time can appear a moment late. The console records what it had to
> prepare; the last step of the guide feeds that back into your next build.

**Updating:** build the newer version and install it on top of the old one. Your saves and settings stay.

## Controls

| DualShock 4 | Switch | In the game |
|---|---|---|
| Cross / Circle | A / B, or B / A on a console where Circle confirms | Jump |
| Triangle / Square | X / Y | Throw the cap |
| L2 / R2 | ZL / ZR | Crouch |
| L1 / R1 | L / R | |
| OPTIONS | + | Menu |
| Touchpad click | - | Map |
| Left / right stick, L3 / R3 | the same | |
| D-pad | the same | |
| Moving the controller | motion controls | Switched off in the quick menu, if you like |
| **L3 + R3** | | Open or close the quick menu |
| **Touchpad + R3** | | Capture a frame for a report |

**Two players:** choose *Two Players* in the pause menu. The second controller needs its own PS4 user: press its PS
button and pick one. Whoever started the game is player 1.

## The quick menu

**L3 + R3** while playing (again, **OPTIONS** or the back button, to close it). **L1 / R1** switch tabs, the D-pad or
the left stick moves and changes values. The game keeps running, though your pad doesn't reach it while the menu is
open. Settings are saved when the menu closes. Rows marked * apply at the next start. The defaults are in bold.

| Tab | Row | Choices |
|---|---|---|
| Video | Render mode * | Handheld (720p), **Docked (1080p)**: this game draws 1600x900 in it |
| | Dynamic resolution | **The game's choice**, Always full |
| | Upscaler | **Bilinear**, AMD FSR 1, Nearest |
| | FSR 1 sharpening | Off, 2.0 (soft) to 0.0 (sharpest), **0.2** |
| Performance | Frame rate cap | 30, **60**, Unlocked |
| | V-sync * | **On**, Off |
| | Replay thread * | **On**, Off |
| | Early GPU start * | Off, every 1, **1.5** or 3 ms |
| | New shaders * | Effects late, Wait, **Objects late** |
| | Occlusion queries * | **On**, Off |
| | GPU write flush * | **Lazy**, Eager |
| | Placed GPU memory * | **Off**, Map (testing) |
| | Native HLE code, direct library calls, short branch lookup | **On**, Off |
| Frame gen | Frame generation | **Off**, AMD FSR 3 |
| | Motion source, flow detail, interface handling, debug view | how the extra frames are made |
| Overlay | Frame counter | **Off**, FPS, Detailed |
| | Position | **Bottom left**, or any other corner |
| | Button icons * | **PlayStation**, Nintendo Switch |
| | Motion controls | **On**, Off |
| Diagnostics | Capture a frame, record a CPU profile, thread report | saved in `/data/SMOX29172` |
| | Freeze report, long-wait log, GPU timings, performance log and more | each with its own switch |
| About | Build, game, players, CPU, GPU, shaders | and **Restore defaults** |

## Your files

The game itself is inside the app. Everything it writes sits in **`/data/SMOX29172/`**:

- `save/`: your saves. Back these up.
- `settings.ini`: the quick menu's settings
- `live.log`, `live.prev.log`, `boot-trace.log`: the logs of the last sessions
- `crash.log`, `hang.log`: crash and freeze reports
- `diag/`, `profiles/`: frame captures and CPU profiles
- `shader-miss/`, `pipeline-*.history`, `romfs_order.bin`: what your next build can use to prepare more

## FAQ

**Why isn't there a package to download?**
It would hold the game's code, shaders and data. You build it from your own copy; the releases are source only.

**Which version of the game works?**
Only 1.4.1. The native routines and the fixes are made for its exact modules, and `nx2j doctor` checks them before
anything is built. The build IDs are in [docs/BUILDING.md](docs/BUILDING.md).

**How fast is it?**
59.8 fps on average on a PS4 Pro with Boost Mode, in docked mode, over 47 minutes. The Metro Kingdom is the exception to
watch: see [Status](#status). If a place is too slow for you, *Render mode: Handheld* and *Frame rate cap: 30* help.

**Does it need a PS4 Pro?**
Only a Pro has been tested. The CPU is the limit in busy scenes, so expect less from a launch-model PS4. On a Pro,
turn on **Boost Mode** in the PS4's settings.

**Something appears a moment late.**
With *New shaders: Objects late*, a new object shows up a few frames later instead of holding the whole picture. Choose
*Wait* if you'd rather have a short stop.

**Handheld mode shows fine stripes in the sky.**
That's how the game itself draws there: every second column is new, the rest comes from the picture before. Docked mode
draws them all.

**How do I report a bug?**
[Open an issue](https://github.com/iHaiDeeZ/Super-Mario-Odyssey-PS4/issues) with `live.log` and, if there is one,
`crash.log` or `hang.log`, your PS4 model and firmware, and what you were doing. Please don't attach frame captures: they
contain parts of the game.

**Can you help me get the game's files?**
No. Use the copy you own and your own console.

## How it works on the PS4

| Part | Where | What it does |
|---|---|---|
| This game | [`games/mario-odyssey/`](games/mario-odyssey) | Its settings, native routines, buttons, and what its shaders need |
| Command line | `nx2j`, `nx2jaguar/` | Runs every step, and refuses parts that don't belong together |
| Lifter | [`lifter/`](lifter/README.md) | Translates the ARM64 code to C |
| Game library | [`library/`](library/README.md) | Links it into one library, with native versions of hot functions |
| Runtime | [`runtime/`](runtime/README.md) | Stands in for the Switch's system: memory, threads, files, audio, input, movies |
| Graphics | `runtime/gfx/` | Records the game's NVN commands and replays them on Vulkan |
| Shaders | [`shaders/`](shaders/README.md), [`engines/nintendoware/`](engines/nintendoware/README.md) | Finds the shaders and pipelines in the game's files, translates and compiles them |
| PS4 app | `ps4/` | The package, the driver patch and the PS4's memory layer |

These are the parts of **NX2Jaguar** that this game needs. It's the toolkit that came out of
**[FF-Resonance-PS4](https://github.com/iHaiDeeZ/FF-Resonance-PS4)**, and its shared code names no game. The runtime also
runs on Linux, where captured frames are replayed and compared between versions. [docs/DESIGN.md](docs/DESIGN.md)
explains how the parts fit together, [docs/PROFILE.md](docs/PROFILE.md) every key of `game.toml`.

## Good to know

- The first build takes a while, most of it waiting: the guide says how long each step takes. Later ones reuse what
  didn't change.
- The game keeps running while the quick menu is open.
- There are no save states; save in the game.
- A frame capture can take several hundred MB. Turn off *Capture replay data* to save only the pictures and lists.
- A USB drive for the package must be exFAT: FAT32 holds no file above 4 GB.

## Thanks

- **[TotK Recomp](https://github.com/valentderah/totk-pc-recomp)** by Valiantsin Dzerakh: the recompiler, and the base
  of much of the runtime
- **[LAS Recomp](https://github.com/peiikai/LASRecomp)** by Peiikai, **[MacNativeGames](https://github.com/ly05010419/MacNativeGames)**
  and **[d2r-mobile](https://github.com/jhaizhou-ops/d2r-mobile)** by jhaizhou: the work TotK Recomp and this runtime
  build on
- **[Ryujinx](https://ryujinx.app)**: the shader translator
- **[Mesa](https://mesa3d.org)**: the RADV Vulkan driver that draws every frame
- **[AMD FidelityFX](https://github.com/GPUOpen-Effects/FidelityFX-FSR)** and
  **[ps5-fgng](https://github.com/Swordpdf/ps5-fgng)**: FSR 1 and the optical flow of the frame generation
- **[PromptFont](https://github.com/Shinmera/promptfont)** by Yukari Hafner: the PS4 buttons in the game's menus
- **[OpenOrbis](https://github.com/OpenOrbis)** and **[PacBrew](https://github.com/PacBrew)**: the PS4 toolchains

Everyone involved, with licences, is listed in **[CREDITS.md](CREDITS.md)**.

## License and disclaimer

This project's own code is released under the **MIT License**. See [LICENSE](LICENSE). Code from other projects keeps
its own licence: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This is a fan-made project with no ties to Nintendo, Sony Interactive Entertainment or the authors of the projects it
builds on, and none of them endorses it. Super Mario Odyssey and Nintendo Switch are trademarks of Nintendo; PlayStation,
PS4 and DUALSHOCK are trademarks of Sony Interactive Entertainment. Please only play games you own. This project won't
help you find or share game files.
