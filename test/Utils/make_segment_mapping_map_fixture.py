#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Builds a small synthetic binary map file whose Segments/OutputSections
correspond to the ELF produced by make_elf_segment_mapping_fixture.py, with
the Segment<->OutputSection cross-reference deliberately left in three
different states to exercise MapData::populateSegmentOutputSectionMappingFromELF:
  - '.text': missing (empty) -> should be filled in from the ELF (PT_LOAD).
  - '.tbss': missing (empty) -> should be filled in from the ELF, but with
    ONLY the PT_TLS segment, even though the enclosing PT_LOAD's address
    range also contains it.
  - '.attributes': deliberately wrong/mismatched (set to the PT_LOAD segment,
    which does not actually contain it) -> should be left untouched (not
    auto-corrected) and reported as a mismatch on stderr.
With --without-mapping, every output section's segment cross-reference is
empty, allowing the GUI mapping fallback to be tested independently of which
segment APIs a linker version supports.
"""

import argparse
import sys


PT_LOAD = 1
PT_TLS = 7
PT_RISCV_ATTRIBUTES = 0x70000003

SHF_ALLOC = 0x2


def set_fields(obj, fields):
    for field, value in fields.items():
        setattr(obj, field, value)
    return obj


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output_map_bin")
    parser.add_argument("--without-mapping", action="store_true")
    arguments = parser.parse_args()

    import DMFXPy

    strings = ["", ".text", ".tbss", ".attributes"]

    header = set_fields(
        DMFXPy.MapHeader(),
        {
            "vendor_name": "Qualcomm",
            "version_info": "segment-mapping-test",
            "map_file_major_minor_version": "1.0",
            "architecture_name": "riscv32",
            "target_vendor_name": "QTI",
            "os_name": "ELFOSABI_NONE",
            "link_type": "linker-command-script",
            "cpu_arch_version": "v1",
            "target_triple": "riscv32--",
            "address_size": 64,
            "max_gp_size": 8,
            "abi_page_size": 4096,
            "linker_command_line": "ld.eld --dmfx",
            "target_emulation": "elf64lriscv",
            "link_launch_directory": "/build",
            "entry_symbol_id": 0,
        },
    )

    output_sections = [DMFXPy.OutputSection()]

    output_sections.append(
        set_fields(
            DMFXPy.OutputSection(),
            {
                "output_section_name_id": 1,
                "virtual_address": 0x401000,
                "output_section_offset": 0x1000,
                "output_section_size": 0x10,
                "output_section_permissions": SHF_ALLOC | 0x4,
                "output_section_type": 1,
                "output_elf_section_id": 1,
                "segment_id": [],
            },
        )
    )

    output_sections.append(
        set_fields(
            DMFXPy.OutputSection(),
            {
                "output_section_name_id": 2,
                "virtual_address": 0x402100,
                "output_section_offset": 0x1010,
                "output_section_size": 0x10,
                "output_section_permissions": SHF_ALLOC | 0x400,
                "output_section_type": 8,
                "output_elf_section_id": 2,
                "segment_id": [],
            },
        )
    )

    output_sections.append(
        set_fields(
            DMFXPy.OutputSection(),
            {
                "output_section_name_id": 3,
                "virtual_address": 0,
                "output_section_offset": 0x1020,
                "output_section_size": 0x20,
                "output_section_permissions": 0,
                "output_section_type": 1,
                "output_elf_section_id": 3,
                # Deliberately wrong: PT_LOAD (index 0) does not actually
                # contain this non-allocated section.
                "segment_id": [] if arguments.without_mapping else [0],
            },
        )
    )

    segments = [
        set_fields(
            DMFXPy.Segment(),
            {
                "segment_name_id": 0,
                "segment_type": PT_LOAD,
                "virtual_address": 0x401000,
                "physical_address": 0x401000,
                "segment_offset": 0x1000,
                "segment_permissions": 5,
                "segment_file_size": 0x10,
                "segment_memory_size": 0x2000,
                "segment_alignment": 0x1000,
                "output_section_id": [],
            },
        ),
        set_fields(
            DMFXPy.Segment(),
            {
                "segment_name_id": 0,
                "segment_type": PT_TLS,
                "virtual_address": 0x402100,
                "physical_address": 0x402100,
                "segment_offset": 0x1010,
                "segment_permissions": 4,
                "segment_file_size": 0,
                "segment_memory_size": 0x10,
                "segment_alignment": 4,
                "output_section_id": [],
            },
        ),
        set_fields(
            DMFXPy.Segment(),
            {
                "segment_name_id": 0,
                "segment_type": PT_RISCV_ATTRIBUTES,
                "virtual_address": 0,
                "physical_address": 0,
                "segment_offset": 0x1020,
                "segment_permissions": 0,
                "segment_file_size": 0x20,
                "segment_memory_size": 0,
                "segment_alignment": 1,
                "output_section_id": [],
            },
        ),
    ]

    map_file = DMFXPy.MapFile()
    map_file.header = header
    map_file.strings = strings
    map_file.outputSections = output_sections
    map_file.segments = segments

    with open(arguments.output_map_bin, "wb") as handle:
        handle.write(map_file.to_bytes())


if __name__ == "__main__":
    main()
