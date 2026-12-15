# Plan C phase 9: does the game feel the same at a fast physics rate? Long AI races at 60 Hz (sim60_144: one tick to
# the update, the original's physics) and at a fast rate (uncapped144, the default 240 Hz), the same races, compared
# through the game's "# feel" lines (RaceHandler, once a racing second: each car's speed, race distance, laps, position
# and last lap time).
#
# The AI is not deterministic, so single cars differ run to run; the field's averages and the lap times are compared.
# Target (Plan C): lap times within 0.5 %, the field's distance and speed within 1 %.
#
#   powershell -ExecutionPolicy Bypass -File tests\feel_compare.ps1 -Races "0,0;1,2" -Seconds 150 -Repeats 2
#   powershell -ExecutionPolicy Bypass -File tests\feel_compare.ps1 -ParseOnly     (the runs already in build\tests\feel)
param(
    [string]$Exe = "",
    [string]$Races = "0,0",
    [int]$Seconds = 150,
    [int]$Repeats = 1,
    [string]$Base = "sim60_144",
    [string]$Fast = "uncapped144",
    [switch]$ParseOnly
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$feelRoot = Join-Path $root "build\tests\feel"
$runner = Join-Path $PSScriptRoot "run_game_tests.ps1"
New-Item -ItemType Directory -Force $feelRoot | Out-Null

if (-not $ParseOnly) {
    foreach ($race in $Races.Split(";")) {
        $race = $race.Trim()
        if ($race -eq "") { continue }
        for ($rep = 1; $rep -le $Repeats; ++$rep) {
            $name = "$($race.Replace(',', '-'))_$rep"
            Write-Host "== race $race, run $rep"
            # (Start-Process joins the arguments with spaces: the paths quoted, the repo's path has spaces)
            # (an earlier run's logs gone first: a harness that stops before its run leaves none, not old ones)
            foreach ($mode in @($Base, $Fast)) { Remove-Item (Join-Path $root "build\tests\game\$mode\selftest.csv") -ErrorAction SilentlyContinue }
            $argList = @("-ExecutionPolicy", "Bypass", "-File", "`"$runner`"", "-Modes", "$Base,$Fast", "-Seconds", "$Seconds", "-Race", "`"$race`"")
            if ($Exe -ne "") { $argList += "-Exe"; $argList += "`"$Exe`"" }
            $p = Start-Process powershell -ArgumentList $argList -NoNewWindow -Wait -PassThru `
                -RedirectStandardOutput (Join-Path $feelRoot "$name.out.txt") -RedirectStandardError (Join-Path $feelRoot "$name.err.txt")
            foreach ($mode in @($Base, $Fast)) {
                $src = Join-Path $root "build\tests\game\$mode\selftest.csv"
                if (Test-Path $src) { Copy-Item $src (Join-Path $feelRoot "$name.$mode.csv") -Force }
                else { Write-Host "   no log for $mode" }
            }
        }
    }
}

# one run's samples: racing second -> cars (speed, distance, laps, position, last lap)
function Read-Feel($path) {
    $samples = New-Object "System.Collections.Generic.SortedDictionary[int,object]"
    foreach ($line in Get-Content $path) {
        if (-not $line.StartsWith("# feel ")) { continue }
        $parts = $line.Substring(7).Trim().Split(" ")
        if ($parts.Count -lt 3) { continue }
        $sec = [int]$parts[1]
        $cars = @{}
        for ($i = 2; $i -lt $parts.Count; ++$i) {
            $kv = $parts[$i].Split(":")
            # (car entries only: "cam:..." is the camera's)
            $carId = 0
            if ($kv.Count -ne 2 -or -not [int]::TryParse($kv[0], [ref]$carId)) { continue }
            $v = $kv[1].Split(",")
            $cars[$carId] = [pscustomobject]@{
                Speed = [double]$v[0]; Distance = [double]$v[1]; Laps = [int]$v[2]; Position = [int]$v[3]; LastLap = [double]$v[4] }
        }
        $samples[$sec] = $cars
    }
    return $samples
}

function Get-Stats($samples, $upTo) {
    $speeds = @(); $laps = @{}
    $distance = 0.0; $count = 0
    foreach ($sec in $samples.Keys) {
        if ($sec -gt $upTo) { break }
        foreach ($car in $samples[$sec].GetEnumerator()) {
            $speeds += $car.Value.Speed
            # a lap time once per completed lap of each car
            if ($car.Value.LastLap -gt 0) { $laps["$($car.Key)/$($car.Value.Laps)"] = $car.Value.LastLap }
        }
        if ($sec -eq $upTo) {
            foreach ($car in $samples[$sec].GetEnumerator()) { $distance += $car.Value.Distance; ++$count }
        }
    }
    $lapList = @($laps.Values)
    return [pscustomobject]@{
        Speed = if ($speeds.Count) { ($speeds | Measure-Object -Average).Average } else { 0 }
        Distance = if ($count) { $distance / $count } else { 0 }
        Laps = $lapList.Count
        LapTime = if ($lapList.Count) { ($lapList | Measure-Object -Average).Average } else { 0 }
    }
}

function Pct($a, $b) { if ($b -eq 0) { return "n/a" }; return ("{0:+0.00;-0.00} %" -f (100.0 * ($a - $b) / $b)) }

$report = New-Object System.Collections.Generic.List[string]
$sum = @{ Base = @{ Speed = 0.0; Distance = 0.0; LapTime = 0.0; LapRuns = 0 }; Fast = @{ Speed = 0.0; Distance = 0.0; LapTime = 0.0; LapRuns = 0 } }
$runs = 0
foreach ($baseLog in Get-ChildItem $feelRoot -Filter "*.$Base.csv" | Sort-Object Name) {
    $name = $baseLog.Name.Substring(0, $baseLog.Name.Length - ".$Base.csv".Length)
    $fastLog = Join-Path $feelRoot "$name.$Fast.csv"
    if (-not (Test-Path $fastLog)) { continue }
    $b = Read-Feel $baseLog.FullName
    $f = Read-Feel $fastLog
    if ($b.Count -eq 0 -or $f.Count -eq 0) { $report.Add("$name : no feel lines"); continue }
    $upTo = [Math]::Min(@($b.Keys)[-1], @($f.Keys)[-1])
    # the second both runs reached (a run may stop early)
    $sb = Get-Stats $b $upTo
    $sf = Get-Stats $f $upTo
    $report.Add(("{0,-10} {1,4} s  speed {2,7:0.00} / {3,7:0.00} ({4})  distance {5,8:0.0} / {6,8:0.0} ({7})  laps {8,2} / {9,2}  lap time {10,6:0.00} / {11,6:0.00} ({12})" -f `
        $name, $upTo, $sb.Speed, $sf.Speed, (Pct $sf.Speed $sb.Speed), $sb.Distance, $sf.Distance, (Pct $sf.Distance $sb.Distance),
        $sb.Laps, $sf.Laps, $sb.LapTime, $sf.LapTime, (Pct $sf.LapTime $sb.LapTime)))
    ++$runs
    $sum.Base.Speed += $sb.Speed; $sum.Fast.Speed += $sf.Speed
    $sum.Base.Distance += $sb.Distance; $sum.Fast.Distance += $sf.Distance
    if ($sb.Laps -gt 0 -and $sf.Laps -gt 0) {
        $sum.Base.LapTime += $sb.LapTime; $sum.Fast.LapTime += $sf.LapTime; ++$sum.Base.LapRuns
    }
}
if ($runs -gt 0) {
    $report.Add("")
    $report.Add(("all {0} runs ({1} vs {2}): speed {3}, distance {4}, lap time {5}" -f $runs, $Fast, $Base,
        (Pct $sum.Fast.Speed $sum.Base.Speed), (Pct $sum.Fast.Distance $sum.Base.Distance),
        $(if ($sum.Base.LapRuns) { Pct $sum.Fast.LapTime $sum.Base.LapTime } else { "n/a" })))
}
$report | ForEach-Object { Write-Host $_ }
$report | Set-Content (Join-Path $feelRoot "report.txt")
