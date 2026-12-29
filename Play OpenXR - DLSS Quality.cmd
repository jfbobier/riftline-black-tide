@echo off
cd /d "%~dp0"
if not exist "NVIDIA\Streamline\nvngx_dlss.dll" (
    echo DLSS Quality needs the optional NVIDIA runtime.
    echo Review the NVIDIA license linked in engine\DLSS.md before installing.
    choice /M "Download and install NVIDIA Streamline 2.14.16 for this game"
    if errorlevel 2 goto fallback
    powershell.exe -NoProfile -File "%~dp0Install-DLSS.ps1"
    if errorlevel 1 goto fallback
)
start "" "%~dp0Riftline.exe" --vr --native --dx12 --dlss-quality
exit /b
:fallback
echo Starting native DX12 with adaptive resolution.
start "" "%~dp0Riftline.exe" --vr --dx12 --adaptive --scale=1 --target-hz=100
