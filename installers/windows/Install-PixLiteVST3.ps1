[CmdletBinding()]
param(
    [string]$Destination = (Join-Path $env:CommonProgramFiles 'VST3')
)

$ErrorActionPreference = 'Stop'
if ([Runtime.InteropServices.RuntimeInformation]::OSArchitecture -ne 'X64') {
    throw 'This package requires Windows x64.'
}
$bundle = 'PixLite-SHOWTime-DAW.vst3'
$module = 'Contents/x86_64-win/PixLite-SHOWTime-DAW.vst3'
$source = Join-Path $PSScriptRoot $bundle
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'BUILD.json') -Raw | ConvertFrom-Json
if ((Get-FileHash -LiteralPath (Join-Path $source $module)).Hash -ne $manifest.moduleSha256) {
    throw 'The package payload does not match its build manifest.'
}
$root = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
$target = Join-Path $root $bundle
if (Test-Path -LiteralPath $target) {
    throw "An item already exists at $target. Select a different destination."
}
[IO.Directory]::CreateDirectory($root) | Out-Null
$stage = Join-Path $root ('.pixlite-stage-' + [Guid]::NewGuid().ToString('N'))
Copy-Item -LiteralPath $source -Destination $stage -Recurse -Force
if ((Get-FileHash -LiteralPath (Join-Path $stage $module)).Hash -ne $manifest.moduleSha256) {
    throw "The copied payload failed verification. Staging path: $stage"
}
# ZIP extractors may discard the Windows attributes needed for the bundle icon.
foreach ($name in 'desktop.ini', 'PlugIn.ico') {
    $asset = Join-Path $stage $name
    [IO.File]::SetAttributes($asset, [IO.FileAttributes]::Hidden -bor [IO.FileAttributes]::System)
}
[IO.File]::SetAttributes($stage, [IO.File]::GetAttributes($stage) -bor [IO.FileAttributes]::ReadOnly)
[IO.Directory]::Move($stage, $target)
Write-Output $target
