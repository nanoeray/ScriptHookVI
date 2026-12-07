# ScriptHookVI mod developer guide

This guide is for people who want to write their own mods for ScriptHookVI. It covers everything the SDK
offers today — no more. If something you need is missing, open an issue.

- [1. What a mod is](#1-what-a-mod-is)
- [2. Project setup](#2-project-setup)
- [3. Why `/MT` is required](#why-mt-is-required)
- [4. Script lifecycle](#4-script-lifecycle-scriptregister-fibers-wait)
- [5. Calling natives](#5-calling-natives)
- [6. Finding natives by name: `shviNativeByName` and `natives.ini`](#6-finding-natives-by-name-shvinativebyname-and-nativesini)
- [7. Known natives](#7-known-natives)
- [8. Keyboard input](#8-keyboard-input)
- [9. Other API](#9-other-api)
- [10. Discovering new natives](#discovering-new-natives)
- [11. A complete example mod](#11-a-complete-example-mod)
- [12. Packaging and installing a mod](#12-packaging-and-installing-a-mod)
- [13. Debugging](#13-debugging)
- [14. Localising your mod](#14-localising-your-mod)
- [15. Porting from ScriptHookV](#15-porting-from-scripthookv)

## 1. What a mod is

A mod is an ordinary 64-bit Windows DLL renamed to `.asi`. ScriptHookVI loads it from
`<game>\mods\<ModName>\`, and in `DllMain` the mod registers a *script* — a function that runs on the game's
script thread and calls game functions (**natives**) through the SDK.

## 2. Project setup

You need **Visual Studio 2022** (or Build Tools 2022) with *Desktop development with C++*, and the SDK:
download `ScriptHookVI-SDK-<version>.zip` from the
[Releases](https://github.com/nanoeray/ScriptHookVI/releases) page. It contains:

```
sdk\main.h               the SDK header
sdk\ScriptHookVI.lib     import library for ScriptHookVI.dll
examples\HelloVI\        a complete small mod (source + built .asi)
docs\DEVELOPING.md       this guide
```

### Command line

From an *x64 Native Tools Command Prompt for VS 2022*:

```bat
cl /nologo /O2 /MT /EHa /std:c++17 /utf-8 /LD /I path\to\sdk MyMod.cpp /FeMyMod.asi ^
   /link path\to\sdk\ScriptHookVI.lib
```

### Visual Studio project

1. New project → *Dynamic-Link Library (DLL)*, platform **x64**.
2. *Configuration Properties → Advanced → Target File Extension*: `.asi`.
3. *C/C++ → General → Additional Include Directories*: the `sdk` folder.
4. *C/C++ → Code Generation → Runtime Library*: **Multi-threaded (`/MT`)** (Release) /
   **Multi-threaded Debug (`/MTd`)** (Debug).
5. *C/C++ → Precompiled Headers*: *Not Using Precompiled Headers* (simplest).
6. *Linker → Input → Additional Dependencies*: add `ScriptHookVI.lib`; *Linker → General → Additional
   Library Directories*: the `sdk` folder.

`#include "main.h"` and you are ready. The header includes `<windows.h>` itself.

<a id="why-mt-is-required"></a>
## 3. Why `/MT` is required

The game folder contains the Xbox title's **own** `msvcp140.dll` / `vcruntime140.dll`. They are not the PC
versions. A DLL built with the default `/MD` imports those names, and Windows will happily load the copies
next to the game's exe — with unpredictable results (crashes at load or later).

Building with the static runtime (`/MT`) puts the C/C++ runtime inside your `.asi`, so it imports nothing
but Windows system DLLs and `ScriptHookVI.dll`. ScriptHookVI itself, the loader and the trainer are all
built this way. Check your mod with `dumpbin /dependents MyMod.asi`: you should see no `MSVCP*`,
`VCRUNTIME*` or `api-ms-win-crt-*` entries.

## 4. Script lifecycle: `scriptRegister`, fibers, `WAIT`

```cpp
static void ScriptMain()
{
    for (;;) {
        // ... your logic, calling natives ...
        WAIT(0);
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) scriptRegister(inst, ScriptMain);
    else if (reason == DLL_PROCESS_DETACH) scriptUnregister(inst);
    return TRUE;
}
```

How it runs:

- `scriptRegister(module, fn)` adds `fn` to the list of scripts. Nothing runs yet. Do **not** call natives
  from `DllMain`.
- When the core has found the game's natives and installed its **script tick** (a detour on a native the
  game calls every frame), it runs every registered script on each tick, one after the other.
- Each script runs in **its own fiber** (512 KB stack). `WAIT(ms)` (= `scriptWait`) saves the script's
  place and returns to the game; the script continues where it stopped once `ms` milliseconds have passed
  (`WAIT(0)` = next tick). A script **must** call `WAIT` in every loop: while it runs, the game's script
  thread is blocked.
- The game runs its scripts on a pool of threads. A script's fiber may be resumed on a different OS
  thread on the next tick, so don't rely on thread-local storage or the thread id inside a script.
- When `ScriptMain` returns, the script is finished and not restarted.
- If a script crashes (access violation, ...), the crash is caught, logged, and **only that script is
  stopped**; the game and the other scripts keep running.
- `scriptRegisterAdditionalThread` is the same as `scriptRegister` (it exists for ScriptHookV
  compatibility). `scriptUnregister(module)` stops every script of that module.
- Calling `WAIT` outside a script (for example from your own thread) just `Sleep`s.

The order of events after the game starts: the core waits ~5 s, finds the game's code, loads the mods
(`DllMain` runs, scripts are registered), then surveys the game's scripts for a few seconds and installs
the tick. Only then do scripts start. Use `shviGetStatus` if you need to know where things stand.

## 5. Calling natives

### Low level

```cpp
nativeInit(hash);          // start a call
nativePush64(value);       // push each argument slot (up to 32)
UINT64* r = nativeCall();  // call; returns a pointer to the result slots
```

`nativeCall` returns a pointer to a thread-local buffer of 8 zero-initialised 64-bit slots; copy what you
need before the next call. If the hash is not a native of the running game, or the core is not ready, the
call is not made, the log says `nativeCall: unknown native ...` and the result is all zeros. If the native
itself raises an exception, it is caught and logged (`nativeCall: native ... raised an exception`).

### `invoke<>` and `invokeVoid`

`main.h` wraps that into typed helpers:

```cpp
Entity  ped = invoke<Entity>(PLAYER_PED_ID);
Vector3 pos = invoke<Vector3>(GET_ENTITY_COORDS, ped, false);
int     hp  = invoke<int>(GET_ENTITY_HEALTH, ped);
float   hdg = invoke<float>(GET_ENTITY_HEADING, ped);
invokeVoid(SET_ENTITY_COORDS, ped, pos, 0.0f, false, false, 0.0f);
```

The return type may be `int`, `float`, `bool`, `Entity` or `Vector3` (anything trivially copyable of at most
64 bytes works; the bytes are copied from the start of the result buffer).

### Argument and return conventions in GTA VI

Every argument is pushed into one or more 64-bit **slots**. The overloads of `nativePush` in `main.h` do it
for you:

| C++ type | Slots | How |
| --- | --- | --- |
| `int` | 1 | 32-bit value, zero-extended (`(UINT64)(UINT32)i`) |
| `DWORD` / `UINT64` | 1 | as is. Use `DWORD` for 32-bit hashes (`(DWORD)joaat("...")`). |
| `float` | 1 | the float's bits in the low 32 bits |
| `bool` | 1 | `0` or `1` |
| **`Entity`** | **2** | `{ type, id }`. In GTA VI an entity handle is **16 bytes, two slots** — not one `int` as in GTA V. `Entity{0, 0}` is "no entity"; `valid()` checks `type != 0`. |
| **`Vector3`** | **2** | `{ x, y, z, w }` — **four packed floats in two slots**, not three separate float slots as in GTA V. Set `w` to `0`. |

Return values come back the same way: an `Entity` or a `Vector3` fills the first two result slots, an `int`
or `float` the low bits of the first slot.

Be careful with natives whose signature you are not sure about: a wrong argument count or type usually just
gives a wrong result, but it can also crash your script.

## 6. Finding natives by name: `shviNativeByName` and `natives.ini`

Native hashes in GTA VI do not match any public database, so mods should not hard-code them where avoidable.
Instead ask the core by name:

```cpp
UINT64 h = shviNativeByName("GET_ENTITY_COORDS");   // 0 = not known (yet)
```

How a name is resolved:

1. `[natives]` in `<game>\mods\ScriptHookVI\natives.ini` (`NAME=HASH`, hex). This file is shared by all mods
   and can be edited by users.
2. Otherwise the core's built-in table ([section 7](#7-known-natives)). The result (or `0`) is then written
   back to `natives.ini`, so the file becomes a complete list of every name any mod asked for.
3. The hash is returned only if the running game really has that native **and** the core has finished
   scanning. Before that, the function returns `0` — so look names up from your script, retrying until they
   resolve:

```cpp
static UINT64 PLAYER_PED_ID;
static void ScriptMain()
{
    while (!(PLAYER_PED_ID = shviNativeByName("PLAYER_PED_ID"))) WAIT(1000);
    ...
}
```

To check a raw hash: `shviNativeExists(hash)` returns `1` if the game has a native with that hash.

When you find a new native, use a clear `UPPER_SNAKE_CASE` name, put it in `natives.ini`, and consider
sending it upstream (pull request to `g_known[]` in `src/core.cpp`) so other mods can use the same name.

## 7. Known natives

These names are built in (title build 930.048.020). **The names are this project's**, chosen from what the
natives do; signatures were worked out by tracing and testing and some are marked as candidates.

| Name | Hash | Signature | Notes |
| --- | --- | --- | --- |
| `PLAYER_PED_ID` | `6471F11FF69D8A77` | `() -> Entity` | |
| `GET_ENTITY_COORDS` | `6C660BB25792A0F9` | `(Entity, bool) -> Vector3` | |
| `SET_ENTITY_COORDS` | `A3DF0FC3F6E71CA9` | `(Entity, Vector3, float, bool, bool, float)` | |
| `SET_ENTITY_COORDS_NO_OFFSET` | `53E25C7ADC65CCAE` | `(Entity, Vector3, bool, bool, int, float)` | |
| `GET_ENTITY_HEADING` | `91D0AAF83DCF226A` | `(Entity) -> float` | degrees |
| `GET_ENTITY_HEALTH` | `158C3F087DC97878` | `(Entity) -> int` | |
| `GET_ENTITY_MAX_HEALTH` | `2DAD857725B788D7` | `(Entity) -> int` | candidate; may return nonsense, sanity-check it |
| `SET_ENTITY_HEALTH` | `742054EA53D89812` | `(Entity, int, Entity instigator, bool, int)` | pass `Entity{0,0}`, `false`, `0` for the last three |
| `GET_PED_WANTED_LEVEL` | `F6740262543ACD06` | `(Entity ped) -> int` | GTA VI keeps the wanted level per ped |
| `SET_PED_WANTED_LEVEL` | `88C97E5E37D82C5F` | `(Entity ped, int level)` | `0` clears the wanted state; raising it is experimental |
| `CLEAR_PED_WANTED_LEVEL` | `6D738559B1B46693` | `(Entity ped)` | misnamed: tested in game, does **not** clear the stars |
| `GET_VEHICLE_MODEL_FROM_SPEC` | `A81D93C14400F82A` | `(Hash spec) -> Hash model` | spec = `joaat("banshee_base_spec")` etc. |
| `GET_VEHICLE_SPEC` | `DE8970004F3DF5DE` | `(Entity vehicle) -> Hash spec` | |
| `GET_WEAPONTYPE_GROUP` | `AE6600DA1235EB35` | `(Hash weapon) -> Hash group` | |
| `GET_CLOCK_HOURS` | `3D4E6E6637D30DF7` | `() -> int` | |
| `GET_CLOCK_MINUTES` | `47DC2440B1E9DDCE` | `() -> int` | |
| `GET_CLOCK_SECONDS` | `9D4A0F7F49EFE541` | `() -> int` | |
| `GET_CLOCK_DAY_OF_MONTH` | `3ABB7F5A20D02869` | `() -> int` | |
| `GET_CLOCK_DAY_OF_WEEK` | `804CFF89B22FD2B3` | `() -> int` | |
| `GET_CLOCK_MONTH` | `86154E53D2BB1703` | `() -> int` | |
| `GET_CLOCK_YEAR` | `73B5B7451EC9235D` | `() -> int` | |

`Hash` values are 32-bit Jenkins one-at-a-time hashes of lower-case names (`joaat`), pushed as `DWORD`:

```cpp
static UINT32 Joaat(const char* s)
{
    UINT32 h = 0;
    for (; *s; ++s) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; h += (BYTE)c; h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
UINT32 model = (UINT32)invoke<int>(GET_VEHICLE_MODEL_FROM_SPEC, (DWORD)Joaat("banshee_base_spec"));
```

Not identified yet (the trainer asks for them; they resolve to `0`): `SET_ENTITY_INVINCIBLE`.
Contributions welcome.

**Natives the trainer calls by hash** (confirmed in game, but not in the shared name table yet; the names in the
first column only describe them):

| What it does | Hash | Signature | Notes |
| --- | --- | --- | --- |
| set the game clock | `88FE2CC95483DAE3` | `(int hour, int minute, int second)` | the trainer's `SET_CLOCK_TIME` |
| place id → world position | `46672075B8E14E2E` | `(DWORD placeId) -> Vector3` | place id = `joaat` of the place's name key; a zero vector means the game has no position for it |
| vehicle spec → model key | `745232A5EAF4CDBF` | `(DWORD specHash) -> UINT64` | 64-bit model key used by the create request; `0` = no such vehicle |
| is model known | `53852E42645E00E9` | `(UINT64 modelKey) -> int` | low byte only; the trainer just logs it |

### Case study: how the trainer spawns vehicles

Vehicle spawning in NativeTrainerVI (confirmed working on title build 930.048.020) shows what it takes when
a native cannot simply be called. Read the code in [`trainer/trainer.cpp`](../trainer/trainer.cpp)
(`SpawnVehicle`, `ACT_SPAWN`) alongside this.

1. **Pick a variant.** GTA VI identifies a vehicle variant by a *spec* name such as `banshee_base_spec` or
   `lowline_police_spec`. The 319 spec names of this build are listed in
   [`trainer/vehicles.h`](../trainer/vehicles.h); the menu labels are made from them.
2. **Spec → model key.** The native `745232A5EAF4CDBF` takes `(DWORD)joaat(spec)` and returns the **64-bit
   model key** that the game itself passes to its create request (`0` = this game has no such vehicle).
   `53852E42645E00E9` takes that key and reports whether the model is known; the trainer only logs it.
   Neither has a name in the shared table yet.
3. **Create request.** The script native that creates a vehicle (`E964952958DEF7B3`) wraps the request in a
   script callback object that a mod cannot supply. So the trainer calls the game's own, non-script request
   function directly and fills in its parameters (model key, position 6 m in front of the player, heading) the
   way the native does — minus the script part. This uses **fixed addresses inside the game image**; before
   anything is called, the bytes at two of them are compared with known signatures, and on any other build
   the trainer refuses (*"This game build is not recognised"*).
4. **Callbacks.** The request takes three closures: *done*, *failed* and *still wanted?*. The trainer passes
   small wrappers for *done* / *failed* that log (`spawn callback: ...`) and then forward to the game's own
   handlers. The game's own *still wanted?* check looks the request up among script promises, where a
   request without one is never found — so it would always cancel. The trainer's version answers "yes"
   until the request completes. That was the missing piece that made spawning work.

Calling internal game functions like this is fragile: it is tied to one build, and a wrong address or
argument crashes the game, not only your script. Prefer natives whenever one does the job.

### Case study: giving weapons, and the carry limit

Weapon giving (confirmed in game) works the same way as vehicle spawning. The script native for it
(`F6B90B9A3B4F8493`) also ends in a script callback object a mod cannot supply, so `GiveWeapon` in
[`trainer/trainer.cpp`](../trainer/trainer.cpp) runs the native's two inner steps itself: one internal game
function turns the options into a request, a second queues the request for the ped's inventory. The options
block (0x30 bytes, as the game's scripts pass it) carries the weapon spec hash (`joaat` of a name from
[`trainer/weapons.h`](../trainer/weapons.h), 95 entries), the ammo mode and amount, an inventory slot id
(0 = the game's default) and a placement value. Both functions sit at fixed addresses that are checked
against byte signatures before use, so this only works on title build 930.048.020.

**Limitation:** the weapon goes to the ped's carried weapons, and the game's own carry rules still apply
(for example only two long guns). A request for a slot that is already full is refused (the trainer reports
the step). Other placement values and other inventory slot ids were tried in game and did not get around
it; no way past the limit is known yet.

## 8. Keyboard input

```cpp
// key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow
void OnKey(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
keyboardHandlerRegister(OnKey);    // in DllMain
keyboardHandlerUnregister(OnKey);  // on DLL_PROCESS_DETACH
```

The core polls the keyboard every ~8 ms **while the game window has focus** and calls every handler once
for each key that goes down (`wasDownBefore = FALSE, isUpNow = FALSE`) or up (`wasDownBefore = TRUE,
isUpNow = TRUE`). `key` is a Windows virtual-key code (`VK_F5`, `'A'`, ...). `repeats` is always `1` and
`scanCode` / `isExtended` are always `0` for now.

Handlers run on the core's keyboard thread, **not** on the script thread: don't call natives there. Set a
flag and act on it in your script (see the example in [section 11](#11-a-complete-example-mod)).

## 9. Other API

| Function | What it does |
| --- | --- |
| `void shviGetStatus(ShviStatus* s)` | Fills in the core's state. Set `s->size = sizeof(ShviStatus)` first. Fields: `ready` (natives found), `natives` (handlers found), `nativesSeen` (natives seen called by the game), `ticks` (script ticks so far; `0` = scripts are not running yet), `scriptThread`, `tickNative` (hash of the hooked native), `gameBase` (base address of the game image). |
| `int shviNativeExists(UINT64 hash)` | `1` if the running game has that native. |
| `UINT64 shviNativeByName(const char* name)` | See [section 6](#6-finding-natives-by-name-shvinativebyname-and-nativesini). |
| `const char* shviLanguage()` | The user's language: `"en"`, `"tr"`, `"de"`, `"es"` or `"ru"`. See [section 14](#14-localising-your-mod). |
| `void shviLog(const char* text)` | Writes `[mod] text` to `ScriptHookVI.log`. |
| `void shviMark(int number)` | Writes a numbered marker into the log and into `ScriptHookVI_events.tsv`. See [section 10](#discovering-new-natives). |
| `const wchar_t* shviModsDir()` | Full path of `<game>\mods`. Your mod's folder is `shviModsDir() + L"\\<ModName>"`; or use `GetModuleFileNameW` on your own module. |
| `const char* shviVersion()` | Version string of the core, e.g. `"0.6.0"`. |
| `int getGameVersion()` | Always `1021` for now. |
| `UINT64* getGlobalPtr(int)` | Not available yet: always `nullptr`. |

<a id="discovering-new-natives"></a>
## 10. Discovering new natives

Most of GTA VI's natives have no known name yet. ScriptHookVI records what the game's own scripts call so
you can find them.

While `trace=1` (the default), for `trace_minutes` after the tick is installed, the core writes two files to
`<game>\mods\ScriptHookVI\` (updated every 10 seconds):

**`ScriptHookVI_trace.tsv`** — one line per native the game called at least once:

| Column | Meaning |
| --- | --- |
| `hash` | the native's hash |
| `rva` | address of its handler relative to the game image |
| `rounds_hit` | in how many 1-second rounds the game called it (≈ "how often") |
| `thread` | thread id that called it |
| `caller_rva` | where in the game it was called from |
| `argc0`, `args0`, `ret0` | the first call seen: argument count, up to 6 argument slots (hex), 4 result slots |
| `argc1`, `args1`, `ret1` | the same for the latest call seen |

**`ScriptHookVI_events.tsv`** — a timeline of the calls to *rare* natives (ones called in at most 30 rounds),
which is where things like "the player picked up a weapon" show up:

```
seconds  hash              rva      argc  args              ret
812.4    MARK              3
812.9    F6740262543ACD06  1a2b3c0  2     ...               ...
```

**Markers** tie the timeline to what you did in the game. Call `shviMark(n)` from a mod, or use the trainer's
*Record* page, at the moment something happens; a `MARK n` line appears in the events file and `[mark] n` in
the log.

A typical session:

1. Make sure `trace=1`. Start the game and get into the world.
2. Open the trainer, *Record* page. Select the marker for what you are about to do (for example
   *1: picking up a weapon*), then do it in the game. Repeat a few times, a few seconds apart.
3. Close the game (or wait 10 s) and open `ScriptHookVI_events.tsv` in a spreadsheet.
4. Look at the natives that appear right after each matching `MARK` line, and *only* there. Compare the
   argument values with what you did (your ped's `Entity` slots, a weapon hash, an amount...). Use
   `ScriptHookVI_trace.tsv` for the overall picture (how often it is called, what it returns).
5. Give the candidate a name in `natives.ini` and try it from a small test mod. Log what it returns with
   `shviLog`. Only call natives whose argument layout you have worked out.

Trace files can get large and may contain details of your game session: don't post them publicly without
looking at them first.

## 11. A complete example mod

`examples/HelloVI/HelloVI.cpp` (also in the SDK zip) — F5 writes the player's position, heading and health to
the log, F6 lifts the player 2 m:

```cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "main.h"

static UINT64 PLAYER_PED_ID, GET_ENTITY_COORDS, GET_ENTITY_HEADING, GET_ENTITY_HEALTH, SET_ENTITY_COORDS;

static void LoadNatives()
{
    PLAYER_PED_ID      = shviNativeByName("PLAYER_PED_ID");
    GET_ENTITY_COORDS  = shviNativeByName("GET_ENTITY_COORDS");
    GET_ENTITY_HEADING = shviNativeByName("GET_ENTITY_HEADING");
    GET_ENTITY_HEALTH  = shviNativeByName("GET_ENTITY_HEALTH");
    SET_ENTITY_COORDS  = shviNativeByName("SET_ENTITY_COORDS");
}

static volatile LONG g_request;   // 0 = nothing, 5 = F5, 6 = F6

static void OnKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow)
{
    if (isUpNow || wasDownBefore) return;
    if (key == VK_F5) InterlockedExchange(&g_request, 5);
    if (key == VK_F6) InterlockedExchange(&g_request, 6);
}

static void ScriptMain()
{
    while (!(PLAYER_PED_ID && GET_ENTITY_COORDS)) { LoadNatives(); WAIT(1000); }

    char line[200];
    sprintf(line, "HelloVI running (ScriptHookVI %s, language %s)", shviVersion(), shviLanguage());
    shviLog(line);

    for (;;) {
        LONG r = InterlockedExchange(&g_request, 0);
        if (r) {
            Entity ped = invoke<Entity>(PLAYER_PED_ID);
            if (!ped.valid()) shviLog("HelloVI: no player ped yet");
            else if (r == 5) {
                Vector3 p = invoke<Vector3>(GET_ENTITY_COORDS, ped, false);
                float heading = GET_ENTITY_HEADING ? invoke<float>(GET_ENTITY_HEADING, ped) : 0.0f;
                int health = GET_ENTITY_HEALTH ? invoke<int>(GET_ENTITY_HEALTH, ped) : -1;
                sprintf(line, "HelloVI: x %.2f y %.2f z %.2f heading %.1f health %d", p.x, p.y, p.z, heading, health);
                shviLog(line);
            } else if (r == 6 && SET_ENTITY_COORDS) {
                Vector3 p = invoke<Vector3>(GET_ENTITY_COORDS, ped, false);
                p.z += 2.0f; p.w = 0;
                invokeVoid(SET_ENTITY_COORDS, ped, p, 0.0f, false, false, 0.0f);
            }
        }
        WAIT(0);
    }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        scriptRegister(inst, ScriptMain);
        keyboardHandlerRegister(OnKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKey);
        scriptUnregister(inst);
    }
    return TRUE;
}
```

For a bigger example — menus, toggles that run every frame, an overlay window — read
[`trainer/trainer.cpp`](../trainer/trainer.cpp).

## 12. Packaging and installing a mod

Ship your mod as a folder named after it:

```
MyMod\
  MyMod.asi
  MyMod.ini        (optional: your settings)
  README.txt       (optional)
```

Users put it in `<game>\mods\` so the result is `<game>\mods\MyMod\MyMod.asi`. Rules the core enforces:

- every `.asi` directly inside `mods\<ModName>\` is loaded (sub-folders are not searched);
- `.asi` files lying loose in the game folder or in `mods\` are **not** loaded;
- a folder whose name starts with `_` or `.` is skipped (users switch mods off this way);
- `mods\ScriptHookVI\` is reserved for the core.

Keep your files inside your own folder; find it from your module:

```cpp
wchar_t dir[MAX_PATH];
GetModuleFileNameW(inst, dir, MAX_PATH);            // in DllMain
*wcsrchr(dir, L'\\') = 0;                            // -> <game>\mods\MyMod
```

## 13. Debugging

- **The log** — `<game>\mods\ScriptHookVI\ScriptHookVI.log`: mod loading (`mod X: loaded Y.asi`,
  `FAILED to load ... (error N)` — error 126 usually means a missing DLL dependency, see `/MT`), script
  registration, tick installation, and everything your mod writes with `shviLog`.
- **Crash lines** — when your script crashes:

  ```
  crash: code c0000005 at game+4ab8720, access 0
  crash: game addresses on stack: 4ab8a10 1f3c2e0 ...
  script 00007FF8123456A0 crashed (exception c0000005); it is stopped
  ```

  `code` is the exception code (`c0000005` = access violation), `at` the faulting address (`game+rva` when it
  is inside the game's code, otherwise an absolute address — likely in your mod), `access` the address that
  was read or written. The stack line lists return addresses inside the game, as offsets from the game
  image: compare them with the `rva` / `caller_rva` columns of the trace to see which native was involved.
  The number after `script` is your `ScriptMain`'s address.
- `nativeCall: unknown native X` — the hash is wrong for this build, or you called before the core was ready.
- **Status** — `shviGetStatus`: `ticks == 0` means scripts are not running yet.
- **Attaching a debugger** — you can attach Visual Studio to `darner.exe` or `larp.exe` (*Debug → Attach to Process*,
  native code) and set breakpoints in your mod if you build it with `/Zi` and keep the `.pdb` next to the
  `.asi`. Expect first-chance breakpoint exceptions while the survey is running (that is how tracing works);
  let the debugger pass them on, or set `trace=0` while debugging.

## 14. Localising your mod

`shviLanguage()` returns the language the user picked in `ScriptHookVI.ini` (`language=auto` uses the
Windows display language; unsupported languages become `"en"`). Use it to choose your texts, so all mods
follow one setting:

```cpp
static const wchar_t* Hello()
{
    const char* l = shviLanguage();
    if (!strcmp(l, "tr")) return L"Merhaba";
    if (!strcmp(l, "de")) return L"Hallo";
    if (!strcmp(l, "es")) return L"Hola";
    if (!strcmp(l, "ru")) return L"Привет";
    return L"Hello";
}
```

The trainer keeps all of its texts in one table ([`trainer/lang.h`](../trainer/lang.h)) with a compile-time
check that no string is missing — a pattern you can copy. Build with `/utf-8` so non-ASCII text in source files
is read correctly.

## 15. Porting from ScriptHookV

The API has the same shape, so the structure of a GTA V mod carries over: `scriptRegister`, `WAIT`,
`nativeInit` / `nativePush64` / `nativeCall`, `keyboardHandlerRegister`. What changes:

- **Hashes**: none of the GTA V hashes or names apply. Use `shviNativeByName` and the table above.
- **Entities** are two slots (`Entity`), not an `int`. GTA V's `Ped`, `Vehicle`, `Object` typedefs become
  `Entity`.
- **Vectors** are four packed floats in two slots (`Vector3 {x, y, z, w}`), not three padded floats.
- **No drawing natives yet**: draw your UI in your own window like the trainer does, or log.
- `getGlobalPtr` returns `nullptr`; `getGameVersion` returns `1021`.
- Build with `/MT` ([section 3](#why-mt-is-required)).
