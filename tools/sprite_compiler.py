#!/usr/bin/env python3
"""Compile text sprite sheets (assets/sprites/*.sprite) into C++ data shared by
every PixelPetie target (desktop, M5Stack CoreS3 firmware, future iOS).

Species: every `species <id> <zh>` block brings its own frames. A species only
has to draw a few bodies (e.g. `idle` and `tap`, faceless); the remaining
frames are composed from shared `face` layers with `derive` rules, so one new
expression works for every species at once. A skin belongs to the species it is
declared under, so picking a skin also picks the species.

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
    skins: list[tuple[str, str, dict[str, str], dict[str, str]]] = field(default_factory=list)
    frames: dict[str, list[str]] = field(default_factory=dict)  # explicit frames of the current species
    species: list[tuple[str, str, str]] = field(default_factory=list)  # (id, zh, en)
    species_frames: dict[str, dict[str, list[str]]] = field(default_factory=dict)
    skin_species: list[str] = field(default_factory=list)
    faces: dict[str, list[str]] = field(default_factory=dict)
    # frame name -> (base frame, face) or ("mirror", source)
    derives: dict[str, tuple[str, str]] = field(default_factory=dict)
    emotes: list[tuple[str, str]] = field(default_factory=list)  # (frame, zh) offered in the UI
    # name -> (zh, rows, attrs)
    overlays: dict[str, tuple[str, list[str], dict[str, str]]] = field(default_factory=dict)


SLOTS = ["head", "face", "neck", "back"]


class SpriteError(Exception):
    pass


def parse(path: Path, sheet: Sheet) -> None:
    lines = path.read_text(encoding="utf-8").splitlines()
    i = 0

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
        elif kw == "species":
            sid = parts[1]
            meta = dict(x.split("=", 1) for x in parts[3:])
            if sid not in sheet.species_frames:
                sheet.species.append((sid, parts[2], meta.get("en", sid).replace("_", " ")))
                sheet.species_frames[sid] = {}
            sheet.frames = sheet.species_frames[sid]
        elif kw == "face":
            rows, i = block(i)
            sheet.faces[parts[1]] = rows
        elif kw == "derive":
            # derive <frame> = <base> + <face>   |   derive <frame> = mirror <frame>
            if parts[2] != "=":
                raise SpriteError(f"{path.name}:{i}: derive <frame> = <base> + <face>")
            if parts[3] == "mirror":
                sheet.derives[parts[1]] = ("mirror", parts[4])
            else:
                sheet.derives[parts[1]] = (parts[3], parts[5])
        elif kw == "emote":
            sheet.emotes.append((parts[1], parts[2]))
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
        elif kw == "skin":
            sid, name_zh = parts[1], parts[2]
            kv = dict(p.split("=") for p in parts[3:])
            meta = {k: kv.pop(k) for k in ("level", "price") if k in kv}
            sheet.skins.append((sid, name_zh, kv, meta))
            sheet.skin_species.append(sheet.species[-1][0] if sheet.species else "")
        elif kw == "frame":
            name = parts[1]
            if not sheet.species:
                raise SpriteError(f"{path.name}:{i}: frame before any 'species'")
            if len(parts) >= 5 and parts[2] == "=" and parts[3] == "mirror":
                src = parts[4]
                if src not in sheet.frames:
                    raise SpriteError(f"mirror source {src!r} not defined yet")
                sheet.frames[name] = [row[::-1] for row in sheet.frames[src]]
            else:
                rows, i = block(i)
                sheet.frames[name] = rows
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


def frame_order(sheet: Sheet) -> list[str]:
    """FrameId order: frames of the first species, then derived frames, then the rest."""
    order: list[str] = []
    for sid, _, _ in sheet.species:
        for n in sheet.species_frames[sid]:
            if n not in order and n not in BODY_ONLY:
                order.append(n)
        if sid == sheet.species[0][0]:
            order += [n for n in sheet.derives if n not in order]
    return order


BODY_ONLY = {"idle", "tap"}  # faceless bodies: building blocks, not frames


def compose(base: list[str], face: list[str]) -> list[str]:
    return ["".join(f if f != "." else b for f, b in zip(frow, brow)) for frow, brow in zip(face, base)]


def resolve(sheet: Sheet) -> dict[str, dict[str, list[str]]]:
    """Every species gets every frame: explicit > derived > its idle_open."""
    order = frame_order(sheet)
    out: dict[str, dict[str, list[str]]] = {}
    for sid, _, _ in sheet.species:
        own = sheet.species_frames[sid]
        res: dict[str, list[str]] = {}

        def get(name: str, depth: int = 0) -> list[str] | None:
            if name in res:
                return res[name]
            if name in own:
                return own[name]
            if depth > 8 or name not in sheet.derives:
                return None
            a, b = sheet.derives[name]
            if a == "mirror":
                src = get(b, depth + 1)
                return [r[::-1] for r in src] if src else None
            base = get(a, depth + 1)
            if base is None or b not in sheet.faces:
                return None
            return compose(base, sheet.faces[b])

        for name in order:
            rows = get(name)
            res[name] = rows if rows is not None else (get("idle_open") or own[next(iter(own))])
        out[sid] = res
    return out


def validate(sheet: Sheet) -> None:
    chars = {c for c, _, _ in sheet.palette}
    if len(chars) != len(sheet.palette):
        raise SpriteError("duplicate palette characters")
    all_frames = [(f"{sid}.{k}", v) for sid, fr in sheet.species_frames.items() for k, v in fr.items()]
    for label, rows in all_frames + [(f"face {k}", v) for k, v in sheet.faces.items()] + [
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
    for sid, _, ov, _ in sheet.skins:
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
    banner = "// GENERATED by tools/sprite_compiler.py from assets/sprites/*.sprite. Do not edit.\n"

    h = [banner, "#pragma once\n", "#include <cstdint>\n", '#include "pixelpetie/color.h"\n\n',
         "namespace pixelpetie {\nnamespace sprites {\n\n",
         f"constexpr int kWidth = {sheet.width};\n",
         f"constexpr int kHeight = {sheet.height};\n",
         f"constexpr int kPaletteSize = {pal_size};  // index 0 = transparent\n\n",
         "enum class FrameId : uint8_t {\n"]
    order = frame_order(sheet)
    resolved = resolve(sheet)
    h += [f"  {camel(n)},\n" for n in order]
    h += ["  Count\n};\n\n", "enum class SpeciesId : uint8_t {\n"]
    h += [f"  {camel(sid)},\n" for sid, _, _ in sheet.species]
    h += ["  Count\n};\n\n", "enum class OverlayId : uint8_t {\n  None,\n"]
    h += [f"  {camel(n)},\n" for n in sheet.overlays]
    h += ["  Count\n};\n\n", "enum class SkinId : uint8_t {\n"]
    h += [f"  {camel(s)},\n" for s, *_ in sheet.skins]
    h += ["  Count\n};\n\n",
          "enum class Slot : uint8_t {\n" + "".join(f"  {camel(x)},\n" for x in SLOTS) + "  Count\n};\n\n",
          "struct Species {\n  const char* id;\n  const char* nameZh;\n  const char* nameEn;\n};\n\n",
          "struct Skin {\n  const char* id;\n  const char* nameZh;\n  SpeciesId species;\n"
          "  uint8_t level;   // unlock level\n"
          "  uint16_t price;  // coins, 0 = owned from the start\n  Rgb palette[kPaletteSize];\n};\n\n",
          "// An expression the player can trigger from the interaction page.\n",
          "struct Emote {\n  FrameId frame;\n  const char* nameZh;\n};\n\n",
          "struct Overlay {\n  const char* id;\n  const char* nameZh;\n  Slot slot;\n  uint8_t level;\n"
          "  uint16_t price;\n  bool behind;  // drawn before the body\n  const uint8_t* pixels;\n};\n\n",
          "// Row-major palette indices, kWidth * kHeight bytes per frame, per species.\n",
          "extern const uint8_t* const kFrames[static_cast<int>(SpeciesId::Count)][static_cast<int>(FrameId::Count)];\n",
          "extern const Species kSpecies[static_cast<int>(SpeciesId::Count)];\n",
          f"constexpr int kEmoteCount = {len(sheet.emotes)};\n",
          "extern const Emote kEmotes[kEmoteCount];\n",
          "extern const char* const kFrameNames[static_cast<int>(FrameId::Count)];\n",
          "// Index 0 (None) has pixels == nullptr.\n",
          "extern const Overlay kOverlays[static_cast<int>(OverlayId::Count)];\n",
          "extern const Skin kSkins[static_cast<int>(SkinId::Count)];\n\n",
          "inline const uint8_t* framePixels(SkinId skin, FrameId frame) {\n"
          "  return kFrames[static_cast<int>(kSkins[static_cast<int>(skin)].species)][static_cast<int>(frame)];\n}\n\n",
          "}  // namespace sprites\n}  // namespace pixelpetie\n"]

    def pixels(rows: list[str]) -> str:
        out = []
        for row in rows:
            out.append("    " + ", ".join(f"{idx.get(c, 0):2d}" for c in row) + ",")
        return "\n".join(out)

    c = [banner, '#include "pixelpetie/sprite_data.h"\n\n',
         "namespace pixelpetie {\nnamespace sprites {\n\n",
         ]
    # identical frames (e.g. a species without its own art) are stored once
    pool: dict[str, str] = {}
    for sid, _, _ in sheet.species:
        for name in order:
            key = "\n".join(resolved[sid][name])
            if key not in pool:
                pool[key] = f"kPx{camel(sid)}{camel(name)}"
                c.append(f"static const uint8_t {pool[key]}[kWidth * kHeight] = {{\n{pixels(resolved[sid][name])}\n}};\n")
    c.append("\nconst uint8_t* const kFrames[static_cast<int>(SpeciesId::Count)][static_cast<int>(FrameId::Count)] = {\n")
    for sid, _, _ in sheet.species:
        c.append(f"  {{  // {sid}\n")
        c += [f"    {pool[chr(10).join(resolved[sid][n])]},\n" for n in order]
        c.append("  },\n")
    c.append("};\n\n")
    c.append("const char* const kFrameNames[static_cast<int>(FrameId::Count)] = {\n")
    c += [f'  "{n}",\n' for n in order]
    c.append("};\n\n")
    c.append("const Species kSpecies[static_cast<int>(SpeciesId::Count)] = {\n")
    c += [f'  {{"{sid}", "{zh}", "{en}"}},\n' for sid, zh, en in sheet.species]
    c.append("};\n\n")
    c.append("const Emote kEmotes[kEmoteCount] = {\n")
    c += [f'  {{FrameId::{camel(f)}, "{zh}"}},\n' for f, zh in sheet.emotes]
    c.append("};\n\n")
    for name, (_, rows, _) in sheet.overlays.items():
        c.append(f"static const uint8_t kOverlay{camel(name)}[{n_px}] = {{\n{pixels(rows)}\n}};\n\n")
    c.append("const Overlay kOverlays[static_cast<int>(OverlayId::Count)] = {\n")
    c.append('  {"none", "无", Slot::Head, 0, 0, false, nullptr},\n')
    for name, (zh, _, a) in sheet.overlays.items():
        c.append(f'  {{"{name}", "{zh}", Slot::{camel(a.get("slot", "head"))}, {int(a.get("level", 0))}, '
                 f'{int(a.get("price", 0))}, {"true" if "behind" in a else "false"}, kOverlay{camel(name)}}},\n')
    c.append("};\n\n")
    c.append("const Skin kSkins[static_cast<int>(SkinId::Count)] = {\n")
    for (sid, zh, ov, meta), spc in zip(sheet.skins, sheet.skin_species):
        cols = ["{0, 0, 0}"] + [rgb(ov.get(ch, hx)) for ch, hx, _ in sheet.palette]
        c.append(f'  {{"{sid}", "{zh}", SpeciesId::{camel(spc)}, {int(meta.get("level", 1))}, {int(meta.get("price", 0))}, {{'
                 + ", ".join(cols) + "}},\n")
    c.append("};\n\n}  // namespace sprites\n}  // namespace pixelpetie\n")
    return "".join(h), "".join(c)


def preview(sheet: Sheet, out: Path, scale: int = 6) -> None:
    """One row of frames per species, then every skin, then every accessory."""
    from PIL import Image  # type: ignore

    base_pal = {ch: hx for ch, hx, _ in sheet.palette}
    resolved = resolve(sheet)
    first = sheet.species[0][0]
    idle = resolved[first]["idle_open"]

    def compose(rows, over=None, behind=False):
        if over is None:
            return rows
        out_rows = []
        for orow, brow in zip(over, rows):
            if behind:
                out_rows.append("".join(b if b != "." else o for o, b in zip(orow, brow)))
            else:
                out_rows.append("".join(o if o != "." else b for o, b in zip(orow, brow)))
        return out_rows

    tiles = []
    for sid, _, _ in sheet.species:
        pal = dict(base_pal)
        for (_, _, ov, _), spc in zip(sheet.skins, sheet.skin_species):
            if spc == sid:
                pal.update(ov)
                break
        tiles.append([(rows, pal) for rows in resolved[sid].values()])
    skins_tiles = [(resolved[spc]["idle_open"], {**base_pal, **ov})
                   for (_, _, ov, _), spc in zip(sheet.skins, sheet.skin_species)]
    per = max(len(tiles[0]), 8)
    for k in range(0, len(skins_tiles), per):
        tiles.append(skins_tiles[k:k + per])
    acc = [(compose(idle, rows, "behind" in a), base_pal) for _, rows, a in sheet.overlays.values()]
    per_row = max(len(tiles[0]), 8)
    for k in range(0, len(acc), per_row):
        tiles.append(acc[k:k + per_row])
    cols = max(len(r) for r in tiles)
    pad = scale * 2
    W = cols * (sheet.width * scale + pad) + pad
    H = len(tiles) * (sheet.height * scale + pad) + pad
    img = Image.new("RGB", (W, H), (240, 240, 244))
    for r, row in enumerate(tiles):
        for col, (rows_, pal) in enumerate(row):
            ox = pad + col * (sheet.width * scale + pad)
            oy = pad + r * (sheet.height * scale + pad)
            for y, line in enumerate(rows_):
                for x, ch in enumerate(line):
                    if ch == ".":
                        continue
                    hx = pal[ch]
                    rgbv = tuple(int(hx[i:i + 2], 16) for i in (0, 2, 4))
                    img.paste(rgbv, (ox + x * scale, oy + y * scale, ox + (x + 1) * scale, oy + (y + 1) * scale))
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
