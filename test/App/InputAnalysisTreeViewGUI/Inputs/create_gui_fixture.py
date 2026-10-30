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
        description="Create a DMFX bitsery fixture exercising real Qt "
        "widget rendering and click/select interaction on a tree node "
        "('sub') that groups multiple inputs but has no input id of its "
        "own, alongside sibling archives and a standalone object."
    )
    parser.add_argument("output")
    args = parser.parse_args()

    import DMFXPy

    map_file = DMFXPy.MapFile()
    map_file.strings = [
        "",
        "archive_x",
        "member_x.o",
        "archive_y",
        "sub/member_y1.o",
        "sub/member_y2.o",
        "root_obj.o",
        "text",
        "sym_a",
        "sym_b",
        "sym_c",
    ]

    text = DMFXPy.OutputSection()
    text.output_section_name_id = 7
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

    archive_x = DMFXPy.InputTable()
    archive_x.archive_file_entry_id = 1

    member_x = DMFXPy.InputTable()
    member_x.member_or_object_file_id = 2
    member_x.archive_file_entry_id = 1
    member_x.input_file_size = 0x50

    archive_y = DMFXPy.InputTable()
    archive_y.archive_file_entry_id = 3

    member_y1 = DMFXPy.InputTable()
    member_y1.member_or_object_file_id = 4
    member_y1.archive_file_entry_id = 3
    member_y1.input_file_size = 0x60

    member_y2 = DMFXPy.InputTable()
    member_y2.member_or_object_file_id = 5
    member_y2.archive_file_entry_id = 3
    member_y2.input_file_size = 0x70

    root_obj = DMFXPy.InputTable()
    root_obj.member_or_object_file_id = 6
    root_obj.input_file_size = 0x80

    map_file.inputTableRecords = [
        DMFXPy.InputTable(),
        archive_x,
        member_x,
        archive_y,
        member_y1,
        member_y2,
        root_obj,
    ]

    map_file.inputSections = [
        DMFXPy.InputSection(),
        make_input_section(20, 2, 1, 0x10),
        make_input_section(21, 4, 1, 0x20),
        make_input_section(22, 5, 1, 0x30),
        make_input_section(23, 6, 1, 0x40),
        make_input_section(24, 6, 1, 0x50),
    ]

    map_file.resolvedSymbols = [
        DMFXPy.Symbol(),
        make_symbol(8, 20, 2),
        make_symbol(9, 21, 4),
        make_symbol(10, 23, 6),
    ]

    Path(args.output).write_bytes(map_file.to_bytes())


if __name__ == "__main__":
    main()
