# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path

import DMFXPy
from check_dmfx_complete import (
    make_input_section,
    make_map_file,
    make_output_section,
    make_rule,
    make_symbol,
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("path", type=Path)
    args = parser.parse_args()
    fixture = make_map_file(DMFXPy)
    fixture.outputSections = [
        make_output_section(
            DMFXPy,
            output_section_name_id=2,
            output_section_size=128,
            output_section_permissions=6,
        )
        for index in range(500)
    ]
    fixture.rules = [
        make_rule(
            DMFXPy,
            rule_id=index,
            output_section_id=index % 500,
            rule_string_id=9,
        )
        for index in range(2000)
    ]
    fixture.inputSections = [
        make_input_section(
            DMFXPy,
            input_section_id=9,
            input_file_id=1,
            output_section_id=index % 500,
            linker_script_rule_id=index % 2000,
            section_size=32,
            elf_section_type=1,
            elf_section_flag=6,
        )
        for index in range(5000)
    ]
    fixture.resolvedSymbols = [
        make_symbol(
            DMFXPy,
            symbol_name_id=13,
            input_section_id=index % 5000,
            input_file_id=1,
            symbol_size=16,
        )
        for index in range(10000)
    ]
    args.path.write_bytes(fixture.to_bytes())


if __name__ == "__main__":
    main()
