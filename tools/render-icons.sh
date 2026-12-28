#!/usr/bin/env bash
# Derives the repository icon, in-game tile, SVG app artwork and README/Palm
# cover from the high-resolution master artwork. The phone tile is a true circle,
# matching GTA VI's native phone app icons (not a rounded square).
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

def circular(image, size, supersample=4):
    out = image.resize((size, size), Image.Resampling.LANCZOS).convert("RGBA")
    mask = Image.new("L", (size * supersample, size * supersample), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, size * supersample - 1, size * supersample - 1), fill=255)
    out.putalpha(mask.resize((size, size), Image.Resampling.LANCZOS))
    return out

circular(square, 512).save(root / "assets/GTAndroidLink-icon.png", optimize=True, compress_level=9)
tile_path = root / "phone-icon/data/ttdb/ui/ttdb_ui.ttpf/app_icon_gtandroidlink.png"
tile_path.parent.mkdir(parents=True, exist_ok=True)
circular(square, 128).save(tile_path, optimize=True, compress_level=9)

small = square.resize((384, 384), Image.Resampling.LANCZOS)
embedded = io.BytesIO()
small.save(embedded, "WEBP", quality=50, method=6)
encoded = base64.b64encode(embedded.getvalue()).decode("ascii")

def icon_svg(dimension):
    template = '''<svg xmlns="http://www.w3.org/2000/svg" width="DIM" height="DIM" viewBox="0 0 512 512">
  <title>GTAndroid Link - Neon City</title>
  <desc>The supplied GTAndroid Link artwork, circularly cropped to match GTA VI's native phone app icons.</desc>
  <defs><clipPath id="app-circle"><circle cx="256" cy="256" r="256"/></clipPath></defs>
  <image href="data:image/webp;base64,IMAGE" x="0" y="0" width="512" height="512" preserveAspectRatio="none" clip-path="url(#app-circle)"/>
</svg>
'''
    return template.replace("DIM", str(dimension)).replace("IMAGE", encoded)

(root / "assets/GTAndroidLink-icon.svg").write_text(icon_svg(512), encoding="utf-8")
(root / "phone-icon/app_icon_gtandroidlink.svg").write_text(icon_svg(128), encoding="utf-8")

banner_template = '''<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="720" viewBox="0 0 1280 720">
  <title>GTAndroid Link - Neon City</title>
  <desc>High-resolution Neon City artwork, shown as a circular GTA VI phone app icon.</desc>
  <defs>
    <linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#07091c"/><stop offset=".52" stop-color="#10142a"/><stop offset="1" stop-color="#10091e"/></linearGradient>
    <radialGradient id="cyan"><stop offset="0" stop-color="#18cdf5" stop-opacity=".28"/><stop offset="1" stop-color="#18cdf5" stop-opacity="0"/></radialGradient>
    <radialGradient id="pink"><stop offset="0" stop-color="#ee2dc1" stop-opacity=".25"/><stop offset="1" stop-color="#ee2dc1" stop-opacity="0"/></radialGradient>
    <clipPath id="hero-circle"><circle cx="640" cy="364" r="328"/></clipPath>
    <filter id="shadow" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="18"/></filter>
  </defs>
  <rect width="1280" height="720" fill="url(#bg)"/>
  <ellipse cx="70" cy="430" rx="340" ry="360" fill="url(#cyan)"/><ellipse cx="1200" cy="250" rx="350" ry="380" fill="url(#pink)"/>
  <circle cx="640" cy="374" r="330" fill="#000" opacity=".55" filter="url(#shadow)"/>
  <image href="data:image/webp;base64,IMAGE" x="312" y="36" width="656" height="656" preserveAspectRatio="none" clip-path="url(#hero-circle)"/>
</svg>
'''
(root / "assets/GTAndroidLink-banner.svg").write_text(banner_template.replace("IMAGE", encoded), encoding="utf-8")

check = Image.open(tile_path).convert("RGBA")
alpha = check.getchannel("A")
if check.size != (128, 128) or alpha.getpixel((0, 0)) != 0 or alpha.getpixel((64, 64)) != 255:
    raise SystemExit("The GTA VI app tile is not a 128px transparent circle")
print("Rendered the circular 512px icon, circular 128px phone tile and 1280x720 README/Palm SVG cover.")
PY
