#!/usr/bin/env bash
# Derives the icon sizes and the readme banner from the project artwork:
# assets/GTAndroidLink-neon-city.png when it is in the tree, otherwise the older
# assets/GTAndroidLink-art.png. Python's Pillow does the work, so no librsvg is
# needed.
set -euo pipefail
cd "$(dirname "$0")/.."

if ! python3 -c 'import PIL' 2>/dev/null; then
  if [ -f assets/GTAndroidLink-icon.png ] && [ -f phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png ]; then
    echo "Pillow is missing; keeping the icons already in the tree"
    exit 0
  fi
  echo "Pillow is needed to cut the icons from the artwork" >&2
  exit 1
fi

mkdir -p "phone-icon/data/ttdb/ui/ttdb_ui.ttpf"

python3 - <<'PY'
import os
from PIL import Image, ImageDraw

# The Neon City picture when it is in the tree, else the older square art.
def artwork():
    for name in ("assets/GTAndroidLink-neon-city.png", "assets/GTAndroidLink-art.png"):
        if os.path.exists(name):
            return Image.open(name).convert("RGBA")
    raise SystemExit("no artwork found in assets/")

# Rounded corners, the way a phone shows an app icon: the corners go
# transparent, the picture itself is not squeezed into a circle.
def rounded(img, ratio=0.22):
    w, h = img.size
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=int(min(w, h) * ratio), fill=255)
    out = img.copy()
    out.putalpha(mask)
    return out

art = artwork()
w, h = art.size
# A wide picture is cropped to a square around its centre for the icons, so
# nothing is squashed; the banner keeps the picture's own width.
side = min(w, h)
left, top = (w - side) // 2, (h - side) // 2
square = art.crop((left, top, left + side, top + side))

rounded(square.resize((256, 256), Image.LANCZOS)).save("assets/GTAndroidLink-icon.png")
tile = "phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png"
os.makedirs(os.path.dirname(tile), exist_ok=True)
rounded(square.resize((128, 128), Image.LANCZOS)).save(tile)

# A wide banner for the README. Palm reads a mod's picture from the README, and
# only takes one big enough and wide enough to be a picture rather than an icon,
# so the release needs a banner beside the square icon.
bw = 1200
bh = max(1, round(bw * h / w))
art.convert("RGB").resize((bw, bh), Image.LANCZOS).save("assets/GTAndroidLink-banner.png")
print("wrote the icon sizes and the banner from", w, "x", h, "artwork")
PY
