param([Parameter(Mandatory)][string]$Package, [int]$Port = 17787, [switch]$EmulateNetwork)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path (Join-Path $Package 'TheDayIsHere\Binaries\Win64\TheDayIsHere.exe')).Path
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) ('Saved\Encounter-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $logs | Out-Null
Write-Host "Logs in $logs"
$common = '-NoSteam -DirectLAN -TestEncounter -ZombieSeed=78 -nullrhi -unattended -nosound -ExecCmds="t.MaxFPS 60"'
if ($EmulateNetwork) { $common += ' -PktLag=80 -PktLoss=2' }
$server = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
    "/Engine/Maps/Entry?listen -multihome=127.0.0.1 -port=$Port $common -seconds=26 -abslog=`"$logs\Host.log`"")
$deadline = (Get-Date).AddSeconds(35)
while (!(Test-Path "$logs\Host.log") -or !(Select-String -Path "$logs\Host.log" -Pattern 'Encounter host dead' -Quiet -ErrorAction SilentlyContinue)) {
    if ($server.HasExited -or (Get-Date) -gt $deadline) { throw 'Host did not die on contact' }
    Start-Sleep -Milliseconds 100
}
$client = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
    "127.0.0.1:$Port $common -seconds=18 -abslog=`"$logs\Guest.log`"")
foreach ($process in $client,$server) {
    if (!$process.WaitForExit(40000) -or $process.ExitCode -ne 0) { throw 'Encounter process failed' }
}
foreach ($peer in 'Host','Guest') {
    $lines = Get-Content "$logs\$peer.log"
    foreach ($check in 'host dead','both dead','both respawned','second deaths','second recovery','reset') {
        if (!($lines -match "Encounter $check")) { throw "$peer missed $check" }
    }
    if ($EmulateNetwork -and (!($lines -match 'PktLag set to 80') -or !($lines -match 'PktLoss set to 2'))) {
        throw "$peer did not apply network emulation"
    }
    Write-Host "$peer passed"
}
