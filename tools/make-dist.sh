#!/usr/bin/env bash
# Makes the release packages in dist/:
#   GTAndroidLink-<version>.zip             canonical Palm release archive
#   GTAL-<version>.zip                       byte-identical alias named in portwatch.json
#   GTAndroidLink-<version>-vicehook.zip    the same plugin wrapped for ViceHook's installer
#   GTAndroidLink-<version>-manual.zip      files to copy into a mods folder
#   GTAndroidLink-<version>-phone-icon.zip  optional vicerpf phone-tile texture
#   GTAndroidLink-<version>-source.zip      source, SDK headers and build scripts
set -euo pipefail
cd "$(dirname "$0")/.."

./tools/render-icons.sh

# The version is the VERSION file; the manifests are stamped from it here, so a
# bump is one edited line and nothing can ship with a stale version in it.
version=$(python3 tools/version.py)
python3 tools/version.py json mod.json vicemod.json portwatch.json phone-icon/vicerpf-mod.json GTAndroidLink/GTAndroidLink.manifest.ini
name="GTAndroidLink-$version"
mkdir -p dist
rm -f "dist/$name.zip" "dist/GTAL-$version.zip" "dist/$name-vicehook.zip" "dist/$name-manual.zip" "dist/$name-phone-icon.zip" "dist/$name-source.zip"

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

# The release file, and the only one the release carries: the plugin with the
# tile picture beside it and mod.json. Palm reads a .asi that sits at the root
# of an archive as a native mod and installs it as one, and puts the other
# root files beside it in the mods folder, so the picture travels with the
# plugin. mod.json is read by Palm and by Keystone before that: it names the
# ViceHook dependency, the game build and the mod's id, which a bare .asi
# cannot say. A .asi inside a folder it does not know (asi/, here) is left
# where it lands and never loaded, which is why an install from Palm did
# nothing before. One asset also means Palm has nothing to choose between, so
# it cannot pick the wrong one.
cp GTAndroidLink.asi "$stage/"
cp phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png "$stage/GTAndroidLink-tile.png"
cp mod.json "$stage/"
(cd "$stage" && zip -q -X "$OLDPWD/dist/$name.zip" GTAndroidLink.asi GTAndroidLink-tile.png mod.json)
# PortWatch names this exact compatibility alias. Its contents are identical to
# the canonical GitHub release archive above, so either link installs the same mod.
cp "dist/$name.zip" "dist/GTAL-$version.zip"

# The same plugin wrapped the way ViceHook's own installer wants it: vicemod.json
# plus its asi/, scripts/<id>/ and data/ folders and nothing else. mod.json and
# portwatch.json are for this repository (and the release zip Palm reads), not
# for the ViceHook package shape, so they stay out. Not a release asset - it is
# the mod-manager shape.
rm -rf "$stage"
mkdir -p "$stage/asi"
cp vicemod.json "$stage/"
cp GTAndroidLink.asi "$stage/asi/"
(cd "$stage" && zip -q -X "$OLDPWD/dist/$name-vicehook.zip" vicemod.json asi/GTAndroidLink.asi)

# Manual install package: files to copy into an existing mods folder.
rm -rf "$stage"
mkdir -p "$stage/assets"
cp GTAndroidLink.asi README.md LICENSE THIRD_PARTY.md "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
cp phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png "$stage/GTAndroidLink-tile.png"
cp assets/GTAndroidLink-icon.png "$stage/assets/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-manual.zip" .)

# Optional in-game app icon. This is a separate vicerpf texture-store mod.
rm -rf "$stage"
mkdir -p "$stage/data/ttdb/ui/ttdb_ui.ttpf"
cp phone-icon/vicerpf-mod.json "$stage/"
cp phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png "$stage/data/ttdb/ui/ttdb_ui.ttpf/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-phone-icon.zip" .)

# Source package, including the original project art and optional texture mod.
rm -rf "$stage"
mkdir -p "$stage/SDK/inc" "$stage/SDK/lib"
cp CMakeLists.txt build.bat build.sh README.md LICENSE THIRD_PARTY.md vicemod.json mod.json portwatch.json "$stage/"
cp GTAndroidLink/GTAndroidLink.manifest.ini GTAndroidLink/GTAndroidLink.ini GTAndroidLink/install.bat "$stage/"
cp -r src tools phone-icon "$stage/"
mkdir -p "$stage/assets"
cp assets/GTAndroidLink-art.png assets/GTAndroidLink-icon.svg "$stage/assets/"
cp SDK/inc/main.h SDK/inc/types.h SDK/inc/nativecaller.h SDK/inc/natives.h "$stage/SDK/inc/"
cp SDK/lib/ViceHook.lib "$stage/SDK/lib/"
(cd "$stage" && zip -q -r "$OLDPWD/dist/$name-source.zip" .)

# Catch packaging regressions before CI publishes a release.
python3 - "$version" <<'PY'
import json
import sys
import zipfile
from pathlib import Path

version = sys.argv[1]
name = f"GTAndroidLink-{version}"
dist = Path("dist")
manager = dist / f"{name}.zip"
compat = dist / f"GTAL-{version}.zip"
vicehook = dist / f"{name}-vicehook.zip"
manual = dist / f"{name}-manual.zip"
phone_icon = dist / f"{name}-phone-icon.zip"

# The release file must hold the plugin, its tile picture and mod.json at the
# root and nothing else: that is the shape Palm installs as a native mod, with
# the picture beside the plugin for [general] icon=custom and mod.json naming
# the loader and the game build.
with zipfile.ZipFile(manager) as archive:
    entries = archive.namelist()
    if entries != ["GTAndroidLink.asi", "GTAndroidLink-tile.png", "mod.json"]:
        raise SystemExit(f"Release package is not the plugin with its tile picture and mod.json: {entries}")
    if archive.read("GTAndroidLink.asi") != Path("GTAndroidLink.asi").read_bytes():
        raise SystemExit("Release package does not hold the plugin that was just built")
    if archive.read("GTAndroidLink-tile.png") != Path("phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png").read_bytes():
        raise SystemExit("Release package does not hold the tile picture that was just rendered")
    # The tile must be a true circle with transparency beyond its edge.
    from PIL import Image
    tile = Image.open("phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png").convert("RGBA")
    alpha = tile.getchannel("A")
    if tile.size != (128, 128) or alpha.getpixel((0, 0)) != 0 or alpha.getpixel((64, 64)) != 255:
        raise SystemExit("In-game tile is not a 128px transparent circle")
    if '<circle cx="256" cy="256" r="256"' not in Path("assets/GTAndroidLink-icon.svg").read_text():
        raise SystemExit("Repository SVG is not clipped to a circular app icon")

    # The manifest Palm reads must agree with the version being packaged.
    zipmod = json.loads(archive.read("mod.json"))
    if zipmod.get("version") != version or zipmod.get("spec") != 1:
        raise SystemExit("mod.json inside the release package is not the version being packaged")
    if zipmod.get("framework", {}).get("id") != "vicehook":
        raise SystemExit("mod.json inside the release package does not declare ViceHook")

if not compat.is_file() or compat.read_bytes() != manager.read_bytes():
    raise SystemExit("GTAL compatibility asset is missing or differs from the canonical release ZIP")

# The plugin must state its own version: a file Palm did not install itself is
# shown with the version it states, and without the resource Palm cannot tell
# an installed copy from a release.
import subprocess
strings = subprocess.run([sys.executable, "tools/check-version.py", "GTAndroidLink.asi"],
                        capture_output=True, text=True, check=True).stdout
if f"ProductVersion: {version}" not in strings:
    raise SystemExit(f"GTAndroidLink.asi does not state ProductVersion {version}:\n{strings}")

with zipfile.ZipFile(vicehook) as archive:
    entries = archive.namelist()
    # Exactly what ViceHook's package format allows, byte for byte: anything else
    # in the zip is a package the format does not describe.
    if sorted(entries) != ["asi/GTAndroidLink.asi", "vicemod.json"]:
        raise SystemExit(f"ViceHook package holds more than the format allows: {entries}")
    if any(entry.startswith(("./", "/")) for entry in entries):
        raise SystemExit(f"ViceHook package has a path that starts oddly: {entries}")
    if archive.read("asi/GTAndroidLink.asi") != Path("GTAndroidLink.asi").read_bytes():
        raise SystemExit("ViceHook package does not hold the plugin that was just built")

    vicemod = json.loads(archive.read("vicemod.json"))
    if vicemod.get("version") != version or vicemod.get("author") != "ChrissNeo":
        raise SystemExit("vicemod.json version/author mismatch")
    if vicemod.get("id") != "gtandroidlink" or vicemod.get("game_build") != "1.0.2.1":
        raise SystemExit("vicemod.json id/game_build mismatch")

# The repository's own metadata still has to agree with the package it ships.
manifest = json.loads(Path("mod.json").read_text())
portwatch = json.loads(Path("portwatch.json").read_text())
if manifest.get("version") != version or manifest.get("spec") != 1:
    raise SystemExit("mod.json version/spec mismatch")
if manifest.get("framework", {}).get("id") != "vicehook":
    raise SystemExit("mod.json does not declare ViceHook")
if portwatch.get("version") != version or portwatch.get("releaseAsset") != compat.name:
    raise SystemExit("portwatch.json version/releaseAsset mismatch")
if portwatch.get("installTarget") != "vodka-mods" or portwatch.get("files") != ["GTAndroidLink.asi"]:
    raise SystemExit("portwatch.json install target/files mismatch")

with zipfile.ZipFile(phone_icon) as archive:
    entries = {p.removeprefix("./") for p in archive.namelist()}
    required = {
        "vicerpf-mod.json",
        "data/ttdb/ui/ttdb_ui.ttpf/app_icon_default.png",
    }
    missing = required - entries
    if missing:
        raise SystemExit(f"Phone-icon package is missing: {sorted(missing)}")

if not manual.is_file():
    raise SystemExit("Manual package was not created")

print("Validated the circular tile, canonical release ZIP, identical GTAL alias, ViceHook package, metadata, manual package and phone-icon payload.")
PY

echo "Made dist/$name.zip, dist/GTAL-$version.zip (identical PortWatch alias), dist/$name-vicehook.zip, dist/$name-manual.zip, dist/$name-phone-icon.zip and dist/$name-source.zip"
