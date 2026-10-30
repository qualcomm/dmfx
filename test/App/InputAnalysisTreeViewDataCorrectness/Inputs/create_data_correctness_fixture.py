#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path


def make_input_section(section_id, input_file_id, output_section_id, size):
    import DMFXPy

    section = DMFXPy.InputSection()
    section.input_section_id = section_id
    section.virtual_address = 0x1000 + section_id
    section.physical_address = 0x1000 + section_id
    section.section_offset = 0
    section.section_size = size
    section.input_file_id = input_file_id
    section.elf_section_type = 1
    section.elf_section_flag = 6
    section.section_alignment = 4
    section.section_origin_kind = 3
    section.output_section_id = output_section_id
    return section


def make_symbol(symbol_id, input_section_id, input_file_id):
    import DMFXPy

    symbol = DMFXPy.Symbol()
    symbol.symbol_name_id = symbol_id
    symbol.symbol_value = 0x2000 + symbol_id
    symbol.input_section_id = input_section_id
    symbol.symbol_size = 4
    symbol.input_file_id = input_file_id
    symbol.is_function_type = True
    return symbol


def main():
    parser = argparse.ArgumentParser(
        description="Create a DMFX bitsery fixture with hand-computed "
        "per-input sizes, section counts, and symbol counts for input "
        "analysis tree data-correctness tests."
    )
    parser.add_argument("output")
    args = parser.parse_args()

    import DMFXPy

    map_file = DMFXPy.MapFile()
    map_file.strings = [
        "",
        "archive_a",
        "member_one.o",
        "member_two.o",
        "standalone.o",
        "text",
        "sym_one",
        "sym_two",
        "sym_three",
        "sym_four",
        "sym_five",
        "sym_six",
    ]

    text = DMFXPy.OutputSection()
    text.output_section_name_id = 5
    text.virtual_address = 0x1000
    text.output_section_offset = 0x100
    text.physical_address = 0x1000
    text.output_section_alignment = 4
    text.output_section_size = 0x200
    text.output_section_type = 1
    text.output_section_permissions = 6
    text.section_desc_type = DMFXPy.SectionDescType.DEFAULT_TYPE
    text.has_flag = True
    text.has_lma = True
    text.has_vma = True
    text.has_alignment = True
    text.output_elf_section_id = 1
    map_file.outputSections = [DMFXPy.OutputSection(), text]

    archive_a = DMFXPy.InputTable()
    archive_a.archive_file_entry_id = 1

    member_a1 = DMFXPy.InputTable()
    member_a1.member_or_object_file_id = 2
    member_a1.archive_file_entry_id = 1
    member_a1.input_file_size = 0x100

    member_a2 = DMFXPy.InputTable()
    member_a2.member_or_object_file_id = 3
    member_a2.archive_file_entry_id = 1
    member_a2.input_file_size = 0x200

    object_b = DMFXPy.InputTable()
    object_b.member_or_object_file_id = 4
    object_b.input_file_size = 0x300

    map_file.inputTableRecords = [
        DMFXPy.InputTable(),
        archive_a,
        member_a1,
        member_a2,
        object_b,
    ]

    map_file.inputSections = [
        DMFXPy.InputSection(),
        make_input_section(10, 2, 1, 0x10),
        make_input_section(11, 2, 1, 0x20),
        make_input_section(12, 3, 1, 0x30),
        make_input_section(13, 4, 1, 0x40),
        make_input_section(14, 4, 1, 0x50),
        make_input_section(15, 4, 1, 0x60),
    ]

    map_file.resolvedSymbols = [
        DMFXPy.Symbol(),
        make_symbol(6, 10, 2),
        make_symbol(7, 11, 2),
        make_symbol(8, 10, 2),
        make_symbol(9, 12, 3),
        make_symbol(10, 13, 4),
        make_symbol(11, 14, 4),
    ]

    Path(args.output).write_bytes(map_file.to_bytes())


if __name__ == "__main__":
    main()
