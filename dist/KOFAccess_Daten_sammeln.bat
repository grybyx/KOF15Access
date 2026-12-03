@echo off
chcp 65001 >nul
setlocal
set "SRC=%~dp0"
echo KOFAccess: Daten werden gesammelt ...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$stamp = Get-Date -Format 'yyyy-MM-dd_HH-mm';" ^
  "$desk = [Environment]::GetFolderPath('Desktop');" ^
  "$zip = Join-Path $desk ('KOFAccess_Daten_' + $stamp + '.zip');" ^
  "$dirs = @('%SRC%', (Join-Path $env:LOCALAPPDATA 'KOFAccess'));" ^
  "$files = @();" ^
  "foreach ($d in $dirs) { if (Test-Path $d) { $files += Get-ChildItem -Path $d -Recurse -File | Where-Object { $_.Extension -in '.log','.ini','.txt' -and $_.Length -lt 60MB } } };" ^
  "if ($files.Count -eq 0) { Write-Host 'Keine Daten gefunden.'; exit 1 };" ^
  "$tmp = Join-Path $env:TEMP ('KOFAccess_' + $stamp); if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }; New-Item -ItemType Directory $tmp | Out-Null;" ^
  "foreach ($f in $files) { $rel = $f.Directory.Name; $t = Join-Path $tmp $rel; if (-not (Test-Path $t)) { New-Item -ItemType Directory $t | Out-Null }; Copy-Item $f.FullName $t -Force };" ^
  "Compress-Archive -Path (Join-Path $tmp '*') -DestinationPath $zip -Force; Remove-Item $tmp -Recurse -Force;" ^
  "$last = $files | Where-Object { $_.Name -eq 'KOFAccess.log' } | Sort-Object LastWriteTime -Descending | Select-Object -First 1;" ^
  "if ($last) { Write-Host ('Letztes Mod-Protokoll: ' + $last.LastWriteTime) };" ^
  "Write-Host ('Fertig: ' + $zip)"
echo.
pause
