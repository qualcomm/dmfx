#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Build a minimal binary map, optionally with one invalid reference.

Modes:
  valid                 all references in range
  bad-rule-section      Rule.output_section_id out of range
  bad-symbol-section    Symbol.input_section_id out of range
  bad-input-name        InputSection.input_section_id (string ID) out of range
"""

import sys
from pathlib import Path


def set_fields(obj, fields):
    for name, value in fields.items():
        setattr(obj, name, value)
    return obj


def main():
    if len(sys.argv) != 3:
        raise SystemExit(
            "usage: create_invalid_references_fixture.py <mode> <output>"
        )
    mode, output = sys.argv[1], sys.argv[2]

    import DMFXPy

    header = set_fields(DMFXPy.MapHeader(), {"vendor_name": "DMFXTest"})

    sentinel_section = DMFXPy.OutputSection()
    section = set_fields(
        DMFXPy.OutputSection(),
        {
            "output_section_name_id": 1,
            "output_section_type": 1,
            "output_section_size": 16,
            "output_section_permissions": 5,
        },
    )

    sentinel_rule = DMFXPy.Rule()
    rule = set_fields(
        DMFXPy.Rule(),
        {
            "rule_id": 1,
            "output_section_id": 1,
            "rule_string_id": 2,
            "rule_kind": DMFXPy.RuleKind.KEEP,
        },
    )
    section.rule_id = [1]

    sentinel_input = DMFXPy.InputTable()
    sentinel_input_section = DMFXPy.InputSection()
    input_section = set_fields(
        DMFXPy.InputSection(),
        {
            "input_section_id": 1,
            "input_file_id": 0,
            "output_section_id": 1,
            "linker_script_rule_id": 1,
        },
    )
    symbol = set_fields(
        DMFXPy.Symbol(),
        {
            "symbol_name_id": 1,
            "input_section_id": 1,
            "input_file_id": 0,
        },
    )

    if mode == "bad-rule-section":
        rule.output_section_id = 999
    elif mode == "bad-symbol-section":
        symbol.input_section_id = 999
    elif mode == "bad-input-name":
        input_section.input_section_id = 0x100000001
    elif mode != "valid":
        raise SystemExit(f"unknown mode: {mode}")

    map_file = DMFXPy.MapFile()
    map_file.header = header
    map_file.strings = ["", ".text", "KEEP(*(.text))"]
    map_file.outputSections = [sentinel_section, section]
    map_file.rules = [sentinel_rule, rule]
    map_file.inputTableRecords = [sentinel_input]
    map_file.inputSections = [sentinel_input_section, input_section]
    map_file.resolvedSymbols = [symbol]

    Path(output).write_bytes(map_file.to_bytes())


if __name__ == "__main__":
    main()
