#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys


def fail(message: str) -> None:
    raise AssertionError(message)


def main() -> None:
    if len(sys.argv) != 2:
        fail("usage: check_common_symbols.py MAPFILE")

    import DMFXPy

    map_file = DMFXPy.load_full_map_file(sys.argv[1])
    try:
        var_name_id = map_file.strings.index("var")
    except ValueError as error:
        raise AssertionError("missing common symbol name 'var'") from error

    common_symbols = [
        symbol
        for symbol in map_file.resolvedSymbols
        if symbol.symbol_name_id == var_name_id and symbol.is_common
    ]
    if len(common_symbols) != 1:
        fail(f"expected one common resolved symbol for 'var', got {len(common_symbols)}")

    common_symbol = common_symbols[0]
    if common_symbol.symbol_size != 200 or not common_symbol.is_object_type:
        fail("resolved common symbol did not preserve expected metadata")

    matching_records = [
        record
        for record in map_file.commonSymbols
        if record.resolved_symbol_id < len(map_file.resolvedSymbols)
        and map_file.resolvedSymbols[record.resolved_symbol_id].symbol_name_id
        == var_name_id
    ]
    if len(matching_records) != 1:
        fail(f"expected one common-symbol record for 'var', got {len(matching_records)}")

    record = matching_records[0]
    if record.symbol_size != 200 or record.is_garbage_collected:
        fail("common-symbol record did not preserve expected metadata")
    if record.output_section_id >= len(map_file.outputSections):
        fail("common-symbol record has an invalid output-section reference")
    if record.input_file_id >= len(map_file.inputTableRecords):
        fail("common-symbol record has an invalid input-file reference")

    print("common symbol metadata and references are consistent")


if __name__ == "__main__":
    main()
