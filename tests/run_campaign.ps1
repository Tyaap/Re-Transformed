# Not from the original game: the uncapped frame rate test campaign (docs/UncappedFrameRate_Status.md). Starts a race on
# every grand prix track and a range of party play and World Tour events (the game's own list, SART_EVENTLIST), each
# through run_game_tests.ps1 in the given modes, and gathers the results in build\tests\campaign\report.txt; each case's
# logs, screenshots and frame bursts are kept in build\tests\campaign\<case>\<mode>.
#   -Modes     run_game_tests.ps1 modes for each case (default: 240 Hz under a 144 cap, and the 60 Hz tick groups)
#   -Cases     gp, pp, wt or a mix ("gp,pp,wt"); -Only "gp,3,1" (or "pp,5", "wt,12") runs one case
#   -NoMirror  grand prix tracks unmirrored only
#   -PerMode   World Tour and party play: how many events of each mode (default 2; 0: all)
#   -Exe       the game to run (default the build's; a copy lets the build go on during a long campaign)
# Exit code 0 when every case passed.
param(
    [string]$Modes = "sim240_144,uncapped144",
    [string]$Cases = "gp,pp,wt",
    [string]$Only = "",
    [int]$PerMode = 2,
    [switch]$NoMirror,
    [int]$Seconds = 25,
    [string]$Capture = "8",
    [string]$GameDir = "",
    [string]$Exe = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$runner = Join-Path $PSScriptRoot "run_game_tests.ps1"
$gameOut = Join-Path $root "build\tests\game"
$outRoot = Join-Path $root "build\tests\campaign"
New-Item -ItemType Directory -Force $outRoot | Out-Null
$listPath = Join-Path $outRoot "events.txt"
$extra = @{}
if ($GameDir -ne "") { $extra["GameDir"] = $GameDir }
# the game for run_game_tests.ps1 (an environment variable: a path with "&" does not survive a child's command line)
if ($Exe -ne "") { [Environment]::SetEnvironmentVariable("SART_TEST_EXE", $Exe, "Process") }

function Invoke-Case($name, $race, $eventId, $modes, $seconds, $capture, $listFile) {
    $runArgs = @{ Modes = $modes; Seconds = [int]$seconds; Race = "$race" }
    if ($eventId -ne "") { $runArgs["Event"] = $eventId }
    if ($capture -ne "") { $runArgs["Capture"] = $capture }
    if ($listFile -ne "") { $runArgs["EventList"] = $listFile }
    foreach ($e in $extra.GetEnumerator()) { $runArgs[$e.Key] = $e.Value }
    $argList = @("-ExecutionPolicy", "Bypass", "-File", $runner)
    foreach ($e in $runArgs.GetEnumerator()) { $argList += "-$($e.Key)"; $argList += "$($e.Value)" }
    & powershell @argList *> (Join-Path $outRoot "last_run.log")
    $code = $LASTEXITCODE
    $dir = Join-Path $outRoot $name
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    New-Item -ItemType Directory -Force $dir | Out-Null
    foreach ($mode in $modes.Split(",")) {
        $src = Join-Path $gameOut $mode.Trim()
        if (Test-Path $src) { Copy-Item -Recurse $src (Join-Path $dir $mode.Trim()) }
    }
    $report = Join-Path $gameOut "report.txt"
    if (Test-Path $report) { Copy-Item $report (Join-Path $dir "report.txt") }
    # the case's spot check sheet (a random frame of each burst), moved so the next case cannot show it
    $sheet = Join-Path $gameOut "spotcheck.png"
    if (Test-Path $sheet) { Move-Item -Force $sheet (Join-Path $dir "spotcheck.png") }
    return $code
}

# the game's list of tracks and events (a short single race that writes it)
if (-not (Test-Path $listPath) -or $Only -eq "") {
    Write-Host "== listing the tracks and events"
    if (Test-Path $listPath) { Remove-Item $listPath }
    $null = Invoke-Case "list" "1" "" "uncapped144" 15 "" $listPath
    if (-not (Test-Path $listPath)) { Write-Host "no event list written"; exit 2 }
}
$entries = Get-Content $listPath | Where-Object { $_ -ne "" } | ForEach-Object {
    $f = $_.Split(",")
    if ($f[0] -eq "gp") { [pscustomobject]@{ Kind = "gp"; Id = "$($f[1]),$($f[2])"; Mode = "SingleRace"; Track = $f[3]; Mirrored = $f[4] } }
    else { [pscustomobject]@{ Kind = $f[0]; Id = $f[1]; Mode = $f[2]; Track = $f[3]; Mirrored = $f[4] } }
}

# the cases: every grand prix track once (mirrored or not), and up to -PerMode events of each party play and World
# Tour mode, on different tracks where the list allows
$caseList = New-Object System.Collections.Generic.List[object]
$kinds = $Cases.Split(",") | ForEach-Object { $_.Trim() }
if ($Only -ne "") {
    $f = $Only.Split(",")
    $id = $(if ($f[0] -eq "gp") { "$($f[1]),$($f[2])" } else { $f[1] })
    $caseList.Add(($entries | Where-Object { $_.Kind -eq $f[0] -and $_.Id -eq $id } | Select-Object -First 1))
} else {
    $seen = @{}
    foreach ($e in $entries) {
        if ($kinds -notcontains $e.Kind) { continue }
        if ($e.Kind -eq "gp") {
            if ($NoMirror -and $e.Mirrored -eq "1") { continue }
            $key = "gp|$($e.Track)|$($e.Mirrored)"
            if (-not $seen.ContainsKey($key)) { $seen[$key] = 1; $caseList.Add($e) }
            continue
        }
        $modeKey = "$($e.Kind)|$($e.Mode)"
        $trackKey = "$($e.Kind)|$($e.Mode)|$($e.Track)"
        $count = $(if ($seen.ContainsKey($modeKey)) { $seen[$modeKey] } else { 0 })
        if (($PerMode -eq 0 -or $count -lt $PerMode) -and -not $seen.ContainsKey($trackKey)) {
            $seen[$modeKey] = $count + 1; $seen[$trackKey] = 1; $caseList.Add($e)
        }
    }
}

$summary = New-Object System.Collections.Generic.List[string]
$summary.Add("campaign $(Get-Date -Format s): modes $Modes, $Seconds s a race, capture at $Capture s; $($caseList.Count) cases")
$failed = 0
$i = 0
foreach ($c in $caseList) {
    $i++
    $name = "{0}_{1}_{2}_{3}" -f $c.Kind, ($c.Id -replace ",", "-"), $c.Mode, $c.Track
    $mirror = $(if ($c.Mirrored -eq "1") { " (mirrored)" } else { "" })
    Write-Host ("== [{0}/{1}] {2} {3}: {4} on {5}{6}" -f $i, $caseList.Count, $c.Kind, $c.Id, $c.Mode, $c.Track, $mirror)
    $race = $(if ($c.Kind -eq "gp") { $c.Id } else { "1" })
    $eventId = $(if ($c.Kind -eq "gp") { "" } else { "$($c.Kind),$($c.Id)" })
    # the auto race does not drive the pad-0 human car of an event; the game's takeover hands it to the AI, except in
    # the arenas (the AI parks it), Versus (the game type keeps it) and the World Tour challenges (the AI driving the
    # player's car fails the challenge and the event ends, the car stopped): there the cars check is shown, not judged
    $extra.Remove("CarsCheck")
    if (@("Versus", "CaptureTheChao", "BattleArena", "DriftChallenge", "BoostChallenge", "Overtake", "Pursuit", "HotLapWT") -contains $c.Mode) { $extra["CarsCheck"] = "show" }
    $code = Invoke-Case $name $race $eventId $Modes $Seconds $Capture ""
    $report = Join-Path (Join-Path $outRoot $name) "report.txt"
    $lines = $(if (Test-Path $report) { Get-Content $report } else { @("no report") })
    $fails = @($lines | Where-Object { $_ -match "^\S+\s+FAIL" })
    $rates = @($lines | Where-Object { $_ -match "PASS\s+frame rate" } | ForEach-Object { ($_ -split "\s{2,}")[0] + " " + (($_ -split "frame rate\s+")[1]) })
    $status = $(if ($code -eq 0 -and $fails.Count -eq 0) { "PASS" } else { $failed++; "FAIL" })
    $summary.Add(("{0}  {1,-60} {2}" -f $status, "$($c.Kind) $($c.Id) $($c.Mode) $($c.Track)$mirror", ($rates -join "; ")))
    foreach ($f in $fails) { $summary.Add("      $f") }
    $summary | Set-Content (Join-Path $outRoot "report.txt")
    Write-Host "   $status"
}
$summary.Add("$($caseList.Count - $failed) of $($caseList.Count) cases passed")
$summary | Set-Content (Join-Path $outRoot "report.txt")
$summary | ForEach-Object { Write-Host $_ }
if ($failed -ne 0) { exit 1 }
exit 0
