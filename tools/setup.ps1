<#
.SYNOPSIS
  Sets up everything the build needs (BUILDING.md), with nothing but Windows PowerShell 5.1 and the .NET Framework 4
  (both part of Windows 10 and 11): the portable Visual C++ 2010 SP1 x86 toolset with its MSBuild targets, and the
  public third-party SDKs the game uses. 7-Zip, which unpacks the ISOs and installers,
  is fetched too (its MSI, unpacked into toolchains\7zip). Nothing is installed on the system: the Microsoft packages are unpacked
  with msiexec's administrative install (msiexec /a), which only copies files. Every download is hash checked.
  Each step is skipped when its result is already there, so the script can be rerun after a failure.

.DESCRIPTION
  toolchains\vc10:
    Windows SDK 7.1 (GRMSDK_EN_DVD.iso): WinSDKBuild_x86.msi (Include, Lib), WinSDKWin32Tools_x86.msi (rc, mt) and
      WinSDKTools_x86.msi (the MSBuild file tracker, Tracker.exe).
    Visual C++ 2010 SP1 compiler update for the Windows SDK 7.1 (VC-Compiler-KB2519277.exe): vc_stdx86.msi, the
      x86 compiler cl 16.00.40219.01 with the CRT headers and libraries, mspdb100.dll, and the SP1 MSBuild
      Microsoft.Cpp v4.0 targets (the v100 toolset).
    Visual Studio 2010 SP1 (VS2010SP1dvd1.iso, archive.org; the Wayback copy of Microsoft's URL as fallback): ammintrin.h,
      which intrin.h includes and the compiler update leaves out.
    vc10env.bat (the tools on PATH, INCLUDE, LIB) and the MSBuild property sheets of tools/vc10_msbuild.
  toolchains\sdk:
    DirectX SDK (June 2010): Include, Lib\x86 and the licence files.
    Steamworks SDK 1.23a: the public/steam headers (github.com/42zen/steam_sdk_versions; Valve's archive needs a
      partner login); redistributable_bin steam_api.lib and steam_api.dll from the mirror github.com/rlabrecque/
      SteamworksSDK (commit "v1.23a").
    zlib 1.2.7 (zlib.net/fossils).
    Audiokinetic Wwise SDK v2012.2 build 4419 (archive.org): include\ and Win32_vc100\Release\lib.


.PARAMETER Toolchains
  Where the toolchain goes: the SART_TOOLCHAINS environment variable, else toolchains\ in the repository.
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\setup.ps1
#>
param(
    [string]$Toolchains = ''
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

$Root = Split-Path -Parent $PSScriptRoot
if (-not $Toolchains) { $Toolchains = if ($env:SART_TOOLCHAINS) { $env:SART_TOOLCHAINS } else { Join-Path $Root 'toolchains' } }
$VC10 = Join-Path $Toolchains 'vc10'
$DL = Join-Path $Toolchains 'downloads'
$SdkRoot = Join-Path $Toolchains 'sdk'
$SdkDL = Join-Path $SdkRoot 'downloads'

# every download has a backup source (same file: the hash check after the download), the faster source first
$SDK71_URL = @('https://download.microsoft.com/download/F/1/0/F10113F5-B750-4969-A255-274341AC6BCE/GRMSDK_EN_DVD.iso',
    'https://archive.org/download/grmsdkx-en-dvd/GRMSDK_EN_DVD.iso')
$SDK71_SHA1 = 'cde254e83677c34c8fd509d6b733c32002fe3572'
$KB2519277_URL = @('https://download.microsoft.com/download/7/5/0/75040801-126C-4591-BCE4-4CD1FD1499AA/VC-Compiler-KB2519277.exe',
    # the Wayback captures before 2022 hold an earlier signing of the update (another SHA-1)
    'http://web.archive.org/web/20250908203229id_/https://download.microsoft.com/download/7/5/0/75040801-126C-4591-BCE4-4CD1FD1499AA/VC-Compiler-KB2519277.exe')
$KB2519277_SHA1 = '387abb694df7bb3af18b3cc85e2616a70d74cc4e'
# Microsoft no longer serves the VS2010 ISOs: archive.org items first (same SHA-1), the Wayback copy of Microsoft's
# own download as the fallback
$VS2010SP1_URL = @('https://archive.org/download/vs-2010-sp-1dvd-1/VS2010SP1dvd1.iso',
    'http://web.archive.org/web/20160314091924id_/http://download.microsoft.com/download/E/B/A/EBA0A152-F426-47E6-9E3F-EFB686E3CA20/VS2010SP1dvd1.iso')
$VS2010SP1_SHA1 = '61c2088850185ede8e18001d1ef3e6d12daa5692'     # published by Microsoft (Setup blog, 2011-03-25)
$DXSDK_URL = @('https://download.microsoft.com/download/A/E/7/AE743F1F-632B-4809-87A9-AA1BB3458E31/DXSDK_Jun10.exe',
    'https://archive.org/download/dxsdk-jun-10_202603/DXSDK_Jun10.exe')
$DXSDK_SHA1 = '495ad05ae5fc4ecd76b53a69a35bacb66d958608'
$STEAM_URL = @('https://raw.githubusercontent.com/42zen/steam_sdk_versions/main/steamworks_sdk_123a/{0}',
    'https://cdn.jsdelivr.net/gh/42zen/steam_sdk_versions@main/steamworks_sdk_123a/{0}')
$STEAM_BIN_URL = @('https://raw.githubusercontent.com/rlabrecque/SteamworksSDK/4c216e6bce2fda99204c30df34823338a3a01b41/redistributable_bin/{0}',
    'https://cdn.jsdelivr.net/gh/rlabrecque/SteamworksSDK@4c216e6bce2fda99204c30df34823338a3a01b41/redistributable_bin/{0}')
$STEAM_BIN_SHA1 = @{ 'steam_api.dll' = '03bd9f3e352553a0af41f5fe006f6249a168c243'; 'steam_api.lib' = 'fc7a04b0746de06548b2c1c5ec287c25f9888555' }
$STEAM_HEADERS = @('isteamapps', 'isteamappticket', 'isteamclient', 'isteamfriends', 'isteamgamecoordinator',
    'isteamgameserver', 'isteamgameserverstats', 'isteamhttp', 'isteammasterserverupdater', 'isteammatchmaking',
    'isteamnetworking', 'isteamps3overlayrenderer', 'isteamremotestorage', 'isteamscreenshots',
    'isteamunifiedmessages', 'isteamuser', 'isteamuserstats', 'isteamutils', 'matchmakingtypes', 'steam_api',
    'steam_gameserver', 'steamclientpublic', 'steamencryptedappticket', 'steamhttpenums', 'steamps3params', 'steamtypes')
$STEAM_HEADER_SHA1 = @{
    'isteamapps' = '76c4eaea9a3b086c184673cf32be15a17f0cd23c'; 'isteamappticket' = 'aadc55aef135084fee57ed9809154f07e8b2c87b'
    'isteamclient' = '676b94dcd78b355b092e150133aa0cdefd97d499'; 'isteamfriends' = '1198bf1eccfaf38c4f09e17a7b06413da315daa7'
    'isteamgamecoordinator' = 'aabc214168bd3131a9b16eea8c0f77596e752519'; 'isteamgameserver' = 'fed7078b244c156f4341a85ec96c341537dae304'
    'isteamgameserverstats' = '083e730fc5e0dd5fa75073d1fb50ad0bfd1350db'; 'isteamhttp' = '42f8f3aa1fc4eb0e1b8aa0d4e7af85c47890ac97'
    'isteammasterserverupdater' = '88f706ff736ad12857c2cdc74a09f39e76ce94cb'; 'isteammatchmaking' = '409d538de0522985342f08a2e27e58e4cf0cf354'
    'isteamnetworking' = '38232479b442434bd59ac2fe3116ea8c1d80d05d'; 'isteamps3overlayrenderer' = '899940de729690b482d1c5c767eaa4054f0f9eac'
    'isteamremotestorage' = '860242aabbbcc8c63774f123ee86af97ff0ebb06'; 'isteamscreenshots' = 'efe0fc8c389ab30225f51dba988e05c3e437bcd5'
    'isteamunifiedmessages' = 'e03065306c5567a0422212b1cd7b5f9ada342dda'; 'isteamuser' = '98fe05bca90b5be49f797e97b8e9f59d285ced27'
    'isteamuserstats' = '68f8c6c7fa49857247a3b41d871fa4842b6b383f'; 'isteamutils' = '3652e4331434a5f85e525f9287e9cf694fd21f29'
    'matchmakingtypes' = 'ee207d968107399489da626f77a43558c72f56a3'; 'steam_api' = '8cd9740ea3a0472fff922d79ee8d61c7d5b38899'
    'steam_gameserver' = 'b88a71aee754fee9afa092f5a62bcda955cc3be0'; 'steamclientpublic' = 'd3b7ef6ee79198705f8332ecaeb84a0a0554b9da'
    'steamencryptedappticket' = '0ba476a92c735dbc4edd3b1b0fd036fe47b95c8a'; 'steamhttpenums' = '4210e951b74af376749c9ab43a9eaef73c5f1263'
    'steamps3params' = 'a7a095dbe0c8b61c0afdaabc137bd3134e91f751'; 'steamtypes' = '2b4f978fea4b6577dd8087b2d02092d51871a58e'
}
$ZLIB_URL = @('https://zlib.net/fossils/zlib-1.2.7.tar.gz',
    'https://downloads.sourceforge.net/project/libpng/zlib/1.2.7/zlib-1.2.7.tar.gz')
$ZLIB_SHA256 = 'fa9c9c8638efb8cb8ef5e4dd5453e455751e1c530b1595eed466e1be9b7e26c5'
$WWISE_ZIP = 'Wwise_v2012.2_build_4419.zip'
# each item in parentheses: in a list the comma binds before +, so 'a' + $z, 'b' + $z is ONE string 'a z b' + z
$WWISE_URL = @(('https://www.saintsrowmods.com/files/' + $WWISE_ZIP),
    ('https://archive.org/download/wwise-2012.2-windows/' + $WWISE_ZIP))
$WWISE_SHA1 = 'b8a9d39ef30ecf2aa2a9ba8277518de4f3eef399'
$SEVENZIP_URL = @('https://github.com/ip7z/7zip/releases/download/24.09/7z2409-x64.msi', 'https://www.7-zip.org/a/7z2409-x64.msi')
$SEVENZIP_SHA256 = 'ec6af1ea0367d16dde6639a89a080a524cebc4d4bedfe00ed0cac4b865a918d8'   # as downloaded 2026-12-02

$VC10ENV_BAT = @'
@echo off
rem Environment for the portable Visual C++ 2010 SP1 x86 toolset (cl 16.00.40219.01) and Windows SDK 7.1,
rem unpacked here by tools/setup.ps1. Paths are relative to this file; every set is quoted, so a
rem folder name with '&' or spaces in it is fine.
set "VC10ROOT=%~dp0"
set "VC10ROOT=%VC10ROOT:~0,-1%"
set "PATH=%VC10ROOT%\VC\bin;%VC10ROOT%\Common7\IDE;%VC10ROOT%\WinSDK\Bin;%PATH%"
set "INCLUDE=%VC10ROOT%\VC\include;%VC10ROOT%\WinSDK\Include"
set "LIB=%VC10ROOT%\VC\lib;%VC10ROOT%\WinSDK\Lib"
set "LIBPATH=%VC10ROOT%\VC\lib"
'@

function Fail([string]$Message) { Write-Host "error: $Message" -ForegroundColor Red; exit 1 }

function Install-SevenZip {
    # 7-Zip (the ISOs, the DirectX SDK's cabinet, the SP1 patch): its own MSI unpacked like the Microsoft ones
    # (msiexec /a, nothing installed) into toolchains\7zip
    $dir = Join-Path $Toolchains '7zip'
    if (-not (Test-Path -LiteralPath "$dir\7z.exe")) {
        $msi = Test-Hash (Get-File $SEVENZIP_URL "$DL\7z2409-x64.msi") SHA256 $SEVENZIP_SHA256
        $work = "$DL\unpack_7z"
        Remove-Tree $work
        Invoke-AdminInstall $msi $work
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
        foreach ($f in @('7z.exe', '7z.dll', 'License.txt')) { Copy-Item -LiteralPath "$work\Files\7-Zip\$f" -Destination "$dir\$f" -Force }
        Remove-Tree $work
        Write-Host "7-Zip 24.09 -> $dir"
    }
    return "$dir\7z.exe"
}

function Save-Url([string]$Url, [string]$Path) {
    # streams the download to PATH and prints its progress on one line (size, percent when the server gives the
    # length, speed) about once a second
    $request = [Net.WebRequest]::Create($Url)
    $request.ReadWriteTimeout = 120000
    # web.archive.org can take minutes before it answers at all: show the wait, give up after 5 minutes
    $pending = $request.BeginGetResponse($null, $null)
    $clock = [Diagnostics.Stopwatch]::StartNew()
    while (-not $pending.AsyncWaitHandle.WaitOne(1000)) {
        $secs = [int]$clock.Elapsed.TotalSeconds
        if ($secs -ge 300) {
            $request.Abort()
            Write-Host ("`r" + ''.PadRight(60) + "`r") -NoNewline
            throw 'the server did not answer within 5 minutes'
        }
        Write-Host -NoNewline ("`r" + ('  waiting for the server: {0} s' -f $secs).PadRight(60))
    }
    if ($clock.Elapsed.TotalSeconds -ge 1) { Write-Host -NoNewline ("`r" + ''.PadRight(60) + "`r") }
    $response = $request.EndGetResponse($pending)
    try {
        $total = $response.ContentLength
        $in = $response.GetResponseStream()
        $out = [IO.File]::Create($Path)
        try {
            $buffer = New-Object byte[] 262144
            $done = [long]0
            $clock = [Diagnostics.Stopwatch]::StartNew()
            $shown = -1000
            while (($n = $in.Read($buffer, 0, $buffer.Length)) -gt 0) {
                $out.Write($buffer, 0, $n)
                $done += $n
                $now = $clock.ElapsedMilliseconds
                if ($now - $shown -ge 1000) {
                    $shown = $now
                    $speed = if ($now -gt 0) { $done / 1MB / ($now / 1000) } else { 0 }
                    $line = if ($total -gt 0) {
                        '  {0:N1} of {1:N1} MB ({2:N0}%), {3:N1} MB/s' -f ($done / 1MB), ($total / 1MB), (100 * $done / $total), $speed
                    } else {
                        '  {0:N1} MB, {1:N1} MB/s' -f ($done / 1MB), $speed
                    }
                    Write-Host -NoNewline ("`r" + $line.PadRight(60))
                }
            }
            $secs = [Math]::Max($clock.ElapsedMilliseconds / 1000, 0.001)
            Write-Host ("`r" + ('  {0:N1} MB in {1:N1} s' -f ($done / 1MB), $secs).PadRight(60))
            if ($total -gt 0 -and $done -ne $total) { throw "the connection closed after $done of $total bytes" }
        } finally {
            $out.Close()
            $in.Close()
        }
    } finally {
        $response.Close()
    }
}

function Get-File([string[]]$Url, [string]$Path) {
    # URL: one address or several sources of the same file (the hash check after it tells a wrong one)
    if (Test-Path -LiteralPath $Path) { return $Path }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Path) | Out-Null
    $part = "$Path.part"
    # servers such as web.archive.org answer 502 / 503 / 504, rate-limit with 429 or drop the connection now and then:
    # a failed source passes to the next one at once; when every source failed, wait (growing, or the server's
    # Retry-After up to 10 minutes) and go round again
    $waits = @(30, 120, 300, 600)
    $live = [Collections.ArrayList]@($Url)
    for ($round = 0; ; $round++) {
        $wait = 0
        foreach ($u in @($live)) {
            Write-Host "downloading $u"
            try {
                Save-Url $u $part
                Move-Item -LiteralPath $part -Destination $Path -Force
                return $Path
            } catch {
                $why = $_.Exception.InnerException
                if ($null -eq $why) { $why = $_.Exception }
                $response = if ($why -is [Net.WebException]) { $why.Response } else { $null }
                $status = if ($response) { [int]$response.StatusCode } else { 0 }
                if ($status -ge 400 -and $status -lt 500 -and $status -ne 408 -and $status -ne 429) {
                    $live.Remove($u)                       # not found, forbidden, ...: this source will not help
                    Write-Host "  $($why.Message)" -ForegroundColor Yellow
                    continue
                }
                Write-Host "  $($why.Message)" -ForegroundColor Yellow
                $after = 0
                if ($response -and [int]::TryParse([string]$response.Headers['Retry-After'], [ref]$after)) {
                    $wait = [Math]::Max($wait, [Math]::Min($after, 600))
                }
            }
        }
        if ($live.Count -eq 0) { Fail "download failed: no source has $(Split-Path -Leaf $Path)" }
        if ($round -ge $waits.Count) { Fail "download of $(Split-Path -Leaf $Path) failed after $($round + 1) rounds. Rerun setup.bat later." }
        $wait = [Math]::Max($wait, $waits[$round])
        Write-Host "  retrying in $wait s" -ForegroundColor Yellow
        Start-Sleep -Seconds $wait
    }
}

function Test-Hash([string]$Path, [string]$Algorithm, [string]$Want) {
    $got = (Get-FileHash -LiteralPath $Path -Algorithm $Algorithm).Hash.ToLowerInvariant()
    if ($got -ne $Want) { Fail "${Path}: unexpected $Algorithm $got (delete it and rerun)" }
    return $Path
}

function Invoke-SevenZip([string[]]$Arguments) {
    # 7-Zip parses its own command line: every argument quoted (paths can hold spaces and '&')
    $line = ($Arguments | ForEach-Object {
        if ($_ -match '^-o(.+)$') { '-o"' + $Matches[1] + '"' } elseif ($_ -match '^-') { $_ } else { '"' + $_ + '"' }
    }) -join ' '
    $p = Start-Process -FilePath $script:SevenZip -ArgumentList $line -NoNewWindow -Wait -PassThru -RedirectStandardOutput (Join-Path $env:TEMP 'sart_7z.log')
    if ($p.ExitCode -ne 0) { Fail "7-Zip failed ($($p.ExitCode)): $line" }
}

function Invoke-AdminInstall([string]$Msi, [string]$Target) {
    # msiexec /a: the package's files under Target, nothing registered
    New-Item -ItemType Directory -Force -Path $Target | Out-Null
    $p = Start-Process -FilePath msiexec.exe -ArgumentList "/a `"$Msi`" /qn TARGETDIR=`"$Target`"" -Wait -PassThru
    if ($p.ExitCode -ne 0) { Fail "msiexec /a $Msi failed ($($p.ExitCode))" }
}

function Copy-Tree([string]$From, [string]$To) {
    # robocopy merges into an existing folder; exit codes below 8 are success
    & robocopy.exe $From $To /E /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { Fail "copy $From -> $To failed ($LASTEXITCODE)" }
    $global:LASTEXITCODE = 0
}

function Remove-Tree([string]$Path) {
    if (Test-Path -LiteralPath $Path) { Remove-Item -LiteralPath $Path -Recurse -Force }   # -Force: unpacked files are read-only
}

function Invoke-VC10([string]$Exe, [string[]]$Arguments) {
    # a tool of the portable toolset with vc10env.bat's PATH (mspdb100.dll is in Common7\IDE)
    $saved = $env:PATH
    $env:PATH = "$VC10\VC\bin;$VC10\Common7\IDE;$VC10\WinSDK\Bin;$saved"
    $eap = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'                  # cl prints its banner on stderr
    try { $out = & (Join-Path "$VC10\VC\bin" $Exe) @Arguments 2>&1 | ForEach-Object { "$_" } | Out-String }
    finally { $env:PATH = $saved; $ErrorActionPreference = $eap }
    return $out
}

# ---- Visual C++ 2010 SP1 ----

function Install-VC10 {
    if ((Test-Path -LiteralPath "$VC10\VC\bin\cl.exe") -and (Test-Path -LiteralPath "$VC10\vc10env.bat")) { return }
    $iso = Test-Hash (Get-File $SDK71_URL "$DL\GRMSDK_EN_DVD.iso") SHA1 $SDK71_SHA1
    $kb = Test-Hash (Get-File $KB2519277_URL "$DL\VC-Compiler-KB2519277.exe") SHA1 $KB2519277_SHA1
    $work = "$DL\unpack"
    Remove-Tree $work
    Invoke-SevenZip @('x', '-y', "-o$work\iso", $iso, 'Setup\WinSDKBuild\*', 'Setup\WinSDKWin32Tools\*')
    Invoke-SevenZip @('x', '-y', "-o$work\kb2519277", $kb)
    $msi = "$work\msi"
    Invoke-AdminInstall "$work\kb2519277\vc_stdx86.msi" "$msi\vc"
    Invoke-AdminInstall "$work\iso\Setup\WinSDKBuild\WinSDKBuild_x86.msi" "$msi\sdk"
    Invoke-AdminInstall "$work\iso\Setup\WinSDKWin32Tools\WinSDKWin32Tools_x86.msi" "$msi\sdktools"
    $vs = "$msi\vc\Program Files\Microsoft Visual Studio 10.0"
    New-Item -ItemType Directory -Force -Path "$VC10\Common7" | Out-Null
    Move-Item -LiteralPath "$vs\VC" -Destination "$VC10\VC"
    Move-Item -LiteralPath "$vs\Common7\IDE" -Destination "$VC10\Common7\IDE"
    foreach ($part in @('sdk', 'sdktools', 'vc')) {
        $src = "$msi\$part\Program Files\Microsoft SDKs\Windows\v7.1"
        if (Test-Path -LiteralPath $src) { Copy-Tree $src "$VC10\WinSDK" }
    }
    [IO.File]::WriteAllText("$VC10\vc10env.bat", ($VC10ENV_BAT -replace "`r?`n", "`r`n"), [Text.Encoding]::ASCII)
    Remove-Tree $work
    Write-Host "Visual C++ 2010 SP1 -> $VC10"
}

function Install-Ammintrin {
    # SP1's ammintrin.h, from the SP1 ISO's VC patch, where it is stored whole
    $dst = @{ 'F_ammintrin.h_for_inc' = "$VC10\VC\include\ammintrin.h"; 'FL_ammintrin_h_x86_ln' = "$VC10\VC\crt\src\ammintrin.h" }
    if (-not ($dst.Values | Where-Object { -not (Test-Path -LiteralPath $_) })) { return }
    $iso = Test-Hash (Get-File $VS2010SP1_URL "$DL\VS2010SP1dvd1.iso") SHA1 $VS2010SP1_SHA1
    $work = "$DL\unpack_sp1"
    Invoke-SevenZip @('x', '-y', "-o$work", $iso, 'VC10sp1-KB983509-x86.msp')
    Invoke-SevenZip (@('x', '-y', "-o$work", "$work\VC10sp1-KB983509-x86.msp") + @($dst.Keys))
    foreach ($k in $dst.Keys) {
        if (-not (Test-Path -LiteralPath $dst[$k])) { Copy-Item -LiteralPath "$work\$k" -Destination $dst[$k] }
    }
    Remove-Tree $work
    Write-Host "ammintrin.h (VS2010 SP1) -> $VC10\VC\include"
}


function Install-MSBuildTargets {
    # the SP1 Microsoft.Cpp v4.0 targets (v100 toolset, CL / LIB / Link tasks) from vc_stdx86.msi, the file tracker
    # from WinSDKTools_x86.msi; the property sheets of tools/vc10_msbuild beside them (nothing in the GAC or registry)
    $targets = "$VC10\MSBuild\Microsoft.Cpp\v4.0"
    $tracker = "$VC10\WinSDK\Bin\NETFX 4.0 Tools"
    if (-not ((Test-Path -LiteralPath "$targets\Microsoft.Cpp.targets") -and (Test-Path -LiteralPath "$tracker\Tracker.exe"))) {
        $iso = Test-Hash (Get-File $SDK71_URL "$DL\GRMSDK_EN_DVD.iso") SHA1 $SDK71_SHA1
        $kb = Test-Hash (Get-File $KB2519277_URL "$DL\VC-Compiler-KB2519277.exe") SHA1 $KB2519277_SHA1
        $work = "$DL\unpack_msbuild"
        Remove-Tree $work
        Invoke-SevenZip @('x', '-y', "-o$work\kb", $kb, 'vc_stdx86.msi', 'vc_stdx86.cab')
        Invoke-SevenZip @('x', '-y', "-o$work\iso", $iso, 'Setup\WinSDKTools\*')
        Invoke-AdminInstall "$work\kb\vc_stdx86.msi" "$work\vc"
        Invoke-AdminInstall "$work\iso\Setup\WinSDKTools\WinSDKTools_x86.msi" "$work\tools"
        $src = "$work\vc\Program Files\MSBuild\Microsoft.Cpp"
        foreach ($other in @('Itanium', 'x64')) { Remove-Tree "$src\v4.0\Platforms\$other" }   # the game is x86 only
        Copy-Tree $src "$VC10\MSBuild\Microsoft.Cpp"
        $bin40 = "$work\tools\Program Files\Microsoft SDKs\Windows\v7.1\Bin\NETFX 4.0 Tools"
        New-Item -ItemType Directory -Force -Path "$tracker\1033" | Out-Null
        Copy-Item -LiteralPath "$bin40\Tracker.exe" -Destination "$tracker\Tracker.exe" -Force
        Copy-Item -LiteralPath "$bin40\1033\TrackerUI.dll" -Destination "$tracker\1033\TrackerUI.dll" -Force
        Remove-Tree $work
        Write-Host "MSBuild Microsoft.Cpp v4.0 (VS2010 SP1) + Tracker -> $VC10\MSBuild"
    }
    foreach ($f in @('vc10.props', 'vc10.toolset.props')) {   # kept up to date with their source
        Copy-Item -LiteralPath "$PSScriptRoot\vc10_msbuild\$f" -Destination "$VC10\MSBuild\$f" -Force
    }
}

# ---- the third-party SDKs ----

function Install-DXSDK {
    $dx = "$SdkRoot\dxsdk_jun10"
    if (Test-Path -LiteralPath "$dx\DXSDK\Lib\x86\d3dx9.lib") { return }
    $exe = Test-Hash (Get-File $DXSDK_URL "$SdkDL\DXSDK_Jun10.exe") SHA1 $DXSDK_SHA1
    $work = "$SdkDL\dxsdk_cab"
    Invoke-SevenZip @('x', '-t#', '-y', "-o$work", $exe, '2.cab')
    Invoke-SevenZip @('x', '-y', '-r', "-o$dx", "$work\2.cab", 'DXSDK\Include\*', 'DXSDK\Lib\x86\*', 'DXSDK\Documentation\License Agreements\*')
    Remove-Tree $work
    Write-Host "DirectX SDK (June 2010) -> $dx\DXSDK"
}

function Install-Steamworks {
    $sw = "$SdkRoot\steamworks_sdk_123a"
    $inc = "$sw\public\steam"
    foreach ($h in $STEAM_HEADERS) {
        if (Test-Path -LiteralPath "$inc\$h.h") { continue }
        $urls = @($STEAM_URL | ForEach-Object { $_ -f "$h.h" })
        Test-Hash (Get-File $urls "$SdkDL\steamworks_sdk_123a\public\$h.h") SHA1 $STEAM_HEADER_SHA1[$h] | Out-Null
        New-Item -ItemType Directory -Force -Path $inc | Out-Null
        Copy-Item -LiteralPath "$SdkDL\steamworks_sdk_123a\public\$h.h" -Destination $inc -Force
    }
    $bin = "$sw\redistributable_bin"
    foreach ($f in @('steam_api.lib', 'steam_api.dll')) {
        if (Test-Path -LiteralPath "$bin\$f") { continue }
        Test-Hash (Get-File @($STEAM_BIN_URL | ForEach-Object { $_ -f $f }) "$SdkDL\steamworks_sdk_123a\$f") SHA1 $STEAM_BIN_SHA1[$f] | Out-Null
        New-Item -ItemType Directory -Force -Path $bin | Out-Null
        Copy-Item -LiteralPath "$SdkDL\steamworks_sdk_123a\$f" -Destination $bin -Force
    }
    Write-Host "Steamworks SDK 1.23a headers, steam_api.lib and steam_api.dll -> $sw"
}

function Install-Zlib {
    if (Test-Path -LiteralPath "$SdkRoot\zlib-1.2.7\zlib.h") { return }
    $tgz = Test-Hash (Get-File $ZLIB_URL "$SdkDL\zlib-1.2.7.tar.gz") SHA256 $ZLIB_SHA256
    $work = "$SdkDL\zlib_tar"
    Invoke-SevenZip @('x', '-y', "-o$work", $tgz)
    Invoke-SevenZip @('x', '-y', "-o$SdkRoot", "$work\zlib-1.2.7.tar")
    Remove-Tree $work
    Write-Host "zlib 1.2.7 -> $SdkRoot\zlib-1.2.7"
}

function Install-Wwise {
    $ww = "$SdkRoot\wwise_v2012.2_4419"
    if (Test-Path -LiteralPath "$ww\Win32_vc100\Release\lib\AkSoundEngine.lib") { return }
    $local = "$DL\$WWISE_ZIP"
    $zip = if (Test-Path -LiteralPath $local) { $local } else { Get-File $WWISE_URL "$SdkDL\$WWISE_ZIP" }
    Test-Hash $zip SHA1 $WWISE_SHA1 | Out-Null
    $work = "$SdkDL\wwise_msi"
    Remove-Tree $work
    Invoke-SevenZip @('e', '-y', "-o$work", $zip, 'Wwise v2012.2 build 4419\SDK_Common.msi', 'Wwise v2012.2 build 4419\SDK_Windows.msi')
    foreach ($m in @('SDK_Common.msi', 'SDK_Windows.msi')) { Invoke-AdminInstall "$work\$m" "$work\files" }
    $got = "$work\files\Audiokinetic\Wwise v2012.2 build 4419\SDK"
    foreach ($part in @('include', 'Win32_vc100\Release\lib')) {
        Remove-Tree "$ww\$part"
        Copy-Tree "$got\$part" "$ww\$part"
    }
    Remove-Tree $work
    Write-Host "Wwise SDK v2012.2 build 4419 -> $ww"
}

# ---- main ----

$msbuild = "$env:WINDIR\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe"
if (-not (Test-Path -LiteralPath $msbuild)) { Fail '.NET Framework 4 not found (MSBuild 4.0): install the .NET Framework 4.x' }
New-Item -ItemType Directory -Force -Path $DL, $SdkDL | Out-Null
$script:SevenZip = Install-SevenZip
Install-VC10
Install-Ammintrin
Install-MSBuildTargets
Install-DXSDK
Install-Steamworks
Install-Zlib
Install-Wwise
$missing = @("$VC10\VC\bin\cl.exe", "$VC10\VC\include\ammintrin.h", "$VC10\MSBuild\Microsoft.Cpp\v4.0\Microsoft.Cpp.targets",
             "$VC10\WinSDK\Bin\NETFX 4.0 Tools\Tracker.exe", "$SdkRoot\dxsdk_jun10\DXSDK\Include",
             "$SdkRoot\steamworks_sdk_123a\public\steam\steam_api.h", "$SdkRoot\steamworks_sdk_123a\redistributable_bin\steam_api.lib",
             "$SdkRoot\zlib-1.2.7\zlib.h", "$SdkRoot\wwise_v2012.2_4419\include",
             "$SdkRoot\wwise_v2012.2_4419\Win32_vc100\Release\lib\AkSoundEngine.lib") | Where-Object { -not (Test-Path -LiteralPath $_) }
if ($missing) { Fail ('missing: ' + ($missing -join ', ')) }
$ver = (Invoke-VC10 'cl.exe' @()) -split "`r?`n" | Select-Object -First 1
Write-Host "ready: $ver"
