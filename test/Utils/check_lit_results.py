#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Fail if lit reported Unsupported tests outside the allowlist.

Usage: check_lit_results.py <lit-results.json> <allowlist-file>

Allowlist lines are substrings matched against unsupported test names;
prefix `win:`/`linux:` restricts a line to that platform family. Blank
lines and `#` comments are ignored. This guards against whole test groups
silently becoming Unsupported in CI (lit still exits 0) — see
test/lit-unsupported-allowlist.txt.
"""

import json
import os
import sys
from pathlib import Path


def result_code(test):
    result = test.get("result", test.get("code", ""))
    if isinstance(result, dict):
        return str(result.get("code") or result.get("name") or "")
    return str(result)


def unsupported_names(payload):
    names = []

    def walk(node):
        if isinstance(node, dict):
            if "name" in node and "UNSUPPORTED" in result_code(node).upper():
                names.append(str(node["name"]))
                return
            for value in node.values():
                walk(value)
        elif isinstance(node, list):
            for item in node:
                walk(item)

    walk(payload)
    return names


def main():
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} <lit-results.json> <allowlist>")
    results_path, allowlist_path = sys.argv[1], sys.argv[2]

    payload = json.loads(Path(results_path).read_text(encoding="utf-8"))
    unsupported = unsupported_names(payload)
    if not payload:
        raise SystemExit("lit results are empty")

    platform = "win" if os.name == "nt" else "linux"
    allowed = []
    for line in Path(allowlist_path).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        prefix, _, pattern = line.partition(":")
        if prefix in ("win", "linux"):
            if prefix != platform:
                continue
            allowed.append(pattern)
        else:
            allowed.append(line)

    unexpected = [
        name for name in unsupported
        if not any(pattern in name for pattern in allowed)
    ]
    print(f"Unsupported tests: {len(unsupported)}; unexpected: {len(unexpected)}")
    for name in unsupported:
        print(f"  {'allowed' if name not in unexpected else 'UNEXPECTED'}: {name}")
    if unexpected:
        raise SystemExit(
            "Unsupported tests outside the allowlist (see "
            "test/lit-unsupported-allowlist.txt)"
        )


if __name__ == "__main__":
    main()
