[CmdletBinding()]
param(
    [string]$SdkDir = "",
    [string]$Generator = "Visual Studio 18 2026",
    # Copies only CarryAll.asi into the runner after a successful build.
    [switch]$Install,
    [string]$PluginsDir = "$env:LOCALAPPDATA\larp-more-better\bin\plugins"
)
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$version = "0.5.1"

if (-not $SdkDir) {
    $SdkDir = Join-Path $root 'sdk\VISE-Offline-Luau-0.1.0-windows-x64'
}
if (-not (Test-Path -LiteralPath (Join-Path $SdkDir 'include\vise.h') -PathType Leaf)) {
    throw "VISE SDK not found: $SdkDir. Extract your SDK or pass -SdkDir."
}
$SdkDir = (Resolve-Path -LiteralPath $SdkDir).Path

$cmd = Get-Command cmake.exe -ErrorAction SilentlyContinue
if ($cmd) { $cmake = $cmd.Source }
else {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath |
            Select-Object -First 1
        if ($vs) {
            $cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
        }
    }
}
if (-not $cmake -or -not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
    throw "CMake not found. Open Visual Studio Developer PowerShell or install CMake."
}

$build = Join-Path $root 'build'
& $cmake -S $root -B $build -G $Generator -A x64 "-DCARRYALL_SDK_DIR=$SdkDir"
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed (exit $LASTEXITCODE)." }
& $cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)." }

$binary = Join-Path $build 'Release\CarryAll.asi'
if (-not (Test-Path -LiteralPath $binary -PathType Leaf)) { throw "Expected build output missing: $binary" }
$release = Join-Path $root "releases\v$version"
New-Item -ItemType Directory -Path $release -Force | Out-Null
Copy-Item -LiteralPath $binary -Destination (Join-Path $release 'CarryAll.asi') -Force
$releaseIni = Join-Path $release 'CarryAll.ini'
if (-not (Test-Path -LiteralPath $releaseIni)) {
    Copy-Item -LiteralPath (Join-Path $root 'CarryAll.ini') -Destination $releaseIni
}
Write-Host "BUILD SUCCESSFUL"
Write-Host (Join-Path $release 'CarryAll.asi')
Write-Host $releaseIni

if ($Install) {
    # Never touches CarryAll.ini or any other file in the plugins folder.
    if (-not (Test-Path -LiteralPath $PluginsDir -PathType Container)) { throw "Plugins folder not found: $PluginsDir" }
    $source = Join-Path $release 'CarryAll.asi'
    $target = Join-Path $PluginsDir 'CarryAll.asi'
    try { Copy-Item -LiteralPath $source -Destination $target -Force }
    catch { throw "Build succeeded but the install failed. If the game is running, close it and retry. $_" }
    if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $target).Hash) { throw "Installed file does not match the build: $target" }
    Write-Host "INSTALLED $target"
}
