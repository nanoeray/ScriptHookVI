@echo off
rem Runs the core against test\fake_game.cpp (a stand-in for the game; no game files needed).
rem Exit code 0 = pass. Build first with: build.bat test
setlocal
cd /d "%~dp0\..\out"
set SHVI_TEST=1
.\fake_game.exe .\ScriptHookVI.dll %1
if errorlevel 1 (
  echo --- ScriptHookVI.log ---
  if exist mods\ScriptHookVI\ScriptHookVI.log type mods\ScriptHookVI\ScriptHookVI.log
  exit /b 1
)
exit /b 0
