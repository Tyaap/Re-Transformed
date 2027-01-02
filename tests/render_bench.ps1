# The render benchmark: Samba Studios (race 0,1), the field seeded, S class, simrate 240, no frame cap, run -Runs
# times; the frames from the first car's -From metres of race distance until -To are averaged, and the game closes at
# once after them. -To is metres, t<n> (the first car's nth transform) or end (the first car over the finish line).
# By default the window is the whole race, from just after the start (50 m) to its end: one run of that is steadier
# than several short ones (-From 700 -To t2 is the old window, the first water section). -Seconds is only the longest
# a run may take:
#   .\tests\render_bench.ps1 [-Runs 1] [-Window 1366x768] [-Players 4] [-Label name] [-Probe] [-Vulkan [-CachedBuffers]]
# -Vulkan runs it on Direct3D 9 through DXVK (the harness's vulkan mode, also uncapped); -CachedBuffers with it
# turns <resizablebar> off (the vulkancached mode). -Mode names another of the harness's modes.
# -Players (default 4) races that many idle human cars, split screen, which the AI takes over (the harness's -Hud
# -Players); several views of the field even out how much of it one car's camera sees. -Players 0 is the single
# camera of an all-AI race (no HUD). Every run is at <modellevel> -ModelLevel (SART_MODELLEVEL; 2: the full track and
# every car's detailed model), whatever the player's settings.xml says.
# -Probe first makes an extra run, not averaged, that writes build\tests\bench\<label>_probe.txt (SlRenderProbe.h)
# and names it with tests\render_probe.py. Results: build\tests\bench\<label>.txt.
param(
    [int]$Runs = 1,
    [string]$Window = "1366x768",
    [string]$Label = "bench",
    [int]$Seed = 12345,
    [int]$From = 50,
    [string]$To = "end",
    [int]$Seconds = 420,
    [int]$Players = 4,
    [int]$ModelLevel = 2,
    [string]$Exe = "",
    [switch]$Probe,
    [switch]$Vulkan,
    [switch]$CachedBuffers,
    [string]$Mode = ""
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root "build\tests\bench"
New-Item -ItemType Directory -Force $out | Out-Null
$columns = "renderMs", "renderCpuMs", "gpuMs", "mainMs", "presentMs", "latencyMs"
$mode = $(if ($Mode -ne "") { $Mode } elseif ($Vulkan -and $CachedBuffers) { "vulkancached" } elseif ($Vulkan) { "vulkan" } else { "uncapped" })
$lines = @()
$all = @{}
foreach ($c in $columns + "fps") { $all[$c] = @() }
for ($run = $(if ($Probe) { 0 } else { 1 }); $run -le $Runs; ++$run) {
    $env:SART_SEED = "$Seed"
    $env:SART_BENCH = "$From,$To"
    $env:SART_MODELLEVEL = "$ModelLevel"
    if ($run -eq 0) { $env:SART_RENDER_PROBE = Join-Path $out "${Label}_probe.txt" }
    $runStart = Get-Date
    try {
        # no random spot checks (they could fall after the window, where the game has already closed); one frame at
        # 150 s, for looking at
        $harness = @{ Modes = $mode; Seconds = $Seconds; Race = "0,1"; Window = $Window; SpotChecks = 0; Capture = "150s"; CaptureFrames = 1; NoDlc = $true }
        if ($Players -gt 0) { $harness.Hud = $true; $harness.Players = $Players }
        if ($Exe -ne "") { $harness.Exe = $Exe }
        & (Join-Path $PSScriptRoot "run_game_tests.ps1") @harness *> (Join-Path $out "${Label}_run$run.log")
    } finally {
        Remove-Item Env:SART_SEED, Env:SART_BENCH, Env:SART_MODELLEVEL -ErrorAction SilentlyContinue
        Remove-Item Env:SART_RENDER_PROBE -ErrorAction SilentlyContinue
    }
    $csv = Join-Path $out "${Label}_run$run.csv"   # kept, to compare runs part by part
    $src = Join-Path $root "build\tests\game\$mode\frametimes.csv"
    # (the harness removes its mode's folder before a run: no file, or one older than the run, means it did not run)
    if (-not (Test-Path $src) -or (Get-Item $src).LastWriteTime -lt $runStart) {
        $lines += "run $run`: the harness did not run (see ${Label}_run$run.log)"
        continue
    }
    Copy-Item $src $csv
    $rows = Import-Csv $csv | Where-Object { $_.bench -eq "1" }
    if ($run -eq 0) { continue }  # the probe's run: its hooks add time
    if ($rows.Count -lt 100) {
        # say why: the harness's log has the crash, when there was one
        $crash = Select-String -Path (Join-Path $out "${Label}_run$run.log") -Pattern '^# crash|^#   0x[0-9A-F]+ \S' | Select-Object -First 2 | ForEach-Object { $_.Line.Trim() }
        $lines += "run $run`: only $($rows.Count) frames in the window$(if ($crash) { ': ' + ($crash -join ' ') })"
        continue
    }
    $text = "run $run`: $($rows.Count) frames"
    foreach ($c in $columns) {
        $values = $rows | ForEach-Object { [double]$_.$c } | Where-Object { $_ -ge 0 }
        $avg = ($values | Measure-Object -Average).Average
        $all[$c] += $avg
        $text += ("  {0} {1:N2}" -f $c, $avg)
    }
    $fps = 1000.0 / (($rows | ForEach-Object { [double]$_.mainMs } | Where-Object { $_ -ge 0 } | Measure-Object -Average).Average)
    $all["fps"] += $fps
    $text += ("  fps {0:N1}" -f $fps)
    $lines += $text
}
$summary = "mean of $($all["fps"].Count) runs:"
foreach ($c in $columns + "fps") {
    if ($all[$c].Count -gt 0) { $summary += ("  {0} {1:N2}" -f $c, ($all[$c] | Measure-Object -Average).Average) }
}
$lines += $summary
$header = "render bench '$Label': $Window, $(if ($Players -gt 0) { "$Players players" } else { 'all AI' }), seed $Seed, window $From m to $To, $(Get-Date -Format s)"
($header, $lines) | ForEach-Object { $_ } | Set-Content -Encoding utf8 (Join-Path $out "$Label.txt")
$header; $lines
if ($Probe) { python (Join-Path $PSScriptRoot "render_probe.py") (Join-Path $out "${Label}_probe.txt") --top 25 | Set-Content -Encoding utf8 (Join-Path $out "${Label}_probe_named.txt") }
