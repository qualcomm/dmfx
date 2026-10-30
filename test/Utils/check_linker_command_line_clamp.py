#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import sys
from pathlib import Path


def fail(message: str) -> int:
    print(f"error: {message}", file=sys.stderr)
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate MapHeader.linker_command_line contents."
    )
    parser.add_argument("map_file")
    parser.add_argument("--token", required=True)
    parser.add_argument("--min-length", type=int, default=1)
    args = parser.parse_args()

    map_file = Path(args.map_file)
    if not map_file.is_file():
        return fail(f"map file does not exist: {map_file}")

    try:
        import DMFXPy  # type: ignore
    except ModuleNotFoundError as exc:
        return fail(f"failed to import DMFXPy: {exc}")

    header = DMFXPy.load_map_header(str(map_file))
    command_line = header.linker_command_line
    length = len(command_line)
    has_token = int(args.token in command_line)

    print(f"linker_command_line_length: {length}")
    print(f"has_tail_token: {has_token}")

    if length < args.min_length:
        return fail(
            "linker_command_line shorter than expected: "
            f"expected >= {args.min_length}, got {length}"
        )
    if not has_token:
        return fail(f"missing expected token: {args.token}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
