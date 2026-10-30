#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: check_contains.py <file> <expected-substring>", file=sys.stderr)
        return 2

    file_path = sys.argv[1]
    expected = sys.argv[2]

    try:
        with open(file_path, "r", encoding="utf-8", errors="replace") as handle:
            content = handle.read()
    except OSError as exc:
        print(f"error: failed to read '{file_path}': {exc}", file=sys.stderr)
        return 1

    if expected in content:
        return 0

    print(
        f"error: expected substring '{expected}' was not found in '{file_path}'",
        file=sys.stderr,
    )
    return 1


if __name__ == "__main__":
    raise SystemExit(main())

