#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import re
from pathlib import Path


STRINGS = [
    "",
    "rx-segment",
    ".text.hot",
    ".data.rw",
    ".debug_info",
    ".bss",
    ".note.noalloc",
    "archive/libcomplete.a",
    "complete.o",
    ".text.input",
    ".data.input",
    ".debug.input",
    ".bss.input",
    "func_main",
    "object_global",
    "section_marker",
    "source_file.c",
    "notype_label",
    "rw-segment",
    "ro-segment",
    ".rodata",
    ".rodata.input",
]


MAP_HEADER_FIELDS = {
    "vendor_name": "Qualcomm",
    "version_info": "complete-version",
    "map_file_major_minor_version": "23.0",
    "architecture_name": "Hexagon",
    "target_vendor_name": "QTI",
    "os_name": "ELFOSABI_NONE",
    "link_type": "linker-command-script",
    "cpu_arch_version": "v73",
    "target_triple": "hexagon-unknown-elf",
    "address_size": 64,
    "max_gp_size": 8,
    "abi_page_size": 4096,
    "linker_command_line": "ld.eld --dmfx complete.o",
    "target_emulation": "elf32hexagon",
    "link_launch_directory": "/build/complete",
    "entry_symbol_id": 13,
}

MAP_HEADER_STRING_FIELDS = [
    "vendor_name",
    "version_info",
    "map_file_major_minor_version",
    "architecture_name",
    "target_vendor_name",
    "os_name",
    "link_type",
    "cpu_arch_version",
    "target_triple",
    "linker_command_line",
    "target_emulation",
    "link_launch_directory",
]


STRUCT_FIELDS = {
    "MapHeader": list(MAP_HEADER_FIELDS),
    "Segment": [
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
    ],
    "OutputSection": [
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
    ],
    "Rule": [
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
    ],
    "LinkerScriptFile": [
        "file_id",
        "file_path",
        "file_contents",
        "is_found",
    ],
    "OutputSectionPadding": [
        "start_offset",
        "end_offset",
        "fill_value",
        "output_section_id",
        "is_alignment",
    ],
    "InputTable": [
        "member_or_object_file_id",
        "archive_file_entry_id",
        "input_file_size",
    ],
    "InputSection": [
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
    ],
    "Fragment": [
        "fragment_type",
        "fragment_size",
        "fragment_owning_section_id",
    ],
    "Symbol": [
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
    ],
    "CommonSymbol": [
        "common_symbol_id",
        "symbol_size",
        "output_section_id",
        "is_garbage_collected",
        "input_file_id",
        "resolved_symbol_id",
    ],
    "Trampoline": [
        "trampoline_symbol_id",
        "target_symbol_id",
        "output_section_id",
    ],
    "ELFTypes": [
        "elf_section_types",
        "elf_segment_types",
        "elf_section_flags",
        "elf_segment_flags",
    ],
    "MapFile": [
        "header",
        "strings",
        "outputSections",
        "rules",
        "segments",
        "outputSectionPaddings",
        "inputTableRecords",
        "inputSections",
        "fragments",
        "resolvedSymbols",
        "commonSymbols",
        "trampolines",
        "linkerScriptFiles",
        "elfTypes",
    ],
}


EXPECTED_COUNTS = {
    "string_count": "22",
    "output_section_count": "7",
    "rule_count": "2",
    "segment_count": "3",
    "padding_count": "2",
    "input_table_record_count": "3",
    "input_section_count": "5",
    "fragment_count": "3",
    "resolved_symbol_count": "6",
    "common_symbol_count": "2",
    "elf_output_section_count": "7",
    "elf_symbol_count": "0",
    "elf_program_header_count": "0",
}


QUERY_RECORDS = {
    "Map Output Sections": {
        "key": "output_section_name",
        "records": {
            ".text.hot": {
                "output_section_name_id": "2",
                "virtual_address": "0x1000",
                "output_section_offset": "0x100",
                "physical_address": "0x2000",
                "output_section_alignment": "0x10",
                "output_section_size": "0x30",
                "output_section_type": "0x1",
                "output_section_type_name": "SHT_PROGBITS",
                "output_section_permissions": "0x6",
                "output_section_permission_flags": "A X",
                "section_desc_type": "PROGBITS",
                "has_flag": "true",
                "has_lma": "true",
                "has_vma": "true",
                "has_alignment": "true",
                "has_sub_alignment": "true",
                "has_plugin": "true",
                "constraint": "ONLY_IF_RO",
                "has_region": "true",
                "has_lma_region": "true",
                "has_phdrs": "true",
                "has_fill_expr": "true",
                "user_lma": "0x2000",
                "user_vma": "0x1000",
                "user_alignment": "0x10",
                "sub_alignment": "0x4",
                "fill_expr": "0xaa",
                "PHDRS": "[1, 2]",
                "rule_id": "[1]",
                "output_elf_section_id": "4",
                "entry_size": "0x4",
                "segment_id": "[0, 1]",
                "unmatched_count": "3",
                "link_index": "0x2",
                "section_info": "0x1",
                "memory_region_vma_id": "100",
                "memory_region_lma_id": "101",
            },
            ".data.rw": {
                "output_section_permissions": "0x3",
                "output_section_permission_flags": "W A",
                "section_desc_type": "LOAD",
                "constraint": "ONLY_IF_RW",
            },
            ".rodata": {
                "output_section_permissions": "0x2",
                "output_section_permission_flags": "A",
                "section_desc_type": "INFO",
            },
            ".debug_info": {
                "output_section_permissions": "0x0",
                "output_section_permission_flags": "",
                "section_desc_type": "DSECT",
            },
            ".bss": {
                "output_section_type": "0x8",
                "output_section_type_name": "SHT_NOBITS",
                "section_desc_type": "COPY",
            },
            ".note.noalloc": {
                "output_section_type": "0x7",
                "output_section_type_name": "SHT_NOTE",
                "section_desc_type": "NOLOAD",
                "constraint": "NO_CONSTRAINT",
            },
        },
    },
    "Map Segments": {
        "key": "segment_name",
        "records": {
            "rx-segment": {
                "segment_name_id": "1",
                "segment_type": "0x1",
                "segment_type_name": "PT_LOAD",
                "segment_permissions": "0x5",
                "segment_permissions_string": "R X",
                "output_section_id": "[1]",
                "output_section_names": "[.text.hot]",
            },
            "rw-segment": {
                "segment_permissions": "0x6",
                "segment_permissions_string": "R W",
                "output_section_id": "[2, 4]",
            },
            "ro-segment": {
                "segment_type": "0x6474e551",
                "segment_type_name": "PT_GNU_STACK",
                "output_section_id": "[3, 5]",
            },
        },
    },
    "Map Input Table Records": {
        "key": "member_or_object_file",
        "records": {
            "complete.o": {
                "member_or_object_file_id": "8",
                "archive_file_entry_id": "7",
                "archive_file_entry": "archive/libcomplete.a",
                "input_file_size": "0x1234",
            }
        },
    },
    "Map Input Sections": {
        "key": "input_section_name",
        "records": {
            ".text.input": {
                "input_section_id": "9",
                "virtual_address": "0x1000",
                "physical_address": "0x2000",
                "section_offset": "0x10",
                "section_size": "0x30",
                "input_file_id": "2",
                "elf_section_type": "0x1",
                "elf_section_flag": "0x6",
                "section_alignment": "0x10",
                "discarded_kind": "0",
                "section_origin_kind": "3",
                "entry_size": "0x4",
                "output_section_id": "1",
                "output_section_name": ".text.hot",
                "link_index": "0x3",
                "section_info": "0x4",
                "linker_script_rule_id": "1",
            },
            ".bss.input": {
                "discarded_kind": "1",
                "elf_section_type": "0x8",
                "output_section_name": ".bss",
            },
        },
    },
    "Map Resolved Symbols": {
        "key": "symbol_name",
        "records": {
            "func_main": {
                "symbol_name_id": "13",
                "symbol_value": "0x1004",
                "input_section_id": "1",
                "symbol_size": "0x10",
                "input_file_id": "2",
                "symbol_binding": "0",
                "symbol_binding_name": "Global",
                "is_common": "false",
                "is_no_type": "false",
                "is_object_type": "false",
                "is_function_type": "true",
                "is_section_type": "false",
                "is_file_type": "false",
            },
            "object_global": {"is_object_type": "true", "symbol_binding_name": "Weak"},
            "section_marker": {"is_section_type": "true", "symbol_binding_name": "Local"},
            "source_file.c": {"is_file_type": "true", "symbol_binding_name": "Local"},
            "notype_label": {"is_no_type": "true", "symbol_binding_name": "Global"},
        },
    },
    "Map Common Symbols": {
        "key": "resolved_symbol_name",
        "records": {
            "object_global": {
                "common_symbol_id": "1",
                "symbol_size": "0x4",
                "output_section_id": "2",
                "output_section_name": ".data.rw",
                "is_garbage_collected": "false",
                "input_file_id": "2",
                "input_file_name": "complete.o",
                "resolved_symbol_id": "2",
            }
        },
    },
}


def set_fields(obj, fields):
    for field, value in fields.items():
        setattr(obj, field, value)
    return obj


def make_header(DMFXPy):
    return set_fields(DMFXPy.MapHeader(), MAP_HEADER_FIELDS)


def make_output_section(DMFXPy, **overrides):
    fields = {
        "output_section_name_id": 0,
        "virtual_address": 0,
        "output_section_offset": 0,
        "physical_address": 0,
        "output_section_alignment": 0,
        "output_section_size": 0,
        "output_section_type": 0,
        "output_section_permissions": 0,
        "section_desc_type": DMFXPy.SectionDescType.DEFAULT_TYPE,
        "has_flag": False,
        "has_lma": False,
        "has_vma": False,
        "has_alignment": False,
        "has_sub_alignment": False,
        "has_plugin": False,
        "constraint": DMFXPy.Constraint.NO_CONSTRAINT,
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
    }
    fields.update(overrides)
    return set_fields(DMFXPy.OutputSection(), fields)


def make_rule(DMFXPy, **overrides):
    fields = {
        "rule_id": 0,
        "output_section_id": 0,
        "rule_string_id": 0,
        "rule_kind": DMFXPy.RuleKind.DONTMOVE,
        "rule_matched_count": 0,
        "matched_time": 0,
        "is_internal": False,
        "is_linker_inserted": False,
        "is_keep": False,
        "has_expressions": False,
        "does_expression_modify_dot": False,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.Rule(), fields)


def make_segment(DMFXPy, **overrides):
    fields = {
        "segment_name_id": 0,
        "segment_type": 0,
        "virtual_address": 0,
        "physical_address": 0,
        "segment_offset": 0,
        "segment_permissions": 0,
        "segment_file_size": 0,
        "segment_memory_size": 0,
        "segment_alignment": 0,
        "output_section_id": [],
    }
    fields.update(overrides)
    return set_fields(DMFXPy.Segment(), fields)


def make_padding(DMFXPy, **overrides):
    fields = {
        "start_offset": 0,
        "end_offset": 0,
        "fill_value": 0,
        "output_section_id": 0,
        "is_alignment": False,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.OutputSectionPadding(), fields)


def make_input_table(DMFXPy, **overrides):
    fields = {
        "member_or_object_file_id": 0,
        "archive_file_entry_id": 0,
        "input_file_size": 0,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.InputTable(), fields)


def make_input_section(DMFXPy, **overrides):
    fields = {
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
    }
    fields.update(overrides)
    return set_fields(DMFXPy.InputSection(), fields)


def make_fragment(DMFXPy, **overrides):
    fields = {
        "fragment_type": 0,
        "fragment_size": 0,
        "fragment_owning_section_id": 0,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.Fragment(), fields)


def make_symbol(DMFXPy, **overrides):
    fields = {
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
    }
    fields.update(overrides)
    return set_fields(DMFXPy.Symbol(), fields)


def make_common_symbol(DMFXPy, **overrides):
    fields = {
        "common_symbol_id": 0,
        "symbol_size": 0,
        "output_section_id": 0,
        "is_garbage_collected": False,
        "input_file_id": 0,
        "resolved_symbol_id": 0,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.CommonSymbol(), fields)


def make_trampoline(DMFXPy, **overrides):
    fields = {
        "trampoline_symbol_id": 0,
        "target_symbol_id": 0,
        "output_section_id": 0,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.Trampoline(), fields)


def make_linker_script_file(DMFXPy, **overrides):
    fields = {
        "file_id": 0,
        "file_path": "",
        "file_contents": "",
        "is_found": False,
    }
    fields.update(overrides)
    return set_fields(DMFXPy.LinkerScriptFile(), fields)


def make_elf_types(DMFXPy):
    elf_types = DMFXPy.ELFTypes()
    elf_types.elf_section_types = {
        0: "SHT_NULL",
        1: "SHT_PROGBITS",
        7: "SHT_NOTE",
        8: "SHT_NOBITS",
    }
    elf_types.elf_segment_types = {
        1: "PT_LOAD",
        0x6474E551: "PT_GNU_STACK",
    }
    elf_types.elf_section_flags = {1: "SHF_WRITE", 2: "SHF_ALLOC", 4: "SHF_EXECINSTR"}
    elf_types.elf_segment_flags = {1: "PF_X", 2: "PF_W", 4: "PF_R"}
    return elf_types


def make_map_file(DMFXPy):
    map_file = DMFXPy.MapFile()
    map_file.header = make_header(DMFXPy)
    map_file.strings = STRINGS
    map_file.outputSections = [
        make_output_section(DMFXPy),
        make_output_section(
            DMFXPy,
            output_section_name_id=2,
            virtual_address=0x1000,
            output_section_offset=0x100,
            physical_address=0x2000,
            output_section_alignment=0x10,
            output_section_size=0x30,
            output_section_type=1,
            output_section_permissions=0x6,
            section_desc_type=DMFXPy.SectionDescType.PROGBITS,
            has_flag=True,
            has_lma=True,
            has_vma=True,
            has_alignment=True,
            has_sub_alignment=True,
            has_plugin=True,
            constraint=DMFXPy.Constraint.ONLY_IF_RO,
            has_region=True,
            has_lma_region=True,
            has_phdrs=True,
            has_fill_expr=True,
            user_lma=0x2000,
            user_vma=0x1000,
            user_alignment=0x10,
            sub_alignment=0x4,
            fill_expr=0xAA,
            PHDRS=[1, 2],
            rule_id=[1],
            output_elf_section_id=4,
            entry_size=4,
            segment_id=[0, 1],
            unmatched_count=3,
            link_index=2,
            section_info=1,
            memory_region_vma_id=100,
            memory_region_lma_id=101,
        ),
        make_output_section(
            DMFXPy,
            output_section_name_id=3,
            virtual_address=0x3000,
            output_section_offset=0x180,
            physical_address=0x3000,
            output_section_alignment=8,
            output_section_size=0x20,
            output_section_type=1,
            output_section_permissions=0x3,
            section_desc_type=DMFXPy.SectionDescType.LOAD,
            has_flag=True,
            has_lma=False,
            has_vma=True,
            has_alignment=True,
            constraint=DMFXPy.Constraint.ONLY_IF_RW,
            output_elf_section_id=5,
            segment_id=[1],
        ),
        make_output_section(
            DMFXPy,
            output_section_name_id=20,
            virtual_address=0x4000,
            output_section_offset=0x1A0,
            physical_address=0x4000,
            output_section_alignment=8,
            output_section_size=0x28,
            output_section_type=1,
            output_section_permissions=0x2,
            section_desc_type=DMFXPy.SectionDescType.INFO,
            has_flag=True,
            has_vma=True,
            has_alignment=True,
            output_elf_section_id=6,
            segment_id=[2],
        ),
        make_output_section(
            DMFXPy,
            output_section_name_id=4,
            virtual_address=0,
            output_section_offset=0x1D0,
            physical_address=0,
            output_section_alignment=1,
            output_section_size=0x40,
            output_section_type=1,
            output_section_permissions=0,
            section_desc_type=DMFXPy.SectionDescType.DSECT,
            output_elf_section_id=7,
        ),
        make_output_section(
            DMFXPy,
            output_section_name_id=5,
            virtual_address=0x5000,
            output_section_offset=0x220,
            physical_address=0x5000,
            output_section_alignment=0x10,
            output_section_size=0x18,
            output_section_type=8,
            output_section_permissions=0x3,
            section_desc_type=DMFXPy.SectionDescType.COPY,
            has_flag=True,
            has_vma=True,
            has_alignment=True,
            output_elf_section_id=8,
            segment_id=[1, 2],
        ),
        make_output_section(
            DMFXPy,
            output_section_name_id=6,
            virtual_address=0,
            output_section_offset=0x240,
            physical_address=0,
            output_section_alignment=4,
            output_section_size=0x10,
            output_section_type=7,
            output_section_permissions=0,
            section_desc_type=DMFXPy.SectionDescType.NOLOAD,
            output_elf_section_id=9,
        ),
    ]
    map_file.outputSections[1].rule_id = [1]
    map_file.rules = [
        make_rule(DMFXPy),
        make_rule(
            DMFXPy,
            rule_id=1,
            output_section_id=1,
            rule_string_id=2,
            rule_kind=DMFXPy.RuleKind.KEEP,
            rule_matched_count=3,
            matched_time=7,
            is_internal=True,
            is_keep=True,
            has_expressions=True,
            does_expression_modify_dot=True,
        ),
    ]
    map_file.segments = [
        make_segment(
            DMFXPy,
            segment_name_id=1,
            segment_type=1,
            virtual_address=0x1000,
            physical_address=0x2000,
            segment_offset=0x100,
            segment_permissions=0x5,
            segment_file_size=0x30,
            segment_memory_size=0x30,
            segment_alignment=0x1000,
            output_section_id=[1],
        ),
        make_segment(
            DMFXPy,
            segment_name_id=18,
            segment_type=1,
            virtual_address=0x3000,
            physical_address=0x3000,
            segment_offset=0x180,
            segment_permissions=0x6,
            segment_file_size=0x38,
            segment_memory_size=0x40,
            segment_alignment=0x1000,
            output_section_id=[2, 4],
        ),
        make_segment(
            DMFXPy,
            segment_name_id=19,
            segment_type=0x6474E551,
            virtual_address=0x4000,
            physical_address=0x4000,
            segment_offset=0x1A0,
            segment_permissions=0x4,
            segment_file_size=0x28,
            segment_memory_size=0x28,
            segment_alignment=0x1000,
            output_section_id=[3, 5],
        ),
    ]
    map_file.outputSectionPaddings = [
        make_padding(
            DMFXPy,
            start_offset=0x1030,
            end_offset=0x1038,
            fill_value=0xAA,
            output_section_id=1,
            is_alignment=True,
        ),
        make_padding(
            DMFXPy,
            start_offset=0x3030,
            end_offset=0x3034,
            fill_value=0,
            output_section_id=2,
            is_alignment=False,
        ),
    ]
    map_file.inputTableRecords = [
        make_input_table(DMFXPy),
        make_input_table(DMFXPy, archive_file_entry_id=7),
        make_input_table(
            DMFXPy,
            member_or_object_file_id=8,
            archive_file_entry_id=7,
            input_file_size=0x1234,
        ),
    ]
    map_file.inputSections = [
        make_input_section(DMFXPy),
        make_input_section(
            DMFXPy,
            input_section_id=9,
            virtual_address=0x1000,
            physical_address=0x2000,
            section_offset=0x10,
            section_size=0x30,
            input_file_id=2,
            elf_section_type=1,
            elf_section_flag=0x6,
            section_alignment=0x10,
            section_origin_kind=3,
            entry_size=4,
            output_section_id=1,
            link_index=3,
            section_info=4,
            linker_script_rule_id=1,
        ),
        make_input_section(
            DMFXPy,
            input_section_id=10,
            virtual_address=0x3000,
            physical_address=0x3000,
            section_offset=0x20,
            section_size=0x20,
            input_file_id=2,
            elf_section_type=1,
            elf_section_flag=0x3,
            section_alignment=8,
            section_origin_kind=3,
            output_section_id=2,
        ),
        make_input_section(
            DMFXPy,
            input_section_id=21,
            virtual_address=0x4000,
            physical_address=0x4000,
            section_offset=0x30,
            section_size=0x28,
            input_file_id=2,
            elf_section_type=1,
            elf_section_flag=0x2,
            section_alignment=8,
            section_origin_kind=3,
            output_section_id=3,
        ),
        make_input_section(
            DMFXPy,
            input_section_id=12,
            virtual_address=0x5000,
            physical_address=0x5000,
            section_offset=0,
            section_size=0x18,
            input_file_id=2,
            elf_section_type=8,
            elf_section_flag=0x3,
            section_alignment=0x10,
            discarded_kind=1,
            section_origin_kind=3,
            output_section_id=5,
        ),
    ]
    map_file.fragments = [
        make_fragment(DMFXPy),
        make_fragment(
            DMFXPy, fragment_type=1, fragment_size=0x8, fragment_owning_section_id=1
        ),
        make_fragment(
            DMFXPy, fragment_type=2, fragment_size=0x10, fragment_owning_section_id=2
        ),
    ]
    map_file.resolvedSymbols = [
        make_symbol(DMFXPy),
        make_symbol(
            DMFXPy,
            symbol_name_id=13,
            symbol_value=0x1004,
            input_section_id=1,
            symbol_size=0x10,
            input_file_id=2,
            is_function_type=True,
        ),
        make_symbol(
            DMFXPy,
            symbol_name_id=14,
            symbol_value=0x3008,
            input_section_id=2,
            symbol_size=4,
            input_file_id=2,
            symbol_binding=1,
            is_common=True,
            is_object_type=True,
        ),
        make_symbol(
            DMFXPy,
            symbol_name_id=15,
            symbol_value=0x1000,
            input_section_id=1,
            symbol_size=0,
            input_file_id=2,
            symbol_binding=2,
            is_section_type=True,
        ),
        make_symbol(
            DMFXPy,
            symbol_name_id=16,
            symbol_value=0,
            input_section_id=0,
            symbol_size=0,
            input_file_id=2,
            symbol_binding=2,
            is_file_type=True,
        ),
        make_symbol(
            DMFXPy,
            symbol_name_id=17,
            symbol_value=0x1018,
            input_section_id=1,
            symbol_size=1,
            input_file_id=2,
            is_no_type=True,
        ),
    ]
    map_file.commonSymbols = [
        make_common_symbol(DMFXPy),
        make_common_symbol(
            DMFXPy,
            common_symbol_id=1,
            symbol_size=4,
            output_section_id=2,
            input_file_id=2,
            resolved_symbol_id=2,
        ),
    ]
    map_file.trampolines = [
        make_trampoline(
            DMFXPy,
            trampoline_symbol_id=1,
            target_symbol_id=2,
            output_section_id=1,
        )
    ]
    map_file.linkerScriptFiles = [
        make_linker_script_file(
            DMFXPy,
            file_id=0,
            file_path="/build/complete/linker.ld",
            file_contents="SECTIONS { .text : { *(.text) } }\n",
            is_found=True,
        ),
        make_linker_script_file(
            DMFXPy,
            file_id=1,
            file_path="/build/complete/missing.ld",
        ),
    ]
    map_file.elfTypes = make_elf_types(DMFXPy)
    return map_file


def require_equal(actual, expected, description):
    if actual != expected:
        raise AssertionError(
            f"{description} mismatch:\nexpected: {expected!r}\nactual:   {actual!r}"
        )


def normalize(value):
    return " ".join(value.strip().split())


def parse_query_output(path):
    headings = {}
    current_heading = None
    current_entry = None
    for raw_line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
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


def require_record(records, key_field, key_value, expected_fields, description):
    for record in records:
        if record.get(key_field) == key_value:
            for field, expected in expected_fields.items():
                require_equal(record.get(field), expected, f"{description} {key_value} {field}")
            return
    raise AssertionError(f"missing {description} record for {key_value!r}")


def check_query_output(path):
    data = parse_query_output(path)
    for heading in ["Query Request", "Map String Table", "Query Complete"]:
        require_equal(heading in data, True, f"heading {heading}")

    request = data["Query Request"]["fields"]
    for field in ["map_file_option", "elf_option", "output_option", "summary_only"]:
        require_equal(field in request, True, f"Query Request {field}")

    all_fields = {}
    for heading_data in data.values():
        all_fields.update(heading_data["fields"])
    for field, expected in EXPECTED_COUNTS.items():
        require_equal(all_fields.get(field), expected, field)

    header = data["Map Header"]["fields"]
    for field, expected in MAP_HEADER_FIELDS.items():
        require_equal(header.get(field), str(expected), f"Map Header {field}")

    strings = Path(path).read_text(encoding="utf-8", errors="replace")
    for index, value in enumerate(STRINGS):
        require_equal(f"  [{index}] {value}" in strings, True, f"string table {index}")

    paddings = data["Map Output Section Paddings"]["entries"]
    require_record(
        paddings,
        "start_offset",
        "0x1030",
        {
            "end_offset": "0x1038",
            "fill_value": "0xaa",
            "output_section_id": "1",
            "is_alignment": "true",
        },
        "padding",
    )
    require_record(
        paddings,
        "start_offset",
        "0x3030",
        {"end_offset": "0x3034", "fill_value": "0x0", "is_alignment": "false"},
        "padding",
    )

    fragments = data["Map Fragments"]["entries"]
    require_record(
        fragments,
        "fragment_type",
        "1",
        {"fragment_size": "0x8", "fragment_owning_section_id": "1"},
        "fragment",
    )
    require_record(
        fragments,
        "fragment_type",
        "2",
        {"fragment_size": "0x10", "fragment_owning_section_id": "2"},
        "fragment",
    )

    for heading, descriptor in QUERY_RECORDS.items():
        entries = data[heading]["entries"]
        for key_value, fields in descriptor["records"].items():
            require_record(entries, descriptor["key"], key_value, fields, heading)


def object_values(obj, fields):
    return {field: getattr(obj, field) for field in fields}


def require_object_equal(actual, expected, fields, description):
    for field in fields:
        require_equal(getattr(actual, field), getattr(expected, field), f"{description}.{field}")


def check_byte_roundtrip(DMFXPy, cls_name, obj, fields):
    data = obj.to_bytes()
    clone = getattr(DMFXPy, cls_name)()
    clone.from_bytes(data)
    if cls_name == "MapFile":
        require_object_equal(clone.header, obj.header, STRUCT_FIELDS["MapHeader"], "MapFile.header")
        require_equal(clone.strings, obj.strings, "MapFile.strings")
        for attr, element_cls in [
            ("outputSections", "OutputSection"),
            ("rules", "Rule"),
            ("segments", "Segment"),
            ("outputSectionPaddings", "OutputSectionPadding"),
            ("inputTableRecords", "InputTable"),
            ("inputSections", "InputSection"),
            ("fragments", "Fragment"),
            ("resolvedSymbols", "Symbol"),
            ("commonSymbols", "CommonSymbol"),
            ("trampolines", "Trampoline"),
            ("linkerScriptFiles", "LinkerScriptFile"),
        ]:
            actual_records = getattr(clone, attr)
            expected_records = getattr(obj, attr)
            require_equal(len(actual_records), len(expected_records), f"MapFile.{attr}")
            for index, (actual, expected) in enumerate(zip(actual_records, expected_records)):
                require_object_equal(
                    actual,
                    expected,
                    STRUCT_FIELDS[element_cls],
                    f"MapFile.{attr}[{index}]",
                )
        require_equal(
            object_values(clone.elfTypes, STRUCT_FIELDS["ELFTypes"]),
            object_values(obj.elfTypes, STRUCT_FIELDS["ELFTypes"]),
            "MapFile.elfTypes",
        )
        return
    require_equal(object_values(clone, fields), object_values(obj, fields), cls_name)


def check_python_api(path):
    import DMFXPy

    expected = make_map_file(DMFXPy)
    loaded = DMFXPy.load_full_map_file(str(path))

    require_object_equal(
        DMFXPy.load_map_header(str(path)),
        expected.header,
        STRUCT_FIELDS["MapHeader"],
        "load_map_header",
    )
    require_object_equal(loaded.header, expected.header, STRUCT_FIELDS["MapHeader"], "header")
    require_equal(loaded.strings, expected.strings, "strings")
    require_equal(len(DMFXPy.load_map_file(str(path))), 2, "load_map_file tuple size")
    require_equal(DMFXPy.load_map_strings(str(path)), expected.strings, "load_map_strings")

    loader_checks = [
        ("load_output_sections", "outputSections", "OutputSection"),
        ("load_rules", "rules", "Rule"),
        ("load_segments", "segments", "Segment"),
        ("load_output_section_paddings", "outputSectionPaddings", "OutputSectionPadding"),
        ("load_input_table_records", "inputTableRecords", "InputTable"),
        ("load_input_sections", "inputSections", "InputSection"),
        ("load_fragments", "fragments", "Fragment"),
        ("load_resolved_symbols", "resolvedSymbols", "Symbol"),
        ("load_common_symbols", "commonSymbols", "CommonSymbol"),
        ("load_trampolines", "trampolines", "Trampoline"),
        ("load_linker_script_files", "linkerScriptFiles", "LinkerScriptFile"),
    ]
    for loader, attr, cls_name in loader_checks:
        actual_records = getattr(DMFXPy, loader)(str(path))
        expected_records = getattr(expected, attr)
        require_equal(len(actual_records), len(expected_records), loader)
        for index, (actual, wanted) in enumerate(zip(actual_records, expected_records)):
            require_object_equal(actual, wanted, STRUCT_FIELDS[cls_name], f"{loader}[{index}]")

    actual_elf_types = DMFXPy.load_elf_types(str(path))
    require_equal(
        object_values(actual_elf_types, STRUCT_FIELDS["ELFTypes"]),
        object_values(expected.elfTypes, STRUCT_FIELDS["ELFTypes"]),
        "load_elf_types",
    )

    samples = {
        "MapHeader": expected.header,
        "Segment": expected.segments[0],
        "OutputSection": expected.outputSections[1],
        "OutputSectionPadding": expected.outputSectionPaddings[0],
        "InputTable": expected.inputTableRecords[2],
        "InputSection": expected.inputSections[1],
        "Fragment": expected.fragments[1],
        "Symbol": expected.resolvedSymbols[1],
        "CommonSymbol": expected.commonSymbols[1],
        "Trampoline": expected.trampolines[0],
        "LinkerScriptFile": expected.linkerScriptFiles[0],
        "ELFTypes": expected.elfTypes,
        "MapFile": expected,
    }
    for cls_name, obj in samples.items():
        check_byte_roundtrip(DMFXPy, cls_name, obj, STRUCT_FIELDS[cls_name])

    max_sized_header = make_header(DMFXPy)
    for field in MAP_HEADER_STRING_FIELDS:
        setattr(max_sized_header, field, "x" * 2048)
    check_byte_roundtrip(
        DMFXPy,
        "MapHeader",
        max_sized_header,
        STRUCT_FIELDS["MapHeader"],
    )

    max_sized_linker_script_file = make_linker_script_file(
        DMFXPy,
        file_path="p" * 2048,
        file_contents="c" * 2048,
        is_found=True,
    )
    check_byte_roundtrip(
        DMFXPy,
        "LinkerScriptFile",
        max_sized_linker_script_file,
        STRUCT_FIELDS["LinkerScriptFile"],
    )

    try:
        DMFXPy.load_full_map_file(str(path) + ".missing")
    except RuntimeError as exc:
        require_equal("Unable to open map file" in str(exc), True, "missing map error")
    else:
        raise AssertionError("missing map file did not raise RuntimeError")


def check_python_cli_output(path):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    required_titles = [
        "MapHeader:",
        "Strings:",
        "OutputSection count: 7",
        "Rule count: 2",
        "Segment count: 3",
        "OutputSectionPadding count: 2",
        "InputTable count: 3",
        "InputSection count: 5",
        "Fragment count: 3",
        "Symbol count: 6",
        "CommonSymbol count: 2",
        "Trampoline count: 1",
        "LinkerScriptFile count: 2",
        "ELFTypes:",
    ]
    for title in required_titles:
        require_equal(title in text, True, title)

    for fields in STRUCT_FIELDS.values():
        for field in fields:
            if field in {"header", "strings", "outputSections", "rules", "segments", "outputSectionPaddings", "inputTableRecords", "inputSections", "fragments", "resolvedSymbols", "commonSymbols", "trampolines", "linkerScriptFiles", "elfTypes"}:
                continue
            pattern = re.compile(rf"^\s+{re.escape(field)}(?: count)?:", re.MULTILINE)
            require_equal(bool(pattern.search(text)), True, f"DMFXPy CLI field {field}")

    for expected in [
        "  vendor_name: Qualcomm",
        "  [13]: func_main",
        "  output_section_name_id: 2",
        "  PHDRS: [1, 2]",
        "  is_alignment: True",
        "  member_or_object_file_id: 8",
        "  linker_script_rule_id: 1",
        "  is_function_type: True",
        "  file_path: /build/complete/linker.ld",
        "  elf_section_types count: 4",
        "    1685382481: PT_GNU_STACK",
    ]:
        require_equal(expected in text, True, expected)


def create_fixture(path):
    import DMFXPy

    Path(path).write_bytes(make_map_file(DMFXPy).to_bytes())


def mutate_mapdate_fixture(path):
    import DMFXPy

    map_file_path = Path(path)
    map_file = DMFXPy.load_full_map_file(str(map_file_path))
    map_file.outputSections[1].output_section_size = 0x38
    map_file.resolvedSymbols[1].symbol_size = 0x18
    map_file.resolvedSymbols[2].symbol_name_id = 17

    symbol = DMFXPy.Symbol()
    symbol.symbol_name_id = 13
    symbol.symbol_value = 0x1020
    symbol.input_section_id = 1
    symbol.symbol_size = 4
    symbol.input_file_id = 2
    symbol.is_function_type = True
    map_file.resolvedSymbols.append(symbol)

    map_file_path.write_bytes(map_file.to_bytes())


def unname_segments_fixture(path):
    import DMFXPy

    map_file_path = Path(path)
    map_file = DMFXPy.load_full_map_file(str(map_file_path))
    for segment in map_file.segments:
        segment.segment_name_id = 0

    map_file_path.write_bytes(map_file.to_bytes())



def main():
    parser = argparse.ArgumentParser(description="DMFX complete API test helper")
    subparsers = parser.add_subparsers(dest="command", required=True)

    create_parser = subparsers.add_parser("create")
    create_parser.add_argument("output")

    mutate_parser = subparsers.add_parser("mutate-mapdate")
    mutate_parser.add_argument("map_file")

    unname_parser = subparsers.add_parser("unname-segments")
    unname_parser.add_argument("map_file")

    python_parser = subparsers.add_parser("check-python-api")
    python_parser.add_argument("map_file")

    query_parser = subparsers.add_parser("check-dmfx-query")
    query_parser.add_argument("output")

    cli_parser = subparsers.add_parser("check-dmfx-py")
    cli_parser.add_argument("output")

    args = parser.parse_args()

    if args.command == "create":
        create_fixture(args.output)
    elif args.command == "mutate-mapdate":
        mutate_mapdate_fixture(args.map_file)
    elif args.command == "unname-segments":
        unname_segments_fixture(args.map_file)
    elif args.command == "check-python-api":
        check_python_api(Path(args.map_file))
    elif args.command == "check-dmfx-query":
        check_query_output(Path(args.output))
    elif args.command == "check-dmfx-py":
        check_python_cli_output(Path(args.output))


if __name__ == "__main__":
    main()
