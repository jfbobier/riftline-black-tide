# SPDX-License-Identifier: MIT
# Retain the original game command while sharing the engine runner.
& (Join-Path $PSScriptRoot '..\engine\harness\Test-OpenXR.ps1') -Executable (Join-Path $PSScriptRoot '..\Riftline.exe') @args
