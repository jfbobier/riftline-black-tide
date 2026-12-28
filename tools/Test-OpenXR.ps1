# SPDX-License-Identifier: MIT
# For the developer's local OpenXR Simulator build. Process-local overrides only.
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Manifest,
    [string] $OutputDirectory = (Join-Path $PWD 'xr-capture'),
    [ValidateRange(320,4096)] [int] $Width = 1280,
    [ValidateRange(240,4096)] [int] $Height = 1400,
    [ValidateRange(1,75)] [int] $Stop = 1,
    [switch] $ExpectStickMotion,
    [switch] $StairTest,
    [switch] $ExerciseActions,
    [ValidateSet('underpass','skybridge')] [string] $Deck,
    [string] $ValidationLayerDirectory
)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\Riftline.exe')).Path
$manifestPath = (Resolve-Path -LiteralPath $Manifest).Path
$run = Join-Path $OutputDirectory ('run-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$data = Join-Path $run 'simulator'
New-Item -ItemType Directory -Path $data -Force | Out-Null
$run = (Resolve-Path -LiteralPath $run).Path
$data = (Resolve-Path -LiteralPath $data).Path
$log = Join-Path $run 'Riftline.log'
$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $exe
$start.UseShellExecute = $false
$start.WorkingDirectory = $run
$start.WindowStyle = [System.Diagnostics.ProcessWindowStyle]::Hidden
$start.Arguments = "--xr-test --native --stop=$Stop"
if ($Deck) {
    if ($Stop -ne 28) {throw 'Use -Stop 28 for the Kite Market bridge test.'}
    $start.Arguments += " --$Deck"
}
if ($StairTest) {
    if (!$ExpectStickMotion -or $Stop -ne 27) {throw 'Stair test uses -Stop 27 -ExpectStickMotion and the stick simulator'}
    $start.Arguments += " --stairs"
}
$start.EnvironmentVariables['XR_RUNTIME_JSON'] = $manifestPath
$start.EnvironmentVariables['SIMXR_DATA_DIR'] = $data
$start.EnvironmentVariables['SIMXR_AUTOMATION_ONLY'] = '1'
if ($ValidationLayerDirectory) {
    $start.EnvironmentVariables['XR_API_LAYER_PATH'] = (Resolve-Path -LiteralPath $ValidationLayerDirectory).Path
    $start.EnvironmentVariables['XR_ENABLE_API_LAYERS'] = 'XR_APILAYER_LUNARG_core_validation'
    $start.EnvironmentVariables['XR_CORE_VALIDATION_EXPORT_TYPE'] = 'text'
    $start.EnvironmentVariables['XR_CORE_VALIDATION_FILE_NAME'] = 'validation.txt'
}
@{headset_profile='quest3';render_width=$Width;render_height=$Height;asymmetric_fov=$true;ipd_mm=64} |
    ConvertTo-Json | Set-Content -Encoding ascii -LiteralPath (Join-Path $data 'settings.json')
'{"hand":1,"posX":0.23,"posY":-0.2,"posZ":-0.4,"yaw":0,"pitch":0.10,"trigger":1}' |
    Set-Content -Encoding ascii -LiteralPath (Join-Path $data 'controller_pose_command.json')
$process = [System.Diagnostics.Process]::Start($start)
$limit = (Get-Date).AddSeconds(45)
while (!$process.HasExited -and (Get-Date) -lt $limit) {
    if ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -SimpleMatch 'Frame 5 IPD' -Quiet)) {
        # Publish only complete JSON. The runtime polls the directory while
        # rendering and can consume an empty file during Set-Content.
        $pending = Join-Path $data 'head_pose_command.pending'
        $command = Join-Path $data 'head_pose_command.json'
        $ack = Join-Path $data 'command_ack.json'
        $pose = '{"x":0.1,"y":1.70,"z":0,"yaw":0.29,"pitch":0.12,"roll":0}'
        for ($attempt = 0; $attempt -lt 4 -and !$process.HasExited; $attempt++) {
            if (![IO.File]::Exists($command)) {
                [IO.File]::WriteAllText($pending, $pose, [Text.Encoding]::ASCII)
                [IO.File]::Move($pending, $command)
            }
            Start-Sleep -Milliseconds 45
            if ((Test-Path -LiteralPath $ack) -and (Select-String -LiteralPath $ack -SimpleMatch 'head_pose' -Quiet)) {break}
        }
        break
    }
    Start-Sleep -Milliseconds 10
}
if (!$process.WaitForExit(45000)) { throw "Timeout. Check $log" }
if ($process.ExitCode -ne 0) { throw "Process exit $($process.ExitCode). Check $log" }
$lines = Get-Content -LiteralPath $log
$lines | Select-String 'Runtime|Render resolution|Frame 3 |Frame 23 |GPU render|Submitted|Exit'
if (!($lines -match 'Submitted 32 stereo frames, tracked 1, fired 1')) {throw "Input test failed. See $log"}
if ($Deck) {
    $target = if ($Deck -eq 'underpass') { 0 } else { 3.82 }
    $samples = $lines | Where-Object { $_ -match '^Frame [0-9]+ ' }
    if ($samples.Count -ne 32) {throw "Missing frame logs. See $log"}
    foreach ($frame in $samples) {
        if (!($frame -match 'offset [-0-9.]+,(-[0-9.]+) elevation ([-0-9.]+)') -or
            [math]::Abs([double]$Matches[1]+34.6) -gt .01 -or
            [math]::Abs([double]$Matches[2]-$target) -gt .01) {throw "Wrong deck on $frame"}
    }
}
if ($ExerciseActions) {
    foreach ($field in 'offhand','jet','focus','pull','recall','bash','dash'){
        if (!($lines -match (" "+$field+" 1 "))) {throw "Missing input $field in $log"}
    }
    if (!($lines -match ' slow [1-9]') -or !($lines -match ' lift [1-9]')) {throw "Power not engaged in $log"}
    $lines | Select-String '^Frame (4|11|26|30) '
}
if ($ExpectStickMotion) {
    # Requires the separate test-only simulator-sticks.patch. One rightward
    # snap at startup, then the opposite 0.29 radian simulated head turn.
    if (!($lines -match 'head dir 0\.5[0-9]*,') -or !($lines -match 'head dir 0\.22[0-9]*,0\.11')) {
        throw "Expected a single snap turn followed by a head turn. See $log"
    }
    $frame = $lines | Where-Object { $_ -match '^Frame 31 ' } | Select-Object -First 1
    if (!($frame -match 'walk 0,1 offset ([0-9.]+),(-[0-9.]+)') -or
        [double]$Matches[1] -le 0.05 -or [double]$Matches[2] -ge -0.25) {
        throw "Forward stick movement was not observed. See $log"
    }
    if ($StairTest) {
        if (!($frame -match 'elevation ([0-9.]+)') -or [double]$Matches[1] -le .45) {throw "No stair climb observed. See $log"}
    }
} elseif (!($lines -match 'head dir -0.28[0-9]*,0.11')) {throw "Head pose update was not observed. See $log"}
foreach ($file in 'left03.bmp','right03.bmp','left23.bmp','right23.bmp') {
    if (!(Test-Path -LiteralPath (Join-Path $run $file))) { throw "Missing $file" }
}
if ($ValidationLayerDirectory) {
    $validation = Get-Content -LiteralPath (Join-Path $run 'validation.txt')
    if (!($validation -match 'initialized') -or ($validation -match 'VALID_ERROR|VALID_WARNING')) {
        throw "Check validation.txt in $run"
    }
}
Write-Output "Passed. See $run"
