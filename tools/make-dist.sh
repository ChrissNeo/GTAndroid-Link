#!/usr/bin/env bash
# Makes the release packages in dist/:
#   GTAndroidLink-<version>.zip             canonical mod-manager / ViceHook package
#   GTAndroidLink-<version>-vodka.zip       identical alias preferred by Palm's asset ranking
#   GTAndroidLink-<version>-manual.zip      files to copy into a mods folder
#   GTAndroidLink-<version>-phone-icon.zip  optional vicerpf phone-tile texture
#   GTAndroidLink-<version>-source.zip      source, SDK headers and build scripts
set -euo pipefail
cd "$(dirname "$0")/.."

./tools/render-icons.sh

version=$(python3 -c 'import json; print(json.load(open("vicemod.json"))["version"])')
name="GTAndroidLink-$version"
mkdir -p dist
rm -f "dist/$name.zip" "dist/$name-vodka.zip" "dist/$name-manual.zip" "dist/$name-phone-icon.zip" "dist/$name-source.zip"

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

# Standard mod-manager package: this is the one for Palm and ViceHook's
# installer. A ViceHook package holds vicemod.json and its asi/, scripts/<id>/
# and data/ folders and nothing else - mod.json and portwatch.json are for this
# repository and the PortWatch catalogue, not for the zip - so they stay out of
# it. The files are named one by one so the archive has no "./" entries.
mkdir -p "$stage/asi"
cp vicemod.json "$stage/"
cp GTAndroidLink.asi "$stage/asi/"
(cd "$stage" && zip -q -X "$OLDPWD/dist/$name.zip" vicemod.json asi/GTAndroidLink.asi)
# Palm scores a release asset whose filename names its main runner more highly.
# This alias is the exact same manager package; the canonical filename above stays unchanged.
cp "dist/$name.zip" "dist/$name-vodka.zip"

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
vodka_alias = dist / f"{name}-vodka.zip"
manual = dist / f"{name}-manual.zip"
phone_icon = dist / f"{name}-phone-icon.zip"

with zipfile.ZipFile(manager) as archive:
    entries = archive.namelist()
    # Exactly what ViceHook's package format allows, byte for byte: its
    # installer and Palm both read this shape, and anything else in the zip is
    # a package the format does not describe.
    if sorted(entries) != ["asi/GTAndroidLink.asi", "vicemod.json"]:
        raise SystemExit(f"Manager package holds more than a ViceHook package may: {entries}")
    if any(entry.startswith(("./", "/")) for entry in entries):
        raise SystemExit(f"Manager package has a path that starts oddly: {entries}")
    if archive.read("asi/GTAndroidLink.asi") != Path("GTAndroidLink.asi").read_bytes():
        raise SystemExit("Manager package does not hold the plugin that was just built")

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
if portwatch.get("version") != version or portwatch.get("releaseAsset") != manager.name:
    raise SystemExit("portwatch.json version/releaseAsset mismatch")
if portwatch.get("installTarget") != "vodka-mods" or portwatch.get("files") != ["asi/GTAndroidLink.asi"]:
    raise SystemExit("portwatch.json install target/files mismatch")

if manager.read_bytes() != vodka_alias.read_bytes():
    raise SystemExit("Palm's -vodka.zip asset is not byte-identical to the manager package")

with zipfile.ZipFile(phone_icon) as archive:
    entries = {p.removeprefix("./") for p in archive.namelist()}
    required = {
        "vicerpf-mod.json",
        "data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png",
    }
    missing = required - entries
    if missing:
        raise SystemExit(f"Phone-icon package is missing: {sorted(missing)}")

if not manual.is_file():
    raise SystemExit("Manual package was not created")

print("Validated the ViceHook package shape, its metadata, the Palm alias, the manual package and the phone-icon payload.")
PY

echo "Made dist/$name.zip, dist/$name-vodka.zip, dist/$name-manual.zip, dist/$name-phone-icon.zip and dist/$name-source.zip"
