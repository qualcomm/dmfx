#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys


EXPECTED_MAP_COUNTS = {
    "string_count": "8",
    "output_section_count": "8",
    "segment_count": "2",
    "resolved_symbol_count": "0",
    "elf_output_section_count": "8",
    "elf_symbol_count": "5",
    "elf_program_header_count": "2",
}

EXPECTED_OUTPUT_SECTIONS = {
    ".text": {
        "index": "1",
        "virtual_address": "0x401000",
        "output_section_offset": "0x1000",
        "output_section_size": "0x10",
        "output_section_type": "0x1",
        "output_section_type_name": "SHT_PROGBITS",
        "output_section_permissions": "0x6",
        "output_section_permission_flags": "A X",
        "output_section_alignment": "0x10",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
    ".rodata": {
        "index": "2",
        "virtual_address": "0x402000",
        "output_section_offset": "0x1010",
        "output_section_size": "0x10",
        "output_section_type": "0x1",
        "output_section_type_name": "SHT_PROGBITS",
        "output_section_permissions": "0x2",
        "output_section_permission_flags": "A",
        "output_section_alignment": "0x8",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
    ".data": {
        "index": "3",
        "virtual_address": "0x403000",
        "output_section_offset": "0x1020",
        "output_section_size": "0x4",
        "output_section_type": "0x1",
        "output_section_type_name": "SHT_PROGBITS",
        "output_section_permissions": "0x3",
        "output_section_permission_flags": "W A",
        "output_section_alignment": "0x4",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
    ".bss": {
        "index": "4",
        "virtual_address": "0x404000",
        "output_section_offset": "0x1024",
        "output_section_size": "0x20",
        "output_section_type": "0x8",
        "output_section_type_name": "SHT_NOBITS",
        "output_section_permissions": "0x3",
        "output_section_permission_flags": "W A",
        "output_section_alignment": "0x10",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
    ".symtab": {
        "index": "5",
        "virtual_address": "0x0",
        "output_section_offset": "0x1028",
        "output_section_size": "0x78",
        "output_section_type": "0x2",
        "output_section_type_name": "SHT_SYMTAB",
        "output_section_permissions": "0x0",
        "output_section_permission_flags": "",
        "output_section_alignment": "0x8",
        "entry_size": "0x18",
        "link_index": "0x6",
        "section_info": "0x2",
    },
    ".strtab": {
        "index": "6",
        "virtual_address": "0x0",
        "output_section_offset": "0x10a0",
        "output_section_size": "0x2f",
        "output_section_type": "0x3",
        "output_section_type_name": "SHT_STRTAB",
        "output_section_permissions": "0x0",
        "output_section_permission_flags": "",
        "output_section_alignment": "0x1",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
    ".shstrtab": {
        "index": "7",
        "virtual_address": "0x0",
        "output_section_offset": "0x10cf",
        "output_section_size": "0x34",
        "output_section_type": "0x3",
        "output_section_type_name": "SHT_STRTAB",
        "output_section_permissions": "0x0",
        "output_section_permission_flags": "",
        "output_section_alignment": "0x1",
        "entry_size": "0x0",
        "link_index": "0x0",
        "section_info": "0x0",
    },
}

EXPECTED_SYMBOLS = {
    "local_data": {
        "index": "1",
        "value": "0x403000",
        "size": "0x4",
        "binding_name": "Local",
        "binding": "0x0",
        "type_name": "Object",
        "type": "0x1",
        "other": "0x0",
        "section_name": ".data",
        "section_index": "3",
    },
    "main_symbol": {
        "index": "2",
        "value": "0x401000",
        "size": "0x10",
        "binding_name": "Global",
        "binding": "0x1",
        "type_name": "Function",
        "type": "0x2",
        "other": "0x0",
        "section_name": ".text",
        "section_index": "1",
    },
    "const_table": {
        "index": "3",
        "value": "0x402000",
        "size": "0xd",
        "binding_name": "Global",
        "binding": "0x1",
        "type_name": "Object",
        "type": "0x1",
        "other": "0x0",
        "section_name": ".rodata",
        "section_index": "2",
    },
    "bss_buffer": {
        "index": "4",
        "value": "0x404000",
        "size": "0x20",
        "binding_name": "Global",
        "binding": "0x1",
        "type_name": "Object",
        "type": "0x1",
        "other": "0x0",
        "section_name": ".bss",
        "section_index": "4",
    },
}

EXPECTED_PROGRAM_HEADERS = {
    "0": {
        "type_name": "PT_LOAD",
        "type": "0x1",
        "offset": "0x1000",
        "virtual_address": "0x401000",
        "physical_address": "0x401000",
        "file_size": "0x10",
        "memory_size": "0x10",
        "flags": "0x5",
        "flags_string": "R X",
        "alignment": "0x1000",
    },
    "1": {
        "type_name": "PT_LOAD",
        "type": "0x1",
        "offset": "0x1020",
        "virtual_address": "0x403000",
        "physical_address": "0x403000",
        "file_size": "0x4",
        "memory_size": "0x24",
        "flags": "0x6",
        "flags_string": "R W",
        "alignment": "0x1000",
    },
}


def normalize(value):
    return " ".join(value.strip().split())


def parse_output(path):
    headings = {}
    current_heading = None
    current_entry = None

    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        for raw_line in handle:
            line = raw_line.rstrip("\n")
            if line.startswith("==================== "):
                current_heading = line.strip("= ")
                headings.setdefault(current_heading, {"fields": {}, "entries": []})
                current_entry = None
                continue

            if line.startswith("-- ") and line.endswith(" --"):
                if current_heading is None:
                    raise AssertionError(f"entry found before heading: {line}")
                current_entry = {}
                headings[current_heading]["entries"].append(current_entry)
                continue

            if not line.startswith("  ") or ":" not in line:
                continue

            key, value = line.split(":", 1)
            target = current_entry if current_entry is not None else headings[current_heading]["fields"]
            target[key.strip()] = normalize(value)

    return headings


def require_equal(actual, expected, description):
    if actual != expected:
        raise AssertionError(
            f"{description} mismatch:\nexpected: {expected!r}\nactual:   {actual!r}"
        )


def require_record(actual_records, key_field, record_key, expected_fields, description):
    for record in actual_records:
        if record.get(key_field) == record_key:
            for field, expected in expected_fields.items():
                require_equal(record.get(field), expected, f"{description} {record_key} {field}")
            return record
    raise AssertionError(f"missing {description} record for {record_key!r}")


def check_counts(data):
    all_fields = {}
    for heading_data in data.values():
        all_fields.update(heading_data["fields"])

    for field, expected in EXPECTED_MAP_COUNTS.items():
        require_equal(all_fields.get(field), expected, field)


def check_elf_output_sections(data):
    sections = data["ELF Output Sections"]["entries"]
    for section_name, expected in EXPECTED_OUTPUT_SECTIONS.items():
        require_record(sections, "name", section_name, expected, "ELF output section")


def check_map_output_sections(data):
    sections = data["Map Output Sections"]["entries"]
    for section_name, expected in EXPECTED_OUTPUT_SECTIONS.items():
        expected_map_fields = {
            "output_section_name": section_name,
            "virtual_address": expected["virtual_address"],
            "output_section_offset": expected["output_section_offset"],
            "physical_address": expected["virtual_address"],
            "output_section_alignment": expected["output_section_alignment"],
            "output_section_size": expected["output_section_size"],
            "output_section_type": expected["output_section_type"],
            "output_section_type_name": expected["output_section_type_name"],
            "output_section_permissions": expected["output_section_permissions"],
            "output_section_permission_flags": expected[
                "output_section_permission_flags"
            ],
            "output_elf_section_id": expected["index"],
            "entry_size": expected["entry_size"],
            "link_index": expected["link_index"],
            "section_info": expected["section_info"],
        }
        require_record(
            sections,
            "output_section_name",
            section_name,
            expected_map_fields,
            "map output section",
        )


def check_symbols(data):
    symbols = data["ELF Symbols"]["entries"]
    for symbol_name, expected in EXPECTED_SYMBOLS.items():
        require_record(symbols, "name", symbol_name, expected, "ELF symbol")


def check_program_headers(data):
    program_headers = data["ELF Program Headers"]["entries"]
    for header_index, expected in EXPECTED_PROGRAM_HEADERS.items():
        require_record(
            program_headers,
            "index",
            header_index,
            expected,
            "ELF program header",
        )


def main():
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} <mode> <dmfx-query-output>")

    mode = sys.argv[1]
    data = parse_output(sys.argv[2])

    if mode == "counts":
        check_counts(data)
    elif mode == "sections":
        check_elf_output_sections(data)
    elif mode == "map-sections":
        check_map_output_sections(data)
    elif mode == "symbols":
        check_symbols(data)
    elif mode == "program-headers":
        check_program_headers(data)
    elif mode == "all":
        check_counts(data)
        check_elf_output_sections(data)
        check_map_output_sections(data)
        check_symbols(data)
        check_program_headers(data)
    else:
        raise SystemExit(f"unknown mode: {mode}")


if __name__ == "__main__":
    main()
