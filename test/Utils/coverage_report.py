#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import re
from pathlib import Path


TEST_UTILS = "test/Utils"


def read_text(path):
    return path.read_text(encoding="utf-8", errors="replace")


def collect_test_sources(source_root):
    contents = []
    for test_file in sorted((source_root / "test").rglob("*.test")):
        contents.append(read_text(test_file))
    for helper_file in sorted((source_root / TEST_UTILS).glob("*.py")):
        contents.append(read_text(helper_file))
    for helper_file in sorted((source_root / TEST_UTILS).glob("*.cpp")):
        contents.append(read_text(helper_file))
    return "\n".join(contents)


def extract_dmfxpy_symbols(source_root):
    api = read_text(source_root / "dmfx_plugin" / "DMFXPythonAPI.cpp")
    cli = read_text(source_root / "dmfx_plugin" / "dmfx.py")

    symbols = set(re.findall(r'py::class_<[^>]+>\(m, "([^"]+)"\)', api))
    symbols.update(re.findall(r'py::enum_<[^>]+>\(m, "([^"]+)"\)', api))
    symbols.update(re.findall(r'm\.def\("([^"]+)"', api))
    symbols.update(re.findall(r'"([A-Za-z_][A-Za-z0-9_]*)"\s*,\s*&DMFX[A-Za-z0-9_:]+::', api))
    symbols.update(re.findall(r'"([A-Za-z_][A-Za-z0-9_]*)"', cli))

    ignored = {"dmbld"}
    return {symbol for symbol in symbols if not symbol.startswith("__")} - ignored


def extract_dmfx_query_fields(source_root):
    query = read_text(source_root / "dmfx_app" / "tools" / "dmfx_query.cpp")
    fields = set(re.findall(r'printField\("([^"]+)"', query))
    headings = set(re.findall(r'printHeading\("([^"]+)"', query))
    return fields | headings


def extract_mapdata_symbols(source_root):
    header = read_text(source_root / "dmfx_app" / "include" / "dm" / "Core" / "MapData.h")
    config = read_text(source_root / "dmfx_app" / "include" / "dm" / "Config" / "MapConfig.h")
    options = read_text(source_root / "dmfx_app" / "include" / "dm" / "Config" / "MapOptions.h")
    state = read_text(source_root / "dmfx_app" / "include" / "dm" / "Config" / "DMFXState.h")
    combined = "\n".join([header, config, options, state])
    symbols = set(re.findall(r'\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)\s*(?:const\s*)?;', combined))
    symbols.update(re.findall(r'\b(get[A-Za-z0-9_]+|set[A-Za-z0-9_]+|is[A-Za-z0-9_]+|has[A-Za-z0-9_]+)\b', combined))
    ignored = {
        "clearBinaryMapData",
        "clearELFData",
        "ensureBinaryMapLoaded",
        "has_new_symbol",
        "has_old_symbol",
        "isGood",
        "loadMap",
        "populateBinaryMapFromELFData",
        "populateFromELF",
        "populateMissingOutputSectionFieldsFromELF",
        "readBinaryMapFromFile",
        "rebuildOutputSectionPointers",
        "signals",
        "slots",
    }
    return symbols - ignored


def report_category(name, symbols, test_text):
    covered = sorted(symbol for symbol in symbols if symbol in test_text)
    missed = sorted(symbol for symbol in symbols if symbol not in test_text)
    total = len(symbols)
    percentage = 100.0 if total == 0 else (100.0 * len(covered) / total)
    print(f"{name}: {len(covered)}/{total} covered ({percentage:.1f}%)")
    if missed:
        print(f"  missing: {', '.join(missed)}")
    return len(covered), total


def main():
    parser = argparse.ArgumentParser(description="Print DMFX test coverage summary.")
    parser.add_argument("--source-root", required=True)
    parser.add_argument("--fail-under", type=float, default=0.0)
    args = parser.parse_args()

    source_root = Path(args.source_root).resolve()
    test_text = collect_test_sources(source_root)

    categories = [
        ("DMFXPy API/classes/fields", extract_dmfxpy_symbols(source_root)),
        ("dmfx-query recorded fields", extract_dmfx_query_fields(source_root)),
        ("C++ MapData/Config APIs", extract_mapdata_symbols(source_root)),
    ]

    covered_total = 0
    symbol_total = 0
    print("DMFX coverage summary")
    print("==========================")
    for name, symbols in categories:
        covered, total = report_category(name, symbols, test_text)
        covered_total += covered
        symbol_total += total

    percentage = 100.0 if symbol_total == 0 else (100.0 * covered_total / symbol_total)
    print("--------------------------")
    print(f"Overall named API/field coverage: {covered_total}/{symbol_total} ({percentage:.1f}%)")

    if percentage < args.fail_under:
        raise SystemExit(
            f"coverage {percentage:.1f}% is below required {args.fail_under:.1f}%"
        )


if __name__ == "__main__":
    main()
