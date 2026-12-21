[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string]$BuildDirectory,
    [Parameter(Mandatory)] [string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
$bundle = 'PixLite-SHOWTime-DAW.vst3'
$module = "$bundle/Contents/x86_64-win/$bundle"
$source = Join-Path $build "out/$bundle"
$hash = (Get-FileHash -LiteralPath (Join-Path $build "out/$module") -Algorithm SHA256).Hash
$commit = git -C $PSScriptRoot rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot read the source revision.' }
$dirty = git -C $PSScriptRoot status --porcelain
if ($LASTEXITCODE -ne 0 -or $dirty) { throw 'Package a clean checkout to keep the manifest traceable.' }
$versionLine = Select-String -LiteralPath (Join-Path $build 'CMakeCache.txt') -Pattern '^CMAKE_PROJECT_VERSION:STATIC=(\d+\.\d+\.\d+)$'
if (!$versionLine) { throw 'Cannot read the version from CMakeCache.txt.' }
$version = $versionLine.Matches[0].Groups[1].Value
$zip = Join-Path $output ("PixLite-SHOWTime-DAW-$version-Windows-x64-" + $commit.Substring(0,7) + '.zip')
$package = Join-Path $output 'package'
if ((Test-Path -LiteralPath $package) -or (Test-Path -LiteralPath $zip)) {
    throw 'Choose a fresh output directory to preserve the previous build.'
}
[IO.Directory]::CreateDirectory($package) | Out-Null
Copy-Item -LiteralPath $source -Destination $package -Recurse -Force
# The SDK marks its generic icon as a protected system file. Only edit the staged copy.
$icon = Join-Path $package "$bundle/PlugIn.ico"
if ([IO.File]::Exists($icon)) { [IO.File]::SetAttributes($icon, [IO.FileAttributes]::Normal) }
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Advatek.ico') -Destination $icon
$resources = Join-Path $package "$bundle/Contents/Resources"
[IO.Directory]::CreateDirectory($resources) | Out-Null
foreach ($notice in 'LICENSE', 'THIRD_PARTY_NOTICES.txt', 'assets/fonts/Inter-OFL.txt') {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "../../$notice") -Destination $resources -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Install-PixLiteVST3.ps1') -Destination $package
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.txt') -Destination $package
if ((Get-FileHash -LiteralPath (Join-Path $package $module)).Hash -ne $hash) { throw 'Copy verification failed.' }
[ordered]@{
    version=$version
    commit=$commit
    moduleSha256=$hash
    platform='windows-x64'
    api='1.10'
    targetFirmware='4.0.0'
    hardwareVerified=$false
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $package 'BUILD.json') -Encoding UTF8
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($package,$zip)
Get-FileHash -LiteralPath $zip
