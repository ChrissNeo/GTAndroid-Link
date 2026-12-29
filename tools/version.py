#!/usr/bin/env python3
"""The one place GTAndroid Link's version lives: the VERSION file at the root.

Usage:
  version.py                      print the version (1.2.10)
  version.py rc SRC OUT           write SRC with @MAJOR@ @MINOR@ @PATCH@ @VERSION@ filled in
  version.py h OUT                write a header that defines GTAL_VERSION
  version.py json FILE...         set "version" (and portwatch's releaseAsset) in JSON files
                                  and the plugin manifest's version line (.ini files too)
  version.py check                fail if a JSON file or src/version.rc's numbers disagree

Bump the version by editing VERSION and adding a "## <version>" section to
CHANGELOG.md; the build, the packages and the GitHub release all follow it.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
JSON_FILES = ["mod.json", "vicemod.json", "portwatch.json", "phone-icon/vicerpf-mod.json"]
INI_FILES = ["GTAndroidLink/GTAndroidLink.manifest.ini"]


def version():
    v = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    if not re.fullmatch(r"\d+\.\d+\.\d+", v):
        raise SystemExit(f"VERSION must be major.minor.patch, not {v!r}")
    return v


def parts(v):
    return (int(p) for p in v.split("."))


def rc(src, out):
    major, minor, patch = parts(version())
    text = Path(src).read_text(encoding="utf-8")
    for key, value in (("@MAJOR@", major), ("@MINOR@", minor), ("@PATCH@", patch)):
        text = text.replace(key, str(value))
    text = text.replace("@VERSION@", version())
    Path(out).write_text(text, encoding="utf-8")


def header(out):
    Path(out).write_text(f'// Made by tools/version.py from the VERSION file.\n#define GTAL_VERSION "{version()}"\n',
                         encoding="utf-8")


def stamp(files):
    v = version()
    for name in files:
        path = ROOT / name
        if name.endswith(".ini"):
            text = path.read_text(encoding="utf-8")
            new, n = re.subn(r"^(version\s*=\s*)\S+", rf"\g<1>{v}", text, flags=re.M)
            if n != 1:
                raise SystemExit(f"{name}: expected one 'version =' line, found {n}")
            path.write_text(new, encoding="utf-8")
            continue
        data = json.loads(path.read_text(encoding="utf-8"))
        data["version"] = v
        if name == "portwatch.json":
            data["releaseAsset"] = f"GTAL-{v}.zip"
        path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def check():
    v = version()
    major, minor, patch = parts(v)
    bad = []
    for name in JSON_FILES:
        data = json.loads((ROOT / name).read_text(encoding="utf-8"))
        if data.get("version") != v:
            bad.append(f"{name} says {data.get('version')}, VERSION says {v}")
        if name == "portwatch.json" and data.get("releaseAsset") != f"GTAL-{v}.zip":
            bad.append(f"{name} releaseAsset is not GTAL-{v}.zip")
    for name in INI_FILES:
        m = re.search(r"^version\s*=\s*(\S+)", (ROOT / name).read_text(encoding="utf-8"), re.M)
        if not m or m.group(1) != v:
            bad.append(f"{name} says {m.group(1) if m else 'nothing'}, VERSION says {v}")
    changes = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    if not re.search(rf"^## {re.escape(v)} ", changes, re.M):
        bad.append(f"CHANGELOG.md has no '## {v}' section (the release notes come from it)")
    if bad:
        raise SystemExit("version mismatch:\n  " + "\n  ".join(bad))
    print(f"version {v}: VERSION, the manifests and CHANGELOG.md agree")


if __name__ == "__main__":
    args = sys.argv[1:]
    if not args:
        print(version())
    elif args[0] == "rc" and len(args) == 3:
        rc(args[1], args[2])
    elif args[0] == "h" and len(args) == 2:
        header(args[1])
    elif args[0] == "json" and len(args) > 1:
        stamp(args[1:])
    elif args == ["check"]:
        check()
    else:
        raise SystemExit(__doc__)
