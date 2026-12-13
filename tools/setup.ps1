<#
.SYNOPSIS
  Sets up the public third-party SDKs the build needs (BUILDING.md), with nothing but Windows PowerShell 5.1 and the
  .NET Framework 4 (both part of Windows 10 and 11). The compiler is Visual Studio's (2026, the v145 toolset). 7-Zip,
  which unpacks the SDK archives, is fetched too (its MSI, unpacked into toolchains\7zip). Nothing is installed on the
  system: the MSIs are unpacked with msiexec's administrative install (msiexec /a), which only copies files. Every
  download is hash checked. Each step is skipped when its result is already there, so the script can be rerun after a
  failure.

.DESCRIPTION
  toolchains\sdk:
    DirectX SDK (June 2010): Include, Lib\x86 and the licence files.
    Steamworks SDK 1.23a: the public/steam headers (github.com/42zen/steam_sdk_versions; Valve's archive needs a
      partner login); redistributable_bin steam_api.lib and steam_api.dll from the mirror github.com/rlabrecque/
      SteamworksSDK (commit "v1.23a").
    zlib 1.2.7 (zlib.net/fossils).
    Audiokinetic Wwise SDK v2012.2 build 4419 (archive.org): include\ and Win32_vc100\Release\lib.


.PARAMETER Toolchains
  Where the SDKs go: the SART_TOOLCHAINS environment variable, else toolchains\ in the repository.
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
$DL = Join-Path $Toolchains 'downloads'
$SdkRoot = Join-Path $Toolchains 'sdk'
$SdkDL = Join-Path $SdkRoot 'downloads'

# every download has a backup source (same file: the hash check after the download), the faster source first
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

function Fail([string]$Message) { Write-Host "error: $Message" -ForegroundColor Red; exit 1 }

function Install-SevenZip {
    # 7-Zip (the DirectX SDK's cabinet, zlib's tarball, the Wwise zip): its own MSI unpacked like the Wwise ones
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

New-Item -ItemType Directory -Force -Path $DL, $SdkDL | Out-Null
$script:SevenZip = Install-SevenZip
Install-DXSDK
Install-Steamworks
Install-Zlib
Install-Wwise
$missing = @("$SdkRoot\dxsdk_jun10\DXSDK\Include",
             "$SdkRoot\steamworks_sdk_123a\public\steam\steam_api.h", "$SdkRoot\steamworks_sdk_123a\redistributable_bin\steam_api.lib",
             "$SdkRoot\zlib-1.2.7\zlib.h", "$SdkRoot\wwise_v2012.2_4419\include",
             "$SdkRoot\wwise_v2012.2_4419\Win32_vc100\Release\lib\AkSoundEngine.lib") | Where-Object { -not (Test-Path -LiteralPath $_) }
if ($missing) { Fail ('missing: ' + ($missing -join ', ')) }
# the compiler: Visual Studio 2026 with the C++ workload (build.bat finds it the same way)
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path -LiteralPath $vswhere) {
    & $vswhere -latest -prerelease -products * -version '[18.0,' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property displayName
}
if ($vs) { Write-Host "ready: SDKs in $SdkRoot; compiler: $vs" }
else { Write-Host "SDKs ready in $SdkRoot. Install Visual Studio 2026 (any edition) with the Desktop development with C++ workload to build." -ForegroundColor Yellow }
