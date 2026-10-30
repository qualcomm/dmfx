#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys


def fail(message: str) -> None:
    raise AssertionError(message)


def main() -> None:
    if len(sys.argv) != 2:
        fail("usage: check_trampoline_info.py MAPFILE")

    import DMFXPy

    map_file = DMFXPy.load_full_map_file(sys.argv[1])
    if len(map_file.trampolines) != 1:
        fail(f"expected one trampoline record, got {len(map_file.trampolines)}")

    trampoline = map_file.trampolines[0]
    if trampoline.trampoline_symbol_id >= len(map_file.resolvedSymbols):
        fail("trampoline has an invalid stub-symbol reference")
    if trampoline.target_symbol_id >= len(map_file.resolvedSymbols):
        fail("trampoline has an invalid target-symbol reference")
    if trampoline.output_section_id >= len(map_file.outputSections):
        fail("trampoline has an invalid output-section reference")

    stub = map_file.resolvedSymbols[trampoline.trampoline_symbol_id]
    target = map_file.resolvedSymbols[trampoline.target_symbol_id]
    section = map_file.outputSections[trampoline.output_section_id]
    stub_name = map_file.strings[stub.symbol_name_id]
    target_name = map_file.strings[target.symbol_name_id]
    section_name = map_file.strings[section.output_section_name_id]

    if not stub_name.startswith("trampoline_for_bar_from_.text.baz_"):
        fail(f"unexpected trampoline symbol name: {stub_name}")
    if target_name != "bar":
        fail(f"unexpected trampoline target name: {target_name}")
    if section_name != "BAZ":
        fail(f"unexpected trampoline output section: {section_name}")

    print("trampoline metadata and references are consistent")


if __name__ == "__main__":
    main()
