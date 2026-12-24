@echo off
pushd "%~dp0"
powershell.exe -NoProfile -Command "$ip = Read-Host 'Host IPv4 address'; if ($ip -match '^(\d{1,3}\.){3}\d{1,3}$' -and ($ip -as [ipaddress])) { Start-Process .\TheDayIsHere.exe -ArgumentList ($ip + ':7777 -NoSteam -DirectLAN') } else { Write-Error 'Invalid IPv4 address'; exit 1 }"
if errorlevel 1 pause
popd
