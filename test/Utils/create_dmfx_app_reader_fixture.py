#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description="Create a DMFX bitsery fixture.")
    parser.add_argument("output")
    args = parser.parse_args()

    import DMFXPy

    map_file = DMFXPy.MapFile()
    map_file.strings = [
        "",
        "app/libapp.a",
        "main.c.obj",
        ".comment",
        "text",
        ".text.main",
        "_start",
    ]

    comment = DMFXPy.OutputSection()
    comment.output_section_name_id = 3
    comment.virtual_address = 0x5E14
    comment.output_section_offset = 0x5E14
    comment.physical_address = 0
    comment.output_section_alignment = 1
    comment.output_section_size = 0x25
    comment.output_section_type = 1
    comment.output_section_permissions = 0x30
    comment.section_desc_type = DMFXPy.SectionDescType.DEFAULT_TYPE
    comment.has_flag = True
    comment.has_lma = False
    comment.has_vma = True
    comment.has_alignment = True
    comment.output_elf_section_id = 17

    text = DMFXPy.OutputSection()
    text.output_section_name_id = 4
    text.virtual_address = 0x80000100
    text.output_section_offset = 0x200
    text.physical_address = 0x80000100
    text.output_section_alignment = 4
    text.output_section_size = 0x20
    text.output_section_type = 1
    text.output_section_permissions = 6
    text.section_desc_type = DMFXPy.SectionDescType.DEFAULT_TYPE
    text.has_flag = True
    text.has_lma = True
    text.has_vma = True
    text.has_alignment = True
    text.output_elf_section_id = 1
    text.segment_id = [0]
    map_file.outputSections = [DMFXPy.OutputSection(), comment, text]

    segment = DMFXPy.Segment()
    segment.segment_type = 1
    segment.virtual_address = 0x80000100
    segment.physical_address = 0x80000100
    segment.segment_offset = 0x200
    segment.segment_permissions = 5
    segment.segment_file_size = 0x20
    segment.segment_memory_size = 0x20
    segment.segment_alignment = 4
    segment.output_section_id = [2]
    map_file.segments = [segment]

    archive_sentinel = DMFXPy.InputTable()
    archive_sentinel.archive_file_entry_id = 1
    member = DMFXPy.InputTable()
    member.member_or_object_file_id = 2
    member.archive_file_entry_id = 1
    member.input_file_size = 0x40
    map_file.inputTableRecords = [DMFXPy.InputTable(), archive_sentinel, member]

    input_comment = DMFXPy.InputSection()
    input_comment.input_section_id = 3
    input_comment.virtual_address = 0x5E14
    input_comment.physical_address = 0x5E14
    input_comment.section_offset = 0
    input_comment.section_size = 0x25
    input_comment.input_file_id = 2
    input_comment.elf_section_type = 1
    input_comment.elf_section_flag = 0
    input_comment.section_alignment = 1
    input_comment.section_origin_kind = 3
    input_comment.entry_size = 1
    input_comment.output_section_id = 1

    input_text = DMFXPy.InputSection()
    input_text.input_section_id = 5
    input_text.virtual_address = 0x80000100
    input_text.physical_address = 0x80000100
    input_text.section_offset = 0
    input_text.section_size = 0x20
    input_text.input_file_id = 2
    input_text.elf_section_type = 1
    input_text.elf_section_flag = 6
    input_text.section_alignment = 4
    input_text.section_origin_kind = 3
    input_text.output_section_id = 2
    map_file.inputSections = [DMFXPy.InputSection(), input_comment, input_text]

    fragment = DMFXPy.Fragment()
    fragment.fragment_size = 0x20
    fragment.fragment_owning_section_id = 2
    map_file.fragments = [DMFXPy.Fragment(), fragment]

    symbol = DMFXPy.Symbol()
    symbol.symbol_name_id = 6
    symbol.symbol_value = 0x80000100
    symbol.input_section_id = 2
    symbol.symbol_size = 4
    symbol.input_file_id = 2
    symbol.is_function_type = True
    map_file.resolvedSymbols = [DMFXPy.Symbol(), symbol]

    Path(args.output).write_bytes(map_file.to_bytes())


if __name__ == "__main__":
    main()
