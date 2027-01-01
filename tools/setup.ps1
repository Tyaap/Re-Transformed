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
    Steamworks SDK 1.23a: the public/steam headers (github.com/42zen/steam_sdk_versions; Valve's archive needs a
      partner login); redistributable_bin steam_api and win64\steam_api64 (.lib and .dll) from the mirror github.com/rlabrecque/
      SteamworksSDK (commit "v1.23a").
    zlib 1.3.1 (zlib.net/fossils).
    Audiokinetic Wwise SDK v2012.2 build 4419 (archive.org): include\, Win32_vc100\Release\lib and x64_vc100\Release\lib.
    DXVK 3.2.1 (github.com/doitsujin/dxvk), the source with its submodules (Vulkan-Headers, SPIRV-Headers,
      dxbc-spirv, libdisplay-info), each at the commit DXVK's tag pins. What DXVK's meson build generates is made
      in its generated\: the SPIR-V of its GLSL shaders (with glslang 16.7.0, github.com/KhronosGroup/glslang,
      kept in toolchains\glslang), version.h, buildenv.h and libdisplay-info's pnp-id-table.c (empty, as on Windows).
    The upscalers' libraries and headers: AMD's FidelityFX SDK 2.4.0, Intel's XeSS SDK 3.0.2 and NVIDIA's DLSS SDK 310.9.16.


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
$STEAM_URL = @('https://raw.githubusercontent.com/42zen/steam_sdk_versions/main/steamworks_sdk_123a/{0}',
    'https://cdn.jsdelivr.net/gh/42zen/steam_sdk_versions@main/steamworks_sdk_123a/{0}')
$STEAM_BIN_URL = @('https://raw.githubusercontent.com/rlabrecque/SteamworksSDK/4c216e6bce2fda99204c30df34823338a3a01b41/redistributable_bin/{0}',
    'https://cdn.jsdelivr.net/gh/rlabrecque/SteamworksSDK@4c216e6bce2fda99204c30df34823338a3a01b41/redistributable_bin/{0}')
$STEAM_BIN_SHA1 = @{ 'steam_api.dll' = '03bd9f3e352553a0af41f5fe006f6249a168c243'; 'steam_api.lib' = 'fc7a04b0746de06548b2c1c5ec287c25f9888555'
    'win64/steam_api64.dll' = '735dde78f557281b391466805d52c7fa046e44ba'; 'win64/steam_api64.lib' = '118f4b981f241654fe14e76a2e985570f584f59b' }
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
$ZLIB_URL = @('https://zlib.net/fossils/zlib-1.3.1.tar.gz',
    'https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz')
$ZLIB_SHA256 = '9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23'
$WWISE_ZIP = 'Wwise_v2012.2_build_4419.zip'
# each item in parentheses: in a list the comma binds before +, so 'a' + $z, 'b' + $z is ONE string 'a z b' + z
$WWISE_URL = @(('https://www.saintsrowmods.com/files/' + $WWISE_ZIP),
    ('https://archive.org/download/wwise-2012.2-windows/' + $WWISE_ZIP))
$WWISE_SHA1 = 'b8a9d39ef30ecf2aa2a9ba8277518de4f3eef399'
# DXVK and its submodules: GitHub's archives of the tag and of the commits it pins (SHA-256 as downloaded 2026-12-13)
$DXVK_VERSION = '3.2.1'
$DXVK_PARTS = @(
    @{ Name = 'dxvk-3.2.1'; Path = ''; Url = 'https://github.com/doitsujin/dxvk/archive/refs/tags/v3.2.1.tar.gz'
       Sha256 = '232e5f2f31528c0426a95664f29e5525b61b102f5ffd2ab02cb77b6bfd3dbce7' },
    @{ Name = 'Vulkan-Headers-6802bb4733b63ed5efd3adb308a6c885ef180ea1'; Path = 'include\vulkan'
       Url = 'https://github.com/KhronosGroup/Vulkan-Headers/archive/6802bb4733b63ed5efd3adb308a6c885ef180ea1.tar.gz'
       Sha256 = '9044fbb356160e43201dc2094acb44c8a906722a63a35f48fc0f051579db9bb6' },
    @{ Name = 'SPIRV-Headers-04f10f650d514df88b76d25e83db360142c7b174'; Path = 'include\spirv'
       Url = 'https://github.com/KhronosGroup/SPIRV-Headers/archive/04f10f650d514df88b76d25e83db360142c7b174.tar.gz'
       Sha256 = '1b220e3eec1714f0451b0e3652979bd280edf10893f617837b88e6359a804ded' },
    @{ Name = 'dxbc-spirv-2ecf5bc90a18faf8ed54d2e54f5bb973fdfc445f'; Path = 'subprojects\dxbc-spirv'
       Url = 'https://github.com/doitsujin/dxbc-spirv/archive/2ecf5bc90a18faf8ed54d2e54f5bb973fdfc445f.tar.gz'
       Sha256 = 'dd9a0f1500139aceda7fa2703a95baacf5923860cad843efb6b7a3a9b7008e43' },
    @{ Name = 'SPIRV-Headers-c8ad050fcb29e42a2f57d9f59e97488f465c436d'; Path = 'subprojects\dxbc-spirv\submodules\spirv_headers'
       Url = 'https://github.com/KhronosGroup/SPIRV-Headers/archive/c8ad050fcb29e42a2f57d9f59e97488f465c436d.tar.gz'
       Sha256 = '5b6f38b430f1c68c7395c570053403da14eb4cecc7fcb4040e7a5248c2f63874' },
    @{ Name = 'libdisplay-info-e31831929007a7b46c4150a43597a2ba73d0db76'; Path = 'subprojects\libdisplay-info'
       Url = 'https://github.com/doitsujin/libdisplay-info/archive/e31831929007a7b46c4150a43597a2ba73d0db76.tar.gz'
       Sha256 = 'b5ce21249c1efe5ae16fa8500dc8f62e46c36f8b4b2ac971eeb8ddb0153ce141' }
)
# AMD's FidelityFX SDK, for FSR 4 and 3.1 (upscaling): the signed Vulkan libraries, the headers of their C interface and the
# licence (SHA-256 as downloaded 2026-12-23)
$FFX_VERSION = '2.4.0'
$FFX_URL = "https://raw.githubusercontent.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/v$FFX_VERSION/Kits/FidelityFX/{0}"
$FFX_FILES = [ordered]@{
    'signedbin/amd_fidelityfx_loader_vk.dll' = '38a56a01fb3565c0757d9f5c1e4e69de4b65e5f2e5769b323b200dc1f142bab9'
    'signedbin/amd_fidelityfx_upscaler_vk.dll' = '4a7e895af6e0b615d40a84d59eb8c2b1054ad91cdd0c739567940270d51bdab7'
    'api/include/ffx_api.h' = '4d9dcf243ef5efbf03340a02f16b51a22053243a22e8a9a0b3ce91c26982b4bf'
    'api/include/ffx_api_types.h' = '53f07c113a9ba493f297656e4481b6539aed0afc9f3cc8da682aa477d270c46c'
    'api/include/vk/ffx_api_vk.h' = '09ac1855bc4c2f711243d6982909385072ca3f8d30db44d1a82ee5bd637832ad'
    'upscalers/include/ffx_upscale.h' = '13091e7fe5fd9c82b1fb7c044b9f08f664d9653f599d2ea500738709236fca4d'
    'docs/license.md' = '32357259b965d6a8001e9e508ba60eda6034027c5923a7d226ffbaff813c2bfb'
}
# Intel's XeSS SDK (upscaling): the signed library, the headers of its Vulkan interface and its licence (SHA-256 as downloaded
# 2026-12-23)
$XESS_VERSION = '3.0.2'
$XESS_URL = "https://raw.githubusercontent.com/intel/xess/v$XESS_VERSION/{0}"
$XESS_FILES = [ordered]@{
    'bin/libxess.dll' = '251659dd84a3e84de67c886a4186e01f3eca49b00641906fe38bb6b807e5d5b7'
    'inc/xess/xess.h' = '98dc435f5aed252d83a161fc1f86223f20c67eb863214fe3b5cb215a3f6e3319'
    'inc/xess/xess_vk.h' = '859086df3c531ceccab628b287f69bd9a4528045bcbdd8c639589082dcbf8977'
    'LICENSE.txt' = '784be42c39a4a4d03cf85d88e15e59d75828fca773ce45b8dbfffbd7eaf208df'
    'third-party-programs.txt' = 'e8d8899dbfc4de0e8ca25560be9358e03c1405d7c956d20a1838c3c709b9b51c'
}
# NVIDIA's DLSS SDK (upscaling): the signed library, the static library that has NVIDIA's driver load it, the headers and the
# licence (SHA-256 as downloaded 2026-12-23)
$DLSS_VERSION = '310.9.16'
$DLSS_URL = "https://raw.githubusercontent.com/NVIDIA/DLSS/v$DLSS_VERSION/{0}"
$DLSS_FILES = [ordered]@{
    'lib/Windows_x86_64/rel/nvngx_dlss.dll' = 'd00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e'
    'lib/Windows_x86_64/x64/nvsdk_ngx_d.lib' = 'bc43df9ec032004fde681d3e3afd01cde239e03a0125b822e88674c84287f99c'
    'include/nvsdk_ngx.h' = 'dc38e7467cf415379c9d12ae1b6e4a494c453ed92720fb53e92aecb523e7b848'
    'include/nvsdk_ngx_defs.h' = 'ea23f33497cd274860d1c25a97644fce807dcb0037c594547203343103fad03e'
    'include/nvsdk_ngx_defs_vk.h' = '0a24d0861ace7d6b9362a67b7f08bea1b33ea123c5ce730b19133de8a891d031'
    'include/nvsdk_ngx_helpers.h' = '5bcbadfe7478b802cf6d3aca4dc5ddd7d0889b99726e69c63f9e9bd555f44471'
    'include/nvsdk_ngx_helpers_d3d.h' = 'ec75224f36ed6580baaf250fa83620405ad81a1d98c2c436654a0c9cf6a6b8ba'
    'include/nvsdk_ngx_helpers_cuda.h' = 'f2851a76107bdf4fbcb7b261f3c35573c312d8ecb4bc18fb02d9e2cec7705042'
    'include/nvsdk_ngx_loader.h' = 'abdf5f66a692620538357d29fdf78e3e2a677ee8140b7a638962ecb766585e75'
    'include/nvsdk_ngx_helpers_vk.h' = 'c192bff72138f12f770db48e12c1d8f712dfc81ea0e8e055ebb27d8dd1b31623'
    'include/nvsdk_ngx_params.h' = '943bc8cc5cdae03b6303016fbad3183636f2335ae27a2d18776798c3b4efabbc'
    'include/nvsdk_ngx_vk.h' = '2d364ce7132881eb669e9498fd570d74cba563b1fbebc82c235f8e1ad2dd8b6d'
    'LICENSE.txt' = 'd4216e39ebef5f9b50a6712ebb37beeb5379862a67733a9999c651f21592aaf0'
}
$GLSLANG_URL = @('https://github.com/KhronosGroup/glslang/releases/download/16.7.0/glslang-16.7.0-windows-x86_64-release.zip')
$GLSLANG_SHA256 = '33ac52645145fe2f31f4d7bd451d9b5b8843a38d43efb8945aab49cc9fe28ae1'
$SEVENZIP_URL = @('https://github.com/ip7z/7zip/releases/download/24.09/7z2409-x64.msi', 'https://www.7-zip.org/a/7z2409-x64.msi')
$SEVENZIP_SHA256 = 'ec6af1ea0367d16dde6639a89a080a524cebc4d4bedfe00ed0cac4b865a918d8'   # as downloaded 2026-12-02

function Fail([string]$Message) { Write-Host "error: $Message" -ForegroundColor Red; exit 1 }

function Install-SevenZip {
    # 7-Zip (zlib's tarball, the Wwise zip): its own MSI unpacked like the Wwise ones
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
    foreach ($f in @('steam_api.lib', 'steam_api.dll', 'win64/steam_api64.lib', 'win64/steam_api64.dll')) {
        if (Test-Path -LiteralPath "$bin\$f") { continue }
        Test-Hash (Get-File @($STEAM_BIN_URL | ForEach-Object { $_ -f $f }) "$SdkDL\steamworks_sdk_123a\$f") SHA1 $STEAM_BIN_SHA1[$f] | Out-Null
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent "$bin\$f") | Out-Null
        Copy-Item -LiteralPath "$SdkDL\steamworks_sdk_123a\$f" -Destination "$bin\$f" -Force
    }
    Write-Host "Steamworks SDK 1.23a headers, steam_api and steam_api64 (.lib and .dll) -> $sw"
}

function Install-Zlib {
    if (Test-Path -LiteralPath "$SdkRoot\zlib-1.3.1\zlib.h") { return }
    $tgz = Test-Hash (Get-File $ZLIB_URL "$SdkDL\zlib-1.3.1.tar.gz") SHA256 $ZLIB_SHA256
    $work = "$SdkDL\zlib_tar"
    Invoke-SevenZip @('x', '-y', "-o$work", $tgz)
    Invoke-SevenZip @('x', '-y', "-o$SdkRoot", "$work\zlib-1.3.1.tar")
    Remove-Tree $work
    Write-Host "zlib 1.3.1 -> $SdkRoot\zlib-1.3.1"
}

function Install-Wwise {
    $ww = "$SdkRoot\wwise_v2012.2_4419"
    if ((Test-Path -LiteralPath "$ww\Win32_vc100\Release\lib\AkSoundEngine.lib") -and (Test-Path -LiteralPath "$ww\x64_vc100\Release\lib\AkSoundEngine.lib")) { return }
    $local = "$DL\$WWISE_ZIP"
    $zip = if (Test-Path -LiteralPath $local) { $local } else { Get-File $WWISE_URL "$SdkDL\$WWISE_ZIP" }
    Test-Hash $zip SHA1 $WWISE_SHA1 | Out-Null
    $work = "$SdkDL\wwise_msi"
    Remove-Tree $work
    Invoke-SevenZip @('e', '-y', "-o$work", $zip, 'Wwise v2012.2 build 4419\SDK_Common.msi', 'Wwise v2012.2 build 4419\SDK_Windows.msi')
    foreach ($m in @('SDK_Common.msi', 'SDK_Windows.msi')) { Invoke-AdminInstall "$work\$m" "$work\files" }
    $got = "$work\files\Audiokinetic\Wwise v2012.2 build 4419\SDK"
    foreach ($part in @('include', 'Win32_vc100\Release\lib', 'x64_vc100\Release\lib')) {
        Remove-Tree "$ww\$part"
        Copy-Tree "$got\$part" "$ww\$part"
    }
    Remove-Tree $work
    Write-Host "Wwise SDK v2012.2 build 4419 -> $ww"
}

# the files of an SDK that are fetched one by one, into toolchains\sdk\<folder>
function Install-SdkFiles($what, $folder, $url, $files) {
    foreach ($f in $files.Keys) {
        $to = "$SdkRoot\$folder\$($f.Replace('/', '\'))"
        if (Test-Path -LiteralPath $to) { continue }
        $got = Test-Hash (Get-File @($url -f $f) "$SdkDL\$folder\$f") SHA256 $files[$f]
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
        Copy-Item -LiteralPath $got -Destination $to -Force
    }
    Write-Host "$what -> $SdkRoot\$folder"
}
function Install-Glslang {
    # glslang, the GLSL compiler DXVK's build runs on its shaders: its release zip unpacked into toolchains\glslang
    $dir = Join-Path $Toolchains 'glslang'
    if (-not (Test-Path -LiteralPath "$dir\bin\glslang.exe")) {
        $zip = Test-Hash (Get-File $GLSLANG_URL "$DL\glslang-16.7.0-windows-x86_64-release.zip") SHA256 $GLSLANG_SHA256
        Remove-Tree $dir
        Invoke-SevenZip @('x', '-y', "-o$dir", $zip)
        Write-Host "glslang 16.7.0 -> $dir"
    }
    return "$dir\bin\glslang.exe"
}

function Install-Dxvk {
    $dx = "$SdkRoot\dxvk-$DXVK_VERSION"
    $gen = "$dx\generated"
    if (Test-Path -LiteralPath "$gen\done.txt") { return }
    # the source: DXVK's tag, each submodule in its place
    foreach ($part in $DXVK_PARTS) {
        $target = if ($part.Path) { "$dx\$($part.Path)" } else { $dx }
        if (Test-Path -LiteralPath "$target\README.md") { continue }
        $tgz = Test-Hash (Get-File @($part.Url) "$SdkDL\dxvk\$($part.Name).tar.gz") SHA256 $part.Sha256
        $work = "$SdkDL\dxvk_tar"
        Remove-Tree $work
        Invoke-SevenZip @('x', '-y', "-o$work", $tgz)
        Invoke-SevenZip @('x', '-y', "-o$work\files", "$work\$($part.Name).tar")
        Copy-Tree "$work\files\$($part.Name)" $target
        Remove-Tree $work
    }
    # what DXVK's meson build generates
    Remove-Tree $gen
    New-Item -ItemType Directory -Force -Path $gen | Out-Null
    $utf8 = New-Object Text.UTF8Encoding $false
    [IO.File]::WriteAllText("$gen\version.h", "#pragma once`n`n#define DXVK_VERSION `"v$DXVK_VERSION`"`n", $utf8)
    [IO.File]::WriteAllText("$gen\buildenv.h", "#pragma once`n`n#define DXVK_TARGET `"x86`"`n#define DXVK_COMPILER `"msvc`"`n#define DXVK_COMPILER_VERSION `"v145`"`n", $utf8)
    # libdisplay-info's tool\gen-search-table.py with no pnp.ids (hwdata), as on Windows: no manufacturer names
    [IO.File]::WriteAllText("$gen\pnp-id-table.c", "#include <string.h>`n#include <stdint.h>`n`nconst char *`npnp_id_table(const char *key);`n`nconst char *`npnp_id_table(const char *key)`n{`n    (void)key;`n    return NULL;`n}`n", $utf8)
    # the shaders each module's meson.build lists, compiled as its glsl_generator does
    $glslang = Install-Glslang
    foreach ($module in @('dxvk', 'd3d9')) {
        $dir = "$dx\src\$module"
        $list = [regex]::Matches((Get-Content -LiteralPath "$dir\meson.build" -Raw), "'([^']+\.(comp|frag|vert|geom))'")
        foreach ($m in $list) {
            $src = Join-Path $dir $m.Groups[1].Value
            $name = [IO.Path]::GetFileNameWithoutExtension($src)
            & $glslang --quiet --target-env vulkan1.3 --vn $name $src -o "$gen\$name.h"
            if ($LASTEXITCODE -ne 0) { Fail "glslang failed on $src" }
        }
    }
    # only what the game's build of it uses (recon\ExternalLibraries\dxvk\PcDx9\dxvk_PcDx9_10.vcxproj): Direct3D 9 on
    # Windows. Not Direct3D 8, 10 and 11 or DXGI (but the headers of the last two: util\com\com_guid.cpp names their
    # interfaces), the other platforms' window systems and headers, the submodules' tests, tools and registries
    foreach ($api in @('src\d3d11', 'src\dxgi')) {
        Get-ChildItem -LiteralPath "$dx\$api" -Recurse -File | Where-Object { $_.Extension -ne '.h' } | Remove-Item -Force
    }
    foreach ($unused in @('src\d3d8', 'src\d3d10', 'src\wsi\sdl2', 'src\wsi\sdl3',
            'src\wsi\glfw', 'src\wsi\wayland', 'src\wsi\xcb', 'include\native', 'subprojects\dxbc-spirv\tests',
            'subprojects\dxbc-spirv\tools', 'subprojects\libdisplay-info\test', 'subprojects\libdisplay-info\tool',
            'subprojects\libdisplay-info\di-edid-decode')) {
        Remove-Tree "$dx\$unused"
    }
    foreach ($headers in @('include\vulkan', 'include\spirv', 'subprojects\dxbc-spirv\submodules\spirv_headers')) {
        Get-ChildItem -LiteralPath "$dx\$headers" | Where-Object { $_.Name -ne 'include' -and $_.Name -notlike 'LICENSE*' } |
            ForEach-Object { Remove-Tree $_.FullName }
    }
    [IO.File]::WriteAllText("$gen\done.txt", "DXVK $DXVK_VERSION`n", $utf8)
    Write-Host "DXVK $DXVK_VERSION source and generated headers -> $dx"
}

# The game's changes to DXVK's source, made on every run (so a tree set up before one gets it too).
# 1. In a 32-bit process DXVK lets only 10 MB of discarded buffer memory go to the GPU per submission and 30 MB be in
# flight, then makes the render thread wait for the GPU (D3D9DeviceEx::ThrottleAllocation). The game discards about
# 60 MB of skinned vertices a frame, so it waited several times a frame with the GPU starved after each wait. 64 MB
# per submission (192 MB in flight) covers a frame; the game is large address aware.
# 2. DXVK always turns on Vulkan's maintenance4 feature. With it on, AMD's Windows driver (seen with 2.0.353) gives
# colour targets whose sizes are not powers of two a layout without 64 KB tiles or compression, which made the GPU's
# frame up to 1.6 times as long (four players at 2560x1440). It is left off on every driver; DXVK's two memory queries
# that need it then make the buffer or image and ask about that, as before Vulkan 1.3. Nothing else in Direct3D 9 needs
# it: vertex shader outputs and pixel shader inputs are declared with the same sizes
# 3. The upscalers' commands go into DXVK's own command buffers: recon\ExternalLibraries\dxvk\SlUpscaler.cpp is let into
# the two classes that keep them
# 4. DLSS and XeSS need Vulkan extensions and features that DXVK doesn't use: SlUpscaler.cpp adds the chosen one's where
# DXVK makes its instance and its device, which is made again without them if that fails
# 5. The <lowlatency> setting: SlLatency.cpp is let into the device and the swap chain to be told when the GPU has
# finished a frame, and to use the drivers' own modes. It turns AMD's Anti-Lag 2 on where the device is made, and the
# presents carry the game's frame numbers
# 6. The <raytracing> setting: SlRayTracing.cpp is let into the device and the command list too, and the memory's buffers
# can hold what the rays are traced through
function Update-DxvkSource {
    $edits = @(
        @{ File = 'd3d9\d3d9_device.cpp'; What = '64 MB of discarded buffers per submission'
           Old = '(env::is32BitHostPlatform() ? 10u : 30u) << 20u'
           New = '(env::is32BitHostPlatform() ? 64u : 30u) << 20u' }
        @{ File = 'dxvk\dxvk_device_info.cpp'; What = 'maintenance4 not required'
           Old = 'ENABLE_FEATURE(vk13, maintenance4, true)'
           New = 'ENABLE_FEATURE(vk13, maintenance4, false)' }
        @{ File = 'dxvk\dxvk_device_info.cpp'; What = 'maintenance4 off'
           Old = @'
          bool                        safeMode) {
    if (m_featuresSupported.extDescriptorHeap.descriptorHeap) {
'@
           New = @'
          bool                        safeMode) {
    // With maintenance4, AMD's Windows driver does not compress most render targets
    m_featuresSupported.vk13.maintenance4 = VK_FALSE;

    if (m_featuresSupported.extDescriptorHeap.descriptorHeap) {
'@
           # as this script first made it, for AMD's driver only
           Was = @'
          bool                        safeMode) {
    // With maintenance4, this driver does not compress most render targets
    if (m_properties.vk12.driverID == VK_DRIVER_ID_AMD_PROPRIETARY)
      m_featuresSupported.vk13.maintenance4 = VK_FALSE;

    if (m_featuresSupported.extDescriptorHeap.descriptorHeap) {
'@ }
        @{ File = 'd3d9\d3d9_device.h'; What = 'upscalers on the command thread'
           Old = "    friend D3D9VkInteropDevice;`n"
           New = "    friend D3D9VkInteropDevice;`n    friend struct SlUpscalerAccess;`n"
           Was = "    friend D3D9VkInteropDevice;`n    friend struct SlFsrAccess;`n" }
        @{ File = 'd3d9\d3d9_device.h'; What = 'the GPU finishing a frame reported'
           Old = "    friend struct SlUpscalerAccess;`n"
           New = "    friend struct SlUpscalerAccess;`n    friend struct SlLatencyAccess;`n" }
        @{ File = 'd3d9\d3d9_device.h'; What = 'ray tracing on the command thread'
           Old = "    friend struct SlLatencyAccess;`n"
           New = "    friend struct SlLatencyAccess;`n    friend struct SlRayTracingAccess;`n" }
        @{ File = 'dxvk\dxvk_cmdlist.h'; What = 'ray tracing in the command list'
           Old = "    DxvkCommandList(DxvkDevice* device);`n"
           New = "    friend struct SlRayTracingAccess;`n    DxvkCommandList(DxvkDevice* device);`n" }
        @{ File = 'dxvk\dxvk_memory.cpp'; What = 'ray tracing in the memory: the header'
           Old = "#include `"dxvk_sparse.h`"`n"
           New = "#include `"dxvk_sparse.h`"`n#include `"SlRayTracingDevice.h`"`n" }
        @{ File = 'dxvk\dxvk_memory.cpp'; What = 'buffers for ray tracing'
           Old = "    // Check which individual flags are supported on each memory type. This is a`n"
           New = "    flags |= SlRayTracing_GetBufferUsage();`n`n    // Check which individual flags are supported on each memory type. This is a`n" }
        @{ File = 'dxvk\dxvk_cmdlist.h'; What = 'upscalers in the command list'
           Old = "  class DxvkCommandList : public RcObject {`n    `n  public:`n"
           New = "  class DxvkCommandList : public RcObject {`n    friend struct SlUpscalerAccess;`n  public:`n"
           Was = "  class DxvkCommandList : public RcObject {`n    friend struct SlFsrAccess;`n  public:`n" }
        @{ File = 'dxvk\dxvk_instance.cpp'; What = 'upscalers in the instance: the header'
           Old = "#include `"dxvk_platform_exts.h`"`n"
           New = "#include `"dxvk_platform_exts.h`"`n#include `"SlUpscalerDevice.h`"`n" }
        @{ File = 'dxvk\dxvk_instance.cpp'; What = 'the upscaler''s instance extensions'
           Old = "    Logger::info(`"Enabled instance extensions:`");`n"
           New = "    SlUpscaler_AddInstanceExtensions(extensionsSupported, extensionsEnabled);`n`n    Logger::info(`"Enabled instance extensions:`");`n" }
        @{ File = 'dxvk\dxvk_adapter.cpp'; What = 'upscalers in the device: the header'
           Old = "#include `"dxvk_instance.h`"`n"
           New = "#include `"dxvk_instance.h`"`n#include `"SlUpscalerDevice.h`"`n#include `"SlLatencyDevice.h`"`n"
           Was = "#include `"dxvk_instance.h`"`n#include `"SlUpscalerDevice.h`"`n" }
        @{ File = 'dxvk\dxvk_adapter.cpp'; What = 'the upscaler''s device extensions and features'
           Old = "    VkResult vr = vk->vkCreateDevice(m_handle, &deviceInfo, nullptr, &device);`n`n    if (vr) {`n      Logger::err(str::format(`"Failed to create Vulkan device: `", vr,`n        safeMode"
           New = "    VkResult vr = SlLatency_CreateDevice(*vk, m_handle, deviceInfo, &device);`n`n    if (vr) {`n      Logger::err(str::format(`"Failed to create Vulkan device: `", vr,`n        safeMode"
           Was = "    VkResult vr = SlUpscaler_CreateDevice(*vk, m_handle, deviceInfo, &device);`n`n    if (vr) {`n      Logger::err(str::format(`"Failed to create Vulkan device: `", vr,`n        safeMode" }
        @{ File = 'd3d9\d3d9_swapchain.h'; What = 'the driver''s low latency mode in the swap chain'
           Old = "    friend class D3D9VkExtSwapchain;`n"
           New = "    friend class D3D9VkExtSwapchain;`n    friend struct SlLatencyAccess;`n" }
        @{ File = 'd3d9\d3d9_swapchain.cpp'; What = 'the game''s frame numbers: the header'
           Old = "#include `"d3d9_swapchain.h`"`n#include `"d3d9_surface.h`"`n"
           New = "#include `"d3d9_swapchain.h`"`n#include `"SlLatencyDevice.h`"`n#include `"d3d9_surface.h`"`n" }
        @{ File = 'd3d9\d3d9_swapchain.cpp'; What = 'the game''s frame number taken at the present'
           Old = "        cFrameId        = m_wctx->frameId`n      ] (DxvkContext* ctx) {`n"
           New = "        cFrameId        = m_wctx->frameId,`n        cLatencyFrameId = SlLatency_GetPresentedFrame()`n      ] (DxvkContext* ctx) {`n" }
        @{ File = 'd3d9\d3d9_swapchain.cpp'; What = 'the game''s frame number passed on'
           Old = "cDevice->presentImage(cPresenter, cFrameId, 0, 0, nullptr);"
           New = "cDevice->presentImage(cPresenter, cFrameId, cLatencyFrameId, 0, nullptr);" }
        @{ File = 'dxvk\dxvk_presenter.cpp'; What = 'the driver told of a present: the header'
           Old = "#include `"dxvk_presenter.h`"`n"
           New = "#include `"dxvk_presenter.h`"`n#include `"SlLatencyDevice.h`"`n" }
        @{ File = 'dxvk\dxvk_presenter.cpp'; What = 'the driver told of a present'
           Old = "    if (latencyFrameId)`n      setLatencyMarker(latencyFrameId, VK_LATENCY_MARKER_PRESENT_START_NV);`n"
           New = "    SlLatency_BeforeQueuePresent(*this, latencyFrameId);`n`n    if (latencyFrameId)`n      setLatencyMarker(latencyFrameId, VK_LATENCY_MARKER_PRESENT_START_NV);`n" }
        @{ File = 'dxvk\dxvk_adapter.cpp'; What = 'a device without the upscaler'
           Old = "    Rc<DxvkDevice> device = createDevice(false);`n`n    if (!device)`n"
           New = "    Rc<DxvkDevice> device = createDevice(false);`n`n    if (!device && SlUpscaler_IsRetry())`n      device = createDevice(false);`n`n    if (!device)`n" }
        @{ File = 'dxvk\dxvk_memory.cpp'; What = 'buffer memory query without maintenance4'
           Old = @'
    VkDeviceBufferMemoryRequirements info = { VK_STRUCTURE_TYPE_DEVICE_BUFFER_MEMORY_REQUIREMENTS };
'@
           New = @'
    if (!m_device->features().vk13.maintenance4) {
      VkBuffer buffer = VK_NULL_HANDLE;

      if (vk->vkCreateBuffer(vk->device(), &createInfo, nullptr, &buffer))
        return false;

      VkBufferMemoryRequirementsInfo2 bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2 };
      bufferInfo.buffer = buffer;

      vk->vkGetBufferMemoryRequirements2(vk->device(), &bufferInfo, &memoryRequirements);
      vk->vkDestroyBuffer(vk->device(), buffer, nullptr);
      return true;
    }

    VkDeviceBufferMemoryRequirements info = { VK_STRUCTURE_TYPE_DEVICE_BUFFER_MEMORY_REQUIREMENTS };
'@ }
        @{ File = 'dxvk\dxvk_memory.cpp'; What = 'image memory query without maintenance4'
           Old = @'
    VkDeviceImageMemoryRequirements info = { VK_STRUCTURE_TYPE_DEVICE_IMAGE_MEMORY_REQUIREMENTS };
'@
           New = @'
    if (!m_device->features().vk13.maintenance4) {
      VkImage image = VK_NULL_HANDLE;

      if (vk->vkCreateImage(vk->device(), &createInfo, nullptr, &image))
        return false;

      VkImageMemoryRequirementsInfo2 imageInfo = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2 };
      imageInfo.image = image;

      vk->vkGetImageMemoryRequirements2(vk->device(), &imageInfo, &memoryRequirements);
      vk->vkDestroyImage(vk->device(), image, nullptr);
      return true;
    }

    VkDeviceImageMemoryRequirements info = { VK_STRUCTURE_TYPE_DEVICE_IMAGE_MEMORY_REQUIREMENTS };
'@ }
    )
    foreach ($edit in $edits) {
        $file = "$SdkRoot\dxvk-$DXVK_VERSION\src\$($edit.File)"
        $text = [IO.File]::ReadAllText($file)
        # DXVK's source has LF line ends, whatever this script has
        $old = $edit.Old.Replace("`r`n", "`n")
        $new = $edit.New.Replace("`r`n", "`n")
        if ($text.Contains($new)) { continue }
        if ($edit.Was) {
            $was = $edit.Was.Replace("`r`n", "`n")
            if ($text.Contains($was)) { $old = $was }
        }
        if (-not $text.Contains($old)) { Fail "DXVK's source is not as expected in $file ($($edit.What))" }
        [IO.File]::WriteAllText($file, $text.Replace($old, $new), (New-Object Text.UTF8Encoding $false))
        Write-Host "DXVK: $($edit.What) -> $file"
    }
}

# ---- main ----

New-Item -ItemType Directory -Force -Path $DL, $SdkDL | Out-Null
$script:SevenZip = Install-SevenZip
Install-Steamworks
Install-Zlib
Install-Wwise
Install-Dxvk
Update-DxvkSource
Install-SdkFiles "FidelityFX SDK $FFX_VERSION Vulkan libraries and headers" "fidelityfx_sdk_$FFX_VERSION" $FFX_URL $FFX_FILES
Install-SdkFiles "XeSS SDK $XESS_VERSION library and headers" "xess_$XESS_VERSION" $XESS_URL $XESS_FILES
Install-SdkFiles "DLSS SDK $DLSS_VERSION libraries and headers" "dlss_$DLSS_VERSION" $DLSS_URL $DLSS_FILES
$missing = @("$SdkRoot\dxvk-$DXVK_VERSION\generated\done.txt", "$SdkRoot\steamworks_sdk_123a\public\steam\steam_api.h", "$SdkRoot\steamworks_sdk_123a\redistributable_bin\steam_api.lib",
             "$SdkRoot\fidelityfx_sdk_$FFX_VERSION\signedbin\amd_fidelityfx_upscaler_vk.dll", "$SdkRoot\xess_$XESS_VERSION\bin\libxess.dll",
             "$SdkRoot\dlss_$DLSS_VERSION\lib\Windows_x86_64\x64\nvsdk_ngx_d.lib", "$SdkRoot\dlss_$DLSS_VERSION\lib\Windows_x86_64\rel\nvngx_dlss.dll", "$SdkRoot\zlib-1.3.1\zlib.h", "$SdkRoot\wwise_v2012.2_4419\include",
             "$SdkRoot\wwise_v2012.2_4419\Win32_vc100\Release\lib\AkSoundEngine.lib") | Where-Object { -not (Test-Path -LiteralPath $_) }
if ($missing) { Fail ('missing: ' + ($missing -join ', ')) }
# the compiler: Visual Studio 2026 with the C++ workload (build.bat finds it the same way)
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path -LiteralPath $vswhere) {
    & $vswhere -latest -prerelease -products * -version '[18.0,' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property displayName
}
if ($vs) { Write-Host "ready: SDKs in $SdkRoot; compiler: $vs" }
else { Write-Host "SDKs ready in $SdkRoot. Install Visual Studio 2026 (any edition) with the Desktop development with C++ workload to build." -ForegroundColor Yellow }
