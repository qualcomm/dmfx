# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
from pathlib import Path

from check_dmfx_complete import (make_input_section, make_input_table,
                                 make_map_file, make_output_section, make_symbol)


def create(filename, new):
    import DMFXPy

    data = make_map_file(DMFXPy)
    strings = list(data.strings)

    def string_id(value):
        strings.append(value)
        return len(strings) - 1

    data.inputTableRecords = [make_input_table(DMFXPy), make_input_table(
        DMFXPy, member_or_object_file_id=string_id('input.o'))]
    outputs = [make_output_section(DMFXPy)]
    inputs = [make_input_section(DMFXPy)]
    symbols = [make_symbol(DMFXPy)]
    maximum = (1 << 64) - 1
    for name, old_size, new_size in (
        ('.text', 1025, 2049), ('.data', 9000, 2000), ('.removed', 4096, None),
        ('.added', None, 32768), ('.zero', 0, 0), ('.huge', maximum, 0),
        ('.growth', 0, maximum), ('.tie', 1026, 2050), ('.medium', 2048, 5120),
    ):
        size = new_size if new else old_size
        if size is None:
            continue
        output_id = len(outputs)
        inputs.append(make_input_section(
            DMFXPy, input_section_id=string_id(name + '.input'),
            output_section_id=output_id, input_file_id=1,
            section_size=size, elf_section_type=1, elf_section_flag=2))
        outputs.append(make_output_section(
            DMFXPy, output_section_name_id=string_id(name),
            output_section_size=size, output_section_type=1,
            output_section_permissions=2))
        symbols.append(make_symbol(
            DMFXPy, symbol_name_id=string_id('symbol_' + name),
            input_section_id=len(inputs) - 1, input_file_id=1,
            symbol_size=2 if new else 1, is_object_type=True))
    # Same symbol in .text (input index 1) differing only by binding:
    # Global (0) in the old build, Weak (1) in the new build.
    symbols.append(make_symbol(
        DMFXPy, symbol_name_id=string_id('symbol_binding_flip'),
        input_section_id=1, input_file_id=1,
        symbol_size=2, is_object_type=True, symbol_binding=1 if new else 0))
    data.outputSections = outputs
    data.inputSections = inputs
    data.resolvedSymbols = symbols
    data.commonSymbols = []
    data.trampolines = []
    data.fragments = []
    data.strings = strings
    Path(filename).write_bytes(data.to_bytes())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('old')
    parser.add_argument('new')
    args = parser.parse_args()
    create(args.old, False)
    create(args.new, True)


if __name__ == '__main__':
    main()
