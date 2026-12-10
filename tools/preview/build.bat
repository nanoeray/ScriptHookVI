@echo off
rem Builds the menu preview (preview.exe + a stand-in ScriptHookVI.dll) into tools\preview\out and copies the trainer there.
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not exist out mkdir out
cl /nologo /O2 /MT /LD stub.cpp /Foout\ /Feout\ScriptHookVI.dll || exit /b 1
cl /nologo /O2 /MT preview.cpp /Foout\ /Feout\preview.exe /link user32.lib gdi32.lib msimg32.lib || exit /b 1
copy /y ..\..\out\NativeTrainerVI.asi out\ >nul || exit /b 1
echo PREVIEW BUILD OK
