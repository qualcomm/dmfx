#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import subprocess
import sys
import tempfile
from pathlib import Path


AR_MAGIC = b"!<arch>\n"
AR_HEADER_SIZE = 60


def format_field(value: str, width: int) -> bytes:
    encoded = value.encode("ascii")
    if len(encoded) > width:
        encoded = encoded[:width]
    return encoded.ljust(width, b" ")


def make_header(name: str, size: int) -> bytes:
    normalized_name = name if name.endswith("/") else f"{name}/"
    return b"".join(
        [
            format_field(normalized_name, 16),
            format_field("0", 12),   # timestamp
            format_field("0", 6),    # uid
            format_field("0", 6),    # gid
            format_field("100644", 8),  # mode
            format_field(str(size), 10),
            b"`\n",
        ]
    )


def append_member(archive_data: bytearray, member_name: str, member_data: bytes) -> None:
    archive_data.extend(make_header(member_name, len(member_data)))
    archive_data.extend(member_data)
    if len(member_data) % 2 == 1:
        archive_data.extend(b"\n")


def main() -> int:
    if len(sys.argv) != 2:
        print(f"usage: {sys.argv[0]} <output-archive>", file=sys.stderr)
        return 2

    output_archive = Path(sys.argv[1]).resolve()
    script_dir = Path(__file__).resolve().parent
    elf_fixture_script = script_dir / "make_elf_reader_fixture.py"

    with tempfile.TemporaryDirectory(prefix="dmfx-archive-fixture-") as temp_dir:
        temp_dir_path = Path(temp_dir)
        alpha_path = temp_dir_path / "alpha.elf"
        beta_path = temp_dir_path / "beta.elf"

        subprocess.run(
            [sys.executable, str(elf_fixture_script), str(alpha_path)],
            check=True,
        )
        subprocess.run(
            [sys.executable, str(elf_fixture_script), str(beta_path)],
            check=True,
        )

        alpha_data = alpha_path.read_bytes()
        beta_data = beta_path.read_bytes()

    archive_data = bytearray(AR_MAGIC)
    append_member(archive_data, "alpha.o", alpha_data)
    append_member(archive_data, "beta.o", beta_data)

    output_archive.write_bytes(archive_data)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
