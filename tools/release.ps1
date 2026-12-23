# Makes a release of the Enhanced version from the commit checked out, and publishes it on GitHub.
#
#   powershell -ExecutionPolicy Bypass -File tools\release.ps1             (only the ZIPs, for a look)
#   powershell -ExecutionPolicy Bypass -File tools\release.ps1 -Publish    (the ZIPs, then the GitHub release)
#
# The build number is the number of commits up to the one checked out; the release's tag is build-<number>.
# Output: build\github release\Re-Transformed-Enhanced-Build-<number>-64-bit.zip and -32-bit.zip, which hold
#   - ASN_App_PcDx9_Final.exe, built here (Release), so it is never older than the source;
#   - steam_api64.dll, in the 64-bit one (the game comes with the 32-bit steam_api.dll), and AMD's, Intel's and
#     NVIDIA's upscaling libraries, with their licences in a licenses folder;
#   - settings.xml (docs\settings.xml) and steam_appid.txt;
#   - README.md: the repository's, with the installation instructions (release_install.md) and without the part about
#     the source code. The instructions are also the GitHub release's text.
#
# Changes not committed stop it, and -Publish needs the commit to be on GitHub. The release is a draft until its ZIPs are
# uploaded, and GitHub makes the tag when it is published, so a failure leaves nothing behind.
# GitHub access: the GITHUB_TOKEN environment variable, else the login git itself uses to push.
param([switch]$Publish)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"   # (Windows PowerShell uploads far slower with the progress bar)
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$utf8 = New-Object System.Text.UTF8Encoding($false)
Push-Location $root
try {
	# git's output, or an error when it fails
	function Invoke-Git {
		$output = & git $args
		if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' ') failed" }
		$output
	}

	# what is released: the commit checked out and nothing else
	$branch = Invoke-Git rev-parse --abbrev-ref HEAD
	if ($branch -ne "enhanced") { throw "releases are made from the enhanced branch, not $branch" }
	$changes = @(Invoke-Git status --porcelain | Where-Object { $_ -notmatch '^\?\? (?!"?recon/)' })   # new files count in the source only
	if ($changes) { throw "changes not committed:`n$($changes -join "`n")" }
	$commit = Invoke-Git rev-parse HEAD
	$number = Invoke-Git rev-list --count HEAD
	$tag = "build-$number"
	$title = "Re-Transformed - Enhanced - Build $number"
	$versions = @(
		@{ Name = "64-bit"; Platform = "x64"; Files = "build\PcDx9_x64\Release\ASN_App_PcDx9_Final.exe", "build\PcDx9_x64\Release\steam_api64.dll",
			"build\PcDx9_x64\Release\amd_fidelityfx_loader_vk.dll", "build\PcDx9_x64\Release\amd_fidelityfx_upscaler_vk.dll",
			"build\PcDx9_x64\Release\amd_fidelityfx.license.txt",
			"build\PcDx9_x64\Release\libxess.dll", "build\PcDx9_x64\Release\libxess.license.txt",
			"build\PcDx9_x64\Release\libxess.third-party-programs.txt", "build\PcDx9_x64\Release\nvngx_dlss.dll",
			"build\PcDx9_x64\Release\nvidia_dlss.license.txt" }
		@{ Name = "32-bit"; Platform = "x86"; Files = , "build\PcDx9\Release\ASN_App_PcDx9_Final.exe" }
	)
	foreach ($version in $versions) {
		$version.Zip = Join-Path $root "build\github release\Re-Transformed-Enhanced-Build-$number-$($version.Name).zip"
	}

	if ($Publish) {
		Invoke-Git fetch --quiet --tags origin
		if ((Invoke-Git rev-parse "origin/$branch") -ne $commit) { throw "origin/$branch is not at this commit: push (or pull) first" }
		if (Invoke-Git tag --list $tag) { throw "$tag is already on GitHub or tagged here" }
	}

	Write-Host "$title ($($commit.Substring(0, 7)))"
	foreach ($version in $versions) {
		# (from the folder: cmd does not take a path with an ampersand)
		& cmd /c ".\build.bat Release /p:Platform=$($version.Platform)"
		if ($LASTEXITCODE -ne 0) { throw "the $($version.Name) build failed" }
	}

	$stage = Join-Path $root "build\github release\stage"
	if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
	New-Item -ItemType Directory -Force $stage | Out-Null
	try {
		$install = [IO.File]::ReadAllText((Join-Path $PSScriptRoot "release_install.md"), $utf8).Replace("`r`n", "`n").Trim()
		$readme = [IO.File]::ReadAllText((Join-Path $root "README.md"), $utf8).Replace("`r`n", "`n")
		$features = $readme.IndexOf("`n## Enhancements over the original`n")
		$settings = $readme.IndexOf("`n## Settings`n")
		if ($features -lt 0 -or $settings -lt $features) { throw "README.md's headings have changed: update tools\release.ps1" }
		$readme = $readme.Substring(0, $readme.IndexOf("`n") + 1) + $readme.Substring($features, $settings - $features) +
			"`n$install`n" + $readme.Substring($settings)
		[IO.File]::WriteAllText((Join-Path $stage "README.md"), $readme.Replace("`n", "`r`n"), $utf8)

		Copy-Item "docs\settings.xml", "steam_appid.txt" $stage
		foreach ($version in $versions) {
			$licenses = @($version.Files | Where-Object { $_ -match '\.(license|third-party-programs)\.txt$' })
			Copy-Item @($version.Files | Where-Object { $licenses -notcontains $_ }) $stage -Force
			$licenseFolder = Join-Path $stage "licenses"
			if ($licenses) {
				New-Item -ItemType Directory $licenseFolder | Out-Null
				Copy-Item $licenses $licenseFolder
			}
			Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $version.Zip -Force
			$version.Files | Where-Object { $licenses -notcontains $_ } | ForEach-Object { Remove-Item -LiteralPath (Join-Path $stage (Split-Path -Leaf $_)) }
			if ($licenses) { Remove-Item -LiteralPath $licenseFolder -Recurse }
		}
	}
	finally { Remove-Item -LiteralPath $stage -Recurse -Force }
	foreach ($version in $versions) {
		$version.Hash = (Get-FileHash -LiteralPath $version.Zip -Algorithm SHA256).Hash.ToLower()
		Write-Host "$($version.Zip)`n$((Get-Item -LiteralPath $version.Zip).Length) bytes, SHA-256 $($version.Hash)"
	}

	if (-not $Publish) {
		Write-Host "Not published (-Publish does that)."
		return
	}

	$origin = Invoke-Git remote get-url origin
	if ($origin -notmatch 'github\.com[:/](?<repo>[^/]+/[^/]+?)(\.git)?$') { throw "origin is not on GitHub: $origin" }
	$repo = $Matches.repo
	$token = $env:GITHUB_TOKEN
	if (-not $token) {
		# a console in UTF-8 has PowerShell put a byte order mark before what it pipes, which git does not take
		$encoding = [Console]::InputEncoding
		[Console]::InputEncoding = [Text.Encoding]::ASCII
		try { $login = "protocol=https", "host=github.com", "" | & git credential fill }
		finally { [Console]::InputEncoding = $encoding }
		$token = ($login | Where-Object { $_ -like "password=*" }) -replace '^password=', ''
		if (-not $token) { throw "no GitHub login: push once with git, or set GITHUB_TOKEN" }
	}
	[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
	$request = @{
		Headers = @{ Authorization = "Bearer $token"; Accept = "application/vnd.github+json"; "X-GitHub-Api-Version" = "2022-11-28" }
		UserAgent = "release-script"
	}
	$api = "https://api.github.com/repos/$repo/releases"

	$body = @{ tag_name = $tag; target_commitish = $commit; name = $title; body = $install; draft = $true } | ConvertTo-Json
	$release = Invoke-RestMethod @request -Method Post -Uri $api -ContentType "application/json" -Body $utf8.GetBytes($body)
	$published = $false
	try {
		foreach ($version in $versions) {
			$upload = ($release.upload_url -replace '\{.*$', '') + "?name=" + (Split-Path -Leaf $version.Zip)
			$asset = Invoke-RestMethod @request -Method Post -Uri $upload -ContentType "application/zip" -InFile $version.Zip
			if ($asset.digest -ne "sha256:$($version.Hash)") { throw "the uploaded $($version.Name) ZIP differs: $($asset.digest)" }
		}
		$release = Invoke-RestMethod @request -Method Patch -Uri "$api/$($release.id)" -ContentType "application/json" -Body '{"draft":false}'
		$published = $true
	}
	finally {
		if (-not $published) { Invoke-RestMethod @request -Method Delete -Uri "$api/$($release.id)" | Out-Null }
	}
	Write-Host "Published: $($release.html_url)"
	Invoke-Git fetch --quiet --tags origin
}
finally { Pop-Location }
