#!/usr/bin/env bash
# Derives the icon sizes and the readme banner from assets/GTAndroidLink-art.png.
# Python's Pillow does the work, so no librsvg is needed.
set -euo pipefail
cd "$(dirname "$0")/.."

if ! python3 -c 'import PIL' 2>/dev/null; then
  if [ -f assets/GTAndroidLink-icon.png ] && [ -f phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png ]; then
    echo "Pillow is missing; keeping the icons already in the tree"
    exit 0
  fi
  echo "Pillow is needed to cut the icons from assets/GTAndroidLink-art.png" >&2
  exit 1
fi

mkdir -p "phone-icon/data/ttdb/ui/ttdb_ui.ttpf"

python3 - <<'PY'
import os
from PIL import Image, ImageDraw

art = Image.open("assets/GTAndroidLink-art.png").convert("RGBA")

# The in-game tile and the repository icon: the artwork at the two sizes used.
art.resize((256, 256), Image.LANCZOS).save("assets/GTAndroidLink-icon.png")
tile = "phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png"
os.makedirs(os.path.dirname(tile), exist_ok=True)
art.resize((128, 128), Image.LANCZOS).save(tile)

# A wide banner for the README. Palm reads a mod's picture from the README, and
# only takes one big enough and wide enough to be a picture rather than an icon,
# so the release needs a banner beside the square icon.
w, h = 1200, 630
# A plain vertical fade from deep plum to near black, with the artwork centred.
banner = Image.new("RGB", (w, h))
top, bottom = (38, 16, 58), (8, 5, 14)
for y in range(h):
    t = y / (h - 1)
    banner.paste(
        tuple(round(a + (b - a) * t) for a, b in zip(top, bottom)), (0, y, w, y + 1)
    )
side = 470
icon = art.resize((side, side), Image.LANCZOS)
banner.paste(icon, ((w - side) // 2, (h - side) // 2), icon)
banner.save("assets/GTAndroidLink-banner.png")
print("wrote the icon sizes and the banner")
PY
