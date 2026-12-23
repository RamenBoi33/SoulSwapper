# Turns on Soul Swapper OR Modmee, never both. The game must be closed.
#   switch.ps1 soulswapper | modmee | status      (-Plugins: the game's plugins folder, if this folder is not beside it)
param([ValidateSet('soulswapper', 'modmee', 'status')][string]$To = 'status', [string]$Plugins = (Join-Path (Split-Path $PSScriptRoot -Parent) 'plugins'), [switch]$SkipGameCheck)
$ErrorActionPreference = 'Stop'
$off = Join-Path $Plugins '.disabled'
function Test-On($n) { Test-Path -LiteralPath (Join-Path $Plugins "$n.asi") }
function Show-Status {
    foreach ($n in 'soulswapper', 'modmee') { '{0,-12} {1}' -f $n, $(if (Test-On $n) { 'ON' } elseif (Test-Path -LiteralPath (Join-Path $off "$n.asi")) { 'off' } else { 'not installed' }) }
}
if ($To -eq 'status') { Show-Status; return }
if (-not $SkipGameCheck -and (Get-Process -Name vodka -ErrorAction SilentlyContinue)) { Write-Host 'The game is running. Close it first; nothing was changed.'; exit 1 }
$other = if ($To -eq 'soulswapper') { 'modmee' } else { 'soulswapper' }
$parked = Join-Path $off "$To.asi"
if (-not (Test-On $To) -and -not (Test-Path -LiteralPath $parked)) { Write-Host "$To.asi is not there; nothing was changed."; exit 1 }
New-Item -ItemType Directory -Force $off | Out-Null
# off first, then on: never both. An older copy of the same file in .disabled is kept beside it.
if (Test-On $other) {
    $dst = Join-Path $off "$other.asi"
    if (Test-Path -LiteralPath $dst) { Move-Item -LiteralPath $dst "$dst.old-$(Get-Date -Format yyyyMMdd-HHmmss)" }
    Move-Item -LiteralPath (Join-Path $Plugins "$other.asi") $dst
}
if (-not (Test-On $To)) { Move-Item -LiteralPath $parked (Join-Path $Plugins "$To.asi") }
Show-Status
