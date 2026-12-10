#!/usr/bin/env python3
"""Compile text sprite sheets (assets/sprites/*.sprite) into C++ data shared by
every PixelPetie target (desktop, M5Stack CoreS3 firmware, future iOS).

Usage:
    python3 tools/sprite_compiler.py            # regenerate core/src/generated
    python3 tools/sprite_compiler.py --check    # fail if generated files are stale (CI)
    python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png

Only the Python standard library is needed, except --preview which needs Pillow.
"""
from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SPRITE_DIR = ROOT / "assets" / "sprites"
OUT_HEADER = ROOT / "core" / "include" / "pixelpetie" / "sprite_data.h"
OUT_SOURCE = ROOT / "core" / "src" / "generated" / "sprite_data.cpp"


@dataclass
class Sheet:
    width: int = 0
    height: int = 0
    palette: list[tuple[str, str, str]] = field(default_factory=list)  # (char, hex, name)
    # (id, zh, palette overrides, meta incl. species)
    skins: list[tuple[str, str, dict[str, str], dict[str, str]]] = field(default_factory=list)
    # species id -> (zh, attrs)
    species: dict[str, tuple[str, dict[str, str]]] = field(default_factory=dict)
    # species id -> frame name -> rows
    frames: dict[str, dict[str, list[str]]] = field(default_factory=dict)
    # name -> (zh, rows, attrs)
    overlays: dict[str, tuple[str, list[str], dict[str, str]]] = field(default_factory=dict)
    frame_zh: dict[str, str] = field(default_factory=dict)  # frame name -> Chinese label


SLOTS = ["head", "face", "neck", "back"]


class SpriteError(Exception):
    pass


def parse(path: Path, sheet: Sheet) -> None:
    lines = path.read_text(encoding="utf-8").splitlines()
    i = 0
    current: str | None = None

    def block(start: int) -> tuple[list[str], int]:
        rows: list[str] = []
        j = start
        while j < len(lines) and lines[j].strip() != "end":
            rows.append(lines[j].rstrip())
            j += 1
        if j >= len(lines):
            raise SpriteError(f"{path.name}:{start}: missing 'end'")
        return rows, j + 1

    while i < len(lines):
        raw = lines[i].strip()
        i += 1
        if not raw or raw.startswith("#"):
            continue
        parts = raw.split()
        kw = parts[0]
        if kw == "size":
            sheet.width, sheet.height = int(parts[1]), int(parts[2])
        elif kw == "palette":
            rows, i = block(i)
            for r in rows:
                r = r.strip()
                if not r or r.startswith("#"):
                    continue
                ch, hx, name = r.split()[:3]
                if len(ch) != 1 or ch == ".":
                    raise SpriteError(f"bad palette char {ch!r}")
                if not re.fullmatch(r"[0-9A-Fa-f]{6}", hx):
                    raise SpriteError(f"bad colour {hx!r}")
                sheet.palette.append((ch, hx.upper(), name))
        elif kw == "label":  # label <frame> <中文名>
            sheet.frame_zh[parts[1]] = parts[2]
        elif kw == "species":
            current = parts[1]
            if current in sheet.species:
                raise SpriteError(f"{path.name}:{i}: species {current!r} defined twice")
            attrs = dict(p.split("=", 1) for p in parts[3:] if "=" in p)
            sheet.species[current] = (parts[2], attrs)
            sheet.frames[current] = {}
        elif kw == "skin":
            if current is None:
                raise SpriteError(f"{path.name}:{i}: skin before any species")
            sid, name_zh = parts[1], parts[2]
            kv = dict(p.split("=") for p in parts[3:])
            meta = {k: kv.pop(k) for k in ("level", "price") if k in kv}
            meta["species"] = current
            sheet.skins.append((sid, name_zh, kv, meta))
        elif kw == "frame":
            if current is None:
                raise SpriteError(f"{path.name}:{i}: frame before any species")
            frames = sheet.frames[current]
            name = parts[1]
            if len(parts) >= 5 and parts[2] == "=" and parts[3] == "mirror":
                src = parts[4]
                if src not in frames:
                    raise SpriteError(f"mirror source {src!r} not defined yet")
                frames[name] = [row[::-1] for row in frames[src]]
            else:
                rows, i = block(i)
                frames[name] = rows
        elif kw == "overlay":
            name, name_zh = parts[1], parts[2]
            attrs = {}
            for p in parts[3:]:
                k, _, v = p.partition("=")
                attrs[k] = v if v else "1"
            if attrs.get("slot", "head") not in SLOTS:
                raise SpriteError(f"overlay {name}: unknown slot {attrs.get('slot')!r}")
            rows, i = block(i)
            sheet.overlays[name] = (name_zh, rows, attrs)
        else:
            raise SpriteError(f"{path.name}:{i}: unknown keyword {kw!r}")


def validate(sheet: Sheet) -> None:
    chars = {c for c, _, _ in sheet.palette}
    if not sheet.species:
        raise SpriteError("no species defined")
    first = next(iter(sheet.species))
    names = list(sheet.frames[first])
    for sp, frames in sheet.frames.items():
        if list(frames) != names:
            missing = set(names) ^ set(frames)
            raise SpriteError(f"species {sp}: frame list differs from {first} ({sorted(missing) or 'order'})")
        if not any(m["species"] == sp for *_, m in sheet.skins):
            raise SpriteError(f"species {sp}: needs at least one skin")
    all_frames = [(f"{sp}.{k}", v) for sp, fr in sheet.frames.items() for k, v in fr.items()]
    for label, rows in all_frames + [
        (f"overlay {k}", v[1]) for k, v in sheet.overlays.items()
    ]:
        if len(rows) != sheet.height:
            raise SpriteError(f"{label}: expected {sheet.height} rows, got {len(rows)}")
        for y, row in enumerate(rows):
            if len(row) != sheet.width:
                raise SpriteError(f"{label} row {y}: expected {sheet.width} cols, got {len(row)}")
            for ch in row:
                if ch != "." and ch not in chars:
                    raise SpriteError(f"{label} row {y}: unknown colour char {ch!r}")
    seen = set()
    for sid, _, ov, _ in sheet.skins:
        if sid in seen:
            raise SpriteError(f"skin {sid} defined twice")
        seen.add(sid)
        for ch in ov:
            if ch not in chars:
                raise SpriteError(f"skin {sid}: unknown colour char {ch!r}")


def camel(name: str) -> str:
    return "".join(p.capitalize() for p in name.split("_"))


def rgb(hx: str) -> str:
    return f"{{0x{hx[0:2]}, 0x{hx[2:4]}, 0x{hx[4:6]}}}"


def generate(sheet: Sheet) -> tuple[str, str]:
    idx = {c: n + 1 for n, (c, _, _) in enumerate(sheet.palette)}  # 0 = transparent
    pal_size = len(sheet.palette) + 1
    n_px = sheet.width * sheet.height
    species = list(sheet.species)
    frame_names = list(sheet.frames[species[0]])
    banner = "// GENERATED by tools/sprite_compiler.py from assets/sprites/*.sprite. Do not edit.\n"

    h = [banner, "#pragma once\n", "#include <cstdint>\n", '#include "pixelpetie/color.h"\n\n',
         "namespace pixelpetie {\nnamespace sprites {\n\n",
         f"constexpr int kWidth = {sheet.width};\n",
         f"constexpr int kHeight = {sheet.height};\n",
         f"constexpr int kPaletteSize = {pal_size};  // index 0 = transparent\n\n",
         "enum class FrameId : uint8_t {\n"]
    h += [f"  {camel(n)},\n" for n in frame_names]
    h += ["  Count\n};\n\n", "enum class SpeciesId : uint8_t {\n"]
    h += [f"  {camel(n)},\n" for n in species]
    h += ["  Count\n};\n\n", "enum class OverlayId : uint8_t {\n  None,\n"]
    h += [f"  {camel(n)},\n" for n in sheet.overlays]
    h += ["  Count\n};\n\n", "enum class SkinId : uint8_t {\n"]
    h += [f"  {camel(s)},\n" for s, *_ in sheet.skins]
    h += ["  Count\n};\n\n",
          "enum class Slot : uint8_t {\n" + "".join(f"  {camel(x)},\n" for x in SLOTS) + "  Count\n};\n\n",
          "struct Species {\n  const char* id;\n  const char* nameZh;\n  const char* blurbZh;  // one-line personality\n"
          "  SkinId firstSkin;\n  uint8_t skinCount;\n};\n\n",
          "struct Skin {\n  const char* id;\n  const char* nameZh;\n  SpeciesId species;\n  uint8_t level;   // unlock level\n"
          "  uint16_t price;  // coins, 0 = owned from the start\n  Rgb palette[kPaletteSize];\n};\n\n",
          "struct Overlay {\n  const char* id;\n  const char* nameZh;\n  Slot slot;\n  uint8_t level;\n"
          "  uint16_t price;\n  bool behind;  // drawn before the body\n  const uint8_t* pixels;\n};\n\n",
          "constexpr int kFrameCount = static_cast<int>(FrameId::Count);\n",
          "constexpr int kSpeciesCount = static_cast<int>(SpeciesId::Count);\n",
          "constexpr int kSkinCount = static_cast<int>(SkinId::Count);\n",
          "constexpr int kOverlayCount = static_cast<int>(OverlayId::Count);\n\n",
          "// Row-major palette indices, kWidth * kHeight bytes per frame, per species.\n",
          "extern const uint8_t kFrames[kSpeciesCount][kFrameCount][kWidth * kHeight];\n",
          "extern const char* const kFrameNames[kFrameCount];\n",
          "extern const char* const kFrameNamesZh[kFrameCount];\n",
          "extern const Species kSpecies[kSpeciesCount];\n",
          "// Index 0 (None) has pixels == nullptr.\n",
          "extern const Overlay kOverlays[kOverlayCount];\n",
          "extern const Skin kSkins[kSkinCount];\n\n",
          "inline const uint8_t* framePixels(SkinId skin, FrameId frame) {\n"
          "  return kFrames[static_cast<int>(kSkins[static_cast<int>(skin)].species)][static_cast<int>(frame)];\n}\n\n",
          "}  // namespace sprites\n}  // namespace pixelpetie\n"]

    def pixels(rows: list[str]) -> str:
        out = []
        for row in rows:
            out.append("    " + ",".join(f"{idx.get(c, 0)}" for c in row) + ",")
        return "\n".join(out)

    c = [banner, '#include "pixelpetie/sprite_data.h"\n\n',
         "namespace pixelpetie {\nnamespace sprites {\n\n",
         "const uint8_t kFrames[kSpeciesCount][kFrameCount][kWidth * kHeight] = {\n"]
    for sp in species:
        c.append(f"  {{  // species {sp}\n")
        for name, rows in sheet.frames[sp].items():
            c.append(f"   {{  // {sp}.{name}\n{pixels(rows)}\n   }},\n")
        c.append("  },\n")
    c.append("};\n\n")
    c.append("const char* const kFrameNames[kFrameCount] = {\n")
    c += [f'  "{n}",\n' for n in frame_names]
    c.append("};\n\n")
    zh = sheet.frame_zh
    c.append("const char* const kFrameNamesZh[kFrameCount] = {\n")
    c += [f'  "{zh.get(n, n)}",\n' for n in frame_names]
    c.append("};\n\n")
    c.append("const Species kSpecies[kSpeciesCount] = {\n")
    for sp, (spzh, attrs) in sheet.species.items():
        ids = [k for k, (*_, m) in enumerate(sheet.skins) if m["species"] == sp]
        if ids != list(range(ids[0], ids[0] + len(ids))):
            raise SpriteError(f"species {sp}: skins must be contiguous")
        blurb = attrs.get("blurb", "").replace("_", " ")
        c.append(f'  {{"{sp}", "{spzh}", "{blurb}", SkinId::{camel(sheet.skins[ids[0]][0])}, {len(ids)}}},\n')
    c.append("};\n\n")
    for name, (_, rows, _) in sheet.overlays.items():
        c.append(f"static const uint8_t kOverlay{camel(name)}[{n_px}] = {{\n{pixels(rows)}\n}};\n\n")
    c.append("const Overlay kOverlays[kOverlayCount] = {\n")
    c.append('  {"none", "无", Slot::Head, 0, 0, false, nullptr},\n')
    for name, (zh_, _, a) in sheet.overlays.items():
        c.append(f'  {{"{name}", "{zh_}", Slot::{camel(a.get("slot", "head"))}, {int(a.get("level", 0))}, '
                 f'{int(a.get("price", 0))}, {"true" if "behind" in a else "false"}, kOverlay{camel(name)}}},\n')
    c.append("};\n\n")
    c.append("const Skin kSkins[kSkinCount] = {\n")
    for sid, zh_, ov, meta in sheet.skins:
        cols = ["{0, 0, 0}"] + [rgb(ov.get(ch, hx)) for ch, hx, _ in sheet.palette]
        c.append(f'  {{"{sid}", "{zh_}", SpeciesId::{camel(meta["species"])}, {int(meta.get("level", 1))}, '
                 f'{int(meta.get("price", 0))}, {{' + ", ".join(cols) + "}},\n")
    c.append("};\n\n}  // namespace sprites\n}  // namespace pixelpetie\n")
    return "".join(h), "".join(c)


def _paint(img, rows, pal, ox, oy, scale):
    for y, line in enumerate(rows):
        for x, ch in enumerate(line):
            if ch == ".":
                continue
            hx = pal[ch]
            rgbv = tuple(int(hx[i:i + 2], 16) for i in (0, 2, 4))
            img.paste(rgbv, (ox + x * scale, oy + y * scale, ox + (x + 1) * scale, oy + (y + 1) * scale))


def preview(sheet: Sheet, out: Path, scale: int = 4) -> None:
    """One row per species with every frame (first skin), then all skins, then accessories."""
    from PIL import Image  # type: ignore

    base_pal = {ch: hx for ch, hx, _ in sheet.palette}

    def compose(rows, over, behind=False):
        out_rows = []
        for orow, brow in zip(over, rows):
            if behind:
                out_rows.append("".join(b if b != "." else o for o, b in zip(orow, brow)))
            else:
                out_rows.append("".join(o if o != "." else b for o, b in zip(orow, brow)))
        return out_rows

    first_skin = {}
    for _, _, ov, meta in sheet.skins:
        first_skin.setdefault(meta["species"], {**base_pal, **ov})
    tiles = []
    for sp, frames in sheet.frames.items():
        tiles.append([(rows, first_skin[sp]) for rows in frames.values()])
    cols = len(tiles[0])
    skin_tiles = [(sheet.frames[m["species"]][next(iter(sheet.frames[m["species"]]))], {**base_pal, **ov})
                  for _, _, ov, m in sheet.skins]
    for k in range(0, len(skin_tiles), cols):
        tiles.append(skin_tiles[k:k + cols])
    first_sp = next(iter(sheet.frames))
    idle = next(iter(sheet.frames[first_sp].values()))
    acc = [(compose(idle, rows, "behind" in a), first_skin[first_sp]) for _, rows, a in sheet.overlays.values()]
    for k in range(0, len(acc), cols):
        tiles.append(acc[k:k + cols])
    pad = scale * 2
    W = cols * (sheet.width * scale + pad) + pad
    H = len(tiles) * (sheet.height * scale + pad) + pad
    img = Image.new("RGB", (W, H), (240, 240, 244))
    for r, row in enumerate(tiles):
        for col, (rows_, pal) in enumerate(row):
            _paint(img, rows_, pal, pad + col * (sheet.width * scale + pad), pad + r * (sheet.height * scale + pad),
                   scale)
    out.parent.mkdir(parents=True, exist_ok=True)
    img.save(out, optimize=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="verify generated files are up to date")
    ap.add_argument("--preview", type=Path, help="write a PNG preview sheet (needs Pillow)")
    args = ap.parse_args()

    sheet = Sheet()
    files = sorted(SPRITE_DIR.glob("*.sprite"))
    if not files:
        print("no .sprite files found", file=sys.stderr)
        return 1
    try:
        for f in files:
            parse(f, sheet)
        validate(sheet)
    except SpriteError as e:
        print(f"sprite error: {e}", file=sys.stderr)
        return 1

    header, source = generate(sheet)
    if args.check:
        stale = [p for p, txt in ((OUT_HEADER, header), (OUT_SOURCE, source))
                 if not p.exists() or p.read_text(encoding="utf-8") != txt]
        if stale:
            print("stale generated files, run tools/sprite_compiler.py:", *stale, sep="\n  ")
            return 1
        print("generated sprite data is up to date")
    else:
        OUT_SOURCE.parent.mkdir(parents=True, exist_ok=True)
        OUT_HEADER.write_text(header, encoding="utf-8")
        OUT_SOURCE.write_text(source, encoding="utf-8")
        print(f"wrote {OUT_HEADER.relative_to(ROOT)} and {OUT_SOURCE.relative_to(ROOT)}")
    if args.preview:
        preview(sheet, args.preview)
        print(f"wrote {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
