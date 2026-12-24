[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$EngineRoot,
    [string]$Destination
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Dirty = @(git -C $ProjectRoot status --porcelain)
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect source repository.' }
if ($Dirty.Count -gt 0) { throw 'Commit and push the intended source changes before verifying a clean checkout.' }
$Commit = (git -C $ProjectRoot rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot resolve the intended source commit.' }
$Origin = (git -C $ProjectRoot remote get-url origin).Trim()
if ($LASTEXITCODE -ne 0) { throw 'Cannot resolve origin.' }

if (-not $Destination) {
    $Destination = Join-Path $ProjectRoot ("Artifacts\CleanCheckout-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
}
$Destination = [System.IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $Destination) { throw "Clean checkout destination already exists: $Destination" }
$Parent = Split-Path -Parent $Destination
New-Item -ItemType Directory -Force -Path $Parent | Out-Null

git clone --no-local $Origin $Destination
if ($LASTEXITCODE -ne 0) { throw 'Authenticated remote clone failed.' }
git -C $Destination checkout --detach $Commit
if ($LASTEXITCODE -ne 0) { throw "The target commit $Commit is not available from the remote." }
git -C $Destination lfs install --local
if ($LASTEXITCODE -ne 0) { throw 'Git LFS setup failed in the clean checkout.' }
git -C $Destination lfs pull
if ($LASTEXITCODE -ne 0) { throw 'Git LFS download failed in the clean checkout.' }
git -C $Destination lfs fsck
if ($LASTEXITCODE -ne 0) { throw 'Git LFS object validation failed.' }

$CloneDirty = @(git -C $Destination status --porcelain)
if ($LASTEXITCODE -ne 0 -or $CloneDirty.Count -gt 0) { throw 'The fresh checkout is not clean.' }
Write-Host "Clean authenticated checkout verified: $Commit"
Write-Host "Building the fresh checkout: $Destination"
& (Join-Path $Destination 'Scripts\Build-Windows.ps1') -EngineRoot $EngineRoot -Action Package
Write-Host "Clean checkout and Windows package succeeded for $Commit"
