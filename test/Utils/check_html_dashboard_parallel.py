# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import hashlib
from pathlib import Path


def snapshot(directory):
    directory = Path(directory)
    return {
        entry.name: hashlib.sha256(entry.read_bytes()).hexdigest()
        for entry in directory.iterdir() if entry.is_file()
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("serial")
    parser.add_argument("parallel")
    arguments = parser.parse_args()
    expected = snapshot(arguments.serial)
    actual = snapshot(arguments.parallel)
    assert expected, "Serial dashboard is empty"
    assert expected == actual, "Parallel export differs or leaves temporary files"
    print(f"Parallel export matches serial output: {len(expected)} files")


if __name__ == "__main__":
    main()
