#!/usr/bin/env python3
"""Adds Chinese captions to the personality preview sheet.

    ./build/core/pixelpetie_preview --moods /tmp/moods_raw.png
    python3 tools/authoring/label_personality.py /tmp/moods_raw.png docs/images/personality_preview.png
"""
import sys

from PIL import Image, ImageDraw, ImageFont

LABELS = [
    "悬停：开心", "视线跟随", "长按：抱抱", "双击：击掌", "拎起来晃晕", "甩出去：再来！", "惊吓",
    "担心你太累", "闹别扭", "下雨天：听雨", "打个小盹", "夜里数星星", "想吃的", "自己跳舞",
    "捡到金币", "过节啦",
]
SCALE, COLS, PAD = 6, 8, 12
CELL_W, CELL_H = 16 * SCALE + 40, 16 * SCALE + 52


def main(src, dst):
    img = Image.open(src).convert("RGB")
    draw = ImageDraw.Draw(img)
    font = ImageFont.truetype("/usr/share/fonts/opentype/unifont/unifont.otf", 16)
    for i, text in enumerate(LABELS):
        x = PAD + (i % COLS) * CELL_W + 8 - 6
        y = PAD + (i // COLS) * CELL_H + 18 + 16 * SCALE + 10
        w = draw.textlength(text, font=font)
        draw.text((x + (16 * SCALE + 28 - w) / 2, y), text, font=font, fill=(58, 48, 74))
    img.save(dst)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
