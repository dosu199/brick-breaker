# Builds the browser version with Emscripten into dist\web (index.html plus
# its .js, .wasm and .data files). Serve that folder over http to play, e.g.
#   .\tools\build-web.ps1 -Serve
# Needs the Emscripten SDK; by default it looks in %LOCALAPPDATA%\emsdk.
#   git clone https://github.com/emscripten-core/emsdk.git $env:LOCALAPPDATA\emsdk
#   cd $env:LOCALAPPDATA\emsdk; py emsdk.py install 3.1.74; py emsdk.py activate 3.1.74
param(
  [string]$Emsdk = $(if ($env:EMSDK) { $env:EMSDK } else { Join-Path $env:LOCALAPPDATA 'emsdk' }),
  [switch]$Serve
)

# Native tools write warnings to stderr; exit codes are checked instead.
$ErrorActionPreference = 'Continue'
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build-web'
$out = Join-Path $root 'dist\web'

if (-not (Test-Path (Join-Path $Emsdk '.emscripten'))) {
  throw "Emscripten SDK not found in $Emsdk (see the top of this script)."
}

# What emsdk_env would set, without touching your PATH for good.
$env:EMSDK = $Emsdk
$env:EM_CONFIG = Join-Path $Emsdk '.emscripten'
$node = Get-ChildItem (Join-Path $Emsdk 'node') -Directory | Select-Object -First 1
$python = Get-ChildItem (Join-Path $Emsdk 'python') -Directory | Select-Object -First 1
$env:EMSDK_NODE = Join-Path $node.FullName 'bin\node.exe'
if (-not (Test-Path $env:EMSDK_NODE)) { $env:EMSDK_NODE = Join-Path $node.FullName 'node.exe' }
$env:EMSDK_PYTHON = Join-Path $python.FullName 'python.exe'
$env:PATH = @((Join-Path $Emsdk 'upstream\emscripten'), (Split-Path $env:EMSDK_NODE), $python.FullName, $env:PATH) -join ';'

# cmake and ninja from the Visual Studio Build Tools, when they aren't on the PATH.
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
$ninja = (Get-Command ninja -ErrorAction SilentlyContinue).Source
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if ((-not $cmake -or -not $ninja) -and (Test-Path $vswhere)) {
  $vs = & $vswhere -latest -products * -property installationPath
  $tools = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake'
  if (-not $cmake) { $cmake = Join-Path $tools 'CMake\bin\cmake.exe' }
  if (-not $ninja) { $ninja = Join-Path $tools 'Ninja\ninja.exe' }
}
if (-not (Test-Path $cmake) -or -not (Test-Path $ninja)) { throw 'cmake or ninja not found.' }

$toolchain = Join-Path $Emsdk 'upstream\emscripten\cmake\Modules\Platform\Emscripten.cmake'
& $cmake -S $root -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'cmake configure failed' }
& $cmake --build $build --target brick_breaker
if ($LASTEXITCODE -ne 0) { throw 'build failed' }

if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force $out | Out-Null
Copy-Item (Join-Path $build 'brick_breaker.html') (Join-Path $out 'index.html')
foreach ($ext in 'js', 'wasm', 'data') { Copy-Item (Join-Path $build "brick_breaker.$ext") $out }
Write-Host "Web build in $out"

if ($Serve) {
  # Browsers won't load .wasm from file://, so serve it locally.
  Write-Host 'Serving on http://localhost:8080  (Ctrl+C to stop)'
  & $env:EMSDK_PYTHON -m http.server 8080 --bind 127.0.0.1 --directory $out
}
