# Builds a release of the native game and zips it for sharing:
#   dist\BrickBreaker-windows-x64.zip  (BrickBreaker.exe + assets\)
# Usage: .\tools\package.ps1

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build'
$dist = Join-Path $root 'dist'

# Same cmake lookup as play.ps1: the Build Tools don't put it on the PATH.
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
  $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
  if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -property installationPath
    $candidate = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if (Test-Path $candidate) { $cmake = $candidate }
  }
}
if (-not $cmake) { throw 'cmake not found. Install the Visual Studio 2022 Build Tools (C++ workload).' }

& $cmake -S $root -B $build
if ($LASTEXITCODE -ne 0) { throw 'cmake configure failed' }
& $cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw 'build failed' }

# Check the game before shipping it.
& (Join-Path $build 'Release\unit_tests.exe')
if ($LASTEXITCODE -ne 0) { throw 'unit tests failed' }
& (Join-Path $build 'Release\smoke_test.exe') | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'smoke test failed' }

$stage = Join-Path $dist 'BrickBreaker'
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item (Join-Path $build 'Release\brick_breaker.exe') (Join-Path $stage 'BrickBreaker.exe')
Copy-Item -Recurse (Join-Path $root 'assets') (Join-Path $stage 'assets')
Set-Content (Join-Path $stage 'README.txt') -Encoding utf8 @'
Brick Breaker

Run BrickBreaker.exe. Keep the assets folder next to it.

Move the mouse to steer, click to launch. The first click captures the mouse
(Esc releases it). Between levels click a card or press 1-3 to pick a relic.
P pauses, F toggles fullscreen.

Your best score is saved in %APPDATA%\BrickBreaker.
'@

$zip = Join-Path $dist 'BrickBreaker-windows-x64.zip'
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $stage -DestinationPath $zip
Write-Host "Packaged $zip ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
