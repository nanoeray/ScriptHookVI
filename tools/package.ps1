# Packs the build output (out\) into the two release zips in dist\:
#   ScriptHookVI-<ver>.zip      laid out like the game folder (extract into the folder that holds the game's exe);
#                               larp\winmm.dll in it is the loader for larp and goes next to larp.exe
#   ScriptHookVI-SDK-<ver>.zip  sdk\main.h, ScriptHookVI.lib, the example mod and the developer guide
param([Parameter(Mandatory = $true)][string]$Version)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'out'
$dist = Join-Path $root 'dist'
$stage = Join-Path $dist 'stage'
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }

# --- runtime package
$game = Join-Path $stage 'game'
New-Item -ItemType Directory -Force "$game\mods\ScriptHookVI", "$game\mods\NativeTrainerVI", "$game\larp" | Out-Null
Copy-Item "$out\xinput1_4.dll", "$out\ScriptHookVI.dll" $game
Copy-Item "$out\winmm\winmm.dll" "$game\larp\"
Copy-Item "$root\dist-files\ScriptHookVI.ini" "$game\mods\ScriptHookVI\ScriptHookVI.ini"
Copy-Item "$out\NativeTrainerVI.asi" "$game\mods\NativeTrainerVI\"
Copy-Item "$root\LICENSE" "$game\LICENSE-ScriptHookVI.txt"
Copy-Item "$root\dist-files\README.txt" "$game\ScriptHookVI-README.txt"
Compress-Archive -Path "$game\*" -DestinationPath "$dist\ScriptHookVI-$Version.zip"

# --- SDK package
$sdk = Join-Path $stage 'sdk'
New-Item -ItemType Directory -Force "$sdk\sdk", "$sdk\examples\HelloVI", "$sdk\docs" | Out-Null
Copy-Item "$root\sdk\main.h", "$out\ScriptHookVI.lib" "$sdk\sdk\"
Copy-Item "$root\examples\HelloVI\HelloVI.cpp" "$sdk\examples\HelloVI\"
Copy-Item "$out\HelloVI.asi" "$sdk\examples\HelloVI\"
Copy-Item "$root\docs\DEVELOPING.md" "$sdk\docs\"
Copy-Item "$root\LICENSE" "$sdk\"
Compress-Archive -Path "$sdk\*" -DestinationPath "$dist\ScriptHookVI-SDK-$Version.zip"

Remove-Item -Recurse -Force $stage
Get-ChildItem $dist | ForEach-Object { "{0}  {1:N0} bytes" -f $_.Name, $_.Length }
