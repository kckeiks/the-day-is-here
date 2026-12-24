param([Parameter(Mandatory)][string]$Package, [int]$Port = 17785)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path (Join-Path $Package 'TheDayIsHere\Binaries\Win64\TheDayIsHere.exe')).Path
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) ('Saved\Reconnect-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $logs | Out-Null
Write-Host "Logs in $logs"
$common = '-NoSteam -DirectLAN -nullrhi -unattended -nosound'
$server = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
    "/Engine/Maps/Entry?listen -multihome=127.0.0.1 -port=$Port $common -TestReconnect -seconds=50 " +
    "-abslog=`"$logs\Host.log`" -ExecCmds=`"t.MaxFPS 45,Playground.TestReconnect`"")
$deadline = (Get-Date).AddSeconds(120)
while (!(Test-Path "$logs\Host.log") -or !(Select-String -Path "$logs\Host.log" -Pattern "IpNetDriver listening on port $Port" -Quiet)) {
    if ($server.HasExited -or (Get-Date) -gt $deadline) { throw 'Host did not start listening' }
    Start-Sleep -Milliseconds 250
}
foreach ($cycle in 1..3) {
    if ($server.HasExited) { throw 'Host exited early' }
    $client = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
        "127.0.0.1:$Port $common -seconds=5 -abslog=`"$logs\Guest$cycle.log`" -ExecCmds=`"t.MaxFPS 45`"")
    if (!$client.WaitForExit(90000) -or $client.ExitCode -ne 0) { throw "Guest $cycle failed" }
    Start-Sleep -Seconds 1
}
if (!$server.WaitForExit(60000) -or $server.ExitCode -ne 0) { throw 'Host failed' }
$checks = Select-String -Path "$logs\Host.log" -Pattern 'Reconnect check|Guest return|Guest left'
$checks.Line
foreach ($step in 0..5) {
    if (!($checks.Line -match "Reconnect check ${step}: PASS")) { throw "Missing pass for step $step" }
}
