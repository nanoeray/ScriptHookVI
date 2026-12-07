ScriptHookVI - script hook for GTA VI (Xbox title build 930.048.020) running under the darner or larp runtime.
Unofficial. Contains no game code or assets. Not affiliated with Rockstar Games or Take-Two Interactive.

INSTALL
  Extract everything in this zip into the game folder (the folder that holds the game's .exe; with darner,
  darner.exe is there too), so that you get:
    <game>\xinput1_4.dll                  loader for darner
    <game>\ScriptHookVI.dll
    <game>\mods\ScriptHookVI\ScriptHookVI.ini
    <game>\mods\NativeTrainerVI\NativeTrainerVI.asi
    <game>\larp\winmm.dll                 loader for larp
  larp only: move larp\winmm.dll next to larp.exe (larp's bin folder). With darner, skip this.
  Start the game. In game, press F4 for the trainer menu.

MODS
  Every mod goes in its own folder: <game>\mods\<ModName>\<ModName>.asi
  Loose .asi files (in the game folder or directly in mods\) are NOT loaded, on purpose.
  Rename a mod's folder to start with _ to switch it off.

LANGUAGE
  mods\ScriptHookVI\ScriptHookVI.ini -> language=auto | en | tr | de | es | ru

UNINSTALL
  Delete xinput1_4.dll (darner) or the winmm.dll next to larp.exe (larp) (and, if you like, ScriptHookVI.dll and the mods folder).

LOG / PROBLEMS
  mods\ScriptHookVI\ScriptHookVI.log
  Full documentation: https://github.com/nanoeray/ScriptHookVI
