#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import struct
import sys


ET_EXEC = 2
EM_X86_64 = 62
EV_CURRENT = 1

PT_LOAD = 1
PF_X = 1
PF_W = 2
PF_R = 4

SHT_NULL = 0
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_DYNSYM = 11
SHT_STRTAB = 3
SHT_NOBITS = 8

SHF_WRITE = 1
SHF_ALLOC = 2
SHF_EXECINSTR = 4

STB_LOCAL = 0
STB_GLOBAL = 1
STT_OBJECT = 1
STT_FUNC = 2


def align(value, alignment):
    return (value + alignment - 1) & ~(alignment - 1)


def add_c_string(string_table, value):
    offset = len(string_table)
    string_table.extend(value.encode("ascii") + b"\0")
    return offset


def make_symbol(name_offset, info, other, section_index, value, size):
    return struct.pack("<IBBHQQ", name_offset, info, other, section_index, value, size)


def make_section_header(
    name,
    section_type,
    flags,
    address,
    offset,
    size,
    link,
    info,
    alignment,
    entry_size,
):
    return struct.pack(
        "<IIQQQQIIQQ",
        name,
        section_type,
        flags,
        address,
        offset,
        size,
        link,
        info,
        alignment,
        entry_size,
    )


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(f"usage: {sys.argv[0]} <output-elf> [dynsym-only]")
    # Stripped ELFs carry only .dynsym; emit the symbol table as DYNSYM so
    # readers must fall back to it.
    symbol_section_type = (
        SHT_DYNSYM if len(sys.argv) == 3 and sys.argv[2] == "dynsym-only" else SHT_SYMTAB
    )

    shstrtab = bytearray(b"\0")
    section_names = {
        name: add_c_string(shstrtab, name)
        for name in [
            ".text",
            ".rodata",
            ".data",
            ".bss",
            ".symtab",
            ".strtab",
            ".shstrtab",
        ]
    }

    strtab = bytearray(b"\0")
    symbol_names = {
        name: add_c_string(strtab, name)
        for name in ["local_data", "main_symbol", "const_table", "bss_buffer"]
    }

    text_offset = 0x1000
    text_address = 0x401000
    text_data = b"\x90\x90\xC3" + b"\x90" * 13

    rodata_offset = 0x1010
    rodata_address = 0x402000
    rodata = b"DMFX ELF!".ljust(0x10, b"\0")

    data_offset = 0x1020
    data_address = 0x403000
    data = b"\x11\x22\x33\x44"

    bss_offset = 0x1024
    bss_address = 0x404000
    bss_size = 0x20

    symtab_offset = align(bss_offset, 8)
    symbols = b"".join(
        [
            make_symbol(0, 0, 0, 0, 0, 0),
            make_symbol(
                symbol_names["local_data"],
                (STB_LOCAL << 4) | STT_OBJECT,
                0,
                3,
                data_address,
                len(data),
            ),
            make_symbol(
                symbol_names["main_symbol"],
                (STB_GLOBAL << 4) | STT_FUNC,
                0,
                1,
                text_address,
                len(text_data),
            ),
            make_symbol(
                symbol_names["const_table"],
                (STB_GLOBAL << 4) | STT_OBJECT,
                0,
                2,
                rodata_address,
                13,
            ),
            make_symbol(
                symbol_names["bss_buffer"],
                (STB_GLOBAL << 4) | STT_OBJECT,
                0,
                4,
                bss_address,
                bss_size,
            ),
        ]
    )

    strtab_offset = symtab_offset + len(symbols)
    shstrtab_offset = strtab_offset + len(strtab)
    section_header_offset = align(shstrtab_offset + len(shstrtab), 8)

    program_headers = b"".join(
        [
            struct.pack(
                "<IIQQQQQQ",
                PT_LOAD,
                PF_R | PF_X,
                text_offset,
                text_address,
                text_address,
                len(text_data),
                len(text_data),
                0x1000,
            ),
            struct.pack(
                "<IIQQQQQQ",
                PT_LOAD,
                PF_R | PF_W,
                data_offset,
                data_address,
                data_address,
                len(data),
                len(data) + bss_size,
                0x1000,
            ),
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
        2,
        64,
        8,
        7,
    )

    section_headers = b"".join(
        [
            make_section_header(0, SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0),
            make_section_header(
                section_names[".text"],
                SHT_PROGBITS,
                SHF_ALLOC | SHF_EXECINSTR,
                text_address,
                text_offset,
                len(text_data),
                0,
                0,
                0x10,
                0,
            ),
            make_section_header(
                section_names[".rodata"],
                SHT_PROGBITS,
                SHF_ALLOC,
                rodata_address,
                rodata_offset,
                len(rodata),
                0,
                0,
                8,
                0,
            ),
            make_section_header(
                section_names[".data"],
                SHT_PROGBITS,
                SHF_ALLOC | SHF_WRITE,
                data_address,
                data_offset,
                len(data),
                0,
                0,
                4,
                0,
            ),
            make_section_header(
                section_names[".bss"],
                SHT_NOBITS,
                SHF_ALLOC | SHF_WRITE,
                bss_address,
                bss_offset,
                bss_size,
                0,
                0,
                0x10,
                0,
            ),
            make_section_header(
                section_names[".symtab"],
                symbol_section_type,
                0,
                0,
                symtab_offset,
                len(symbols),
                6,
                2,
                8,
                24,
            ),
            make_section_header(
                section_names[".strtab"],
                SHT_STRTAB,
                0,
                0,
                strtab_offset,
                len(strtab),
                0,
                0,
                1,
                0,
            ),
            make_section_header(
                section_names[".shstrtab"],
                SHT_STRTAB,
                0,
                0,
                shstrtab_offset,
                len(shstrtab),
                0,
                0,
                1,
                0,
            ),
        ]
    )

    image = bytearray(section_header_offset + len(section_headers))
    image[0 : len(elf_header)] = elf_header
    image[64 : 64 + len(program_headers)] = program_headers
    image[text_offset : text_offset + len(text_data)] = text_data
    image[rodata_offset : rodata_offset + len(rodata)] = rodata
    image[data_offset : data_offset + len(data)] = data
    image[symtab_offset : symtab_offset + len(symbols)] = symbols
    image[strtab_offset : strtab_offset + len(strtab)] = strtab
    image[shstrtab_offset : shstrtab_offset + len(shstrtab)] = shstrtab
    image[section_header_offset : section_header_offset + len(section_headers)] = (
        section_headers
    )

    with open(sys.argv[1], "wb") as handle:
        handle.write(image)


if __name__ == "__main__":
    main()
