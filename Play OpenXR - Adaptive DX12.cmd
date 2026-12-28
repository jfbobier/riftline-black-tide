@echo off
cd /d "%~dp0"
start "" "%~dp0Riftline.exe" --vr --dx12 --adaptive --scale=1 --target-hz=100
