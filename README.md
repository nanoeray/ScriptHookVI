# ScriptHookVI

**English** · [Türkçe](docs/README.tr.md) · [Deutsch](docs/README.de.md) · [Español](docs/README.es.md) · [Русский](docs/README.ru.md)

[![build](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml/badge.svg)](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/nanoeray/ScriptHookVI?include_prereleases)](https://github.com/nanoeray/ScriptHookVI/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

ScriptHookVI is a script hook for **GTA VI** (Xbox title build **930.048.020**) running on Windows under the
**darner** or **larp** runtime (both tested and supported). It works like ScriptHookV did for GTA V: it finds the game's script natives at run time,
runs your mods on the game's own script thread, and gives them a ScriptHookV-style C++ API
(`scriptRegister`, `WAIT`, `nativeInit` / `nativePush64` / `nativeCall`, `invoke<>` ...).

It comes with a first mod, **NativeTrainerVI**, an in-game trainer menu (F4) available in English, Turkish,
German, Spanish and Russian.

> 👩‍💻 **Writing a mod?** Read the **[Mod developer guide (docs/DEVELOPING.md)](docs/DEVELOPING.md)**.

---

## Contents

- [Status and limitations](#status-and-limitations)
- [Installation](#installation)
- [Uninstalling](#uninstalling)
- [Installing other mods: the `mods\<ModName>\` rule](#installing-other-mods-the-modsmodname-rule)
- [The trainer (NativeTrainerVI)](#the-trainer-nativetrainervi)
- [Configuration](#configuration)
- [Troubleshooting](#troubleshooting)
- [Building from source](#building-from-source)
- [How it works](#how-it-works)
- [Credits and disclaimer](#credits-and-disclaimer)

## Status and limitations

This is an early, community-made project. Please read this before you install it.

| Area | State |
| --- | --- |
| Finding natives, script tick, fibers, mod loading | Working. The native table is read from the game's code at run time; nothing on disk is changed. |
| Player: health, position, teleport | Working. *Teleport to place* has 7 fixed points and 32 named places whose positions the game itself resolves at run time (a place it has no position for is reported, nothing happens). |
| Wanted level: read, clear, "never wanted" | Working. Raising the level (+1 star, 5 stars) is **experimental**. |
| Game clock | Working: read the time, and set it to 00:00 / 06:00 / 12:00 / 18:00. |
| Vehicle spawn | Working (confirmed in game). The *Spawn vehicle* page lists all 319 vehicle variants of title build 930.048.020 and puts the chosen one 6 m in front of you. It uses the game's internal create request at fixed addresses that are only valid for this build: they are checked first, and on any other build nothing is requested. |
| Invincibility, infinite stamina and breath, infinite focus, infinite armour, infinite ammo | Working. Armour can only be kept full while an armour garment is worn. Infinite ammo keeps the carried ammo topped up (not the magazine), and that ammo is part of your inventory, so it ends up in the save. |
| Free move (fly mode), teleport gun, vehicle gun | Working. The guns react to the mouse (hold right button, click left); a gamepad does not trigger them. |
| Player model | **Experimental, not confirmed in game yet.** The list is read from the game's own ped definitions; only some have a name, the rest are shown by their tags and id. While another model is played the game does not know which story character is active: go back to your own character before saving or starting a mission. |
| Giving weapons | **Working up to the game's carry limit** (confirmed in game). The *Give weapon* page lists 95 weapons. The game's own carry rules still apply (for example only two long guns): a weapon for a full slot is refused, and no way around that is known yet. Like vehicle spawn it uses internal game functions at fixed addresses that are checked first and work only on title build 930.048.020. |
| Script globals (`getGlobalPtr`) | Not available; returns `nullptr`. |

Important to know:

- **Native names are provisional.** GTA VI's native hashes match no public database. The names used here
  (`PLAYER_PED_ID`, `GET_PED_WANTED_LEVEL`, `GET_VEHICLE_MODEL_FROM_SPEC` ...) were given by this project
  after tracing what the game calls; some may be wrong and may be renamed later.
- **Tied to title build 930.048.020.** Hashes and the few fixed addresses come from that build. Another
  build may break some or all features.
- Single-player use only. Do not use it anywhere it could affect other players.

## Supported runtimes

| Runtime | Status | Loader |
| --- | --- | --- |
| **darner** | ✅ tested, working | `xinput1_4.dll` in the game folder |
| **[larp](https://github.com/larpcity/larp)** (tested with v1.2.3) | ✅ tested, working | `winmm.dll` next to `larp.exe` |

The script hook itself (`ScriptHookVI.dll`), the mods and the settings are the same for both; only the small
loader differs. You can have both loaders installed at the same time.

## Installation

1. Download `ScriptHookVI-<version>.zip` from the [Releases](https://github.com/nanoeray/ScriptHookVI/releases) page.
2. Extract **everything** into the game folder — the folder that contains the game's `.exe` (with darner,
   `darner.exe` is in it too). You should end up with:

   ```
   <game>\xinput1_4.dll                              loader for darner (passes XInput through to Windows)
   <game>\ScriptHookVI.dll                           the script hook
   <game>\mods\ScriptHookVI\ScriptHookVI.ini         settings
   <game>\mods\NativeTrainerVI\NativeTrainerVI.asi   the trainer mod
   <game>\larp\winmm.dll                             loader for larp (see step 3)
   ```

3. **larp only:** move `<game>\larp\winmm.dll` next to `larp.exe` (larp's `bin` folder). With darner, skip
   this step.
4. Start the game as usual. After a few seconds a line *"ScriptHookVI loaded · trainer menu: F4"* appears in
   the top-left corner. The trainer works once you are in the game world.

`xinput1_4.dll` is a small stand-in that `darner.exe` loads at start-up anyway; it forwards every XInput call
to Windows' own `xinput1_4.dll` and loads `ScriptHookVI.dll`. `winmm.dll` does the same job for larp, which
loads a `winmm.dll` placed next to `larp.exe` as a mod: it forwards every call to Windows' own `winmm.dll`
and loads `ScriptHookVI.dll` from the game folder. No game file is replaced or modified.

## Uninstalling

Delete `<game>\xinput1_4.dll` (darner) or the `winmm.dll` next to `larp.exe` (larp). That alone switches
everything off. To remove it completely, also delete
`<game>\ScriptHookVI.dll` and the `<game>\mods` folder.

## Installing other mods: the `mods\<ModName>\` rule

Every mod lives in **its own folder** under `mods`:

```
<game>\mods\<ModName>\<ModName>.asi
<game>\mods\<ModName>\(the mod's own settings, logs, data)
```

- Every `.asi` directly inside a mod's folder is loaded.
- **Loose `.asi` files are refused on purpose** — in the game folder or directly in `mods\`. The log says
  `NOT loaded: X.asi lies loose ...`. This keeps every mod's files together and makes removing a mod as
  simple as deleting its folder.
- To switch a mod off without deleting it, rename its folder so it starts with `_` (for example
  `mods\_NativeTrainerVI`).
- `mods\ScriptHookVI\` belongs to the hook itself (settings, log, trace files, `natives.ini`).

## The trainer (NativeTrainerVI)

<p align="center">
  <img src="docs/images/menu-main.png" width="250" alt="NativeTrainerVI: main menu">
  <img src="docs/images/menu-player.png" width="250" alt="NativeTrainerVI: player page">
  <img src="docs/images/menu-vehicles.png" width="250" alt="NativeTrainerVI: vehicle list">
</p>
<p align="center">
  <img src="docs/images/menu-movement.png" width="250" alt="NativeTrainerVI: movement page">
  <img src="docs/images/menu-weapons.png" width="250" alt="NativeTrainerVI: weapon list">
</p>

| Key | Action |
| --- | --- |
| `F4` | open / close the menu |
| `Num8` / `Num2` or `↑` / `↓` | move |
| `Num5` or `Enter` | select |
| `Num-`, `Num0` or `Backspace` | back |
| `Num4` / `Num6` or `←` / `→` | change a value (fly speed) |
| `Num*` | fly mode on / off |
| `PgUp` / `PgDn` | page up / down in long lists (hold `↑` / `↓` to scroll) |

Pages: **Player** (health info, refill health, keep health full, invincibility), **Wanted level** (show,
clear, never wanted, +1 star, 5 stars), **Teleport** (show / save / load position, 5 m forward, 3 m up), **Teleport to place** (7 fixed points, 32 named places),
**World** (show game time, set it to 00/06/12/18 h), **Spawn vehicle** (319 vehicles, scrolling list), **Give weapon** (95 weapons), **Record** (numbered markers 1–10 for finding natives,
see the [developer guide](docs/DEVELOPING.md#discovering-new-natives)) and **Diagnostics** (core status,
reload native mappings).

New in 0.9: **Movement** (free move / fly mode: `W` `A` `S` `D` along the camera, `Space` up, `Ctrl` down,
`Shift` fast, `Alt` slow; it also flies the vehicle you sit in), **Player** gained infinite stamina and breath,
infinite armour and infinite ammo, **Give weapon** starts with the *teleport gun* (aim, click: you are
taken to the point you aim at) and the *vehicle gun* (shoots the vehicle you spawned last), **Spawn vehicle**
can seat you in the new vehicle, and **Player model** (experimental) lets you play as another ped.

The pictures above are made without the game by `tools\preview` (a stand-in window and a stand-in
`ScriptHookVI.dll`), so the menu can be checked and photographed in any of its languages.

An item whose natives are not known yet is shown as *not mapped* and does nothing. The menu is drawn in a
small click-through window over the game; it is shown only while the game window has focus.

## Configuration

`<game>\mods\ScriptHookVI\ScriptHookVI.ini` (created with defaults if missing, read at game start):

| Key (`[core]`) | Default | Meaning |
| --- | --- | --- |
| `language` | `auto` | Language of the trainer and of mods that use `shviLanguage()`: `auto` (Windows display language), `en`, `tr`, `de`, `es`, `ru`. Anything else falls back to English. |
| `trace` | `1` | Write `ScriptHookVI_trace.tsv` and `ScriptHookVI_events.tsv` (which natives the game's scripts call, with arguments). |
| `trace_returns` | `1` | Also record what each traced native returned. |
| `trace_minutes` | `60` | How long the survey keeps running after the script tick is installed. |
| `tick_native` | `0` | Hash (hex) of the native to hook for the script tick; `0` = choose automatically. |
| `min_tick_ms` | `4` | Smallest gap between two script ticks, in ms. |
| `load_asi` | `1` | `0` = load no mods at all. |

`<game>\mods\ScriptHookVI\natives.ini` holds the shared name → hash table (`[natives]`, `NAME=HASH` in hex).
It is filled in automatically with every name a mod asks for (`0` = not known yet). You can add or correct
entries there; the trainer's *Diagnostics → Reload native mappings* re-reads it.

## Troubleshooting

Everything the hook does is written to **`<game>\mods\ScriptHookVI\ScriptHookVI.log`** (cleared when it
grows past 1 MB). Start there.

| Symptom | What to check |
| --- | --- |
| No log file at all (darner) | `xinput1_4.dll` and `ScriptHookVI.dll` must be in the same folder as `darner.exe`. |
| No log file at all (larp) | `winmm.dll` must be next to `larp.exe` and `ScriptHookVI.dll` in the game folder. larp's `logs\play.log` starts with a line `mods  winmm.dll: ...` when it has picked the loader up. |
| `no game code after 10 minutes` | The process is not running the game (or a build this version cannot read). |
| The menu says *"The script tick is not running yet"* | Wait until you are in the game world. The log should show `tick hook installed on native ...`. If it keeps saying `no tick for 15 s`, set `tick_native` to a native from `ScriptHookVI_trace.tsv` that is called in every round. |
| Items show *not mapped* | Their natives are not known for this build. Check `natives.ini`. |
| A mod is not loaded | Look for `NOT loaded` or `FAILED to load` in the log. Mods must be in `mods\<ModName>\`. |
| A mod stopped | `crash: ...` lines and `script ... crashed` in the log: that script was stopped, the game keeps running. Send the lines to the mod's author. |
| The menu does not show | The overlay is only shown while the game window is in front. |

When you report a problem, attach `ScriptHookVI.log` and say which game build you run.

## Building from source

Requirements: Windows 10/11 x64 and **Visual Studio 2022** or **Build Tools for Visual Studio 2022** with
the *Desktop development with C++* workload.

```bat
git clone https://github.com/nanoeray/ScriptHookVI.git
cd ScriptHookVI
build.bat test
test\run_selftest.bat
```

`build.bat` finds Visual Studio with `vswhere`, or uses the compiler of the current Developer Prompt. Output
goes to `out\`: `ScriptHookVI.dll`, `ScriptHookVI.lib`, `xinput1_4.dll`, `winmm\winmm.dll`, `NativeTrainerVI.asi`,
`HelloVI.asi`, and with `test` also `fake_game.exe` and `scan_test.exe`.

`test\run_selftest.bat` loads the core into `fake_game.exe`, a stand-in "game" with 2000 handlers built
exactly like the title's, and checks the scan, the survey, the tick hook, the fibers and `nativeCall`
(exit code 0 = pass). No game files are needed. To make the release zips: `tools\package.ps1 -Version vX.Y.Z`.

Everything is built with the static C runtime (`/MT`) — see the
[developer guide](docs/DEVELOPING.md#why-mt-is-required) for why.

Continuous integration builds and self-tests every push and pull request; pushing a `v*` tag builds the
release zips and publishes a GitHub release.

Repository layout:

```
src/          core (ScriptHookVI.dll) and the two loaders (xinput1_4.dll for darner, winmm.dll for larp)
sdk/main.h    the mod SDK header
trainer/      NativeTrainerVI (lang.h holds all its texts)
examples/     HelloVI, a minimal example mod
test/         stand-in game and offline scanner test
tools/        packaging script, menu preview (tools/preview: the trainer menu without the game)
docs/         translated READMEs, developer guide, release notes
```

## How it works

1. `darner.exe` loads `xinput1_4.dll` (ours), or `larp.exe` loads `winmm.dll` (ours); either one loads
   `ScriptHookVI.dll`.
2. The core waits until the title's code (`darner-image-*.dll` or `larp-image-*.dll`) is mapped and scans it for native handlers.
   Each handler carries its own 64-bit hash, so the hash → handler table is read straight from the code.
3. For a while it records which natives the game's scripts call (one-shot breakpoints on handler entries) —
   this is how natives get identified — and picks one that is called every frame.
4. That native gets a small detour: the **script tick**. On every tick the registered mod scripts run, each
   in its own fiber, on the game's script thread — the same model as ScriptHookV.
5. Mods are loaded from `mods\<ModName>\` and call natives through the exported API.

## Credits and disclaimer

- Inspired by Alexander Blade's ScriptHookV and by
  [ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet). No code from either is used.
- Licensed under the [MIT License](LICENSE).

**ScriptHookVI is an unofficial, fan-made project.** It is not affiliated with, endorsed by or connected to
Rockstar Games, Take-Two Interactive or Microsoft. *Grand Theft Auto* and *GTA* are trademarks of their
owners. This repository contains **no game code, game data or game assets**: the hook reads what it needs
from the running game's memory at run time. You need your own legitimately obtained copy of the game. Use at
your own risk; the authors take no responsibility for any damage, bans or lost saves.
