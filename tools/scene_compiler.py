#!/usr/bin/env python3
"""Compile the pet-home scene assets (assets/scenes/*.scene) into C++ data.

Usage:
    python3 tools/scene_compiler.py            # regenerate core sources
    python3 tools/scene_compiler.py --check    # CI: fail if generated files are stale

Previews are rendered by the real C++ renderer, see tools/render_preview.cpp
(`cmake --build build --target pixelpetie_preview`).
"""
from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCENE_DIR = ROOT / "assets" / "scenes"
OUT_HEADER = ROOT / "core" / "include" / "pixelpetie" / "scene_data.h"
OUT_SOURCE = ROOT / "core" / "src" / "generated" / "scene_data.cpp"
FLAGS = {"emissive", "sky_top", "sky_bottom"}


class SceneError(Exception):
    pass


@dataclass
class Placement:
    prop: str
    x: int
    y: int
    w: int  # 0 = prop size (no tiling)
    h: int
    layer: str
    only: list[str]
    slot: str | None = None  # decor slot id (prop then unused)


@dataclass
class Slot:
    id: str
    zh: str
    kind: str
    x: int
    y: int
    anchor: str
    layer: str
    default: str | None
    scene: str = ""


@dataclass
class Scene:
    name: str
    zh: str
    sky: bool = False
    items: list[Placement] = field(default_factory=list)
    pet: tuple[int, int, int] | None = None


@dataclass
class Data:
    width: int = 0
    height: int = 0
    palette: list[tuple[str, str, str, set[str]]] = field(default_factory=list)
    lightings: list[tuple[str, str, dict[str, str], bool]] = field(default_factory=list)
    props: dict[str, tuple[str, list[str]]] = field(default_factory=dict)
    prop_meta: dict[str, dict[str, str]] = field(default_factory=dict)
    scenes: list[Scene] = field(default_factory=list)
    slots: list[Slot] = field(default_factory=list)


def parse(path: Path, d: Data) -> None:
    lines = path.read_text(encoding="utf-8").splitlines()
    i = 0
    scene: Scene | None = None

    def err(msg: str) -> SceneError:
        return SceneError(f"{path.name}:{i}: {msg}")

    def block() -> list[str]:
        nonlocal i
        rows = []
        while i < len(lines) and lines[i].strip() != "end":
            rows.append(lines[i].rstrip())
            i += 1
        if i >= len(lines):
            raise err("missing 'end'")
        i += 1
        return rows

    while i < len(lines):
        raw = lines[i].split("#", 1)[0].strip()
        i += 1
        if not raw or raw.startswith("#"):
            continue
        p = raw.split()
        kw = p[0]
        if scene is not None:
            if kw == "end":
                d.scenes.append(scene)
                scene = None
            elif kw == "sky":
                scene.sky = True
            elif kw in ("place", "tile"):
                if kw == "place":
                    name, x, y, layer, rest = p[1], int(p[2]), int(p[3]), p[4], p[5:]
                    w = h = 0
                else:
                    name, x, y, w, h, layer, rest = p[1], int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6], p[7:]
                only: list[str] = []
                for r in rest:
                    if r.startswith("only="):
                        only = r[5:].split(",")
                    else:
                        raise err(f"unknown option {r!r}")
                if layer not in ("back", "front"):
                    raise err(f"layer must be back/front, got {layer!r}")
                scene.items.append(Placement(name, x, y, w, h, layer, only))
            elif kw == "slot":
                if len(p) < 8:
                    raise err("slot <id> <zh> <kind> x y <anchor> <layer> default=<prop|none>")
                sid, zh, kind, x, y, anchor, layer = p[1], p[2], p[3], int(p[4]), int(p[5]), p[6], p[7]
                default = None
                for r in p[8:]:
                    if r.startswith("default="):
                        default = None if r[8:] == "none" else r[8:]
                if anchor not in ("top", "center", "bottom") or layer not in ("back", "front"):
                    raise err("bad slot anchor/layer")
                d.slots.append(Slot(sid, zh, kind, x, y, anchor, layer, default, scene.name))
                scene.items.append(Placement("", 0, 0, 0, 0, layer, [], sid))
            elif kw == "pet":
                crop = 0
                for r in p[3:]:
                    if r.startswith("crop="):
                        crop = int(r[5:])
                scene.pet = (int(p[1]), int(p[2]), crop)
            else:
                raise err(f"unknown scene command {kw!r}")
            continue
        if kw == "canvas":
            d.width, d.height = int(p[1]), int(p[2])
        elif kw == "palette":
            for r in block():
                r = r.split("#", 1)[0].strip()
                if not r:
                    continue
                q = r.split()
                ch, hx, name, flags = q[0], q[1], q[2], set(q[3:])
                if len(ch) != 1 or ch == ".":
                    raise err(f"bad palette char {ch!r}")
                if not re.fullmatch(r"[0-9A-Fa-f]{6}", hx):
                    raise err(f"bad colour {hx!r}")
                if flags - FLAGS:
                    raise err(f"unknown flags {flags - FLAGS}")
                d.palette.append((ch, hx.upper(), name, flags))
        elif kw == "lighting":
            kv = dict(x.split("=", 1) for x in p[3:] if "=" in x)
            d.lightings.append((p[1], p[2], kv, "stars" in p[3:]))
        elif kw == "prop":
            d.prop_meta[p[1]] = dict(x.split("=", 1) for x in p[3:] if "=" in x)
            d.props[p[1]] = (p[2], block())
        elif kw == "scene":
            scene = Scene(p[1], p[2])
        else:
            raise err(f"unknown keyword {kw!r}")


def validate(d: Data) -> None:
    chars = {c for c, *_ in d.palette}
    for flag in ("sky_top", "sky_bottom"):
        if sum(flag in f for *_, f in d.palette) != 1:
            raise SceneError(f"exactly one palette entry must be flagged {flag}")
    for name, (_, rows) in d.props.items():
        w = len(rows[0]) if rows else 0
        for y, row in enumerate(rows):
            if len(row) != w:
                raise SceneError(f"prop {name} row {y}: width {len(row)} != {w}")
            bad = set(row) - chars - {"."}
            if bad:
                raise SceneError(f"prop {name} row {y}: unknown colour chars {bad}")
    lnames = {l[0] for l in d.lightings}
    for lid, _, kv, _ in d.lightings:
        for key in ("sky", "tint", "indoor"):
            if key not in kv:
                raise SceneError(f"lighting {lid}: missing {key}=")
    for s in d.scenes:
        if s.pet is None:
            raise SceneError(f"scene {s.name}: missing pet position")
        for it in s.items:
            if it.slot:
                continue
            if it.prop not in d.props:
                raise SceneError(f"scene {s.name}: unknown prop {it.prop!r}")
            if set(it.only) - lnames:
                raise SceneError(f"scene {s.name}: unknown lighting in only= {it.only}")
    kinds = {m["kind"] for m in d.prop_meta.values() if "kind" in m}
    for sl in d.slots:
        if sl.kind not in kinds:
            raise SceneError(f"slot {sl.id}: no decor of kind {sl.kind!r}")
        if sl.default and d.prop_meta.get(sl.default, {}).get("kind") != sl.kind:
            raise SceneError(f"slot {sl.id}: default {sl.default!r} is not a {sl.kind} decor")
    if len(d.lightings) > 8:
        raise SceneError("at most 8 lightings (uint8_t mask)")


def camel(n: str) -> str:
    return "".join(x.capitalize() for x in n.split("_"))


def rgb(hx: str) -> str:
    return f"{{0x{hx[0:2]}, 0x{hx[2:4]}, 0x{hx[4:6]}}}"


def generate(d: Data) -> tuple[str, str]:
    idx = {c: n + 1 for n, (c, *_) in enumerate(d.palette)}
    banner = "// GENERATED by tools/scene_compiler.py from assets/scenes/*.scene. Do not edit.\n"
    sky_top = next(idx[c] for c, _, _, f in d.palette if "sky_top" in f)
    sky_bot = next(idx[c] for c, _, _, f in d.palette if "sky_bottom" in f)
    lnames = [l[0] for l in d.lightings]

    h = [banner, "#pragma once\n#include <cstdint>\n\n#include \"pixelpetie/color.h\"\n\n",
         "namespace pixelpetie {\nnamespace scenes {\n\n",
         f"constexpr int kWidth = {d.width};   // logical pixels\n",
         f"constexpr int kHeight = {d.height};\n",
         f"constexpr int kPaletteSize = {len(d.palette) + 1};  // index 0 = transparent\n",
         f"constexpr uint8_t kSkyTopIndex = {sky_top};\n",
         f"constexpr uint8_t kSkyBottomIndex = {sky_bot};\n\n",
         "enum class PropId : uint8_t {\n"] + [f"  {camel(n)},\n" for n in d.props] + ["  Count\n};\n\n"]
    h += ["enum class SceneId : uint8_t {\n"] + [f"  {camel(s.name)},\n" for s in d.scenes] + ["  Count\n};\n\n"]
    h += ["enum class LightingId : uint8_t {\n"] + [f"  {camel(n)},\n" for n in lnames] + ["  Count\n};\n\n"]
    kinds = []
    for m in d.prop_meta.values():
        if "kind" in m and m["kind"] not in kinds:
            kinds.append(m["kind"])
    decor = [n for n in d.props if "kind" in d.prop_meta.get(n, {})]
    if len(decor) > 250:
        raise SceneError("at most 250 decor items (uint8_t ids, 0xFE/0xFF reserved)")
    h += ["enum class DecorKind : uint8_t {\n"] + [f"  {camel(k)},\n" for k in kinds] + ["  Count\n};\n\n"]
    h += ["enum class DecorId : uint8_t {\n"] + [f"  {camel(n)},\n" for n in decor] + ["  Count\n};\n",
          "constexpr uint8_t kNoDecor = 0xFF;  // empty slot\n\n"]
    h += ["enum class SlotId : uint8_t {\n"] + [f"  {camel(sl.id)},\n" for sl in d.slots] + ["  Count\n};\n\n"]
    h += ["enum class Layer : uint8_t { Back, Front };\n",
          "enum class Anchor : uint8_t { Top, Center, Bottom };\n\n",
          "struct Decor {\n  PropId prop;\n  DecorKind kind;\n  uint8_t level;   // unlock level\n"
          "  uint16_t price;  // coins, 0 = owned from the start\n};\n\n",
          "struct Slot {\n  const char* id;\n  const char* nameZh;\n  SceneId scene;\n  DecorKind kind;\n"
          "  int16_t x, y;  // anchor point in scene pixels\n  Anchor anchor;\n  Layer layer;\n"
          "  uint8_t defaultDecor;  // DecorId or kNoDecor\n};\n\n",
          "struct Prop {\n  const char* id;\n  const char* nameZh;\n  uint8_t w, h;\n  const uint8_t* pixels;\n};\n\n",
          "struct Placement {\n  PropId prop;\n  int16_t x, y;\n  int16_t w, h;  // 0 = prop size; larger = tiled\n"
          "  Layer layer;\n  uint8_t lightingMask;  // bit per LightingId\n"
          "  int8_t slot;  // >= 0: draw whatever decor the player put in this SlotId\n};\n\n",
          "struct Scene {\n  const char* id;\n  const char* nameZh;\n  bool sky;\n  bool indoor;\n"
          "  const Placement* items;\n  uint8_t itemCount;\n  int16_t petX, petY;\n  uint8_t petCropBottom;\n"
          "  uint8_t firstSlot, slotCount;  // range in SlotId\n};\n\n",
          "struct Lighting {\n  const char* id;\n  const char* nameZh;\n  Rgb skyTop, skyBottom;\n"
          "  Rgb tint;        // multiply for outdoor scenes\n  Rgb indoorTint;  // multiply for indoor scenes\n"
          "  bool stars;\n};\n\n",
          "extern const Rgb kPalette[kPaletteSize];\n",
          "extern const bool kEmissive[kPaletteSize];\n",
          "extern const Prop kProps[static_cast<int>(PropId::Count)];\n",
          "extern const Scene kScenes[static_cast<int>(SceneId::Count)];\n",
          "extern const Lighting kLightings[static_cast<int>(LightingId::Count)];\n",
          "extern const Decor kDecor[static_cast<int>(DecorId::Count)];\n",
          "extern const char* const kDecorKindNamesZh[static_cast<int>(DecorKind::Count)];\n",
          "extern const Slot kSlots[static_cast<int>(SlotId::Count)];\n\n",
          "}  // namespace scenes\n}  // namespace pixelpetie\n"]

    c = [banner, '#include "pixelpetie/scene_data.h"\n\n', "namespace pixelpetie {\nnamespace scenes {\n\n"]
    c.append("const Rgb kPalette[kPaletteSize] = {\n  {0, 0, 0},\n")
    c += [f"  {rgb(hx)},  // {ch} {name}\n" for ch, hx, name, _ in d.palette]
    c.append("};\n\nconst bool kEmissive[kPaletteSize] = {\n  false,\n")
    c += [f"  {'true' if 'emissive' in f else 'false'},  // {name}\n" for _, _, name, f in d.palette]
    c.append("};\n\n")
    for name, (_, rows) in d.props.items():
        w = len(rows[0])
        c.append(f"static const uint8_t kProp{camel(name)}[{w * len(rows)}] = {{\n")
        for row in rows:
            c.append("  " + ",".join(str(idx.get(ch, 0)) for ch in row) + ",\n")
        c.append("};\n\n")
    c.append("const Prop kProps[static_cast<int>(PropId::Count)] = {\n")
    for name, (zh, rows) in d.props.items():
        c.append(f'  {{"{name}", "{zh}", {len(rows[0])}, {len(rows)}, kProp{camel(name)}}},\n')
    c.append("};\n\n")
    all_mask = (1 << len(lnames)) - 1
    for s in d.scenes:
        c.append(f"static const Placement kScene{camel(s.name)}Items[] = {{\n")
        for it in s.items:
            mask = all_mask if not it.only else sum(1 << lnames.index(o) for o in it.only)
            if it.slot:
                si = [sl.id for sl in d.slots].index(it.slot)
                c.append(f"  {{PropId::Count, 0, 0, 0, 0, Layer::{it.layer.capitalize()}, 0x{mask:02X}, {si}}},"
                         f"  // slot {it.slot}\n")
            else:
                c.append(f"  {{PropId::{camel(it.prop)}, {it.x}, {it.y}, {it.w}, {it.h}, "
                         f"Layer::{it.layer.capitalize()}, 0x{mask:02X}, -1}},\n")
        c.append("};\n\n")
    c.append("const Scene kScenes[static_cast<int>(SceneId::Count)] = {\n")
    for s in d.scenes:
        px, py, crop = s.pet
        idxs = [i for i, sl in enumerate(d.slots) if sl.scene == s.name]
        first, count = (idxs[0], len(idxs)) if idxs else (0, 0)
        c.append(f'  {{"{s.name}", "{s.zh}", {str(s.sky).lower()}, {str(not s.sky).lower()}, '
                 f"kScene{camel(s.name)}Items, {len(s.items)}, {px}, {py}, {crop}, {first}, {count}}},\n")
    c.append("};\n\nconst Lighting kLightings[static_cast<int>(LightingId::Count)] = {\n")
    for lid, zh, kv, stars in d.lightings:
        top, bot = kv["sky"].split(",")
        c.append(f'  {{"{lid}", "{zh}", {rgb(top)}, {rgb(bot)}, {rgb(kv["tint"])}, '
                 f"{rgb(kv['indoor'])}, {str(stars).lower()}}},\n")
    c.append("};\n\n")
    kind_zh = {"ceiling": "吊饰", "wall": "墙饰", "floor_tall": "立式家具", "rug": "地毯", "floor_small": "小摆件",
               "garland": "彩饰", "tree": "树木", "ground_small": "花草"}
    c.append("const char* const kDecorKindNamesZh[static_cast<int>(DecorKind::Count)] = {\n")
    c += [f'  "{kind_zh.get(k, k)}",\n' for k in kinds]
    c.append("};\n\nconst Decor kDecor[static_cast<int>(DecorId::Count)] = {\n")
    for n in decor:
        m = d.prop_meta[n]
        c.append(f"  {{PropId::{camel(n)}, DecorKind::{camel(m['kind'])}, {int(m.get('level', 1))}, "
                 f"{int(m.get('price', 0))}}},\n")
    c.append("};\n\nconst Slot kSlots[static_cast<int>(SlotId::Count)] = {\n")
    for sl in d.slots:
        dflt = f"static_cast<uint8_t>(DecorId::{camel(sl.default)})" if sl.default else "kNoDecor"
        c.append(f'  {{"{sl.id}", "{sl.zh}", SceneId::{camel(sl.scene)}, DecorKind::{camel(sl.kind)}, {sl.x}, {sl.y}, '
                 f"Anchor::{sl.anchor.capitalize()}, Layer::{sl.layer.capitalize()}, {dflt}}},\n")
    c.append("};\n\n}  // namespace scenes\n}  // namespace pixelpetie\n")
    return "".join(h), "".join(c)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    d = Data()
    try:
        for f in sorted(SCENE_DIR.glob("*.scene")):
            parse(f, d)
        validate(d)
    except SceneError as e:
        print(f"scene error: {e}", file=sys.stderr)
        return 1
    header, source = generate(d)
    if args.check:
        stale = [p for p, t in ((OUT_HEADER, header), (OUT_SOURCE, source))
                 if not p.exists() or p.read_text(encoding="utf-8") != t]
        if stale:
            print("stale generated files, run tools/scene_compiler.py:", *stale, sep="\n  ")
            return 1
        print("generated scene data is up to date")
        return 0
    OUT_HEADER.write_text(header, encoding="utf-8")
    OUT_SOURCE.write_text(source, encoding="utf-8")
    print(f"wrote {OUT_HEADER.relative_to(ROOT)} and {OUT_SOURCE.relative_to(ROOT)}")
    n_decor = sum("kind" in m for m in d.prop_meta.values())
    print(f"{len(d.props)} props ({n_decor} decor), {len(d.slots)} slots, {len(d.scenes)} scenes, "
          f"{len(d.lightings)} lightings")
    return 0


if __name__ == "__main__":
    sys.exit(main())
