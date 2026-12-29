# SPDX-License-Identifier: MIT
# Optional NVIDIA runtime, kept outside the source and build.
[CmdletBinding()]
param([string] $Archive)
$ErrorActionPreference = 'Stop'
$zipName = 'streamline-sdk-v2.14.16.zip'
$sha = '32041e51db0cab709a271b72a352281b690c2abbd669a827809401a5dd23956b'
$download = !$Archive
$dir = Join-Path $PSScriptRoot 'NVIDIA\Streamline'
$files = @('sl.interposer.dll','sl.common.dll','sl.dlss.dll','nvngx_dlss.dll','nvngx_dlss.license.txt')
if ($download) {
    $Archive = Join-Path ([IO.Path]::GetTempPath()) ("Riftline-" + [guid]::NewGuid() + '.zip')
}
try {
    if ($download) {
        Write-Output "Downloading NVIDIA Streamline 2.14.16 from GitHub"
        $ProgressPreference='SilentlyContinue'
        Invoke-WebRequest -UseBasicParsing -Uri "https://github.com/NVIDIA-RTX/Streamline/releases/download/v2.14.16/$zipName" -OutFile $Archive
    }
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $Archive).Hash -ne $sha) {
        throw 'Unexpected Streamline ZIP. No files have been installed.'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $z=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Archive).Path)
    try {
        $null=New-Item -ItemType Directory -Force -Path $dir
        foreach($name in $files) {
            $item=$z.GetEntry("bin/x64/$name")
            [IO.Compression.ZipFileExtensions]::ExtractToFile($item,(Join-Path $dir $name),$true)
        }
    } finally { $z.Dispose() }
    Write-Output 'Installed NVIDIA DLSS Super Resolution. See NVIDIA\Streamline\nvngx_dlss.license.txt for the runtime license.'
} finally {
    if ($download -and (Test-Path -LiteralPath $Archive)) {Remove-Item -LiteralPath $Archive -Force}
}
