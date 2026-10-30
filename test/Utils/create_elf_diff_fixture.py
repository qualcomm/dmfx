# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import struct
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('source')
    parser.add_argument('old')
    parser.add_argument('new')
    args = parser.parse_args()
    old = bytearray(Path(args.source).read_bytes())
    section_offset = struct.unpack_from('<Q', old, 40)[0]
    section_entry_size = struct.unpack_from('<H', old, 58)[0]
    program_offset = struct.unpack_from('<Q', old, 32)[0]
    struct.pack_into('<I', old, section_offset + 2 * section_entry_size + 4, 0x60000001)
    new = bytearray(old)
    struct.pack_into('<I', new, section_offset + 2 * section_entry_size + 4, 0x60000002)
    struct.pack_into('<Q', new, section_offset + section_entry_size + 8, 0x406)
    struct.pack_into('<I', new, program_offset + 4, 13)
    Path(args.old).write_bytes(old)
    Path(args.new).write_bytes(new)


if __name__ == '__main__':
    main()
