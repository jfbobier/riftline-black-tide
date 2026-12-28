@echo off
setlocal
rem Run in an empty working directory with at least 15 GB free.
if exist preview.rgba exit /b 2
if exist preview.s16 exit /b 2
if exist Black-Tide.mp4 exit /b 2
if not defined RIFT_FFMPEG set "RIFT_FFMPEG=ffmpeg.exe"
"%RIFT_FFMPEG%" -version >nul 2>nul || (echo Install FFmpeg with libx264 and AAC & exit /b 1)
where cl.exe >nul 2>nul
if errorlevel 1 (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
cl.exe /nologo /std:c++20 /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DNDEBUG "%~dp0Showcase.cpp" /FeShowcase.exe /link /MACHINE:X64 user32.lib gdi32.lib ole32.lib d3d11.lib dxgi.lib d3dcompiler.lib xaudio2.lib
if errorlevel 1 exit /b 1
.\Showcase.exe "%~dp0.."
if errorlevel 1 exit /b 1
"%RIFT_FFMPEG%" -hide_banner -loglevel error -n -f rawvideo -pix_fmt rgba -s 1920x1080 -r 30 -i preview.rgba -f s16le -ar 44100 -ac 2 -i preview.s16 -vf "fade=t=in:d=0.18,format=yuv420p" -c:v libx264 -threads 5 -crf 22 -preset faster -c:a aac -b:a 160k -movflags +faststart Black-Tide.mp4
exit /b %errorlevel%
