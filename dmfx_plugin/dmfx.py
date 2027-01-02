#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import importlib
import sys
from pathlib import Path
from typing import Iterable


def module_has_expected_api(module: object) -> bool:
    required_symbols = [
        "load_map_header",
        "load_map_strings",
        "load_output_sections",
        "load_rules",
        "load_segments",
        "load_output_section_paddings",
        "load_input_table_records",
        "load_input_sections",
        "load_fragments",
        "load_resolved_symbols",
        "load_common_symbols",
        "load_trampolines",
        "load_linker_script_files",
        "load_memory_regions",
        "load_elf_types",
        "load_elf_map_file",
        "load_elf_output_sections",
        "load_elf_symbols",
        "load_elf_program_headers",
        "load_full_map_file",
    ]
    return all(hasattr(module, symbol) for symbol in required_symbols)


def load_dmfx_py_module() -> object:
    try:
        module = importlib.import_module("DMFXPy")
        if module_has_expected_api(module):
            return module
    except ModuleNotFoundError as import_error:
        base_error = import_error
    else:
        base_error = ModuleNotFoundError(
            "Imported DMFXPy module does not contain expected APIs."
        )

    # Only script-relative locations are searched. The current working
    # directory must never be a search path for a native extension: running
    # this script from an attacker-controlled directory would otherwise
    # import (and execute) their DMFXPy shared library.
    script_dir = Path(__file__).resolve().parent
    candidate_dirs = [
        script_dir.parent / "dmbld" / "dmfx_plugin",
        script_dir.parent / "build" / "dmfx_plugin",
        script_dir,
        script_dir / "dmfx_plugin",
    ]

    checked_dirs: list[str] = []
    seen_dirs: set[str] = set()

    for directory in candidate_dirs:
        directory_str = str(directory)
        if directory_str in seen_dirs:
            continue

        seen_dirs.add(directory_str)
        checked_dirs.append(directory_str)

        if not directory.is_dir():
            continue

        if not any(directory.glob("DMFXPy*.so")) and not any(
            directory.glob("DMFXPy*.pyd")
        ):
            continue

        if directory_str not in sys.path:
            sys.path.insert(0, directory_str)

        try:
            sys.modules.pop("DMFXPy", None)
            module = importlib.import_module("DMFXPy")
        except ModuleNotFoundError:
            continue

        if module_has_expected_api(module):
            return module

    raise ModuleNotFoundError(
        "Unable to import compatible DMFXPy. Checked directories: "
        + ", ".join(checked_dirs)
        + ". You can also set PYTHONPATH manually."
    ) from base_error


DMFXPy = load_dmfx_py_module()


MAP_HEADER_FIELDS = [
    "vendor_name",
    "version_info",
    "map_file_major_minor_version",
    "architecture_name",
    "target_vendor_name",
    "os_name",
    "link_type",
    "cpu_arch_version",
    "target_triple",
    "address_size",
    "max_gp_size",
    "abi_page_size",
    "linker_command_line",
    "target_emulation",
    "link_launch_directory",
    "entry_symbol_id",
]


OUTPUT_SECTION_FIELDS = [
    "output_section_name_id",
    "virtual_address",
    "output_section_offset",
    "physical_address",
    "output_section_alignment",
    "output_section_size",
    "output_section_type",
    "output_section_permissions",
    "section_desc_type",
    "has_flag",
    "has_lma",
    "has_vma",
    "has_alignment",
    "has_sub_alignment",
    "has_plugin",
    "constraint",
    "has_region",
    "has_lma_region",
    "has_phdrs",
    "has_fill_expr",
    "user_lma",
    "user_vma",
    "user_alignment",
    "sub_alignment",
    "fill_expr",
    "PHDRS",
    "rule_id",
    "output_elf_section_id",
    "entry_size",
    "segment_id",
    "unmatched_count",
    "link_index",
    "section_info",
    "memory_region_vma_id",
    "memory_region_lma_id",
]


RULE_FIELDS = [
    "rule_id",
    "output_section_id",
    "rule_string_id",
    "rule_kind",
    "rule_matched_count",
    "matched_time",
    "is_internal",
    "is_linker_inserted",
    "is_keep",
    "has_expressions",
    "does_expression_modify_dot",
]


LINKER_SCRIPT_FILE_FIELDS = [
    "file_id",
    "file_path",
    "file_contents",
    "is_found",
]


SEGMENT_FIELDS = [
    "segment_name_id",
    "segment_type",
    "virtual_address",
    "physical_address",
    "segment_offset",
    "segment_permissions",
    "segment_file_size",
    "segment_memory_size",
    "segment_alignment",
    "output_section_id",
]


OUTPUT_SECTION_PADDING_FIELDS = [
    "start_offset",
    "end_offset",
    "fill_value",
    "output_section_id",
    "is_alignment",
]


INPUT_TABLE_FIELDS = [
    "member_or_object_file_id",
    "archive_file_entry_id",
    "input_file_size",
]


INPUT_SECTION_FIELDS = [
    "input_section_id",
    "virtual_address",
    "physical_address",
    "section_offset",
    "section_size",
    "input_file_id",
    "elf_section_type",
    "elf_section_flag",
    "section_alignment",
    "discarded_kind",
    "section_origin_kind",
    "entry_size",
    "output_section_id",
    "link_index",
    "section_info",
    "linker_script_rule_id",
]


FRAGMENT_FIELDS = [
    "fragment_type",
    "fragment_size",
    "fragment_owning_section_id",
]


SYMBOL_FIELDS = [
    "symbol_name_id",
    "symbol_value",
    "input_section_id",
    "symbol_size",
    "input_file_id",
    "symbol_binding",
    "is_common",
    "is_no_type",
    "is_object_type",
    "is_function_type",
    "is_section_type",
    "is_file_type",
]


COMMON_SYMBOL_FIELDS = [
    "common_symbol_id",
    "symbol_size",
    "output_section_id",
    "is_garbage_collected",
    "input_file_id",
    "resolved_symbol_id",
]


TRAMPOLINE_FIELDS = [
    "trampoline_symbol_id",
    "target_symbol_id",
    "output_section_id",
]


ELF_TYPE_MAPS = [
    "elf_section_types",
    "elf_segment_types",
    "elf_section_flags",
    "elf_segment_flags",
]


ELF_OUTPUT_SECTION_FIELDS = [
    "index",
    "name",
    "virtual_address",
    "output_section_offset",
    "output_section_size",
    "output_section_type",
    "output_section_permissions",
    "output_section_alignment",
    "entry_size",
    "link_index",
    "section_info",
]


ELF_SYMBOL_FIELDS = [
    "index",
    "name",
    "value",
    "size",
    "binding_name",
    "binding",
    "type_name",
    "type",
    "other",
    "section_name",
    "section_index",
]


ELF_PROGRAM_HEADER_FIELDS = [
    "index",
    "type_name",
    "type",
    "offset",
    "virtual_address",
    "physical_address",
    "file_size",
    "memory_size",
    "flags",
    "alignment",
]


def print_struct(title: str, obj: object, fields: Iterable[str]) -> None:
    print(title)
    for field in fields:
        print(f"  {field}: {getattr(obj, field)}")


def print_string_table(strings: list[str], summary_only: bool, max_items: int) -> None:
    print("Strings:")
    print(f"  count: {len(strings)}")

    if summary_only:
        return

    limit = min(len(strings), max_items)
    for index in range(limit):
        print(f"  [{index}]: {strings[index]}")

    if len(strings) > limit:
        print(f"  ... ({len(strings) - limit} more strings)")


def print_records(
    title: str,
    records: list[object],
    fields: Iterable[str],
    summary_only: bool,
    max_items: int,
) -> None:
    print(f"{title} count: {len(records)}")
    if summary_only:
        return

    limit = min(len(records), max_items)
    for index, record in enumerate(records[:limit]):
        print()
        print_struct(f"{title}[{index}]:", record, fields)

    if len(records) > limit:
        print()
        print(f"{title}: ... ({len(records) - limit} more entries)")


def print_elf_type_maps(elf_types: object, summary_only: bool, max_items: int) -> None:
    print("ELFTypes:")
    for field in ELF_TYPE_MAPS:
        records = getattr(elf_types, field)
        print(f"  {field} count: {len(records)}")

        if summary_only:
            continue

        limit = min(len(records), max_items)
        for key in sorted(records)[:limit]:
            print(f"    {key}: {records[key]}")

        if len(records) > limit:
            print(f"    ... ({len(records) - limit} more entries)")


def print_map_file(mapfile: str, summary_only: bool, max_items: int) -> None:
    map_header = DMFXPy.load_map_header(mapfile)
    strings = DMFXPy.load_map_strings(mapfile)
    output_sections = DMFXPy.load_output_sections(mapfile)
    rules = DMFXPy.load_rules(mapfile)
    segments = DMFXPy.load_segments(mapfile)
    output_section_paddings = DMFXPy.load_output_section_paddings(mapfile)
    input_table_records = DMFXPy.load_input_table_records(mapfile)
    input_sections = DMFXPy.load_input_sections(mapfile)
    fragments = DMFXPy.load_fragments(mapfile)
    resolved_symbols = DMFXPy.load_resolved_symbols(mapfile)
    common_symbols = DMFXPy.load_common_symbols(mapfile)
    trampolines = DMFXPy.load_trampolines(mapfile)
    linker_script_files = DMFXPy.load_linker_script_files(mapfile)
    elf_types = DMFXPy.load_elf_types(mapfile)
    map_file = DMFXPy.load_full_map_file(mapfile)
    memory_regions = DMFXPy.load_memory_regions(mapfile)

    if (
        len(strings) != len(map_file.strings)
        or len(memory_regions) != len(map_file.memoryRegions)
        or len(output_sections) != len(map_file.outputSections)
        or len(rules) != len(map_file.rules)
        or len(segments) != len(map_file.segments)
        or len(output_section_paddings) != len(map_file.outputSectionPaddings)
        or len(input_table_records) != len(map_file.inputTableRecords)
        or len(input_sections) != len(map_file.inputSections)
        or len(fragments) != len(map_file.fragments)
        or len(resolved_symbols) != len(map_file.resolvedSymbols)
        or len(common_symbols) != len(map_file.commonSymbols)
        or len(trampolines) != len(map_file.trampolines)
        or len(linker_script_files) != len(map_file.linkerScriptFiles)
        or elf_types.elf_section_types != map_file.elfTypes.elf_section_types
        or elf_types.elf_segment_types != map_file.elfTypes.elf_segment_types
        or elf_types.elf_section_flags != map_file.elfTypes.elf_section_flags
        or elf_types.elf_segment_flags != map_file.elfTypes.elf_segment_flags
    ):
        raise RuntimeError(
            "Per-struct DMFXPy loaders are inconsistent with load_full_map_file"
        )

    print_struct("MapHeader:", map_header, MAP_HEADER_FIELDS)
    print()
    print_string_table(strings, summary_only, max_items)
    print()
    print_records("MemoryRegion", memory_regions,
                  ["memory_region_name_id", "origin", "length", "attributes_id"],
                  summary_only, max_items)
    print()
    print_records("OutputSection", output_sections, OUTPUT_SECTION_FIELDS,
                  summary_only, max_items)
    print()
    print_records("Rule", rules, RULE_FIELDS, summary_only, max_items)
    print()
    print_records("Segment", segments, SEGMENT_FIELDS, summary_only, max_items)
    print()
    print_records("OutputSectionPadding", output_section_paddings,
                  OUTPUT_SECTION_PADDING_FIELDS, summary_only, max_items)
    print()
    print_records("InputTable", input_table_records, INPUT_TABLE_FIELDS,
                  summary_only, max_items)
    print()
    print_records("InputSection", input_sections, INPUT_SECTION_FIELDS,
                  summary_only, max_items)
    print()
    print_records("Fragment", fragments, FRAGMENT_FIELDS, summary_only, max_items)
    print()
    print_records("Symbol", resolved_symbols, SYMBOL_FIELDS, summary_only,
                  max_items)
    print()
    print_records("CommonSymbol", common_symbols, COMMON_SYMBOL_FIELDS,
                  summary_only, max_items)
    print()
    print_records("Trampoline", trampolines, TRAMPOLINE_FIELDS, summary_only,
                  max_items)
    print()
    print_records("LinkerScriptFile", linker_script_files,
                  LINKER_SCRIPT_FILE_FIELDS, summary_only, max_items)
    print()
    print_elf_type_maps(elf_types, summary_only, max_items)


def print_elf_file(elf: str, summary_only: bool, max_items: int) -> None:
    output_sections = DMFXPy.load_elf_output_sections(elf)
    symbols = DMFXPy.load_elf_symbols(elf)
    program_headers = DMFXPy.load_elf_program_headers(elf)
    map_file = DMFXPy.load_elf_map_file(elf)

    if len(output_sections) != len(map_file.outputSections):
        raise RuntimeError(
            "Per-struct DMFXPy ELF loaders are inconsistent with "
            "load_elf_map_file"
        )

    print_records("ELFOutputSection", output_sections, ELF_OUTPUT_SECTION_FIELDS,
                  summary_only, max_items)
    print()
    print_records("ELFSymbol", symbols, ELF_SYMBOL_FIELDS, summary_only, max_items)
    print()
    print_records("ELFProgramHeader", program_headers, ELF_PROGRAM_HEADER_FIELDS,
                  summary_only, max_items)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Print DMFX binary map and ELF structs exposed by DMFXPy.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""supported inputs:
  mapfile positional        Read a DMFX binary map file.
  --map-file <path>        Read a DMFX binary map file.
  --elf <path>             Read an ELF file and print ELF sections, symbols, and program headers.

supported output controls:
  -o, --output <path>      Write output to a file instead of stdout.
  --summary-only           Print counts only.
  --max-items <count>      Limit per-record details printed for each struct type.

examples:
  dmfx.py mapfile.bin --summary-only
  dmfx.py --map-file mapfile.bin --elf image.elf --max-items 10
  dmfx.py --elf /bin/ls -o elf-summary.txt --summary-only""",
    )
    parser.add_argument(
        "mapfile",
        nargs="?",
        help="Path to a DMFX binary map file. Mutually exclusive with --map-file.",
    )
    parser.add_argument(
        "--map-file",
        dest="map_file",
        metavar="PATH",
        help="Path to a DMFX binary map file. May be combined with --elf.",
    )
    parser.add_argument(
        "--elf",
        metavar="PATH",
        help="Path to an ELF file. May be combined with a map input.",
    )
    parser.add_argument(
        "-o",
        "--output",
        metavar="PATH",
        help="Write output to this file instead of stdout.",
    )
    parser.add_argument(
        "--summary-only",
        action="store_true",
        help="Only print counts and skip per-entry fields.",
    )
    parser.add_argument(
        "--max-items",
        type=int,
        default=20,
        metavar="COUNT",
        help="Maximum entries to print per struct type (default: 20).",
    )
    args = parser.parse_args()

    if args.max_items < 0:
        raise ValueError("--max-items must be >= 0")

    mapfile = args.map_file or args.mapfile
    if args.map_file and args.mapfile:
        raise ValueError("Provide a map file either positionally or with --map-file, not both")
    if not mapfile and not args.elf:
        parser.error("provide at least one input: mapfile, --map-file, or --elf")

    output_stream = None
    original_stdout = sys.stdout
    try:
        if args.output:
            output_stream = open(args.output, "w", encoding="utf-8")
            sys.stdout = output_stream

        if mapfile:
            print_map_file(mapfile, args.summary_only, args.max_items)
        if mapfile and args.elf:
            print()
        if args.elf:
            print_elf_file(args.elf, args.summary_only, args.max_items)
    finally:
        if output_stream:
            sys.stdout = original_stdout
            output_stream.close()


if __name__ == "__main__":
    main()
