param([System.Diagnostics.Process]$Server, [string]$Log, [string]$Cue, [int]$TimeoutSeconds = 120)
$deadline = (Get-Date).AddSeconds($TimeoutSeconds)
while (!(Test-Path -LiteralPath $Log) -or !(Select-String -LiteralPath $Log -SimpleMatch $Cue -Quiet -ErrorAction SilentlyContinue)) {
    if ($Server.HasExited -or (Get-Date) -gt $deadline) { throw "Host did not report '$Cue' in $Log" }
    Start-Sleep -Milliseconds 100
}
