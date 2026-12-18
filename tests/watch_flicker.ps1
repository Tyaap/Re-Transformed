# The long flicker test: the main menu left alone (after the splash screens) in full screen, at the desktop's resolution,
# every frame it presents recorded small (SART_WATCH, SlDisplayWatch.h) and then searched for frames that flash
# (watch_flicker\watch_flicker.cpp). Look at the pictures before believing a flash: before, at and after, a row each.
#
#   powershell -File tests\watch_flicker.ps1 [-Minutes 15] [-Keep]
#   powershell -File tests\watch_flicker.ps1 -Recording file     (one made before)
#
# Leave the computer alone meanwhile: the selection moved or the game closed ends up in the recording. About 400 MB a
# minute at 45 frames a second, deleted afterwards unless -Keep. Output: build\tests\watch_flicker. Exit code 0: no flash.
param([double]$Minutes = 15, [string]$Recording = "", [switch]$Keep, [double]$FromSeconds = 14)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$out = Join-Path $root "build\tests\watch_flicker"
New-Item -ItemType Directory -Force $out | Out-Null

# the analyser, when it is older than its source
$source = Join-Path $PSScriptRoot "watch_flicker\watch_flicker.cpp"
$exe = Join-Path $out "watch_flicker.exe"
if (-not (Test-Path $exe) -or (Get-Item $exe).LastWriteTime -lt (Get-Item $source).LastWriteTime) {
	$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
	$vs = & $vswhere -latest -prerelease -products * -version "[18.0," -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
	if (-not $vs) { throw "Visual Studio 2026 with the Desktop development with C++ workload not found" }
	$build = Join-Path $out "build.bat"
	@("@echo off", "call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1",
		"cl /nologo /W4 /WX /EHsc /O2 /D_CRT_SECURE_NO_WARNINGS `"$source`" /Fo`"$out\\`" /Fe`"$exe`"") | Out-File $build -Encoding oem
	Push-Location $out   # (cmd does not take a path with an ampersand)
	& cmd /c ".\build.bat"
	Pop-Location
	if ($LASTEXITCODE -ne 0) { throw "the analyser did not build" }
}

$file = $Recording
if ($file -eq "") {
	$file = Join-Path $out "frames.bin"
	$settings = Join-Path $out "settings.xml"
	'<config><settings><skipintro>1</skipintro></settings></config>' | Out-File $settings -Encoding ascii
	$env:SART_SETTINGS = $settings
	$env:SART_WATCH = $file
	try {
		& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "run_game_tests.ps1") -Menu -Save -Modes file -Window '""' `
			-Seconds ([int]($Minutes * 60)) -MenuKeys "W" -SpotChecks 0 | Select-String "FAIL|frame rate|game speed"
	}
	finally {
		$env:SART_SETTINGS = $null
		$env:SART_WATCH = $null
	}
}

$bitmap = Join-Path $out "flashes.bmp"
$picture = Join-Path $out "flashes.png"
Remove-Item $bitmap, $picture -ErrorAction SilentlyContinue
& $exe $file $FromSeconds $bitmap
$result = $LASTEXITCODE
if (Test-Path $bitmap) {
	Add-Type -AssemblyName System.Drawing
	$image = [Drawing.Image]::FromFile($bitmap)
	$image.Save($picture)
	$image.Dispose()
	Remove-Item $bitmap
	"The frames before, at and after: $picture"
}
if ($Recording -eq "" -and -not $Keep) { Remove-Item $file }
exit $result
