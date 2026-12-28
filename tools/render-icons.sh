#!/usr/bin/env bash
# Derives the repository icon and native 128px game tile from the high-resolution
# master artwork. Both use a true circular alpha mask like GTA VI's stock apps.
set -euo pipefail
cd "$(dirname "$0")/.."

if ! python3 -c 'import PIL' 2>/dev/null; then
  python3 -m pip install --break-system-packages --quiet pillow
fi

python3 - <<'PY'
import base64
import io
from pathlib import Path
from PIL import Image, ImageDraw

root = Path.cwd()
source_path = root / "assets/GTAndroidLink-art.png"
if not source_path.is_file():
    raise SystemExit(f"missing high-resolution artwork: {source_path}")

art = Image.open(source_path).convert("RGB")
w, h = art.size
side = min(w, h)
left, top = (w - side) // 2, (h - side) // 2
square = art.crop((left, top, left + side, top + side))

def circular(image, size):
    out = image.resize((size, size), Image.Resampling.LANCZOS).convert("RGBA")
    mask = Image.new("L", (size * 4, size * 4), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, size * 4 - 1, size * 4 - 1), fill=255)
    out.putalpha(mask.resize((size, size), Image.Resampling.LANCZOS))
    return out

circular(square, 512).save(root / "assets/GTAndroidLink-icon.png", optimize=True, compress_level=9)
tile_path = root / "phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png"
tile_path.parent.mkdir(parents=True, exist_ok=True)
circular(square, 128).save(tile_path, optimize=True, compress_level=9)

small = square.resize((128, 128), Image.Resampling.LANCZOS)
embedded = io.BytesIO()
small.save(embedded, "WEBP", quality=85, method=6)
encoded = base64.b64encode(embedded.getvalue()).decode("ascii")

def make_svg(dimension):
    template = '''<svg xmlns="http://www.w3.org/2000/svg" width="DIM" height="DIM" viewBox="0 0 512 512">
  <title>GTAndroid Link - Neon City</title>
  <desc>The supplied GTAndroid Link artwork, circularly cropped to match GTA VI's native phone app icons.</desc>
  <defs><clipPath id="app-circle"><circle cx="256" cy="256" r="256"/></clipPath></defs>
  <image href="data:image/webp;base64,IMAGE" x="0" y="0" width="512" height="512" preserveAspectRatio="none" clip-path="url(#app-circle)"/>
</svg>
'''
    return template.replace("DIM", str(dimension)).replace("IMAGE", encoded)

(root / "assets/GTAndroidLink-icon.svg").write_text(make_svg(512), encoding="utf-8")
(root / "phone-icon/app_icon_gtandroidlink.svg").write_text(make_svg(128), encoding="utf-8")

check = Image.open(tile_path).convert("RGBA")
alpha = check.getchannel("A")
if check.size != (128, 128) or alpha.getpixel((0, 0)) != 0 or alpha.getpixel((64, 64)) != 255:
    raise SystemExit("The GTA VI app tile is not a 128px transparent circle")
print("Rendered the circular 512px manager icon and transparent circular 128px game tile.")
PY
