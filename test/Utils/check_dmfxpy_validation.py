#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Verify DMFXPy rejects maps with out-of-range references.

Builds a minimal valid map and a copy with Rule.output_section_id = 999,
then checks load_full_map_file and MapFile.from_bytes accept the first
and raise RuntimeError for the second.
"""

import sys
from pathlib import Path


def set_fields(obj, fields):
    for name, value in fields.items():
        setattr(obj, name, value)
    return obj


def build_map(DMFXPy, bad_rule):
    map_file = DMFXPy.MapFile()
    map_file.header = set_fields(
        DMFXPy.MapHeader(), {"vendor_name": "DMFXTest"}
    )
    map_file.strings = ["", ".text", "KEEP(*(.text))"]
    section = set_fields(
        DMFXPy.OutputSection(),
        {
            "output_section_name_id": 1,
            "output_section_type": 1,
            "output_section_size": 16,
            "rule_id": [1],
        },
    )
    rule = set_fields(
        DMFXPy.Rule(),
        {
            "rule_id": 1,
            "output_section_id": 999 if bad_rule else 1,
            "rule_string_id": 2,
            "rule_kind": DMFXPy.RuleKind.KEEP,
        },
    )
    map_file.outputSections = [DMFXPy.OutputSection(), section]
    map_file.rules = [DMFXPy.Rule(), rule]
    map_file.inputTableRecords = [DMFXPy.InputTable()]
    input_section = set_fields(
        DMFXPy.InputSection(),
        {
            "input_section_id": 1,
            "input_file_id": 0,
            "output_section_id": 1,
            "linker_script_rule_id": 1,
        },
    )
    map_file.inputSections = [DMFXPy.InputSection(), input_section]
    symbol = set_fields(
        DMFXPy.Symbol(),
        {"symbol_name_id": 1, "input_section_id": 1, "input_file_id": 0},
    )
    map_file.resolvedSymbols = [symbol]
    return map_file


def expect_rejected(label, thunk):
    try:
        thunk()
    except RuntimeError:
        return
    raise SystemExit(f"{label}: expected RuntimeError")


def main():
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <workdir>")
    workdir = Path(sys.argv[1])

    import DMFXPy

    valid_path = workdir / "valid.map.bin"
    valid_path.write_bytes(build_map(DMFXPy, bad_rule=False).to_bytes())
    loaded = DMFXPy.load_full_map_file(str(valid_path))
    assert len(loaded.outputSections) == 2

    bad = build_map(DMFXPy, bad_rule=True)
    bad_path = workdir / "bad.map.bin"
    bad_path.write_bytes(bad.to_bytes())
    expect_rejected(
        "load_full_map_file", lambda: DMFXPy.load_full_map_file(str(bad_path))
    )
    expect_rejected(
        "MapFile.from_bytes",
        lambda: DMFXPy.MapFile().from_bytes(bad.to_bytes()),
    )
    print("DMFXPy rejects out-of-range references")


if __name__ == "__main__":
    main()
