# Rebuilds the native game if the code changed, then starts it.
# Usage: .\play.ps1   (or just `play` once the profile function is set up)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$build = Join-Path $root 'build'

# The Build Tools don't put cmake on the PATH, so find it if it isn't there.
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

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
  & $cmake -S $root -B $build
  if ($LASTEXITCODE -ne 0) { throw 'cmake configure failed' }
}

& $cmake --build $build --config Release --target brick_breaker | Out-Null
if ($LASTEXITCODE -ne 0) {
  # show the errors this time
  & $cmake --build $build --config Release --target brick_breaker
  throw 'build failed'
}

Start-Process (Join-Path $build 'Release\brick_breaker.exe')
