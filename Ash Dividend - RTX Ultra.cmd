@echo off
setlocal
cd /d "%~dp0"
set "mode=--adaptive --target-hz=100"
if exist "NVIDIA\Streamline\nvngx_dlss.dll" set "mode=--dlss-quality --target-hz=100"
start "" "%~dp0Riftline.exe" --vr --native --dx12 --rtx-ultra %mode% "--contract=%~dp0games\black-tide\contracts\ash-dividend.rift"
