@echo off
rem Builds build\gravelfeeder.dll with MSVC (Visual Studio 2022 or its Build Tools, "Desktop development with C++").
setlocal
call "%~dp0vsenv.bat" || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /O2 /MT /EHa /std:c++20 /DNDEBUG /W3 /D_CRT_SECURE_NO_WARNINGS /Isdk src\gravelfeeder.cpp src\game8bc.cpp src\keem_host.cpp /Fobuild\ /LD /Fe:build\gravelfeeder.dll /link user32.lib || (echo BUILD FAILED & exit /b 1)
echo built build\gravelfeeder.dll
