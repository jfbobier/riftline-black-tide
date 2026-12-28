@echo off
setlocal
rem Run in an empty working directory with at least 15 GB free.
if exist preview.rgba exit /b 2
if exist preview.s16 exit /b 2
if exist Black-Tide.mp4 exit /b 2
if not defined RIFT_FFMPEG set "RIFT_FFMPEG=ffmpeg.exe"
"%RIFT_FFMPEG%" -version >nul 2>nul || (echo Install FFmpeg with libx264 and AAC & exit /b 1)
pushd .
call "%~dp0..\build.cmd" Showcase
set "buildResult=%errorlevel%"
popd
if not "%buildResult%"=="0" exit /b 1
"%~dp0..\Showcase.exe" "%~dp0..\games\black-tide"
if errorlevel 1 exit /b 1
"%RIFT_FFMPEG%" -hide_banner -loglevel error -n -f rawvideo -pix_fmt rgba -s 1920x1080 -r 30 -i preview.rgba -f s16le -ar 44100 -ac 2 -i preview.s16 -vf "fade=t=in:d=0.18,format=yuv420p" -c:v libx264 -threads 5 -crf 22 -preset faster -c:a aac -b:a 160k -movflags +faststart Black-Tide.mp4
exit /b %errorlevel%
