@echo off
rem ScriptHookVI build: static CRT (/MT) on purpose - the game folder holds the Xbox title's own
rem msvcp140/vcruntime140, which must never be picked up by our DLLs.
setlocal
cd /d "%~dp0"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist out mkdir out
set CF=/nologo /O2 /MT /EHa /W3 /std:c++17 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Foout\ /Fdout\
if "%1"=="test" (
  cl %CF% test\scan_test.cpp /Feout\scan_test.exe /link /nologo || exit /b 1
  exit /b 0
)
cl %CF% /LD src\core.cpp /Feout\ScriptHookVI.dll /link /nologo /IMPLIB:out\ScriptHookVI.lib user32.lib || exit /b 1
cl %CF% /LD src\proxy.cpp /Feout\xinput1_4.dll /link /nologo /DEF:src\proxy.def || exit /b 1
cl %CF% /LD /Isdk trainer\trainer.cpp /Feout\NativeTrainerVI.asi /link /nologo out\ScriptHookVI.lib user32.lib gdi32.lib || exit /b 1
echo BUILD OK
