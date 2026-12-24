[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$EngineRoot,
    [ValidateSet('Editor', 'Package')]
    [string]$Action = 'Package'
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $ProjectRoot 'TheDayIsHere.uproject'
$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
$Version = Get-Content -Raw (Join-Path $EngineRoot 'Engine\Build\Build.version') | ConvertFrom-Json
$ActualVersion = "$($Version.MajorVersion).$($Version.MinorVersion).$($Version.PatchVersion)"
if ($ActualVersion -ne '5.9.0') {
    throw "Expected Unreal Engine 5.9.0, got $ActualVersion. Both developers must use the pinned version."
}

$BatchFiles = Join-Path $EngineRoot 'Engine\Build\BatchFiles'
if ($Action -eq 'Editor') {
    $Build = Join-Path $BatchFiles 'Build.bat'
    & $Build TheDayIsHereEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReload
    if ($LASTEXITCODE -ne 0) { throw "Editor build failed (exit $LASTEXITCODE)." }
} else {
    $UAT = Join-Path $BatchFiles 'RunUAT.bat'
    # Each package gets a fresh archive so existing releases are never overwritten.
    $Archive = Join-Path $ProjectRoot ("Artifacts\Windows-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
    & $UAT BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -build -cook '-map=/Engine/Maps/Entry' -stage -pak -package -prereqs -archive "-archivedirectory=$Archive" -unattended -utf8output
    if ($LASTEXITCODE -ne 0) { throw "Windows package failed (exit $LASTEXITCODE)." }
    $Exe = Get-ChildItem -LiteralPath $Archive -Filter 'TheDayIsHere.exe' -File -Recurse |
        Sort-Object { $_.FullName.Length } | Select-Object -First 1
    if (-not $Exe) { throw "Packaging returned success but no TheDayIsHere.exe was found under $Archive." }
    Copy-Item -LiteralPath "$PSScriptRoot\Host-LAN.cmd", "$PSScriptRoot\Join-LAN.cmd", "$PSScriptRoot\Play-Steam.cmd", "$PSScriptRoot\STEAM-PLAYTEST.txt" -Destination $Exe.DirectoryName
    Write-Host "Package ready: $Archive"
    Write-Host "Launch: $($Exe.FullName)"
}
