#!/usr/bin/env bash
# Downloads the ViceHook SDK (headers + import library) from a ViceHook release.
# GTAndroidLink builds against it. Run from anywhere; it works from the repo root.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -f SDK/lib/ViceHook.lib ] && [ -f SDK/inc/main.h ]; then
    echo "ViceHook SDK already present"
    exit 0
fi

ver="${VICEHOOK_VERSION:-0.35.0}"
url="https://github.com/0x000NULL/vicehook/releases/download/v${ver}/ViceHook-${ver}-windows-x64.zip"
tmp="$(mktemp -d)"

echo "Downloading the ViceHook ${ver} SDK..."
if ! curl -fsSL -o "${tmp}/vh.zip" "$url"; then
    echo "The pinned download failed; resolving the latest release instead..."
    url="$(curl -fsSL https://api.github.com/repos/0x000NULL/vicehook/releases/latest |
        grep -o 'https://[^"]*windows-x64\.zip' | head -1)"
    [ -n "$url" ] || { echo "Could not find a ViceHook release zip" >&2; exit 1; }
    curl -fsSL -o "${tmp}/vh.zip" "$url"
fi

unzip -o -q "${tmp}/vh.zip" 'SDK/inc/*' 'SDK/lib/*' -d "${tmp}"
mkdir -p SDK/inc SDK/lib
cp "${tmp}/SDK/inc/main.h" "${tmp}/SDK/inc/types.h" "${tmp}/SDK/inc/nativecaller.h" "${tmp}/SDK/inc/natives.h" SDK/inc/
cp "${tmp}/SDK/lib/ViceHook.lib" SDK/lib/
rm -rf "${tmp}"
echo "ViceHook SDK ready in SDK/"
