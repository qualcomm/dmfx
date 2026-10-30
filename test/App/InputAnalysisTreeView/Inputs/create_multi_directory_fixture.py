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
        description="Create a DMFX bitsery fixture with a multi-directory "
        "input tree (multiple sibling top-level directories, multiple "
        "sibling directories nested inside one archive, and a deeply "
        "nested path) for input tree view tests."
    )
    parser.add_argument("output")
    parser.add_argument("--relative-paths", action="store_true")
    args = parser.parse_args()

    import DMFXPy

    map_file = DMFXPy.MapFile()
    map_file.strings = [
        "",
        "app/libapp.a",
        "main.c.obj",
        "drivers/libdrivers.a",
        "serial/uart.c.obj",
        "kernel/thread.c.obj",
        "platform/CMakeFiles/firmware.dir/isr_tables.c.obj",
        "lib/libnet.a",
        "net/http/http_client.c.obj",
        "gpio/gpio.c.obj",
        "boot/boot.c.obj",
        "text",
        "app_main",
        "uart_init",
        "thread_entry",
        "isr_tables",
        "http_client_init",
        "gpio_init",
        "boot_init",
    ]
    if args.relative_paths:
        strings = list(map_file.strings)
        strings[1] = "../../../app/./temp/../libapp.a"
        strings[2] = "../temp/.././main.c.obj"
        strings[3] = "../../drivers/temp/.././libdrivers.a"
        strings[4] = "serial/./temp/../uart.c.obj"
        strings[5] = "../kernel//./thread.c.obj"
        strings[6] = "./../../platform/CMakeFiles/firmware.dir/./arch/../isr_tables.c.obj"
        strings[7] = "..\\..\\lib\\.\\temp\\..\\libnet.a"
        strings[8] = "net/./http/temp/../http_client.c.obj"
        strings[9] = "./gpio/temp/../gpio.c.obj"
        strings[10] = "./boot/temp/../boot.c.obj"
        map_file.strings = strings

    text = DMFXPy.OutputSection()
    text.output_section_name_id = 11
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

    app_archive = DMFXPy.InputTable()
    app_archive.archive_file_entry_id = 1

    app_member = DMFXPy.InputTable()
    app_member.member_or_object_file_id = 2
    app_member.archive_file_entry_id = 1
    app_member.input_file_size = 0x40

    driver_archive = DMFXPy.InputTable()
    driver_archive.archive_file_entry_id = 3

    driver_member = DMFXPy.InputTable()
    driver_member.member_or_object_file_id = 4
    driver_member.archive_file_entry_id = 3
    driver_member.input_file_size = 0x50

    kernel_object = DMFXPy.InputTable()
    kernel_object.member_or_object_file_id = 5
    kernel_object.input_file_size = 0x60

    nested_object = DMFXPy.InputTable()
    nested_object.member_or_object_file_id = 6
    nested_object.input_file_size = 0x70

    net_archive = DMFXPy.InputTable()
    net_archive.archive_file_entry_id = 7

    net_member = DMFXPy.InputTable()
    net_member.member_or_object_file_id = 8
    net_member.archive_file_entry_id = 7
    net_member.input_file_size = 0x80

    gpio_member = DMFXPy.InputTable()
    gpio_member.member_or_object_file_id = 9
    gpio_member.archive_file_entry_id = 3
    gpio_member.input_file_size = 0x90

    boot_object = DMFXPy.InputTable()
    boot_object.member_or_object_file_id = 10
    boot_object.input_file_size = 0xA0

    map_file.inputTableRecords = [
        DMFXPy.InputTable(),
        app_archive,
        app_member,
        driver_archive,
        driver_member,
        kernel_object,
        nested_object,
        net_archive,
        net_member,
        gpio_member,
        boot_object,
    ]

    map_file.inputSections = [
        DMFXPy.InputSection(),
        make_input_section(11, 2, 1, 0x10),
        make_input_section(12, 4, 1, 0x20),
        make_input_section(13, 5, 1, 0x30),
        make_input_section(14, 6, 1, 0x40),
        make_input_section(15, 8, 1, 0x50),
        make_input_section(16, 9, 1, 0x60),
        make_input_section(17, 10, 1, 0x70),
    ]

    map_file.resolvedSymbols = [
        DMFXPy.Symbol(),
        make_symbol(12, 1, 2),
        make_symbol(13, 2, 4),
        make_symbol(14, 3, 5),
        make_symbol(15, 4, 6),
        make_symbol(16, 5, 8),
        make_symbol(17, 6, 9),
        make_symbol(18, 7, 10),
    ]

    Path(args.output).write_bytes(map_file.to_bytes())


if __name__ == "__main__":
    main()
