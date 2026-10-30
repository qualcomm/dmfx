# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path

from check_dmfx_complete import (make_map_file, make_output_section,
                                 make_input_table, make_input_section)


def main():
    import DMFXPy

    parser = argparse.ArgumentParser()
    parser.add_argument("filename")
    args = parser.parse_args()
    data = make_map_file(DMFXPy)
    strings = list(data.strings)

    def string_id(value):
        strings.append(value)
        return len(strings) - 1

    regions = [DMFXPy.MemoryRegion()]
    for name, origin, length, attributes in (
        ('RAM <&>', 0x1000, 0x100, '(rw)'),
        ('RAM <&>', 0x1000, 0x100, '(rw)'),
        ('FLASH', 0x2000, 0x100, '(rx)'),
        ('EMPTY', 0x3000, 0, ''),
        ('OVERFLOW', 0x4000, 16, '(rw)'),
        ('WIDE', 0x5000, 16, '(rw)'),
        ('AMBIGUOUS_A', 0x6000, 0x100, '(rw)'),
        ('AMBIGUOUS_B', 0x6000, 0x100, '(rw)'),
        ('FLASH', 0x2000, 0x100, '(rx)'),
    ):
        region = DMFXPy.MemoryRegion()
        region.memory_region_name_id = string_id(name)
        region.attributes_id = string_id(attributes)
        region.origin = origin
        region.length = length
        regions.append(region)
    data.memoryRegions = regions
    outputs = [make_output_section(DMFXPy)]

    def section(name, address, size, flags=2, section_type=1, region=1,
                load_region=0, load_address=None, noload=False):
        outputs.append(make_output_section(
            DMFXPy, output_section_name_id=string_id(name),
            virtual_address=address,
            physical_address=address if load_address is None else load_address,
            output_section_size=size, output_section_permissions=flags,
            output_section_type=section_type, memory_region_vma_id=region,
            memory_region_lma_id=load_region,
            has_lma=load_address is not None,
            section_desc_type=DMFXPy.SectionDescType.NOLOAD if noload
            else DMFXPy.SectionDescType.DEFAULT_TYPE))

    section('.text', 0x1000, 32, flags=6, region=2, load_region=1)
    section('.data', 0x1020, 16, flags=3, load_region=9, load_address=0x2000)
    section('.bss', 0x1030, 8, flags=3, section_type=8, load_region=3)
    section('.rodata', 0x2010, 8, region=3, load_region=3)
    section('.debug_info', 0x1000, 64, flags=0)
    section('.noload', 0x1040, 4, flags=3, load_region=3, noload=True)
    section('.zero', 0x1044, 0, flags=3)
    section('.inferred', 0x1044, 4, flags=6, region=0)
    section('.missing_address', 0, 4)
    section('.invalid_region', 0x1000, 3, region=99)
    section('.unmapped', 0x9000, 3, region=0)
    section('.ambiguous', 0x6000, 3, region=0)
    section('.too_large', 0x4000, 20, region=5)
    section('.extra', 0x4000, 8, region=5)
    section('.huge', 0x5000, (1 << 64) - 1, flags=6, region=6)
    section('.carry', 0x5000, 8, flags=3, region=6)
    data.outputSections = outputs
    data.inputTableRecords = [
        make_input_table(DMFXPy),
        make_input_table(DMFXPy, archive_file_entry_id=string_id('libmemory.a')),
        make_input_table(DMFXPy, archive_file_entry_id=strings.index('libmemory.a'),
                         member_or_object_file_id=string_id('archive.o'),
                         input_file_size=128),
        make_input_table(DMFXPy, member_or_object_file_id=string_id('object_global.o'),
                         input_file_size=256),
        make_input_table(DMFXPy, member_or_object_file_id=string_id('unused.o')),
    ]
    input_sections = [make_input_section(DMFXPy)]
    for output_id, input_id, size in (
        (1, 2, 20), (1, 3, 8), (2, 2, 8), (2, 3, 4), (3, 3, 8),
        (4, 2, 8), (5, 2, 64), (6, 3, 4), (7, 3, 0), (8, 2, 4),
        (9, 3, 4), (10, 2, 3), (11, 2, 3), (12, 2, 3),
        (13, 3, 20), (14, 3, 8), (15, 2, (1 << 64) - 1), (16, 2, 8),
    ):
        output = outputs[output_id]
        input_sections.append(make_input_section(
            DMFXPy, input_section_id=output.output_section_name_id,
            input_file_id=input_id, output_section_id=output_id,
            virtual_address=output.virtual_address,
            physical_address=output.physical_address, section_size=size,
            elf_section_type=output.output_section_type,
            elf_section_flag=output.output_section_permissions))
    input_sections.append(make_input_section(
        DMFXPy, input_section_id=outputs[1].output_section_name_id,
        input_file_id=3, output_section_id=1, section_size=9,
        elf_section_type=1, elf_section_flag=6, discarded_kind=1))
    input_sections.append(make_input_section(
        DMFXPy, input_section_id=outputs[2].output_section_name_id,
        input_file_id=3, output_section_id=2, section_size=11,
        elf_section_type=1, elf_section_flag=0))
    data.inputSections = input_sections
    data.strings = strings
    Path(args.filename).write_bytes(data.to_bytes())


if __name__ == '__main__':
    main()
