#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import importlib
import sys


EXPECTED_SECTION_TYPES = {
    0x0: "SHT_NULL",
    0x1: "SHT_PROGBITS",
    0x2: "SHT_SYMTAB",
    0x3: "SHT_STRTAB",
    0x4: "SHT_RELA",
    0x5: "SHT_HASH",
    0x6: "SHT_DYNAMIC",
    0x7: "SHT_NOTE",
    0x8: "SHT_NOBITS",
    0x9: "SHT_REL",
    0xA: "SHT_SHLIB",
    0xB: "SHT_DYNSYM",
    0xC: "SHT_NUM",
    0x70000000: "SHT_LOPROC",
    0x7FFFFFFF: "SHT_HIPROC",
    0x80000000: "SHT_LOUSER",
    0xFFFFFFFF: "SHT_HIUSER",
}

EXPECTED_SEGMENT_TYPES = {
    0x0: "PT_NULL",
    0x1: "PT_LOAD",
    0x2: "PT_DYNAMIC",
    0x3: "PT_INTERP",
    0x4: "PT_NOTE",
    0x5: "PT_SHLIB",
    0x6: "PT_PHDR",
    0x7: "PT_TLS",
    0x8: "PT_NUM",
    0x60000000: "PT_LOOS",
    0x6474E550: "PT_GNU_EH_FRAME",
    0x6474E551: "PT_GNU_STACK",
    0x6474E552: "PT_GNU_RELRO",
    0x6FFFFFFA: "PT_SUNWBSS",
    0x6FFFFFFB: "PT_SUNWSTACK",
    0x6FFFFFFF: "PT_HIOS",
    0x70000000: "PT_LOPROC",
    0x7FFFFFFF: "PT_HIPROC",
}

EXPECTED_SECTION_FLAGS = {
    0x1: "SHF_WRITE",
    0x2: "SHF_ALLOC",
    0x4: "SHF_EXECINSTR",
    0x00100000: "SHF_RELA_LIVEPATCH",
    0x00200000: "SHF_RO_AFTER_INIT",
    0xF0000000: "SHF_MASKPROC",
}

EXPECTED_SEGMENT_FLAGS = {
    0x1: "PF_X",
    0x2: "PF_W",
    0x4: "PF_R",
    0x0FF00000: "PF_MASKOS",
    0xF0000000: "PF_MASKPROC",
}


def require_equal(actual, expected, description):
    if actual != expected:
        raise AssertionError(
            f"{description} mismatch:\nexpected: {expected}\nactual:   {actual}"
        )


def make_expected_elf_types(dmfx_py):
    elf_types = dmfx_py.ELFTypes()
    elf_types.elf_section_types = EXPECTED_SECTION_TYPES
    elf_types.elf_segment_types = EXPECTED_SEGMENT_TYPES
    elf_types.elf_section_flags = EXPECTED_SECTION_FLAGS
    elf_types.elf_segment_flags = EXPECTED_SEGMENT_FLAGS
    return elf_types


def write_expected_map_file(dmfx_py, path):
    map_file = dmfx_py.MapFile()
    map_file.elfTypes = make_expected_elf_types(dmfx_py)
    with open(path, "wb") as map_stream:
        map_stream.write(map_file.to_bytes())


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(f"usage: {sys.argv[0]} [--create] <mapfile>")

    dmfx_py = importlib.import_module("DMFXPy")
    mapfile = sys.argv[-1]

    if len(sys.argv) == 3:
        if sys.argv[1] != "--create":
            raise SystemExit(f"unknown option: {sys.argv[1]}")
        write_expected_map_file(dmfx_py, mapfile)

    elf_types = dmfx_py.load_elf_types(mapfile)
    map_file = dmfx_py.load_full_map_file(mapfile)

    require_equal(
        elf_types.elf_section_types,
        EXPECTED_SECTION_TYPES,
        "standalone ELF section type map",
    )
    require_equal(
        elf_types.elf_segment_types,
        EXPECTED_SEGMENT_TYPES,
        "standalone ELF segment type map",
    )
    require_equal(
        elf_types.elf_section_flags,
        EXPECTED_SECTION_FLAGS,
        "standalone ELF section flag map",
    )
    require_equal(
        elf_types.elf_segment_flags,
        EXPECTED_SEGMENT_FLAGS,
        "standalone ELF segment flag map",
    )
    require_equal(
        elf_types.elf_section_types,
        map_file.elfTypes.elf_section_types,
        "MapFile ELF section type map",
    )
    require_equal(
        elf_types.elf_segment_types,
        map_file.elfTypes.elf_segment_types,
        "MapFile ELF segment type map",
    )
    require_equal(
        elf_types.elf_section_flags,
        map_file.elfTypes.elf_section_flags,
        "MapFile ELF section flag map",
    )
    require_equal(
        elf_types.elf_segment_flags,
        map_file.elfTypes.elf_segment_flags,
        "MapFile ELF segment flag map",
    )

    round_tripped = dmfx_py.ELFTypes()
    round_tripped.from_bytes(elf_types.to_bytes())
    require_equal(
        round_tripped.elf_section_types,
        EXPECTED_SECTION_TYPES,
        "round-tripped ELF section type map",
    )
    require_equal(
        round_tripped.elf_segment_types,
        EXPECTED_SEGMENT_TYPES,
        "round-tripped ELF segment type map",
    )
    require_equal(
        round_tripped.elf_section_flags,
        EXPECTED_SECTION_FLAGS,
        "round-tripped ELF section flag map",
    )
    require_equal(
        round_tripped.elf_segment_flags,
        EXPECTED_SEGMENT_FLAGS,
        "round-tripped ELF segment flag map",
    )


if __name__ == "__main__":
    main()
