@echo off
cd /d "%~dp0"
start "" "%~dp0Riftline.exe" --vr --native "--contract=%~dp0games\black-tide\contracts\the-last-fare.rift"
