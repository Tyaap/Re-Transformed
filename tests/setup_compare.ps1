# The graphics levels compared: each variant is the player's settings with one level changed, written to its own file
# (SART_SETTINGS, so the player's file is left alone), run on the render benchmark's window (Samba Studios, seeded,
# 700 m to the second transform) with frames captured at -Capture seconds after the race starts (the start line, where
# every run shows the same scene; later, the AI makes each run differ) or, for an item ending in m, when the first
# car's race distance along the navigation lines reaches that many metres (the same place on the track every run,
# "-Capture 0,1100m": the first water section; the cars and the camera still differ a little, so its diff is only a
# guide and the PNGs are for looking at). Per variant: the benchmark's means and the
# captures as PNG; per capture, how far it is from the base variant's (mean absolute difference of RGB, 0-255, and
# the share of pixels more than 16 apart). Results: build\tests\setup\results.txt.
#   .\tests\setup_compare.ps1 [-Variants "base,shadow0"] [-Runs 1] [-Mode uncapped]
# -Mode: the harness mode, "vulkan" (the game's own default renderer) or "uncapped" (Direct3D 9).
param(
    [string]$Variants = "",
    [int]$Runs = 2,
    [string]$Window = "1366x768",
    [string]$Capture = "0,1",
    [int]$Seed = 12345,
    [string]$Mode = "vulkan",
    [string]$Exe = ""
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root "build\tests\setup"
New-Item -ItemType Directory -Force $out | Out-Null
$playerFile = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "SART\settings.xml"
$template = [IO.File]::ReadAllText($playerFile)

$base = [ordered]@{ graphiclevel = 3; waterlevel = 2; texturelevel = 2; modellevel = 2; shadowlevel = 2 }
# a variant's levels go in its file; its SART_ entries (settings not in the player's file) in the environment
$table = [ordered]@{
    base = @{}
    graphic0 = @{ graphiclevel = 0 }
    water1 = @{ waterlevel = 1 }
    water0 = @{ waterlevel = 0 }
    texture1 = @{ texturelevel = 1 }
    texture0 = @{ texturelevel = 0 }
    model1 = @{ modellevel = 1 }
    model0 = @{ modellevel = 0 }
    shadow1 = @{ shadowlevel = 1 }
    shadow0 = @{ shadowlevel = 0 }
    shadowquality1 = @{ SART_SHADOWQUALITY = 1 }
    shadowquality2 = @{ SART_SHADOWQUALITY = 2 }
    shadowblur0 = @{ SART_SHADOWBLUR = 0 }
    shadowblur4 = @{ SART_SHADOWBLUR = 4 }
    rayshadows = @{ SART_RAYTRACEDSHADOWS = 2 }
    raylamps = @{ SART_RAYTRACEDSHADOWS = 3 }
    rayocclusion = @{ SART_RAYTRACEDOCCLUSION = 2 }
    rayreflections = @{ SART_RAYTRACEDREFLECTIONS = 2 }
    raygi = @{ SART_RAYTRACEDGI = 2 }
    raytracinglow = @{ SART_RAYTRACEDSHADOWS = 1; SART_RAYTRACEDOCCLUSION = 1; SART_RAYTRACEDREFLECTIONS = 1; SART_RAYTRACEDGI = 1 }
    raytracing = @{ SART_RAYTRACEDSHADOWS = 2; SART_RAYTRACEDOCCLUSION = 2; SART_RAYTRACEDREFLECTIONS = 2; SART_RAYTRACEDGI = 2 }
    dither0 = @{ SART_DITHER = 0 }
    water3 = @{ waterlevel = 3 }
    allfidelity = @{ SART_SHADOWQUALITY = 2; SART_REFLECTIONS = 1; SART_AMBIENTOCCLUSION = 3; SART_WATERLEVEL = 3 }
    reflections = @{ SART_REFLECTIONS = 1 }
    aniso4 = @{ SART_TEXTUREFILTER = 2 }
    aniso16 = @{ SART_TEXTUREFILTER = 4 }
    occlusion3 = @{ SART_AMBIENTOCCLUSION = 3 }
    antialias0 = @{ SART_ANTIALIAS = 0 }
    antialias1 = @{ SART_ANTIALIAS = 1 }
    antialias2 = @{ SART_ANTIALIAS = 2 }
    antialias3 = @{ SART_ANTIALIAS = 3 }
    antialias4 = @{ SART_ANTIALIAS = 4 }
    scale50 = @{ SART_RENDERSCALE = 50 }
    scale150 = @{ SART_RENDERSCALE = 150 }
    scale200 = @{ SART_RENDERSCALE = 200 }
    fsr100 = @{ SART_UPSCALER = 1 }
    fsr67 = @{ SART_UPSCALER = 1; SART_RENDERSCALE = 67 }
    fsr50 = @{ SART_UPSCALER = 1; SART_RENDERSCALE = 50 }
    dlss50 = @{ SART_UPSCALER = 2; SART_RENDERSCALE = 50 }
    xess50 = @{ SART_UPSCALER = 3; SART_RENDERSCALE = 50 }
}
$names = if ($Variants -ne "") { $Variants.Split(",") } else { @($table.Keys) }

function Get-Pixels([string]$path) {
    $bmp = [Drawing.Bitmap]::FromFile($path)
    try {
        $rect = New-Object Drawing.Rectangle 0, 0, $bmp.Width, $bmp.Height
        $data = $bmp.LockBits($rect, [Drawing.Imaging.ImageLockMode]::ReadOnly, [Drawing.Imaging.PixelFormat]::Format24bppRgb)
        $bytes = New-Object byte[] ($data.Stride * $bmp.Height)
        [Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
        $bmp.UnlockBits($data)
        return $bytes
    } finally { $bmp.Dispose() }
}
$diffCode = @"
public static class SetupDiff {
    public static double[] Compare(byte[] a, byte[] b) {
        long sum = 0; long far = 0; int n = System.Math.Min(a.Length, b.Length) / 3;
        for (int i = 0; i < n; ++i) {
            int d = System.Math.Abs(a[3*i] - b[3*i]) + System.Math.Abs(a[3*i+1] - b[3*i+1]) + System.Math.Abs(a[3*i+2] - b[3*i+2]);
            sum += d; if (d > 48) ++far;
        }
        return new double[] { sum / (3.0 * n), 100.0 * far / n };
    }
}
"@
Add-Type -TypeDefinition $diffCode

$lines = @()
foreach ($name in $names) {
    $levels = [ordered]@{}
    foreach ($k in $base.Keys) { $levels[$k] = $base[$k] }
    $envs = @{ SART_TEXTUREFILTER = 0; SART_SHADOWQUALITY = 0; SART_REFLECTIONS = 0; SART_AMBIENTOCCLUSION = 1 }
    foreach ($k in $table[$name].Keys) {
        if ($k -like "SART_*") { $envs[$k] = $table[$name][$k] } else { $levels[$k] = $table[$name][$k] }
    }
    $text = $template
    foreach ($k in $levels.Keys) {
        $text = [regex]::Replace($text, "<$k>[^<]*</$k>", "<$k>$($levels[$k])</$k>")
    }
    $file = Join-Path $out "$name.xml"
    [IO.File]::WriteAllText($file, $text)
    $means = @{}
    for ($run = 1; $run -le $Runs; ++$run) {
        $env:SART_SETTINGS = $file
        $env:SART_SEED = "$Seed"
        $env:SART_BENCH = "700,t2"
        foreach ($k in $envs.Keys) { Set-Item "Env:$k" "$($envs[$k])" }
        $runStart = Get-Date
        try {
            $harness = @{ Modes = $Mode; Seconds = 90; Race = "0,1"; Window = $Window; SpotChecks = 0; Capture = $Capture; CaptureFrames = 1; NoDlc = $true }
            if ($Exe -ne "") { $harness.Exe = $Exe }
            & (Join-Path $PSScriptRoot "run_game_tests.ps1") @harness *> (Join-Path $out "${name}_run$run.log")
        } finally {
            Remove-Item Env:SART_SETTINGS, Env:SART_SEED, Env:SART_BENCH -ErrorAction SilentlyContinue
            foreach ($k in $envs.Keys) { Remove-Item "Env:$k" -ErrorAction SilentlyContinue }
        }
        $src = Join-Path $root "build\tests\game\$Mode\frametimes.csv"
        # (the harness removes its mode's folder before a run: no file, or one older than the run, means it did not run)
        if (-not (Test-Path $src) -or (Get-Item $src).LastWriteTime -lt $runStart) { Write-Host "   $name run $run`: the harness did not run"; continue }
        $rows = Import-Csv $src | Where-Object { $_.bench -eq "1" }
        foreach ($c in "renderCpuMs", "gpuMs", "mainMs") {
            $values = $rows | ForEach-Object { [double]$_.$c } | Where-Object { $_ -ge 0 }
            $means[$c] += @(($values | Measure-Object -Average).Average)
        }
        if ($run -eq 1) {
            $i = 0
            foreach ($t in $Capture.Split(",")) {
                $bmp = Join-Path $root "build\tests\game\$Mode\capture\burst_$i\frame_000.bmp"
                if (Test-Path $bmp) {
                    $img = [Drawing.Image]::FromFile($bmp)
                    try { $img.Save((Join-Path $out "${name}_$i.png"), [Drawing.Imaging.ImageFormat]::Png) } finally { $img.Dispose() }
                    Copy-Item $bmp (Join-Path $out "${name}_$i.bmp") -Force
                }
                ++$i
            }
        }
    }
    $line = "{0,-14} cpu {1:N2} ms  gpu {2:N2} ms  frame {3:N2} ms ({4:N0} fps)" -f $name,
        ($means.renderCpuMs | Measure-Object -Average).Average, ($means.gpuMs | Measure-Object -Average).Average,
        ($means.mainMs | Measure-Object -Average).Average, (1000.0 / ($means.mainMs | Measure-Object -Average).Average)
    $i = 0
    foreach ($t in $Capture.Split(",")) {
        $mine = Join-Path $out "${name}_$i.bmp"
        $theirs = Join-Path $out "base_$i.bmp"
        if ($name -ne "base" -and (Test-Path $mine) -and (Test-Path $theirs)) {
            $d = [SetupDiff]::Compare((Get-Pixels $mine), (Get-Pixels $theirs))
            $line += ("  @{0} diff {1:N2} ({2:N1}% far)" -f $(if ($t -match 'm$') { $t } else { "${t}s" }), $d[0], $d[1])
        }
        ++$i
    }
    $lines += $line
    $line
}
$header = "setup compare: $Window, seed $Seed, captures at $Capture s, $Runs run(s) each, $(Get-Date -Format s)"
($header, $lines) | ForEach-Object { $_ } | Set-Content -Encoding utf8 (Join-Path $out "results.txt")
exit 0  # the harness's own verdicts (its capture count, say) are in the run logs
