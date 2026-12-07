@echo off
rem ScriptHookVI build: static CRT (/MT) on purpose - the game folder holds the Xbox title's own
rem msvcp140/vcruntime140, which must never be picked up by our DLLs.
rem   build.bat         build ScriptHookVI.dll, xinput1_4.dll, winmm\winmm.dll, NativeTrainerVI.asi and the example mod
rem   build.bat test    also build the self-test programs (fake_game.exe, scan_test.exe)
setlocal
cd /d "%~dp0"
rem Use the compiler of the current shell if there is one (Developer Prompt, CI); otherwise find
rem Visual Studio 2022 / Build Tools with vswhere.
where cl >nul 2>nul && goto :have_cl
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto :no_vs
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
:have_cl
if not exist out mkdir out
set CF=/nologo /O2 /MT /EHa /W3 /std:c++17 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Foout\ /Fdout\
cl %CF% /LD src\core.cpp /Feout\ScriptHookVI.dll /link /nologo /IMPLIB:out\ScriptHookVI.lib user32.lib || exit /b 1
cl %CF% /LD src\proxy.cpp /Feout\xinput1_4.dll /link /nologo /DEF:src\proxy.def || exit /b 1
rem winmm.dll stand-in for hosts that load mods through a winmm.dll beside their exe (larp).
if not exist out\winmm mkdir out\winmm
ml64 /nologo /c /Foout\winmm\proxy_winmm_asm.obj src\proxy_winmm.asm >nul || exit /b 1
cl %CF% /LD src\proxy_winmm.cpp out\winmm\proxy_winmm_asm.obj /Feout\winmm\winmm.dll /link /nologo /DEF:src\proxy_winmm.def /IMPLIB:out\winmm\winmm_proxy.lib shell32.lib || exit /b 1
cl %CF% /LD /Isdk trainer\trainer.cpp /Feout\NativeTrainerVI.asi /link /nologo out\ScriptHookVI.lib user32.lib gdi32.lib || exit /b 1
cl %CF% /LD /Isdk examples\HelloVI\HelloVI.cpp /Feout\HelloVI.asi /link /nologo out\ScriptHookVI.lib || exit /b 1
if not "%~1"=="test" goto :done
cl %CF% test\fake_game.cpp /Feout\fake_game.exe /link /nologo || exit /b 1
cl %CF% test\scan_test.cpp /Feout\scan_test.exe /link /nologo || exit /b 1
:done
echo BUILD OK
exit /b 0
:no_vs
echo ERROR: Visual Studio 2022 or Build Tools with the "Desktop development with C++" workload not found.
exit /b 1
