#!/usr/bin/env bash
# Makes four release packages in dist/:
#   GTAndroidLink-<version>.zip             mod-manager / ViceHook package (Palm)
#   GTAndroidLink-<version>-manual.zip      files to copy into a mods folder
#   GTAndroidLink-<version>-phone-icon.zip  optional vicerpf phone-tile texture
#   GTAndroidLink-<version>-source.zip      source, SDK headers and build scripts
set -euo pipefail
cd "$(dirname "$0")/.."

./tools/render-icons.sh

version=$(python3 -c 'import json; print(json.load(open("vicemod.json"))["version"])')
name="GTAndroidLink-$version"
mkdir -p dist
rm -f "dist/$name.zip" "dist/$name-manual.zip" "dist/$name-phone-icon.zip" "dist/$name-source.zip"

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

# Standard mod-manager package: this is the one for Palm and ViceHook's installer.
mkdir -p "$stage/asi"
cp vicemod.json mod.json portwatch.json "$stage/"
cp GTAndroidLink.asi "$stage/asi/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name.zip" .)

# Manual install package: files to copy into an existing mods folder.
rm -rf "$stage"
mkdir -p "$stage/assets"
cp GTAndroidLink.asi README.md LICENSE THIRD_PARTY.md "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
cp assets/GTAndroidLink-icon.png assets/GTAndroidLink-icon.svg "$stage/assets/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-manual.zip" .)

# Optional in-game app icon. This is a separate vicerpf texture-store mod.
rm -rf "$stage"
mkdir -p "$stage/data/ttdb/ui/ttdb_ui.ttpf"
cp phone-icon/vicerpf-mod.json "$stage/"
cp phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png "$stage/data/ttdb/ui/ttdb_ui.ttpf/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-phone-icon.zip" .)

# Source package, including the original project art and optional texture mod.
rm -rf "$stage"
mkdir -p "$stage/SDK/inc" "$stage/SDK/lib"
cp CMakeLists.txt build.bat build.sh README.md LICENSE THIRD_PARTY.md vicemod.json mod.json portwatch.json "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
cp -r src tools phone-icon "$stage/"
mkdir -p "$stage/assets"
cp assets/GTAndroidLink-icon.svg "$stage/assets/"
cp SDK/inc/main.h SDK/inc/types.h SDK/inc/nativecaller.h SDK/inc/natives.h "$stage/SDK/inc/"
cp SDK/lib/ViceHook.lib "$stage/SDK/lib/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-source.zip" .)

echo "Made dist/$name.zip, dist/$name-manual.zip, dist/$name-phone-icon.zip and dist/$name-source.zip"
