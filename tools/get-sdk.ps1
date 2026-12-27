# Downloads the ViceHook SDK (headers + import library) from a ViceHook release.
# GTAndroidLink builds against it. Run from anywhere; it works from the repo root.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if ((Test-Path "$root\SDK\lib\ViceHook.lib") -and (Test-Path "$root\SDK\inc\main.h")) {
    Write-Host "ViceHook SDK already present"
    exit 0
}

$ver = if ($env:VICEHOOK_VERSION) { $env:VICEHOOK_VERSION } else { '0.35.0' }
$url = "https://github.com/0x000NULL/vicehook/releases/download/v$ver/ViceHook-$ver-windows-x64.zip"
$tmp = Join-Path $env:TEMP "gtandroidlink-sdk"

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
New-Item -ItemType Directory -Force -Path $tmp | Out-Null
$zip = Join-Path $tmp 'vh.zip'
Write-Host "Downloading the ViceHook $ver SDK..."
try {
    Invoke-WebRequest -Uri $url -OutFile $zip -UseBasicParsing
} catch {
    Write-Host "The pinned download failed; resolving the latest release instead..."
    $latest = Invoke-RestMethod -Uri 'https://api.github.com/repos/0x000NULL/vicehook/releases/latest' -UseBasicParsing
    $asset = $latest.assets | Where-Object { $_.name -like '*windows-x64.zip' } | Select-Object -First 1
    if (-not $asset) { throw "Could not find a ViceHook release zip" }
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $zip -UseBasicParsing
}

$ex = Join-Path $tmp 'ex'
Expand-Archive -Path $zip -DestinationPath $ex -Force
New-Item -ItemType Directory -Force -Path "$root\SDK\inc", "$root\SDK\lib" | Out-Null
Copy-Item "$ex\SDK\inc\main.h", "$ex\SDK\inc\types.h", "$ex\SDK\inc\nativecaller.h", "$ex\SDK\inc\natives.h" "$root\SDK\inc\" -Force
Copy-Item "$ex\SDK\lib\ViceHook.lib" "$root\SDK\lib\" -Force
Remove-Item -Recurse -Force $tmp
Write-Host "ViceHook SDK ready in SDK\"
