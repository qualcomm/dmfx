#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Builds a small synthetic 64-bit ELF used to validate Segment<->OutputSection
mapping derived purely from ELF program headers/section headers, without
requiring a real toolchain link.

Layout mirrors a target ELF with standard and TLS program headers:
  - a PT_LOAD segment whose virtual-address range encloses BOTH an ordinary
    allocated section (.text) AND a TLS section (.tbss) - replicating the
    address-range ambiguity that must be resolved by excluding TLS sections
    from non-PT_TLS segments.
  - a PT_TLS segment whose range also covers .tbss - the section should only
    be associated with this segment, not the enclosing PT_LOAD.
  - a non-loadable, processor-specific-attributes-like segment (reusing the
    real PT_RISCV_ATTRIBUTES/SHT_RISCV_ATTRIBUTES numeric value 0x70000003)
    that is matched to a non-allocated section (.attributes) purely by file
    offset, since neither has a meaningful virtual address.
"""

import struct
import sys


ET_EXEC = 2
EM_X86_64 = 62
EV_CURRENT = 1

PT_LOAD = 1
PT_TLS = 7
PT_RISCV_ATTRIBUTES = 0x70000003

PF_X = 1
PF_W = 2
PF_R = 4

SHT_NULL = 0
SHT_PROGBITS = 1
SHT_NOBITS = 8
SHT_STRTAB = 3

SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHF_EXECINSTR = 0x4
SHF_TLS = 0x400


def add_c_string(string_table, value):
    offset = len(string_table)
    string_table.extend(value.encode("ascii") + b"\0")
    return offset


def make_section_header(
    name, section_type, flags, address, offset, size, link, info, alignment,
    entry_size,
):
    return struct.pack(
        "<IIQQQQIIQQ", name, section_type, flags, address, offset, size, link,
        info, alignment, entry_size,
    )


def make_program_header(p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz,
                        p_memsz, p_align):
    return struct.pack(
        "<IIQQQQQQ", p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz,
        p_memsz, p_align,
    )


def main():
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <output-elf>")

    shstrtab = bytearray(b"\0")
    section_names = {
        name: add_c_string(shstrtab, name)
        for name in [".text", ".tbss", ".attributes", ".shstrtab"]
    }

    text_offset = 0x1000
    text_address = 0x401000
    text_data = b"\x90\x90\xC3\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90\x90"

    tbss_offset = 0x1010
    tbss_address = 0x402100
    tbss_size = 0x10

    attributes_offset = 0x1020
    attributes_data = bytes(range(0x20))

    shstrtab_offset = 0x1050
    section_header_offset = shstrtab_offset + len(shstrtab)
    section_header_offset = (section_header_offset + 7) & ~7

    program_headers = b"".join(
        [
            # PT_LOAD's range intentionally encloses .tbss's address range
            # too, to exercise TLS-vs-PT_LOAD exclusion.
            make_program_header(PT_LOAD, PF_R | PF_X, text_offset, text_address,
                                text_address, len(text_data), 0x2000, 0x1000),
            make_program_header(PT_TLS, PF_R, tbss_offset, tbss_address,
                                tbss_address, 0, tbss_size, 0x4),
            make_program_header(PT_RISCV_ATTRIBUTES, 0, attributes_offset, 0, 0,
                                len(attributes_data), 0, 1),
        ]
    )

    ident = bytearray(b"\x7fELF") + bytes([2, 1, 1, 0, 0]) + b"\0" * 7
    elf_header = struct.pack(
        "<16sHHIQQQIHHHHHH",
        bytes(ident),
        ET_EXEC,
        EM_X86_64,
        EV_CURRENT,
        text_address,
        64,
        section_header_offset,
        0,
        64,
        56,
        3,
        64,
        5,
        4,
    )

    section_headers = b"".join(
        [
            make_section_header(0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0),
            make_section_header(
                section_names[".text"], SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR,
                text_address, text_offset, len(text_data), 0, 0, 0x10, 0,
            ),
            make_section_header(
                section_names[".tbss"], SHT_NOBITS,
                SHF_ALLOC | SHF_WRITE | SHF_TLS, tbss_address, tbss_offset,
                tbss_size, 0, 0, 0x4, 0,
            ),
            make_section_header(
                section_names[".attributes"], SHT_PROGBITS, 0, 0,
                attributes_offset, len(attributes_data), 0, 0, 1, 0,
            ),
            make_section_header(
                section_names[".shstrtab"], SHT_STRTAB, 0, 0, shstrtab_offset,
                len(shstrtab), 0, 0, 1, 0,
            ),
        ]
    )

    image = bytearray(section_header_offset + len(section_headers))
    image[0 : len(elf_header)] = elf_header
    image[64 : 64 + len(program_headers)] = program_headers
    image[text_offset : text_offset + len(text_data)] = text_data
    image[attributes_offset : attributes_offset + len(attributes_data)] = (
        attributes_data
    )
    image[shstrtab_offset : shstrtab_offset + len(shstrtab)] = shstrtab
    image[section_header_offset : section_header_offset + len(section_headers)] = (
        section_headers
    )

    with open(sys.argv[1], "wb") as handle:
        handle.write(image)


if __name__ == "__main__":
    main()
