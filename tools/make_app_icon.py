"""Builds ios/Cubiclings/Assets.xcassets/AppIcon.appiconset/AppIcon.png (1024x1024, opaque).

Petie typing at a desk on coral, a window behind and a coin: drawn with the shared core's
sprite so the icon matches the game. Needs Pillow and /tmp/sprite_dump (see sprite_dump.c).
"""
import subprocess
import sys
from PIL import Image, ImageDraw

DUMP = sys.argv[1] if len(sys.argv) > 1 else "/tmp/sprite_dump"
OUT = "ios/Cubiclings/Assets.xcassets/AppIcon.appiconset/AppIcon.png"

W, U = 1024, 64
CORAL, DESK, DESK_DARK = (238, 107, 92), (199, 158, 115), (143, 107, 77)
SKY, TRIM = (120, 191, 242), (204, 179, 143)
GOLD, LIGHT, DARK, INK = (246, 184, 51), (252, 226, 140), (176, 120, 30), (51, 43, 56)

raw = subprocess.run([DUMP, "0", "9"], capture_output=True, check=True).stdout  # Petie, typing
petie = Image.frombytes("RGBA", (16, 16), raw).resize((16 * 48, 16 * 48), Image.NEAREST)

img = Image.new("RGB", (W, W), CORAL)
d = ImageDraw.Draw(img)
d.rectangle([U * 2, U * 2, U * 14 - 1, U * 6 - 1], fill=TRIM)
d.rectangle([U * 2 + 24, U * 2 + 24, U * 14 - 25, U * 6 - 25], fill=SKY)
d.rectangle([U * 8 - 12, U * 2, U * 8 + 11, U * 6 - 1], fill=TRIM)
d.rectangle([0, U * 13, W, W], fill=DESK)
d.rectangle([0, U * 15, W, W], fill=DESK_DARK)
img.paste(petie, (128, U * 13 - 16 * 48 + 3 * 48), petie)

coin = ["..XXXX..", ".XGGGGX.", "XGLGGGDX", "XGLGGGDX", "XGLGGGDX", "XGGGGGDX", ".XDDDDX.", "..XXXX.."]
P, OX, OY = 24, 790, 300
for y, row in enumerate(coin):
    for x, ch in enumerate(row):
        c = {"X": INK, "G": GOLD, "L": LIGHT, "D": DARK}.get(ch)
        if c:
            d.rectangle([OX + x * P, OY + y * P, OX + x * P + P - 1, OY + y * P + P - 1], fill=c)

img.save(OUT)
print(OUT)
