#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys
from pathlib import Path


def fail(message):
    raise AssertionError(message)


def main():
    if len(sys.argv) != 3:
        fail("usage: check_dmfx_linker_script_files.py MAPFILE INPUTS")

    import DMFXPy

    map_file = DMFXPy.load_full_map_file(sys.argv[1])
    inputs = Path(sys.argv[2]).resolve()
    records = DMFXPy.load_linker_script_files(sys.argv[1])
    map_file_records = map_file.linkerScriptFiles
    expected_names = {"script.t", "a.t", "b.t", "c.t", "d.t", "e.t", "f.t"}

    if len(records) != len(map_file_records):
        fail("linker-script loader disagrees with load_full_map_file")
    for index, (record, map_file_record) in enumerate(zip(records, map_file_records)):
        for field in ("file_id", "file_path", "file_contents", "is_found"):
            if getattr(record, field) != getattr(map_file_record, field):
                fail(f"loader record {index} field {field} disagrees with MapFile")

    if len(records) != len(expected_names):
        fail(f"expected {len(expected_names)} records, got {len(records)}")

    by_name = {}
    for record in records:
        path = Path(record.file_path).resolve()
        if path.parent != inputs:
            fail(f"unexpected linker script path: {record.file_path}")
        if not record.is_found:
            fail(f"linker script was not marked found: {record.file_path}")
        by_name[path.name] = record

    if set(by_name) != expected_names:
        fail(f"unexpected linker script names: {sorted(by_name)}")

    for name, record in by_name.items():
        expected_contents = (inputs / name).read_text()
        if record.file_contents != expected_contents:
            fail(f"contents mismatch for {name!r}: {record.file_contents!r}")

    print(f"linker_script_files={len(records)}")
    print("root and included linker script contents are recorded")


if __name__ == "__main__":
    main()
