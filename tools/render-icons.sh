#!/usr/bin/env bash
# Rasterise the source SVG artwork for README/manual packages and the vicerpf texture store.
set -euo pipefail
cd "$(dirname "$0")/.."
command -v rsvg-convert >/dev/null 2>&1 || {
  echo "rsvg-convert is required. Install librsvg2-bin first." >&2
  exit 1
}
mkdir -p assets phone-icon/data/ttdb/ui/ttdb_ui.ttpf
rsvg-convert -w 256 -h 256 -o assets/GTAndroidLink-icon.png assets/GTAndroidLink-icon.svg
rsvg-convert -w 128 -h 128 -o phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png phone-icon/app_icon_gtandroidlink.svg
