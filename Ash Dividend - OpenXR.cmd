@echo off
cd /d "%~dp0"
start "" "%~dp0Riftline.exe" --vr --dx12 --adaptive --scale=1 "--contract=%~dp0games\black-tide\contracts\ash-dividend.rift"
