#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
HEADER_ROOT = ROOT / "include/game"
BASELINE = ROOT / "tools/code_debt_baseline.json"

# Every directory holding C is listed, so nothing is outside the ratchet. The
# headers are counted once, with the PAL game code.
SOURCE = ROOT / "src/main"
SOURCE_ROOT = SOURCE / "PAL/main"
SCOPES = {
    "PAL/main": SOURCE_ROOT,
    "PAL/lib": SOURCE / "PAL/lib",
    "USA": SOURCE / "USA",
    "JAP10": SOURCE / "JAP10",
    "JAP11": SOURCE / "JAP11",
    "DEMO": SOURCE / "DEMO",
}

PATTERNS = {
    "byte_pointer_arithmetic": re.compile(
        r"\(\s*(?:const\s+|volatile\s+)?(?:u8|s8|char)\s*\*\s*\)"
        r"(?!\s*\()[^;=\n]*\+"
    ),
    "raw_offset_dereferences": re.compile(
        r"\*\s*\([^)]*\*\s*\)\s*\("
        r"(?:[^();\n]|\([^();\n]*\))*?[+-]\s*(?:0x[0-9A-Fa-f]+|[1-9][0-9]*)"
    ),
    "pointer_integer_casts": re.compile(
        r"\(\s*(?:s32|u32|long|unsigned\s+long)\s*\)\s*"
        r"(?:[A-Za-z_&]|\(\s*[A-Za-z_&])"
    ),
    "address_reinterpret_casts": re.compile(
        r"\*\s*\(\s*(?:(?:const|volatile)\s+)*"
        r"(?:u8|s8|u16|s16|u32|s32)\s*\*\s*\)\s*\(?\s*&"
    ),
    "aggregate_address_casts": re.compile(
        r"\(\s*(?:(?:const|volatile)\s+)*[A-Z][A-Za-z0-9_]*\s*\*\s*\)"
        r"\s*\(?\s*&"
    ),
    "explicit_pointer_casts": re.compile(
        r"\(\s*(?:(?:const|volatile)\s+)*"
        r"(?:void|char|u8|s8|u16|s16|u32|s32|[A-Z][A-Za-z0-9_]*)"
        r"\s*\*+\s*\)"
    ),
    "manual_byte_offsets": re.compile(r"\.byteOffset\b"),
    "address_integer_arithmetic": re.compile(
        r"\b[A-Za-z_][A-Za-z0-9_]*Address\.(?:value|offset)\s*"
        r"(?:\+=|-=|=[^;\n]*(?:\+|<<))"
    ),
    "negative_pointer_indexing": re.compile(
        r"\b[A-Za-z_][A-Za-z0-9_]*(?:\s*->\s*[A-Za-z_][A-Za-z0-9_]*)?"
        r"\s*\[\s*-[1-9][0-9]*\s*\]"
    ),
    "field_macros": re.compile(r"\b(?:(?:FIELD|RAW_FIELD)\w*|RAW)\s*\("),
    "register_pins": re.compile(
        r"\bregister\b[^;\n]*\basm\s*\(\s*\"(?:\$\d+|zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra)\""
    ),
    "empty_barriers": re.compile(
        r"\b(?:__asm__|asm)\s*(?:volatile\s*)?\(\s*\"\""
    ),
    "statement_expressions": re.compile(r"\(\s*\{"),
    "oversized_integer_constants": re.compile(
        r"\b0x[0-9A-Fa-f]{9,}(?:[uUlL]*)\b"
    ),
    "raw_symbol_references": re.compile(r"\bD_[0-9A-Fa-f]{6,}\b"),
    "asm_aliases": re.compile(r"\.globl\s+func_[0-9A-Fa-f]+"),
    "header_asm_aliases": re.compile(
        r'^\s*extern\b[^;\n]*\basm\s*\(\s*"(?!0x)', re.MULTILINE
    ),
    "unknown_fields": re.compile(r"\b(?:field_[0-9A-Fa-f]+|unk[0-9A-Fa-f]+)\b"),
    "externs_in_c": re.compile(r"^\s*extern\b", re.MULTILINE),
    "declaration_overrides": re.compile(
        r"^\s*#define\s+GAME_[A-Z0-9_]+_(?:TYPE|QUALIFIER|DECL)\b", re.MULTILINE
    ),
}

HEADER_PATTERNS = {
    "header_byte_offset_members": re.compile(r"\bs32\s+byteOffset\s*;"),
    "header_address_integer_arithmetic": re.compile(
        r"\.(?:value|offset)\s*(?:\+=|-=|=[^;\n]*(?:\+|<<))"
    ),
}


UNION = re.compile(r"\btypedef\s+union\b[^{;]*\{([^{}]*)\}\s*(\w+)\s*;")
POINTER_MEMBER = re.compile(r"\*\s*\w+\s*;")
INTEGER_MEMBER = re.compile(r"\b(?:s32|u32|int|long)\s+(\w+)\s*;")


def address_unions(text: str) -> dict[str, set[str]]:
    """Unions that view one word as both a pointer and an integer.

    Maps each type name to its integer members. Arithmetic on those members is
    pointer arithmetic with the element size multiplied out by hand.
    """
    found = {}
    for body, name in UNION.findall(text):
        integers = set(INTEGER_MEMBER.findall(body))
        if integers and POINTER_MEMBER.search(body):
            found[name] = integers
    return found


def count_address_unions(text: str) -> int:
    """Unions that give one address several types, or a type and an integer.

    They do the work of a cast without looking like one, so every other pattern
    here is blind to them.
    """
    return sum(
        1
        for body, _ in UNION.findall(text)
        if len(POINTER_MEMBER.findall(body)) > 1
        or (POINTER_MEMBER.search(body) and INTEGER_MEMBER.search(body))
    )


def count_union_address_arithmetic(text: str, unions: dict[str, set[str]]) -> int:
    count = 0
    for name, members in unions.items():
        variables = set()
        for declaration in re.findall(rf"\b{name}\s+([^;(){{}}]+)[;,)=]", text):
            variables |= set(re.findall(r"(?:^|,)\s*(\w+)", declaration))
        if not variables:
            continue
        access = rf"\b(?:{'|'.join(sorted(variables))})\.(?:{'|'.join(sorted(members))})\b"
        count += len(re.findall(rf"{access}\s*(?:\+=|-=|=[^=;][^;]*(?:\+|-|<<))", text))
    return count


def strip_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    return re.sub(r"//[^\n]*", "", text)


def count_debt(source_root: Path = SOURCE_ROOT, header_root: Path | None = None) -> dict[str, int]:
    totals = {name: 0 for name in PATTERNS}
    totals.update({name: 0 for name in HEADER_PATTERNS})
    totals["union_address_arithmetic"] = 0
    totals["address_unions"] = 0
    if header_root is None and source_root == SOURCE_ROOT:
        header_root = HEADER_ROOT
    shared_unions: dict[str, set[str]] = {}
    for root in {HEADER_ROOT.parent, header_root} - {None}:
        for path in sorted(root.rglob("*.h")):
            shared_unions.update(address_unions(strip_comments(path.read_text(errors="ignore"))))
    for path in sorted(source_root.rglob("*.c")):
        source = path.read_text(errors="ignore")
        text = strip_comments(source)
        for name, pattern in PATTERNS.items():
            if name == "register_pins" and "HANDWRITTEN_ASM" in source:
                continue
            totals[name] += len(pattern.findall(text))
        totals["address_unions"] += count_address_unions(text)
        totals["union_address_arithmetic"] += count_union_address_arithmetic(
            text, {**shared_unions, **address_unions(text)}
        )
    if header_root is not None:
        for path in sorted(header_root.rglob("*.h")):
            text = strip_comments(path.read_text(errors="ignore"))
            totals["address_unions"] += count_address_unions(text)
            totals["header_asm_aliases"] += len(
                PATTERNS["header_asm_aliases"].findall(text)
            )
            for name, pattern in HEADER_PATTERNS.items():
                totals[name] += len(pattern.findall(text))
    return totals


def main() -> int:
    parser = argparse.ArgumentParser(description="Measure decompilation scaffolding in the C sources")
    parser.add_argument("--check", action="store_true", help="fail if any count exceeds baseline")
    parser.add_argument("--json", action="store_true", help="print machine-readable output")
    parser.add_argument("--update", action="store_true",
                        help="lower the baseline to the current counts; never raises it")
    args = parser.parse_args()

    current = {scope: count_debt(root) for scope, root in SCOPES.items()}
    if args.json:
        print(json.dumps(current, indent=2, sort_keys=True))
    else:
        print(f"{'':34}" + "".join(f"{scope:>10}" for scope in current))
        for name in current["PAL/main"]:
            print(f"{name:34}" + "".join(f"{counts[name]:10}" for counts in current.values()))

    if not args.check and not args.update:
        return 0

    baseline = json.loads(BASELINE.read_text())
    increases = [
        (scope, name, baseline.get(scope, {}).get(name, 0), count)
        for scope, counts in current.items()
        for name, count in counts.items()
        if count > baseline.get(scope, {}).get(name, 0)
    ]
    for scope, name, before, after in increases:
        print(f"increased: {scope}: {name}: {before} -> {after}")
    if increases:
        return 1
    if args.update:
        BASELINE.write_text(json.dumps(current, indent=2, sort_keys=True) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
