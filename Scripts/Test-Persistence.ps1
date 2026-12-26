param([Parameter(Mandatory)][string]$Package, [int]$Port = 17790)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path (Join-Path $Package 'TheDayIsHere\Binaries\Win64\TheDayIsHere.exe')).Path
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) ('Saved\Persistence-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $logs | Out-Null
Write-Host "Logs in $logs"
$common = '-NoSteam -DirectLAN -nullrhi -unattended -nosound -ExecCmds="t.MaxFPS 45"'
foreach ($case in 'Connected','Departed') {
    $flags = '-TestPersistence'
    if ($case -eq 'Departed') { $flags += ' -DepartFirst' }
    foreach ($phase in 'Save','Reload') {
        $hostLog = "$logs\$case-$phase-Host.log"
        $guestLog = "$logs\$case-$phase-Guest.log"
        $guestFlags = ''
        if ($phase -eq 'Reload') {
            $flags += ' -ReloadWorld'
            $guestFlags = $flags
        }
        $server = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
            "/Engine/Maps/Entry -multihome=127.0.0.1 -port=$Port $common $flags -seconds=24 " +
            "-UserDir=`"$logs\$case`" -abslog=`"$hostLog`"")
        & "$PSScriptRoot\Wait-HostLog.ps1" $server $hostLog "IpNetDriver listening on port $Port"
        $guestSeconds = if ($case -eq 'Departed' -and $phase -eq 'Save') { 3 } else { 5 }
        $client = Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList (
            "127.0.0.1:$Port $common $guestFlags -seconds=$guestSeconds -abslog=`"$guestLog`"")
        if (!$client.WaitForExit(60000) -or $client.ExitCode -ne 0) { throw "Guest failed" }
        $exitSave = $case -eq 'Connected' -and $phase -eq 'Save'
        $hostTimeout = if ($exitSave) { 10000 } else { 60000 }
        if (!$server.WaitForExit($hostTimeout) -or $server.ExitCode -ne 0) { throw "Host failed to exit" }
        if ($phase -eq 'Save') {
            if (!(Select-String -Path $hostLog -Pattern 'Persistence saved PASS' -Quiet)) { throw "$case save failed" }
            if ($exitSave -and !(Select-String -Path $hostLog -Pattern 'Persistence exit recovery PASS' -Quiet)) {
                throw 'The failed window close did not preserve the manual save and return to the menu'
            }
        } else {
            foreach ($log in $hostLog,$guestLog) {
                foreach ($step in 'restored','respawn','pursuit') {
                    if (!(Select-String -Path $log -Pattern "Persistence $step PASS" -Quiet)) { throw "$step failed in $log" }
                }
            }
        }
        Write-Host "$case $phase PASS"
    }
}
