#!/usr/bin/env python3
"""Check the iOS String Catalog against the Swift sources (no Xcode needed, runs in CI on Linux).

Fails when
  - a string the app shows has no entry in ios/Shared/Localizable.xcstrings,
  - an entry has no translated zh-Hant value,
  - a zh-Hant value uses a placeholder the English key doesn't have,
  - an entry is no longer used by any source.

Strings it finds in the Swift sources:
  L.t("English \\(value)")                           the usual way to show text
  LocalizedStringResource("key", defaultValue: ...)  when one English text needs two translations
  "id": "English",                                   inside a `[String: LocalizedStringResource] = [` table
  Line(when: .x, text: "English")                    payslip roasts
  SignatureMove(frames: [...], name: "English")      signature moves

Interpolations become %@ (strings) or %lld (integers) in the key, as Swift's String.LocalizationValue does.

Usage:
    python3 tools/check_strings.py
"""
from __future__ import annotations

import itertools
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IOS = ROOT / "ios"
CATALOG = IOS / "Shared" / "Localizable.xcstrings"
TRANSLATIONS = ["zh-Hant"]
PLACEHOLDER = re.compile(r"%(?:\d+\$)?(@|lld|ld|d|lf|f)")


def read_string(s: str, i: int) -> tuple[int, list[tuple[str, str]]]:
    """Parse the Swift string literal starting at s[i] == '"'. Returns (index after it, parts)."""
    i += 1
    parts: list[tuple[str, str]] = []
    buf = ""
    while True:
        c = s[i]
        if c == "\\" and s[i + 1] == "(":
            if buf:
                parts.append(("lit", buf))
                buf = ""
            j, depth = i + 2, 1
            while depth:
                if s[j] == '"':
                    j, _ = read_string(s, j)
                    continue
                depth += {"(": 1, ")": -1}.get(s[j], 0)
                j += 1
            parts.append(("expr", s[i + 2:j - 1]))
            i = j
        elif c == "\\":
            buf += s[i:i + 2]
            i += 2
        elif c == '"':
            if buf:
                parts.append(("lit", buf))
            return i + 1, parts
        else:
            buf += c
            i += 1


def unescape(t: str) -> str:
    out, i = "", 0
    while i < len(t):
        if t[i] == "\\":
            n = t[i + 1]
            if n == "u":
                j = t.index("}", i)
                out += chr(int(t[i + 3:j], 16))
                i = j + 1
                continue
            out += {"n": "\n", "t": "\t", '"': '"', "'": "'", "\\": "\\", "0": "\0"}[n]
            i += 2
        else:
            out += t[i]
            i += 1
    return out


def candidate_keys(parts: list[tuple[str, str]]) -> list[str]:
    """Every key the literal could produce: each interpolation is a string or an integer."""
    exprs = sum(1 for k, _ in parts if k == "expr")
    keys = []
    for specs in itertools.product(["%@", "%lld"], repeat=exprs):
        it = iter(specs)
        keys.append("".join(unescape(t) if k == "lit" else next(it) for k, t in parts))
    return keys


LITERAL_AFTER = [
    re.compile(r"\bL\.t\(\s*(?=\")"),
    re.compile(r"\bLocalizedStringResource\(\s*(?=\")"),
    re.compile(r"\bLine\(when: \.\w+, text: (?=\")"),
    re.compile(r"\bSignatureMove\(frames: \[[^\]]*\], name: (?=\")"),
]
TABLE_START = re.compile(r":\s*\[String:\s*LocalizedStringResource\]\s*=\s*\[\s*$")
TABLE_ENTRY = re.compile(r'^\s*"\w+":\s*(?=")')


def source_strings() -> list[tuple[str, list[str]]]:
    found = []
    for path in sorted(IOS.rglob("*.swift")):
        text = path.read_text(encoding="utf-8")
        starts = [m.end() for rx in LITERAL_AFTER for m in rx.finditer(text)]
        in_table = False
        offset = 0
        for line in text.splitlines(keepends=True):
            if in_table and line.strip().startswith("]"):
                in_table = False
            if in_table and (m := TABLE_ENTRY.match(line)):
                starts.append(offset + m.end())
            if TABLE_START.search(line):
                in_table = True
            offset += len(line)
        for start in sorted(set(starts)):
            line_start = text.rfind("\n", 0, start) + 1
            if text[line_start:start].lstrip().startswith("//"):
                continue
            _, parts = read_string(text, start)
            where = f"{path.relative_to(ROOT)}:{text.count(chr(10), 0, start) + 1}"
            found.append((where, candidate_keys(parts)))
    return found


def placeholders(s: str) -> list[str]:
    return sorted(m.group(1) for m in PLACEHOLDER.finditer(s.replace("%%", "")))


def main() -> int:
    strings = json.loads(CATALOG.read_text(encoding="utf-8"))["strings"]
    errors = []
    used = set()
    for where, keys in source_strings():
        hit = next((k for k in keys if k in strings), None)
        if hit is None:
            errors.append(f"{where}: {keys[0]!r} is not in {CATALOG.relative_to(ROOT)}")
        else:
            used.add(hit)
    for key, entry in sorted(strings.items()):
        english = entry.get("localizations", {}).get("en", {}).get("stringUnit", {}).get("value", key)
        for lang in TRANSLATIONS:
            unit = entry.get("localizations", {}).get(lang, {}).get("stringUnit", {})
            if unit.get("state") != "translated" or not unit.get("value"):
                errors.append(f"{key!r}: no translated {lang} value")
                continue
            extra = list(placeholders(unit["value"]))
            for p in placeholders(english):
                if p in extra:
                    extra.remove(p)
            if extra:
                errors.append(f"{key!r}: {lang} value {unit['value']!r} has placeholders the English doesn't")
        if key not in used:
            errors.append(f"{key!r}: in the catalog but no source uses it")
    for e in errors:
        print(e, file=sys.stderr)
    print(f"{len(strings)} catalog entries, {len(used)} used, {len(errors)} problems")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
