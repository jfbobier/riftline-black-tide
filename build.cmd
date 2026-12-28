@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>nul
if errorlevel 1 (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
where cl.exe >nul 2>nul || (echo Install Visual Studio C++ Build Tools with a Windows SDK & exit /b 1)
if not defined RIFT_BUILD set "RIFT_BUILD=build"
if not exist "%RIFT_BUILD%" mkdir "%RIFT_BUILD%"
cl.exe /nologo /std:c++20 /EHsc /O2 /MT /W4 /wd4324 /permissive- /utf-8 /DUNICODE /D_UNICODE /DNDEBUG /Ivendor /Fo"%RIFT_BUILD%\main.obj" src\main.cpp /FeRiftline.exe /link /SUBSYSTEM:WINDOWS /MACHINE:X64 user32.lib shell32.lib gdi32.lib ole32.lib d3d11.lib dxgi.lib d3dcompiler.lib xaudio2.lib vendor\openxr\openxr_loader.lib
exit /b %errorlevel%
