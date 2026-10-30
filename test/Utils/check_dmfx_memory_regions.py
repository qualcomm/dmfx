# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse

import DMFXPy


FIELDS = ("memory_region_name_id", "origin", "length", "attributes_id")


def record_values(record):
    return tuple(getattr(record, field) for field in FIELDS)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("map_file")
    parser.add_argument("--no-regions", action="store_true")
    arguments = parser.parse_args()
    map_file = DMFXPy.load_full_map_file(arguments.map_file)
    regions = DMFXPy.load_memory_regions(arguments.map_file)
    assert [record_values(region) for region in regions] == [
        record_values(region) for region in map_file.memoryRegions
    ]
    assert record_values(regions[0]) == (0, 0, 0, 0)
    clone = DMFXPy.MapFile()
    clone.from_bytes(map_file.to_bytes())
    assert [record_values(region) for region in clone.memoryRegions] == [
        record_values(region) for region in regions
    ]
    for region in regions:
        copied_region = DMFXPy.MemoryRegion()
        copied_region.from_bytes(region.to_bytes())
        assert record_values(copied_region) == record_values(region)

    if arguments.no_regions:
        assert len(regions) == 1
        for section in map_file.outputSections:
            assert section.memory_region_vma_id == 0
            assert section.memory_region_lma_id == 0
            assert not section.has_region
            assert not section.has_lma_region
        return

    expected_regions = [
        ("ROM", 0x10000, 0x10000, "(rx)"),
        ("RAM", 0x20000, 0x8000, "(rw!x)"),
        ("UNUSED", 0x100000000, 0x200000000, ""),
        ("EMPTY", 0x40000, 0, ""),
    ]
    assert len(regions) == len(expected_regions) + 1
    for region, expected in zip(regions[1:], expected_regions):
        actual = (
            map_file.strings[region.memory_region_name_id],
            region.origin,
            region.length,
            map_file.strings[region.attributes_id],
        )
        assert actual == expected, (actual, expected)

    expected_sections = {
        ".text": (1, 1),
        ".data": (2, 1),
        ".bss": (2, 2),
        ".explicit": (2, 0),
        ".alias": (2, 2),
        ".auto": (2, 2),
    }
    found_sections = set()
    for section in map_file.outputSections:
        name = map_file.strings[section.output_section_name_id]
        actual = (section.memory_region_vma_id, section.memory_region_lma_id)
        assert 0 <= actual[0] < len(regions)
        assert 0 <= actual[1] < len(regions)
        assert section.has_region == (actual[0] != 0)
        assert section.has_lma_region == (actual[1] != 0)
        if name in expected_sections:
            assert actual == expected_sections[name], (name, actual)
            found_sections.add(name)
        else:
            assert actual == (0, 0), (name, actual)
    assert found_sections == set(expected_sections)


if __name__ == "__main__":
    main()
