#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

# Validate DMFX bitsery maps against schema invariants, text maps,
# ELF metadata, and optional reproducer inputs.

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import re
import struct
from types import SimpleNamespace
from pathlib import Path


# ELF section type names as they appear in text maps and ELF reader output.
ELF_SECTION_TYPES = {
    "SHT_NULL": 0,
    "SHT_PROGBITS": 1,
    "SHT_SYMTAB": 2,
    "SHT_STRTAB": 3,
    "SHT_RELA": 4,
    "SHT_HASH": 5,
    "SHT_DYNAMIC": 6,
    "SHT_NOTE": 7,
    "SHT_NOBITS": 8,
    "SHT_REL": 9,
    "SHT_SHLIB": 10,
    "SHT_DYNSYM": 11,
    "SHT_RISCV_ATTRIBUTES": 0x70000003,
    "SHT_HEXAGON_ATTRIBUTES": 0x70000003,
}

# ELF section flag names accepted by the text-map parser.
ELF_SECTION_FLAGS = {
    "SHF_WRITE": 0x1,
    "SHF_ALLOC": 0x2,
    "SHF_EXECINSTR": 0x4,
    "SHF_MERGE": 0x10,
    "SHF_STRINGS": 0x20,
    "SHF_INFO_LINK": 0x40,
    "SHF_LINK_ORDER": 0x80,
    "SHF_OS_NONCONFORMING": 0x100,
    "SHF_GROUP": 0x200,
    "SHF_TLS": 0x400,
    "SHF_COMPRESSED": 0x800,
    "SHF_HEX_GPREL": 0x10000000,
    "SHF_EXCLUDE": 0x80000000,
}

# DMFX records only the W/A/X bits for input-section flags today.
RECORDED_SECTION_FLAGS_MASK = 0x7


@dataclass
class TextOutputSection:
    # Parsed output-section row from the text linker map.
    line: int
    name: str
    virtual_address: int
    size: int
    offset: int
    physical_address: int | None
    alignment: int
    flags: int
    section_type: int
    has_lma: bool


@dataclass
class TextInputSection:
    # Parsed input-section row plus any symbol rows nested under it.
    line: int
    output_section_id: int
    name: str
    address: int | None
    size: int
    owner_member: str
    owner_archive: str
    section_type: int
    flags: int
    alignment: int
    is_garbage_collected: bool
    symbols: list[tuple[int, str]] = field(default_factory=list)


@dataclass
class TextPadding:
    # Parsed padding or alignment-padding row from the text linker map.
    line: int
    output_section_id: int
    address: int
    size: int
    fill_value: int
    is_alignment: bool


@dataclass
class ParsedTextMap:
    # Normalized text-map data used by the cross-check validators.
    output_sections: list[TextOutputSection]
    input_sections: list[TextInputSection]
    paddings: list[TextPadding]


def string_at(map_file, string_id, field_name):
    # Resolve a string-table reference and fail with the field name on bad IDs.
    if string_id >= len(map_file.strings):
        raise AssertionError(
            f"{field_name} string id {string_id} is outside string table "
            f"size {len(map_file.strings)}"
        )
    return map_file.strings[string_id]


def require_index(index, size, field_name):
    # Shared bounds check for all record-to-record references.
    if index >= size:
        raise AssertionError(f"{field_name} index {index} is outside size {size}")


def archive_pair_pattern(archive_name, member_name):
    # Match the linker map's archive(member) spelling without partial matches.
    return re.compile(
        rf"(?<![\w./-]){re.escape(archive_name)}\({re.escape(member_name)}\)"
    )


def looks_like_archive_name(name):
    # Accept regular archives plus compiler runtime pseudo-archives.
    return name.endswith(".a") or ".a/" in name or name in {"c", "gcc"}


def parse_int(value):
    # int(..., 0) accepts both decimal and 0x-prefixed values.
    return int(value, 0)


def parse_flags(value):
    # Convert pipe-separated ELF flag names from text maps to a bitmask.
    if value == "NONE":
        return 0
    flags = 0
    for part in value.split("|"):
        if part not in ELF_SECTION_FLAGS:
            raise AssertionError(f"unknown ELF section flag {part!r}")
        flags |= ELF_SECTION_FLAGS[part]
    return flags


def split_owner(owner):
    # Text maps spell archive members as archive(member); plain objects have no archive.
    if "(" in owner and owner.endswith(")"):
        archive, member = owner[:-1].split("(", 1)
        return member, archive
    return owner, ""


def parse_text_map(text_map):
    # Extract only the text-map records needed to cross-check binary-map data.
    output_re = re.compile(
        r"^(?P<name>\S+)\t(?P<vma>0x[0-9a-fA-F]+)\t"
        r"(?P<size>0x[0-9a-fA-F]+) # Offset: (?P<offset>0x[0-9a-fA-F]+)"
        r"(?:, LMA: (?P<lma>0x[0-9a-fA-F]+))?, Alignment: "
        r"(?P<align>0x[0-9a-fA-F]+), Flags: (?P<flags>.*?), "
        r"Type: (?P<type>\S+)(?:, Memory :.*)?$"
    )
    input_re = re.compile(
        r"^(?P<comment># )?(?P<name>\S+)\t(?P<addr>0x[0-9a-fA-F]+|<GC>)\t"
        r"(?P<size>0x[0-9a-fA-F]+)\t(?P<owner>.*?)\t#"
        r"(?P<type>[^,]+),(?P<flags>[^,]+),(?P<align>\d+)\s*$"
    )
    padding_re = re.compile(
        r"^(?P<kind>PADDING(?:_ALIGNMENT)?)\t(?P<addr>0x[0-9a-fA-F]+)\t"
        r"(?P<size>0x[0-9a-fA-F]+)\t(?P<fill>0x[0-9a-fA-F]+)\s*$"
    )
    symbol_re = re.compile(r"^\t(?P<value>0x[0-9a-fA-F]+)\t\t(?P<name>.+?)\s*$")

    output_sections = []
    input_sections = []
    paddings = []
    current_output_section_id = 0
    current_input_section = None

    for line_number, line in enumerate(text_map.splitlines(), 1):
        # Output rows establish the section context for following inputs/padding.
        output_match = output_re.match(line)
        if output_match:
            groups = output_match.groupdict()
            section_type = ELF_SECTION_TYPES.get(groups["type"])
            if section_type is None:
                raise AssertionError(
                    f"unknown output section type {groups['type']!r} at line {line_number}"
                )
            current_output_section_id = len(output_sections) + 1
            current_input_section = None
            output_sections.append(TextOutputSection(
                line=line_number,
                name=groups["name"],
                virtual_address=parse_int(groups["vma"]),
                size=parse_int(groups["size"]),
                offset=parse_int(groups["offset"]),
                physical_address=parse_int(groups["lma"]) if groups["lma"] else None,
                alignment=parse_int(groups["align"]),
                flags=parse_flags(groups["flags"]),
                section_type=section_type,
                has_lma=groups["lma"] is not None,
            ))
            continue

        # Input rows belong to the current output section; <GC> marks discards.
        input_match = input_re.match(line)
        if input_match:
            groups = input_match.groupdict()
            section_type = ELF_SECTION_TYPES.get(groups["type"], 0)
            member, archive = split_owner(groups["owner"])
            current_input_section = TextInputSection(
                line=line_number,
                output_section_id=current_output_section_id,
                name=groups["name"],
                address=None if groups["addr"] == "<GC>" else parse_int(groups["addr"]),
                size=parse_int(groups["size"]),
                owner_member=member,
                owner_archive=archive,
                section_type=section_type,
                flags=parse_flags(groups["flags"]),
                alignment=int(groups["align"]),
                is_garbage_collected=groups["addr"] == "<GC>",
            )
            input_sections.append(current_input_section)
            continue

        # Padding records use absolute addresses but still belong to current output.
        padding_match = padding_re.match(line)
        if padding_match:
            groups = padding_match.groupdict()
            paddings.append(TextPadding(
                line=line_number,
                output_section_id=current_output_section_id,
                address=parse_int(groups["addr"]),
                size=parse_int(groups["size"]),
                fill_value=parse_int(groups["fill"]),
                is_alignment=groups["kind"] == "PADDING_ALIGNMENT",
            ))
            continue

        # Indented symbol rows are attached to the most recent input section.
        symbol_match = symbol_re.match(line)
        if symbol_match and current_input_section:
            current_input_section.symbols.append(
                (parse_int(symbol_match.group("value")), symbol_match.group("name"))
            )

    return ParsedTextMap(output_sections, input_sections, paddings)


def assert_equal(actual, expected, field_name):
    # Use one error format so failures are easy to scan in lit output.
    if actual != expected:
        raise AssertionError(f"{field_name}: {actual!r} != {expected!r}")


def assert_default_record(record, fields, record_name):
    # Check sentinel/default records without requiring every schema field here.
    for field_name, expected in fields.items():
        actual = getattr(record, field_name)
        if actual != expected:
            raise AssertionError(
                f"{record_name}.{field_name}: {actual!r} != expected default {expected!r}"
            )


def input_file_names(map_file, input_file_id):
    # Resolve both name columns from the input table for diagnostics/matching.
    input_file = map_file.inputTableRecords[input_file_id]
    return (
        string_at(map_file, input_file.member_or_object_file_id,
                  f"inputTableRecords[{input_file_id}].member_or_object_file_id"),
        string_at(map_file, input_file.archive_file_entry_id,
                  f"inputTableRecords[{input_file_id}].archive_file_entry_id"),
    )


def text_input_key(section):
    # Key used to match a parsed text-map input section to a DMFX record.
    return (
        section.name,
        section.owner_member,
        section.owner_archive,
        section.size,
        section.flags & RECORDED_SECTION_FLAGS_MASK,
        section.alignment,
        section.is_garbage_collected,
    )


def recorded_input_key(map_file, section):
    # Binary-map equivalent of text_input_key().
    member_name, archive_name = input_file_names(map_file, section.input_file_id)
    return (
        string_at(map_file, section.input_section_id, "input section name"),
        member_name,
        archive_name,
        section.section_size,
        section.elf_section_flag & RECORDED_SECTION_FLAGS_MASK,
        section.section_alignment,
        section.discarded_kind == 1,
    )


def parse_mapping_file(reproducer_dir):
    # Map logical archive/object names from the reproducer to real files.
    mapping_path = reproducer_dir / "mapping.ini"
    if not mapping_path.exists():
        return {}, {}

    archive_files = {}
    object_files = {}
    current_section = None
    for raw_line in mapping_path.read_text(encoding="utf-8").splitlines():
        line = raw_line.strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            current_section = line[1:-1]
            continue
        if "=" not in line:
            continue
        logical, physical = line.split("=", 1)
        physical_path = reproducer_dir / physical
        if current_section == "Archive Files":
            archive_files[logical] = physical_path
        elif current_section == "Object Files":
            object_files[logical] = physical_path

    return archive_files, object_files


def read_archive_member_sizes(archive_path):
    # Input-table checks only need each archive member's byte size.
    return {name: len(data) for name, data in read_archive_members(archive_path).items()}


def read_archive_members(archive_path):
    # Minimal ar reader that handles GNU string-table member names.
    data = archive_path.read_bytes()
    if not data.startswith(b"!<arch>\n"):
        raise AssertionError(f"{archive_path} is not an ar archive")

    members = {}
    string_table = b""
    offset = 8
    while offset + 60 <= len(data):
        header = data[offset:offset + 60]
        if header[58:60] != b"`\n":
            raise AssertionError(f"invalid ar header in {archive_path} at offset {offset}")
        raw_name = header[:16].decode("utf-8", errors="replace").strip()
        size = int(header[48:58].decode("ascii").strip() or "0")
        body_offset = offset + 60

        if raw_name == "//":
            string_table = data[body_offset:body_offset + size]
        elif raw_name not in {"/", ""}:
            if raw_name.startswith("/") and raw_name[1:].isdigit() and string_table:
                name_offset = int(raw_name[1:])
                name_end = string_table.find(b"\n", name_offset)
                if name_end == -1:
                    name_end = len(string_table)
                member_name = string_table[name_offset:name_end].decode("utf-8").rstrip("/")
            else:
                member_name = raw_name.rstrip("/")
            members[member_name] = data[body_offset:body_offset + size]

        offset = body_offset + size
        if offset % 2:
            offset += 1

    return members


def parse_elf_sections(data, source_name):
    # Lightweight ELF section parser used for reproducer object validation.
    if len(data) < 16 or data[:4] != b"\x7fELF":
        raise AssertionError(f"{source_name} is not an ELF file")
    elf_class = data[4]
    endian = data[5]
    if endian == 1:
        prefix = "<"
    elif endian == 2:
        prefix = ">"
    else:
        raise AssertionError(f"{source_name} has unknown ELF endian {endian}")

    if elf_class == 1:
        header_fmt = prefix + "HHIIIIIHHHHHH"
        section_fmt = prefix + "IIIIIIIIII"
        section_fields = ("name", "type", "flags", "addr", "offset", "size",
                          "link", "info", "addralign", "entsize")
    elif elf_class == 2:
        header_fmt = prefix + "HHIQQQIHHHHHH"
        section_fmt = prefix + "IIQQQQIIQQ"
        section_fields = ("name", "type", "flags", "addr", "offset", "size",
                          "link", "info", "addralign", "entsize")
    else:
        raise AssertionError(f"{source_name} has unknown ELF class {elf_class}")

    # Read only the ELF header fields needed to locate the section table.
    header = struct.unpack_from(header_fmt, data, 16)
    e_shoff = header[5]
    e_shentsize = header[10]
    e_shnum = header[11]
    e_shstrndx = header[12]
    if e_shoff == 0 or e_shnum == 0:
        return []

    # Decode raw section headers first, then resolve their names via shstrtab.
    raw_sections = []
    for index in range(e_shnum):
        offset = e_shoff + index * e_shentsize
        if offset + struct.calcsize(section_fmt) > len(data):
            raise AssertionError(f"{source_name} section header {index} is truncated")
        values = struct.unpack_from(section_fmt, data, offset)
        section = dict(zip(section_fields, values))
        section["index"] = index
        raw_sections.append(section)

    # Section names are offsets into the section-header string table.
    if e_shstrndx >= len(raw_sections):
        raise AssertionError(f"{source_name} has invalid section-name string table")
    shstr = raw_sections[e_shstrndx]
    shstr_data = data[shstr["offset"]:shstr["offset"] + shstr["size"]]

    sections = []
    for section in raw_sections:
        name_offset = section["name"]
        name_end = shstr_data.find(b"\0", name_offset)
        if name_end == -1:
            name_end = len(shstr_data)
        section["name"] = shstr_data[name_offset:name_end].decode("utf-8", errors="replace")
        sections.append(section)
    return sections


def load_input_object_sections(reproducer_dir):
    # Load sections from reproducer objects and archive members when available.
    if reproducer_dir is None:
        return {}
    # mapping.ini tells us which logical map names correspond to materialized files.
    archive_files, object_files = parse_mapping_file(reproducer_dir)
    sections_by_file = {}

    for object_name, object_path in object_files.items():
        if object_path.exists():
            sections_by_file[(object_name, "")] = parse_elf_sections(
                object_path.read_bytes(), str(object_path))

    for archive_name, archive_path in archive_files.items():
        if not archive_path.exists():
            continue
        for member_name, member_data in read_archive_members(archive_path).items():
            sections_by_file[(member_name, archive_name)] = parse_elf_sections(
                member_data, f"{archive_path}({member_name})")

    return sections_by_file


def expected_output_section_ids_for_segment(program_header, elf_sections, elf_to_output_id):
    # Match ELF sections to the program header range that should contain them.
    expected = []
    for elf_section in elf_sections:
        output_id = elf_to_output_id.get(elf_section.index)
        if output_id is None or elf_section.output_section_size == 0:
            continue

        section_start = elf_section.virtual_address
        section_end = section_start + elf_section.output_section_size
        segment_start = program_header.virtual_address
        segment_end = segment_start + program_header.memory_size
        file_start = elf_section.output_section_offset
        file_end = file_start + elf_section.output_section_size
        segment_file_start = program_header.offset
        segment_file_end = segment_file_start + program_header.file_size

        # PT_LOAD/PT_TLS membership is address-based; other headers use file ranges.
        if program_header.type == 1:
            if (elf_section.output_section_permissions & ELF_SECTION_FLAGS["SHF_ALLOC"] and
                    section_start >= segment_start and section_end <= segment_end):
                expected.append(output_id)
        elif program_header.type == 7:
            if (elf_section.output_section_permissions & ELF_SECTION_FLAGS["SHF_TLS"] and
                    section_start >= segment_start and section_end <= segment_end):
                expected.append(output_id)
        elif file_start >= segment_file_start and file_end <= segment_file_end:
            expected.append(output_id)

    return expected


def recorded_input_section_type(elf_section_type):
    # The plugin records only the section type subset the UI consumes.
    return elf_section_type if elf_section_type in {0, 1, 7, 8} else 0


def find_input_object_section(input_object_sections, member_name, archive_name,
                              section_name, section):
    # Fall back to object-file metadata for sections missing from text maps.
    matches = []
    for object_section in input_object_sections.get((member_name, archive_name), []):
        if object_section["name"] != section_name:
            continue
        if object_section["size"] != section.section_size:
            continue
        if recorded_input_section_type(object_section["type"]) != section.elf_section_type:
            continue
        if (object_section["flags"] & RECORDED_SECTION_FLAGS_MASK) != section.elf_section_flag:
            continue
        if object_section["addralign"] != section.section_alignment:
            continue
        if object_section["entsize"] != section.entry_size:
            continue
        matches.append(object_section)
    return matches[0] if matches else None


def validate_string_and_record_indices(map_file):
    # Validate string-table and vector-index references before deeper checks.
    if not map_file.strings or map_file.strings[0] != "":
        raise AssertionError("string table entry 0 must be the empty sentinel")

    for index, section in enumerate(map_file.outputSections):
        string_at(map_file, section.output_section_name_id,
                  f"outputSections[{index}].output_section_name_id")
        for field in ("memory_region_vma_id", "memory_region_lma_id"):
            region_id = getattr(section, field)
            if region_id:
                require_index(region_id, len(map_file.memoryRegions),
                              f"outputSections[{index}].{field}")
        assert_equal(section.has_region, section.memory_region_vma_id != 0,
                     f"outputSections[{index}].has_region")
        assert_equal(section.has_lma_region, section.memory_region_lma_id != 0,
                     f"outputSections[{index}].has_lma_region")
        for segment_id in section.segment_id:
            require_index(segment_id, len(map_file.segments),
                          f"outputSections[{index}].segment_id")

    for index, region in enumerate(map_file.memoryRegions):
        for field in ("memory_region_name_id", "attributes_id"):
            string_at(map_file, getattr(region, field),
                      f"memoryRegions[{index}].{field}")
        if index == 0:
            assert_default_record(region, {
                "memory_region_name_id": 0, "origin": 0,
                "length": 0, "attributes_id": 0,
            }, "memoryRegions[0]")

    for index, segment in enumerate(map_file.segments):
        string_at(map_file, segment.segment_name_id,
                  f"segments[{index}].segment_name_id")
        for output_section_id in segment.output_section_id:
            require_index(output_section_id, len(map_file.outputSections),
                          f"segments[{index}].output_section_id")

    # Input table entry 0 is the empty sentinel; later entries are archives
    # or objects.
    for index, input_file in enumerate(map_file.inputTableRecords):
        string_at(map_file, input_file.member_or_object_file_id,
                  f"inputTableRecords[{index}].member_or_object_file_id")
        string_at(map_file, input_file.archive_file_entry_id,
                  f"inputTableRecords[{index}].archive_file_entry_id")

    # Entry 0 is the default/sentinel input-section record.
    for index, section in enumerate(map_file.inputSections):
        string_at(map_file, section.input_section_id,
                  f"inputSections[{index}].input_section_id")
        require_index(section.input_file_id, len(map_file.inputTableRecords),
                      f"inputSections[{index}].input_file_id")
        require_index(section.output_section_id, len(map_file.outputSections),
                      f"inputSections[{index}].output_section_id")

    for index, fragment in enumerate(map_file.fragments):
        require_index(fragment.fragment_owning_section_id, len(map_file.inputSections),
                      f"fragments[{index}].fragment_owning_section_id")

    for index, symbol in enumerate(map_file.resolvedSymbols):
        string_at(map_file, symbol.symbol_name_id,
                  f"resolvedSymbols[{index}].symbol_name_id")
        require_index(symbol.input_section_id, len(map_file.inputSections),
                      f"resolvedSymbols[{index}].input_section_id")
        require_index(symbol.input_file_id, len(map_file.inputTableRecords),
                      f"resolvedSymbols[{index}].input_file_id")

    for index, symbol in enumerate(map_file.commonSymbols):
        require_index(symbol.output_section_id, len(map_file.outputSections),
                      f"commonSymbols[{index}].output_section_id")
        require_index(symbol.input_file_id, len(map_file.inputTableRecords),
                      f"commonSymbols[{index}].input_file_id")
        require_index(symbol.resolved_symbol_id, len(map_file.resolvedSymbols),
                      f"commonSymbols[{index}].resolved_symbol_id")
        if symbol.common_symbol_id != index:
            raise AssertionError(
                f"commonSymbols[{index}].common_symbol_id "
                f"{symbol.common_symbol_id} does not match its record index"
            )
        # commonSymbols[0] is the empty sentinel; real records start at index 1.
        if index == 0:
            continue
        resolved_symbol = map_file.resolvedSymbols[symbol.resolved_symbol_id]
        if not resolved_symbol.is_common:
            raise AssertionError(
                f"commonSymbols[{index}].resolved_symbol_id "
                f"{symbol.resolved_symbol_id} does not point to a common symbol"
            )
        assert_equal(symbol.symbol_size, resolved_symbol.symbol_size,
                     f"commonSymbols[{index}].symbol_size")
        assert_equal(symbol.input_file_id, resolved_symbol.input_file_id,
                     f"commonSymbols[{index}].input_file_id")


def validate_input_files(map_file, text_map=None):
    # Validate archive/member semantics and reject archive-sentinel ownership.
    archive_sentinel_ids = set()

    # Input table entry 0 is the empty sentinel; later entries are archives
    # or objects.
    for index, input_file in enumerate(map_file.inputTableRecords):
        member_name = string_at(map_file, input_file.member_or_object_file_id,
                                f"inputTableRecords[{index}].member_or_object_file_id")
        archive_name = string_at(map_file, input_file.archive_file_entry_id,
                                 f"inputTableRecords[{index}].archive_file_entry_id")

        if index == 0:
            if member_name or archive_name or input_file.input_file_size:
                raise AssertionError("inputTableRecords[0] must be the empty sentinel")
            continue

        if not member_name and archive_name:
            if not looks_like_archive_name(archive_name):
                raise AssertionError(
                    f"inputTableRecords[{index}] archive sentinel points to "
                    f"non-archive string {archive_name!r}"
                )
            if input_file.input_file_size != 0:
                raise AssertionError(
                    f"inputTableRecords[{index}] archive sentinel must have size 0"
                )
            archive_sentinel_ids.add(index)
            continue

        if not member_name:
            raise AssertionError(
                f"inputTableRecords[{index}] has no object/member name"
            )

        if archive_name:
            if not looks_like_archive_name(archive_name):
                raise AssertionError(
                    f"inputTableRecords[{index}].archive_file_entry_id points "
                    f"to non-archive string {archive_name!r}"
                )
            if text_map and not archive_pair_pattern(archive_name, member_name).search(text_map):
                raise AssertionError(
                    f"inputTableRecords[{index}] pair {archive_name}({member_name}) "
                    "was not found in the text map"
                )
        elif text_map and member_name not in text_map:
            raise AssertionError(
                f"inputTableRecords[{index}] object {member_name!r} was not "
                "found in the text map"
            )

    # Ownership-bearing records must never point at archive-only sentinel rows.
    for index, section in enumerate(map_file.inputSections):
        if section.input_file_id in archive_sentinel_ids:
            raise AssertionError(
                f"inputSections[{index}].input_file_id points to archive "
                f"sentinel record {section.input_file_id}, not a member record"
            )

    for index, symbol in enumerate(map_file.resolvedSymbols):
        if symbol.input_file_id in archive_sentinel_ids:
            raise AssertionError(
                f"resolvedSymbols[{index}].input_file_id points to archive "
                f"sentinel record {symbol.input_file_id}, not a member record"
            )

    for index, symbol in enumerate(map_file.commonSymbols):
        if symbol.input_file_id in archive_sentinel_ids:
            raise AssertionError(
                f"commonSymbols[{index}].input_file_id points to archive "
                f"sentinel record {symbol.input_file_id}, not a member record"
            )


def validate_output_sections_against_elf(map_file, elf_sections):
    # Cross-check output-section addresses, sizes, flags, and ELF ids.
    elf_by_index = {section.index: section for section in elf_sections}

    for index, section in enumerate(map_file.outputSections):
        section_name = string_at(map_file, section.output_section_name_id,
                                 f"outputSections[{index}].output_section_name_id")
        # Empty synthetic/discarded output sections should not claim an ELF section.
        if section.output_section_size == 0:
            if section.output_elf_section_id != 0:
                raise AssertionError(
                    f"empty output section {section_name!r} at index {index} "
                    f"records ELF id {section.output_elf_section_id}; expected 0"
                )
            continue

        # Some non-empty linker-script buckets have no direct ELF section to compare.
        if section.output_elf_section_id == 0:
            continue

        elf_section = elf_by_index.get(section.output_elf_section_id)
        if elf_section is None:
            raise AssertionError(
                f"output section {section_name!r} references missing ELF "
                f"section id {section.output_elf_section_id}"
            )

        if section_name != elf_section.name:
            raise AssertionError(
                f"output section {section_name!r} references ELF section "
                f"{elf_section.name!r} at id {section.output_elf_section_id}"
            )
        if section.output_section_size != elf_section.output_section_size:
            raise AssertionError(
                f"output section {section_name!r} size "
                f"{section.output_section_size} != ELF size "
                f"{elf_section.output_section_size}"
            )
        # Non-allocatable ELF sections have address zero even if DMFX tracks a VMA.
        if section.output_section_permissions & ELF_SECTION_FLAGS["SHF_ALLOC"]:
            assert_equal(section.virtual_address, elf_section.virtual_address,
                         f"output section {section_name!r}.virtual_address")
        else:
            assert_equal(elf_section.virtual_address, 0,
                         f"ELF output section {section_name!r}.virtual_address")
        assert_equal(section.output_section_offset, elf_section.output_section_offset,
                     f"output section {section_name!r}.output_section_offset")
        assert_equal(section.output_section_alignment,
                     elf_section.output_section_alignment,
                     f"output section {section_name!r}.output_section_alignment")
        assert_equal(section.output_section_type, elf_section.output_section_type,
                     f"output section {section_name!r}.output_section_type")
        assert_equal(section.output_section_permissions,
                     elf_section.output_section_permissions,
                     f"output section {section_name!r}.output_section_permissions")


def validate_output_sections_against_text_map(map_file, text_map):
    # Ensure output sections match the text linker map, plus sentinel entry 0.
    assert_equal(
        len(map_file.outputSections),
        len(text_map.output_sections) + 1,
        "output section count including sentinel",
    )

    sentinel = map_file.outputSections[0]
    assert_default_record(sentinel, {
        "output_section_name_id": 0,
        "virtual_address": 0,
        "output_section_offset": 0,
        "physical_address": 0,
        "output_section_alignment": 0,
        "output_section_size": 0,
        "output_section_type": 0,
        "output_section_permissions": 0,
        "has_alignment": False,
        "has_sub_alignment": False,
        "has_plugin": False,
        "has_region": False,
        "has_lma_region": False,
        "has_phdrs": False,
        "has_fill_expr": False,
        "user_lma": 0,
        "user_vma": 0,
        "user_alignment": 0,
        "sub_alignment": 0,
        "fill_expr": 0,
        "PHDRS": [],
        "rule_id": [],
        "output_elf_section_id": 0,
        "entry_size": 0,
        "segment_id": [],
        "unmatched_count": 0,
        "link_index": 0,
        "section_info": 0,
        "memory_region_vma_id": 0,
        "memory_region_lma_id": 0,
    }, "outputSections[0]")

    for index, expected in enumerate(text_map.output_sections, 1):
        section = map_file.outputSections[index]
        section_name = string_at(map_file, section.output_section_name_id,
                                 f"outputSections[{index}].output_section_name_id")
        prefix = f"outputSections[{index}] {section_name!r}"
        assert_equal(section_name, expected.name, f"{prefix}.name from text line {expected.line}")
        assert_equal(section.output_section_size, expected.size, f"{prefix}.output_section_size")
        assert_equal(section.output_section_offset, expected.offset, f"{prefix}.output_section_offset")
        assert_equal(section.output_section_alignment, expected.alignment,
                     f"{prefix}.output_section_alignment")
        assert_equal(section.output_section_type, expected.section_type,
                     f"{prefix}.output_section_type")
        assert_equal(section.output_section_permissions, expected.flags,
                     f"{prefix}.output_section_permissions")
        assert_equal(section.has_flag, True, f"{prefix}.has_flag")
        assert_equal(section.has_vma, True, f"{prefix}.has_vma")
        assert_equal(section.has_lma, expected.has_lma, f"{prefix}.has_lma")
        assert_equal(section.has_alignment, section.output_section_alignment != 0,
                     f"{prefix}.has_alignment")
        assert_equal(section.virtual_address, expected.virtual_address,
                     f"{prefix}.virtual_address")
        if expected.has_lma:
            assert_equal(section.physical_address, expected.physical_address,
                         f"{prefix}.physical_address")
        else:
            assert_equal(section.physical_address, 0, f"{prefix}.physical_address")

        assert_default_record(section, {
            "has_sub_alignment": False,
            "has_plugin": False,
            "has_phdrs": False,
            "has_fill_expr": False,
            "user_lma": 0,
            "user_vma": 0,
            "user_alignment": 0,
            "sub_alignment": 0,
            "fill_expr": 0,
            "PHDRS": [],
            "rule_id": [],
            "entry_size": 0,
            "unmatched_count": 0,
            "link_index": 0,
            "section_info": 0,
        }, prefix)
        if getattr(section.section_desc_type, "name", None) != "DEFAULT_TYPE":
            raise AssertionError(f"{prefix}.section_desc_type is not DEFAULT_TYPE")
        if getattr(section.constraint, "name", None) != "NO_CONSTRAINT":
            raise AssertionError(f"{prefix}.constraint is not NO_CONSTRAINT")


def validate_segments_against_elf(map_file, elf_sections, program_headers):
    # Compare segment records with ELF program headers and their section lists.
    assert_equal(len(map_file.segments), len(program_headers), "segment count")
    # Translate ELF section indexes back to DMFX output-section ids.
    elf_to_output_id = {
        section.output_elf_section_id: index
        for index, section in enumerate(map_file.outputSections)
        if section.output_elf_section_id
    }

    for index, expected in enumerate(program_headers):
        segment = map_file.segments[index]
        prefix = f"segments[{index}]"
        assert_equal(string_at(map_file, segment.segment_name_id,
                               f"{prefix}.segment_name_id"), "",
                     f"{prefix}.segment_name")
        assert_equal(segment.segment_type, expected.type, f"{prefix}.segment_type")
        assert_equal(segment.virtual_address, expected.virtual_address,
                     f"{prefix}.virtual_address")
        assert_equal(segment.physical_address, expected.physical_address,
                     f"{prefix}.physical_address")
        assert_equal(segment.segment_offset, expected.offset, f"{prefix}.segment_offset")
        assert_equal(segment.segment_permissions, expected.flags,
                     f"{prefix}.segment_permissions")
        assert_equal(segment.segment_file_size, expected.file_size,
                     f"{prefix}.segment_file_size")
        assert_equal(segment.segment_memory_size, expected.memory_size,
                     f"{prefix}.segment_memory_size")
        assert_equal(segment.segment_alignment, expected.alignment,
                     f"{prefix}.segment_alignment")

        # Recompute section membership from ELF ranges and check reciprocal links.
        expected_output_ids = expected_output_section_ids_for_segment(
            expected, elf_sections, elf_to_output_id)
        assert_equal(segment.output_section_id, expected_output_ids,
                     f"{prefix}.output_section_id")
        for output_section_id in segment.output_section_id:
            output_section = map_file.outputSections[output_section_id]
            if index not in output_section.segment_id:
                raise AssertionError(
                    f"outputSections[{output_section_id}].segment_id missing reciprocal {index}"
                )


def validate_paddings_against_text_map(map_file, text_map):
    # Verify each recorded padding range corresponds to text-map padding.
    assert_equal(len(map_file.outputSectionPaddings), len(text_map.paddings),
                 "output section padding count")
    # Padding stores offsets relative to its owning output-section base address.
    for index, (padding, expected) in enumerate(
            zip(map_file.outputSectionPaddings, text_map.paddings)):
        output_section = map_file.outputSections[padding.output_section_id]
        section_name = string_at(map_file, output_section.output_section_name_id,
                                 f"outputSections[{padding.output_section_id}].name")
        section_base = output_section.virtual_address
        prefix = f"outputSectionPaddings[{index}] in {section_name!r}"
        assert_equal(padding.output_section_id, expected.output_section_id,
                     f"{prefix}.output_section_id")
        assert_equal(padding.start_offset, expected.address - section_base,
                     f"{prefix}.start_offset")
        assert_equal(padding.end_offset, expected.address - section_base + expected.size,
                     f"{prefix}.end_offset")
        assert_equal(padding.fill_value, expected.fill_value, f"{prefix}.fill_value")
        assert_equal(padding.is_alignment, expected.is_alignment, f"{prefix}.is_alignment")


def validate_input_files_against_reproducer(map_file, reproducer_dir):
    # Use reproducer files to verify object/archive file sizes when possible.
    if reproducer_dir is None:
        return
    archive_files, object_files = parse_mapping_file(reproducer_dir)
    archive_member_sizes = {}

    for archive_name, archive_path in archive_files.items():
        if not archive_path.exists():
            raise AssertionError(f"archive path from mapping.ini does not exist: {archive_path}")
        archive_member_sizes[archive_name] = read_archive_member_sizes(archive_path)

    for index, input_file in enumerate(map_file.inputTableRecords):
        member_name = string_at(map_file, input_file.member_or_object_file_id,
                                f"inputTableRecords[{index}].member_or_object_file_id")
        archive_name = string_at(map_file, input_file.archive_file_entry_id,
                                 f"inputTableRecords[{index}].archive_file_entry_id")
        if index == 0 or (archive_name and not member_name):
            continue
        if archive_name:
            expected_size = archive_member_sizes.get(archive_name, {}).get(member_name)
            if expected_size is None:
                raise AssertionError(
                    f"inputTableRecords[{index}] member {archive_name}({member_name}) "
                    "not found in mapped archive"
                )
        else:
            object_path = object_files.get(member_name)
            if object_path is None:
                continue
            if not object_path.exists():
                raise AssertionError(f"object path from mapping.ini does not exist: {object_path}")
            expected_size = object_path.stat().st_size
        assert_equal(input_file.input_file_size, expected_size,
                     f"inputTableRecords[{index}].input_file_size")


def validate_input_sections_against_text_map(map_file, text_map, input_object_sections=None):
    # Compare binary input sections against text-map rows and object metadata.
    input_object_sections = input_object_sections or {}
    # Build exact, address-only, and aggregate indexes for robust text-map matching.
    text_by_key = defaultdict(list)
    text_by_exact = defaultdict(list)
    text_aggregate = defaultdict(lambda: {
        "size": 0,
        "types": set(),
        "output_section_ids": set(),
        "lines": [],
    })
    text_symbol_names = set()
    for section in text_map.input_sections:
        text_by_key[text_input_key(section)].append(section)
        text_by_exact[(section.name, section.owner_member, section.owner_archive,
                       section.size, section.address)].append(section)
        aggregate_key = (
            section.name,
            section.owner_member,
            section.owner_archive,
            section.flags & RECORDED_SECTION_FLAGS_MASK,
            section.alignment,
            section.is_garbage_collected,
        )
        text_aggregate[aggregate_key]["size"] += section.size
        text_aggregate[aggregate_key]["types"].add(section.section_type)
        text_aggregate[aggregate_key]["output_section_ids"].add(section.output_section_id)
        text_aggregate[aggregate_key]["lines"].append(section.line)
        for _, symbol_name in section.symbols:
            text_symbol_names.add(symbol_name)

    for index, section in enumerate(map_file.inputSections):
        prefix = f"inputSections[{index}]"
        if index == 0:
            assert_default_record(section, {
                "input_section_id": 0,
                "virtual_address": 0,
                "physical_address": 0,
                "section_offset": 0,
                "section_size": 0,
                "input_file_id": 0,
                "elf_section_type": 0,
                "elf_section_flag": 0,
                "section_alignment": 0,
                "discarded_kind": 0,
                "section_origin_kind": 0,
                "entry_size": 0,
                "output_section_id": 0,
                "link_index": 0,
                "section_info": 0,
                "linker_script_rule_id": 0,
            }, prefix)
            continue

        assert_default_record(section, {
            "section_origin_kind": 3,
            "link_index": 0,
            "section_info": 0,
            "linker_script_rule_id": 0,
        }, prefix)

        if section.discarded_kind not in {0, 1, 2}:
            raise AssertionError(f"{prefix}.discarded_kind invalid: {section.discarded_kind}")

        section_name = string_at(map_file, section.input_section_id,
                                 f"{prefix}.input_section_id")
        output_section = map_file.outputSections[section.output_section_id]
        output_section_name = string_at(map_file, output_section.output_section_name_id,
                                        f"outputSections[{section.output_section_id}].name")
        if section.output_section_id:
            if section.output_section_id >= len(map_file.outputSections):
                raise AssertionError(f"{prefix}.output_section_id out of range")
            if section.elf_section_flag & ELF_SECTION_FLAGS["SHF_ALLOC"]:
                assert_equal(section.virtual_address,
                             output_section.virtual_address + section.section_offset,
                             f"{prefix}.virtual_address from output section offset")
                assert_equal(section.physical_address,
                             output_section.physical_address + section.section_offset,
                             f"{prefix}.physical_address from output section offset")

        # Prefer the fully-qualified text-map row when it is present.
        key = recorded_input_key(map_file, section)
        exact_matches = text_by_key.get(key, [])
        if exact_matches:
            expected = exact_matches.pop(0)
            if section.discarded_kind == 0 and expected.address is not None:
                assert_equal(section.virtual_address, expected.address,
                             f"{prefix}.virtual_address from text map line {expected.line}")
                if section.output_section_id:
                    assert_equal(section.output_section_id, expected.output_section_id,
                                 f"{prefix}.output_section_id from text map line {expected.line}")
            assert_equal(section.elf_section_type, expected.section_type,
                         f"{prefix}.elf_section_type from text map line {expected.line}")
        # Coalesced linker-map rows may require address, aggregate, or ELF fallbacks.
        elif section.discarded_kind == 0 and section.output_section_id and section.section_size:
            fallback_matches = text_by_exact.get(
                (section_name, key[1], key[2], section.section_size, section.virtual_address), [])
            aggregate_key = (key[0], key[1], key[2], key[4], key[5], key[6])
            aggregate = text_aggregate.get(aggregate_key)
            if fallback_matches:
                pass
            elif aggregate and aggregate["size"] == section.section_size:
                if len(aggregate["types"]) == 1:
                    assert_equal(section.elf_section_type, next(iter(aggregate["types"])),
                                 f"{prefix}.elf_section_type from aggregate text map")
                if len(aggregate["output_section_ids"]) == 1:
                    assert_equal(section.output_section_id,
                                 next(iter(aggregate["output_section_ids"])),
                                 f"{prefix}.output_section_id from aggregate text map")
            elif find_input_object_section(input_object_sections, key[1], key[2],
                                           section_name, section):
                pass
            else:
                raise AssertionError(
                    f"{prefix} {section_name!r} from {key[2]}({key[1]}) in "
                    f"{output_section_name!r} was not found in the text map"
                )

    return text_symbol_names


def validate_fragments(map_file):
    # Fragment sizes should add up to their owning input-section size.
    fragment_sizes = Counter()
    for index, fragment in enumerate(map_file.fragments):
        prefix = f"fragments[{index}]"
        assert_equal(fragment.fragment_type, 0, f"{prefix}.fragment_type")
        if index == 0:
            assert_default_record(fragment, {
                "fragment_size": 0,
                "fragment_owning_section_id": 0,
            }, prefix)
            continue
        fragment_sizes[fragment.fragment_owning_section_id] += fragment.fragment_size

    for input_section_id, fragment_size in fragment_sizes.items():
        section = map_file.inputSections[input_section_id]
        assert_equal(fragment_size, section.section_size,
                     f"fragment sizes for inputSections[{input_section_id}]")


def plugin_binding_from_elf_binding(binding):
    # ELD plugin Symbol::Binding uses Global=0, Weak=1, Local=2, while ELF
    # STB uses Local=0, Global=1, Weak=2.
    return {0: 2, 1: 0, 2: 1}.get(binding, 0)


def validate_symbols_against_elf_and_text_map(map_file, elf_symbols, text_symbol_names):
    # Symbol records should mirror ELF symbols by index and basic attributes.
    del text_symbol_names
    assert_equal(len(map_file.resolvedSymbols), len(elf_symbols), "resolved symbol count")
    for index, (symbol, expected) in enumerate(zip(map_file.resolvedSymbols, elf_symbols)):
        prefix = f"resolvedSymbols[{index}]"
        # The first resolved symbol mirrors the ELF null symbol.
        if index == 0:
            assert_default_record(symbol, {
                "symbol_name_id": 0,
                "symbol_value": 0,
                "input_section_id": 0,
                "symbol_size": 0,
                "input_file_id": 0,
                "symbol_binding": 0,
                "is_common": False,
                "is_no_type": False,
                "is_object_type": False,
                "is_function_type": False,
                "is_section_type": False,
                "is_file_type": False,
            }, prefix)
            assert_equal(expected.index, 0, "ELF null symbol index")
            assert_equal(expected.type, 0, "ELF null symbol type")
            continue

        symbol_name = string_at(map_file, symbol.symbol_name_id,
                                f"{prefix}.symbol_name_id")
        expected_name = expected.name
        if expected.type == 3 and expected.name == "" and expected.section_name != "Undefined":
            expected_name = expected.section_name
            if expected_name == "Absolute":
                expected_name = symbol_name

        assert_equal(symbol_name, expected_name, f"{prefix}.symbol_name")
        assert_equal(symbol.symbol_value, expected.value, f"{prefix}.symbol_value")
        assert_equal(symbol.symbol_size, expected.size, f"{prefix}.symbol_size")
        if hasattr(expected, "binding"):
            assert_equal(symbol.symbol_binding, plugin_binding_from_elf_binding(expected.binding),
                         f"{prefix}.symbol_binding")
        assert_equal(symbol.is_no_type, expected.type == 0, f"{prefix}.is_no_type")
        assert_equal(symbol.is_object_type, expected.type == 1, f"{prefix}.is_object_type")
        assert_equal(symbol.is_function_type, expected.type == 2, f"{prefix}.is_function_type")
        assert_equal(symbol.is_section_type, expected.type == 3, f"{prefix}.is_section_type")
        assert_equal(symbol.is_file_type, expected.type == 4, f"{prefix}.is_file_type")

        input_section = map_file.inputSections[symbol.input_section_id]
        if symbol.input_file_id != input_section.input_file_id:
            raise AssertionError(
                f"{prefix}.input_file_id {symbol.input_file_id} does not match "
                f"inputSections[{symbol.input_section_id}].input_file_id "
                f"{input_section.input_file_id}"
            )

def validate_text_symbols_against_recorded_symbols(map_file, text_map):
    # Every symbol printed in the text map should appear in resolvedSymbols.
    recorded_symbols = {
        (string_at(map_file, symbol.symbol_name_id,
                   f"resolvedSymbols[{index}].symbol_name_id"), symbol.symbol_value)
        for index, symbol in enumerate(map_file.resolvedSymbols)
    }
    for section in text_map.input_sections:
        for value, symbol_name in section.symbols:
            if (symbol_name, value) not in recorded_symbols:
                raise AssertionError(
                    f"text map line {section.line} symbol {symbol_name!r} at "
                    f"0x{value:x} was not found in resolvedSymbols"
                )


def validate_elf_type_tables(map_file):
    # Ensure the lookup tables contain the values used by DMFX displays.
    expected_section_types = {
        0: "SHT_NULL",
        1: "SHT_PROGBITS",
        2: "SHT_SYMTAB",
        3: "SHT_STRTAB",
        4: "SHT_RELA",
        5: "SHT_HASH",
        6: "SHT_DYNAMIC",
        7: "SHT_NOTE",
        8: "SHT_NOBITS",
        9: "SHT_REL",
        10: "SHT_SHLIB",
        11: "SHT_DYNSYM",
        12: "SHT_NUM",
        0x70000000: "SHT_LOPROC",
        0x7fffffff: "SHT_HIPROC",
        0x80000000: "SHT_LOUSER",
        0xffffffff: "SHT_HIUSER",
    }
    expected_segment_types = {
        0: "PT_NULL",
        1: "PT_LOAD",
        2: "PT_DYNAMIC",
        3: "PT_INTERP",
        4: "PT_NOTE",
        5: "PT_SHLIB",
        6: "PT_PHDR",
        7: "PT_TLS",
        8: "PT_NUM",
        0x60000000: "PT_LOOS",
        0x6474e550: "PT_GNU_EH_FRAME",
        0x6474e551: "PT_GNU_STACK",
        0x6474e552: "PT_GNU_RELRO",
        0x6ffffffa: "PT_SUNWBSS",
        0x6ffffffb: "PT_SUNWSTACK",
        0x6fffffff: "PT_HIOS",
        0x70000000: "PT_LOPROC",
        0x7fffffff: "PT_HIPROC",
    }
    expected_section_flags = {
        0x1: "SHF_WRITE",
        0x2: "SHF_ALLOC",
        0x4: "SHF_EXECINSTR",
        0x00100000: "SHF_RELA_LIVEPATCH",
        0x00200000: "SHF_RO_AFTER_INIT",
        0xf0000000: "SHF_MASKPROC",
    }
    architecture = map_file.header.architecture_name.lower()
    if "hexagon" in architecture:
        expected_section_types[0x70000003] = "SHT_HEXAGON_ATTRIBUTES"
        expected_section_flags[0x10000000] = "SHF_HEX_GPREL"
        expected_segment_types[0x70000003] = "PT_HEXAGON_ATTRIBUTES"
    elif "riscv" in architecture:
        expected_section_types[0x70000003] = "SHT_RISCV_ATTRIBUTES"
        expected_segment_types[0x70000003] = "PT_RISCV_ATTRIBUTES"
    expected_segment_flags = {
        1: "PF_X",
        2: "PF_W",
        4: "PF_R",
        0x0ff00000: "PF_MASKOS",
        0xf0000000: "PF_MASKPROC",
    }

    assert_equal(dict(map_file.elfTypes.elf_section_types), expected_section_types,
                 "elfTypes.elf_section_types")
    assert_equal(dict(map_file.elfTypes.elf_segment_types), expected_segment_types,
                 "elfTypes.elf_segment_types")
    assert_equal(dict(map_file.elfTypes.elf_section_flags), expected_section_flags,
                 "elfTypes.elf_section_flags")
    assert_equal(dict(map_file.elfTypes.elf_segment_flags), expected_segment_flags,
                 "elfTypes.elf_segment_flags")


def run_self_test():
    # Exercise validator success and representative failure modes in memory.
    import DMFXPy

    def assert_raises(callback, expected_text):
        try:
            callback()
        except AssertionError as error:
            if expected_text not in str(error):
                raise AssertionError(
                    f"expected {expected_text!r} in {str(error)!r}"
                ) from error
            return
        raise AssertionError(f"expected failure containing {expected_text!r}")

    map_file = DMFXPy.MapFile()
    map_file.strings = [
        "",
        "app/libapp.a",
        "main.c.obj",
        ".text.main",
        "text",
        "LOAD",
        "_start",
    ]

    # A valid archive member uses two input-table records: one archive sentinel
    # for the `.a` file, followed by the actual member/object record.
    archive_sentinel = DMFXPy.InputTable()
    archive_sentinel.archive_file_entry_id = 1
    member = DMFXPy.InputTable()
    member.member_or_object_file_id = 2
    member.archive_file_entry_id = 1
    member.input_file_size = 123
    map_file.inputTableRecords = [DMFXPy.InputTable(), archive_sentinel, member]

    output_section = DMFXPy.OutputSection()
    output_section.output_section_name_id = 4
    output_section.output_section_size = 4
    output_section.output_elf_section_id = 1
    map_file.outputSections = [DMFXPy.OutputSection(), output_section]

    segment = DMFXPy.Segment()
    segment.segment_name_id = 5
    segment.output_section_id = [1]
    map_file.segments = [segment]
    output_section.segment_id = [0]

    # Real input sections must point at the member/object record, not the
    # archive sentinel. The negative fixture below mutates this to catch the
    # old archive-id bug.
    input_section = DMFXPy.InputSection()
    input_section.input_section_id = 3
    input_section.input_file_id = 2
    input_section.output_section_id = 1
    map_file.inputSections = [DMFXPy.InputSection(), input_section]

    fragment = DMFXPy.Fragment()
    fragment.fragment_owning_section_id = 1
    map_file.fragments = [DMFXPy.Fragment(), fragment]

    symbol = DMFXPy.Symbol()
    symbol.symbol_name_id = 6
    symbol.input_section_id = 1
    symbol.input_file_id = 2
    symbol.is_common = True
    map_file.resolvedSymbols = [DMFXPy.Symbol(), symbol]

    # Common-symbol records follow the same ownership rule as resolved symbols:
    # input_file_id must reference the member/object record that owns the symbol.
    common_symbol = DMFXPy.CommonSymbol()
    common_symbol.common_symbol_id = 1
    common_symbol.output_section_id = 1
    common_symbol.input_file_id = 2
    common_symbol.resolved_symbol_id = 1
    map_file.commonSymbols = [DMFXPy.CommonSymbol(), common_symbol]

    validate_string_and_record_indices(map_file)
    validate_input_files(map_file, "LOAD app/libapp.a(main.c.obj)(main.c.obj)")

    memory_map = DMFXPy.MapFile()
    memory_map.strings = ["", "ROM", "(rx)"]
    memory_region = DMFXPy.MemoryRegion()
    memory_region.memory_region_name_id = 1
    memory_region.attributes_id = 2
    memory_region.origin = 0x10000
    memory_region.length = 0x10000
    memory_map.memoryRegions = [DMFXPy.MemoryRegion(), memory_region]
    memory_section = DMFXPy.OutputSection()
    memory_section.memory_region_vma_id = 1
    memory_section.memory_region_lma_id = 1
    memory_section.has_region = True
    memory_section.has_lma_region = True
    memory_map.outputSections = [DMFXPy.OutputSection(), memory_section]
    validate_string_and_record_indices(memory_map)
    for field in ("memory_region_vma_id", "memory_region_lma_id"):
        setattr(memory_section, field, 2)
        memory_map.outputSections = [DMFXPy.OutputSection(), memory_section]
        assert_raises(lambda: validate_string_and_record_indices(memory_map),
                      field)
        setattr(memory_section, field, 1)
    memory_map.outputSections = [DMFXPy.OutputSection(), memory_section]
    memory_region.attributes_id = len(memory_map.strings)
    memory_map.memoryRegions = [DMFXPy.MemoryRegion(), memory_region]
    assert_raises(lambda: validate_string_and_record_indices(memory_map),
                  "attributes_id")

    # Regression fixture: older map writers could accidentally record the
    # archive sentinel id as input_file_id. Keep this malformed map to ensure
    # validate_input_files rejects that shape for input sections, resolved
    # symbols, and common symbols.
    old_archive_id_bug = DMFXPy.MapFile()
    old_archive_id_bug.strings = map_file.strings
    old_archive_id_bug.outputSections = map_file.outputSections
    old_archive_id_bug.segments = map_file.segments
    old_archive_id_bug.inputTableRecords = map_file.inputTableRecords
    old_archive_id_bug.inputSections = [DMFXPy.InputSection(), input_section]
    old_archive_id_bug.inputSections[1].input_file_id = 1
    old_archive_id_bug.fragments = map_file.fragments
    old_archive_id_bug.resolvedSymbols = map_file.resolvedSymbols
    old_archive_id_bug.commonSymbols = map_file.commonSymbols
    assert_raises(
        lambda: validate_input_files(old_archive_id_bug),
        "points to archive sentinel",
    )

    # Regression fixture: archive references must name archives, not output sections
    # or other unrelated strings from the shared string table.
    old_string_id_bug = DMFXPy.MapFile()
    old_string_id_bug.strings = map_file.strings
    old_string_id_bug.outputSections = map_file.outputSections
    old_string_id_bug.segments = map_file.segments
    bad_member = DMFXPy.InputTable()
    bad_member.member_or_object_file_id = 2
    bad_member.archive_file_entry_id = 4
    bad_member.input_file_size = 123
    old_string_id_bug.inputTableRecords = [DMFXPy.InputTable(), bad_member]
    old_string_id_bug.inputSections = [DMFXPy.InputSection()]
    old_string_id_bug.fragments = [DMFXPy.Fragment()]
    old_string_id_bug.resolvedSymbols = [DMFXPy.Symbol()]
    assert_raises(
        lambda: validate_input_files(old_string_id_bug),
        "points to non-archive string",
    )

    # Empty output-section records are linker-map artifacts and should not keep
    # stale ELF section indexes.
    empty_section_with_elf_id = DMFXPy.MapFile()
    empty_section_with_elf_id.strings = ["", "discarded"]
    empty_section = DMFXPy.OutputSection()
    empty_section.output_section_name_id = 1
    empty_section.output_elf_section_id = 7
    empty_section_with_elf_id.outputSections = [empty_section]
    assert_raises(
        lambda: validate_output_sections_against_elf(empty_section_with_elf_id, []),
        "expected 0",
    )

    # Positive fixture: exercise every cross-check path with coherent map, text,
    # ELF, segment, padding, input-section, fragment, and symbol data.
    field_map = DMFXPy.MapFile()
    field_map.strings = [
        "",
        "app/libapp.a",
        "main.c.obj",
        "text",
        ".text.main",
        "_start",
    ]
    field_archive = DMFXPy.InputTable()
    field_archive.archive_file_entry_id = 1
    field_member = DMFXPy.InputTable()
    field_member.member_or_object_file_id = 2
    field_member.archive_file_entry_id = 1
    field_member.input_file_size = 16
    field_map.inputTableRecords = [DMFXPy.InputTable(), field_archive, field_member]

    field_output = DMFXPy.OutputSection()
    field_output.output_section_name_id = 3
    field_output.virtual_address = 0x1000
    field_output.output_section_offset = 0x40
    field_output.physical_address = 0x2000
    field_output.output_section_alignment = 4
    field_output.output_section_size = 0x20
    field_output.output_section_type = 1
    field_output.output_section_permissions = 6
    field_output.section_desc_type = DMFXPy.SectionDescType.DEFAULT_TYPE
    field_output.has_flag = True
    field_output.has_lma = True
    field_output.has_vma = True
    field_output.has_alignment = True
    field_output.output_elf_section_id = 1
    field_output.segment_id = [0]
    field_map.outputSections = [DMFXPy.OutputSection(), field_output]

    field_segment = DMFXPy.Segment()
    field_segment.segment_type = 1
    field_segment.virtual_address = 0x1000
    field_segment.physical_address = 0x2000
    field_segment.segment_offset = 0x40
    field_segment.segment_permissions = 5
    field_segment.segment_file_size = 0x20
    field_segment.segment_memory_size = 0x20
    field_segment.segment_alignment = 4
    field_segment.output_section_id = [1]
    field_map.segments = [field_segment]

    field_padding = DMFXPy.OutputSectionPadding()
    field_padding.start_offset = 8
    field_padding.end_offset = 16
    field_padding.output_section_id = 1
    field_padding.is_alignment = True
    field_map.outputSectionPaddings = [field_padding]

    field_input = DMFXPy.InputSection()
    field_input.input_section_id = 4
    field_input.virtual_address = 0x1010
    field_input.physical_address = 0x2010
    field_input.section_offset = 0x10
    field_input.section_size = 0x10
    field_input.input_file_id = 2
    field_input.elf_section_type = 1
    field_input.elf_section_flag = 6
    field_input.section_alignment = 4
    field_input.section_origin_kind = 3
    field_input.output_section_id = 1
    field_map.inputSections = [DMFXPy.InputSection(), field_input]

    field_fragment = DMFXPy.Fragment()
    field_fragment.fragment_size = 0x10
    field_fragment.fragment_owning_section_id = 1
    field_map.fragments = [DMFXPy.Fragment(), field_fragment]

    field_symbol = DMFXPy.Symbol()
    field_symbol.symbol_name_id = 5
    field_symbol.symbol_value = 0x1010
    field_symbol.input_section_id = 1
    field_symbol.symbol_size = 4
    field_symbol.input_file_id = 2
    field_symbol.is_function_type = True
    field_map.resolvedSymbols = [DMFXPy.Symbol(), field_symbol]

    text_map = parse_text_map(
        "text\t0x1000\t0x20 # Offset: 0x40, LMA: 0x2000, "
        "Alignment: 0x4, Flags: SHF_ALLOC|SHF_EXECINSTR, "
        "Type: SHT_PROGBITS, Memory : [RAM, RAM]\n"
        "PADDING_ALIGNMENT\t0x1008\t0x8\t0x0\n"
        ".text.main\t0x1010\t0x10\tapp/libapp.a(main.c.obj)\t"
        "#SHT_PROGBITS,SHF_ALLOC|SHF_EXECINSTR,4\n"
        "\t0x1010\t\t_start\n"
    )
    elf_section = SimpleNamespace(
        index=1,
        name="text",
        virtual_address=0x1000,
        output_section_offset=0x40,
        output_section_size=0x20,
        output_section_permissions=6,
        output_section_alignment=4,
        output_section_type=1,
        entry_size=0,
        link_index=0,
        section_info=0,
    )
    program_header = SimpleNamespace(
        type=1,
        virtual_address=0x1000,
        physical_address=0x2000,
        offset=0x40,
        flags=5,
        file_size=0x20,
        memory_size=0x20,
        alignment=4,
    )
    elf_symbols = [
        SimpleNamespace(index=0, name="", value=0, size=0, type=0,
                        section_name="Undefined"),
        SimpleNamespace(index=1, name="_start", value=0x1010, size=4, type=2,
                        binding=1, section_name="text"),
    ]

    validate_output_sections_against_text_map(field_map, text_map)
    validate_paddings_against_text_map(field_map, text_map)
    text_symbol_names = validate_input_sections_against_text_map(field_map, text_map)
    validate_fragments(field_map)
    validate_output_sections_against_elf(field_map, [elf_section])
    validate_segments_against_elf(field_map, [elf_section], [program_header])
    validate_symbols_against_elf_and_text_map(field_map, elf_symbols, text_symbol_names)


def main():
    # CLI entry point used by lit tests and manual map validation.
    parser = argparse.ArgumentParser(
        description="Validate DMFX bitsery map structural and string-index integrity."
    )
    parser.add_argument("--map-file", help="DMFX bitsery map file to validate")
    parser.add_argument("--text-map", help="Text linker map to cross-check recorded fields")
    parser.add_argument("--elf", help="ELF file to cross-check output sections")
    parser.add_argument("--reproducer-dir",
                        help="Reproducer directory containing mapping.ini/Object/Archives")
    parser.add_argument("--self-test", action="store_true",
                        help="Run validator self-test using synthetic DMFXPy objects")
    args = parser.parse_args()

    if args.self_test:
        run_self_test()
        return

    if not args.map_file:
        parser.error("--map-file is required unless --self-test is used")

    import DMFXPy

    map_file = DMFXPy.load_full_map_file(args.map_file)
    text_map = Path(args.text_map).read_text(encoding="utf-8") if args.text_map else None
    parsed_text_map = parse_text_map(text_map) if text_map else None
    reproducer_dir = Path(args.reproducer_dir) if args.reproducer_dir else None

    validate_string_and_record_indices(map_file)
    validate_input_files(map_file, text_map)
    validate_elf_type_tables(map_file)
    validate_input_files_against_reproducer(map_file, reproducer_dir)

    text_symbol_names = set()
    input_object_sections = load_input_object_sections(reproducer_dir)
    if parsed_text_map:
        # Text-map checks validate DMFX's higher-level linker-map projection.
        validate_output_sections_against_text_map(map_file, parsed_text_map)
        validate_paddings_against_text_map(map_file, parsed_text_map)
        text_symbol_names = validate_input_sections_against_text_map(
            map_file, parsed_text_map, input_object_sections)

    validate_fragments(map_file)

    if args.elf:
        elf_sections = DMFXPy.load_elf_output_sections(args.elf)
        validate_output_sections_against_elf(
            map_file, elf_sections
        )
        validate_segments_against_elf(
            map_file, elf_sections, DMFXPy.load_elf_program_headers(args.elf)
        )
        validate_symbols_against_elf_and_text_map(
            map_file, DMFXPy.load_elf_symbols(args.elf), text_symbol_names
        )


if __name__ == "__main__":
    main()
