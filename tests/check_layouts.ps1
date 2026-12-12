# check_layouts.ps1: compiles the master game's layout checks (the static_asserts of the original class sizes and
# offsets, ..\..\recon\LayoutChecks by default) against this tree's headers, syntax only. A class whose layout differs
# fails unless it is on the reviewed list below: only classes the game itself allocates (new, sizeof) may change.
# The level files (.cpu.spc) hold their nodes in place at the original size, and RttiSlRegisterHandler refuses a node
# class whose size differs: the NiGHTS portals went missing so when SeInstanceParticleSystemNode grew.
# Needs a built tree (build.bat): the compiler options are read from MSBuild's command logs.
param([string]$Checks = (Join-Path $PSScriptRoot "..\..\recon\LayoutChecks"))
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent

# changed on purpose by the uncapped frame rate work, and allocated by the game (none is read from the level files)
$reviewed = @(
    "PcGameSettings",            # the settings: one static instance
    "BoatShadowRenderable",      # BoatShadowRenderable::Allocate: sizeof
    "EntityVisibilityInfo",      # EntityVisibilityManager: new
    "RacerEffects",              # ServiceFactory: new
    "CarSkidMarks",              # World: new CarSkidMarks
    "CarSkidMarkInterface",      # CarSkidMarks: new[]
    "GameEffectBoost",           # RacerEffects' member
    "SlInstanceParticleEmitter", # the particle allocator: sizeof
    "Splash"                     # Water13Simulation: new (the water splash classes)
)

if (-not (Test-Path $Checks)) { Write-Output "SKIP  layout checks: $Checks not found"; exit 0 }
$obj = Join-Path $root "build\PcDx9\Release\obj"
$batch = Join-Path ([System.IO.Path]::GetTempPath()) "sart_layout_checks.bat"
$lines = @("@echo off", ('call "{0}" >nul' -f (Join-Path $root "toolchains\vc10\vc10env.bat")))
foreach ($file in Get-ChildItem $Checks -Filter "*_Layout.cpp" | Sort-Object Name) {
    $tlog = Join-Path $obj ($file.BaseName -replace "_Layout$", "") | Join-Path -ChildPath "cl.command.1.tlog"
    if (-not (Test-Path $tlog)) { $tlog = Join-Path $obj "Race\cl.command.1.tlog" }
    if (-not (Test-Path $tlog)) { Write-Output "FAIL  layout checks: no compiler command log: build the game first"; exit 1 }
    $command = @([System.IO.File]::ReadAllText($tlog, [System.Text.Encoding]::Unicode) -split "`r?`n" | Where-Object { $_.StartsWith("/c ") })[0]
    $command = $command -replace ' /Fo"[^"]*"| /Fd"[^"]*"| /MP|^/c', '' -replace ' [A-Za-z]:\\[^/"]*$', ''
    $lines += "echo ==== " + $file.Name
    $lines += ('cl /Zs {0} "{1}"' -f $command, $file.FullName)
}
Set-Content -Path $batch -Value $lines -Encoding ASCII
$log = [System.IO.Path]::ChangeExtension($batch, ".log")
$ErrorActionPreference = "Continue"
& $batch *> $log
$ErrorActionPreference = "Stop"
$output = @(Get-Content $log)
Remove-Item $batch, $log

$changed = @($output | ForEach-Object { if ($_ -match "error C2338: layout of ([A-Za-z0-9_:]+)") { $Matches[1] } } | Select-Object -Unique)
$other = @($output | Where-Object { $_ -match "error|D8003" -and $_ -notmatch "C2338: layout of" })
$unreviewed = @($changed | Where-Object { $reviewed -notcontains $_ })
$files = @($output | Where-Object { $_ -like "==== *" }).Count
Write-Output ("layout checks: {0} files, {1} classes changed from the original ({2} reviewed)" -f $files, $changed.Count, ($changed.Count - $unreviewed.Count))
foreach ($line in $other) { Write-Output "  $line" }
if ($unreviewed.Count -gt 0) { Write-Output ("FAIL  layout changed, not reviewed: " + ($unreviewed -join ", ")); exit 1 }
if ($other.Count -gt 0) { Write-Output "FAIL  layout checks did not compile"; exit 1 }
Write-Output "PASS  layout checks"
