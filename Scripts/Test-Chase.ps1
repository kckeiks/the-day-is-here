param([Parameter(Mandatory)][string]$Package, [int]$Port = 17786)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path (Join-Path $Package 'TheDayIsHere\Binaries\Win64\TheDayIsHere.exe')).Path
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) ('Saved\Chase-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $logs | Out-Null
Write-Host "Logs in $logs"
$common = '-NoSteam -DirectLAN -TestChase -ZombieSeed=61 -nullrhi -unattended -nosound -forcelogflush -ExecCmds="t.MaxFPS 60"'
function Test-HiddenRoute([string]$route) {
    $log = Join-Path $logs "$route.log"
    $solo = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
        "/Engine/Maps/Entry $common -$route -UseFixedTimeStep -FPS=60 -seconds=23 -abslog=`"$log`"")
    if (!$solo.WaitForExit(35000) -or $solo.ExitCode -ne 0) { throw "$route failed" }
    $lines = Get-Content $log
    if (!($lines -match 'Trail sprint observed') -or !($lines -match 'Trail clock frozen') -or !($lines -match 'Trail sprint projected') -or !($lines -match 'Trail pause passed')) {
        throw "Missing sprint or pause result for $route"
    }
    $samples = @($lines | ForEach-Object { if ($_ -match 'Trail sample (.+)$') { $Matches[1] } })
    if ($samples.Count -lt 8) { throw "Incomplete trail for $route" }
    return $samples -join '|'
}
$forward = Test-HiddenRoute 'ContinueAhead'
$reverse = Test-HiddenRoute 'DoubleBack'
if ($forward -ne $reverse) { throw 'Movement behind cover changed the investigation' }
Write-Host 'PASS. Identical sprint investigations and frozen solo pause.'
$server = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
    "/Engine/Maps/Entry?listen -multihome=127.0.0.1 -port=$Port $common -seconds=46 -abslog=`"$logs\Host.log`"")
Start-Sleep -Seconds 7
if ($server.HasExited) { throw 'Host exited early' }
$client = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
    "127.0.0.1:$Port $common -seconds=9 -abslog=`"$logs\Guest.log`"")
if (!$client.WaitForExit(25000) -or $client.ExitCode -ne 0) { throw 'Guest failed' }
if (!$server.WaitForExit(40000) -or $server.ExitCode -ne 0) { throw 'Host failed' }
$serverLog = Get-Content "$logs\Host.log"
$clientLog = Get-Content "$logs\Guest.log"
foreach ($check in 'roaming without players','investigating','searched frozen sighting','reached host','ignored closer hidden guest','reached guest',
    'switched from unreachable guest','reacquired guest','retargeted host','roaming after unreachable host','resumed roaming') {
    if (!($serverLog -match "Chase $check")) { throw "Missing chase result $check" }
}
if ($serverLog -match 'Chase hidden observation changed') { throw 'Hidden movement changed the trail' }
if ($serverLog -match 'Chase obstacle violation|Chase sample (?!3 )') { throw 'Invalid route or enemy count' }
if ($serverLog -match 'Chase sample 3 (.+)$') {
    # The first 0.4 seconds of pursuit are unobstructed, starting from the reset formation.
    $samples = @($serverLog -match 'Chase sample 3 ' | ForEach-Object { ($_ -split 'Chase sample 3 ')[1] })
    foreach ($index in 0..2) {
        $start = @((100 * ($index - 1)), -100)
        $end = $samples[7].Split(' ')[$index].Split(',')
        $dx = [double]$end[0] - [double]$start[0]
        $dy = [double]$end[1] - [double]$start[1]
        $speed = [Math]::Sqrt($dx*$dx + $dy*$dy) / 0.4
        if ([Math]::Abs($speed - 560) -gt 35) { throw "Unexpected sampled speed $speed" }
    }
}
function Get-ChasePositions($lines) {
    foreach ($line in $lines) {
        if ($line -match 'Chase sample 3 (.+)$') { ($Matches[1].Split(' ') | Sort-Object) -join ' ' }
    }
}
$authority = @(Get-ChasePositions $serverLog)
$replica = @(Get-ChasePositions $clientLog)

if (!($clientLog -match 'Chase guest synchronized') -or ($replica | Sort-Object -Unique).Count -lt 5) {
    throw 'Guest did not receive the chase'
}
if ($authority -notcontains $replica[-1]) { throw 'Guest endpoint differs from server' }
Write-Host "PASS. Three enemies, roaming, memory, speed, cover, reachability, reacquisition, guest sync and disconnect."
Write-Host "Shared guest endpoint $($replica[-1])"
