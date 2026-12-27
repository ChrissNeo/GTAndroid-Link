#!/usr/bin/env bash
# Makes the three release packages in dist/:
#   GTAndroidLink-<version>.zip          ViceHook mod package (Palm / ViceHook installer)
#   GTAndroidLink-<version>-manual.zip   files to copy into a mods folder
#   GTAndroidLink-<version>-source.zip   source, SDK headers and build scripts
set -euo pipefail
cd "$(dirname "$0")/.."

version=$(python3 -c 'import json; print(json.load(open("vicemod.json"))["version"])')
name="GTAndroidLink-$version"
mkdir -p dist
rm -f "dist/$name.zip" "dist/$name-manual.zip" "dist/$name-source.zip"

# The ViceHook mod package: vicemod.json at the root and the plugin in asi/.
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/asi"
cp vicemod.json "$stage/"
cp GTAndroidLink.asi "$stage/asi/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name.zip" .)

# The manual package: the three files the player needs, plus the readme.
rm -rf "$stage"
mkdir -p "$stage"
cp GTAndroidLink.asi README.md LICENSE THIRD_PARTY.md "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-manual.zip" .)

# The source package.
rm -rf "$stage"
mkdir -p "$stage"
cp CMakeLists.txt build.bat build.sh README.md LICENSE THIRD_PARTY.md vicemod.json "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
cp -r src "$stage/"
cp -r tools "$stage/"
mkdir -p "$stage/SDK/inc" "$stage/SDK/lib"
cp SDK/inc/main.h SDK/inc/types.h SDK/inc/nativecaller.h SDK/inc/natives.h "$stage/SDK/inc/"
cp SDK/lib/ViceHook.lib "$stage/SDK/lib/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-source.zip" .)

echo "Made dist/$name.zip, dist/$name-manual.zip and dist/$name-source.zip"
