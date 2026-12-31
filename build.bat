@echo off
setlocal
rem Use an x64 Native Tools Command Prompt for Visual Studio 2022 or later.
if not exist build mkdir build
rc /nologo /fo build\SproutPaw.res SproutPaw.rc || exit /b 1
cl /nologo /O2 /utf-8 /W4 /Fobuild\SproutPaw.obj /FeSproutPaw-4.3.exe app.c build\SproutPaw.res kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib shcore.lib /link /subsystem:windows /manifest:no /dynamicbase /nxcompat || exit /b 1
echo Built SproutPaw-4.3.exe
