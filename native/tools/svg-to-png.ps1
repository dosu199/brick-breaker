# Renders ../img/*.svg to native/assets/*.png with headless Chrome (or Edge),
# which supports every SVG feature the sprites use (gradients, clip paths,
# <use>). raylib can't load SVG, so the game loads these PNGs instead.
# Run it again whenever an SVG changes:  .\tools\svg-to-png.ps1
param([int]$Scale = 3)  # pixels per SVG unit; 3x keeps them sharp on 4K screens

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$source = Join-Path (Split-Path $root -Parent) 'img'
$out = Join-Path $root 'assets'
New-Item -ItemType Directory -Force $out | Out-Null

# Chrome first: headless Edge hangs on some managed machines.
$browser = @(
  "$env:ProgramFiles\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe",
  "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe"
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { throw 'Needs Google Chrome or Microsoft Edge.' }

# A throwaway profile, so the browser never touches your own.
$temp = Join-Path ([IO.Path]::GetTempPath()) "svg-to-png-$PID"
New-Item -ItemType Directory -Force $temp | Out-Null
try {
  foreach ($svg in Get-ChildItem $source -Filter *.svg) {
    [xml]$doc = Get-Content $svg.FullName -Raw
    $w = [int]$doc.svg.width * $Scale
    $h = [int]$doc.svg.height * $Scale
    $url = ([Uri]$svg.FullName).AbsoluteUri
    $page = Join-Path $temp 'page.html'
    Set-Content $page -Encoding utf8 "<html><body style=`"margin:0;background:transparent`"><img src=`"$url`" style=`"display:block;width:${w}px;height:${h}px`"></body></html>"
    $png = Join-Path $out ($svg.BaseName + '.png')
    # The browser chatters harmlessly on stderr; don't let that stop the script.
    $ErrorActionPreference = 'Continue'
    & $browser --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 `
      --default-background-color=00000000 --user-data-dir="$temp\profile" `
      --window-size="$w,$h" --screenshot="$png" ([Uri]$page).AbsoluteUri 2>&1 | Out-Null
    $ErrorActionPreference = 'Stop'
    if (-not (Test-Path $png)) { throw "failed to render $($svg.Name)" }
    Write-Host "$($svg.Name) -> assets\$($svg.BaseName).png (${w}x${h})"
  }
} finally {
  Remove-Item -Recurse -Force $temp -ErrorAction SilentlyContinue
}
