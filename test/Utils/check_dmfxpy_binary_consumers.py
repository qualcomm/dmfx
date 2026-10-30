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
        description="Validate DMFXPy binary consumer basics."
    )
    parser.add_argument("map_file")
    parser.add_argument("--vendor", required=True)
    parser.add_argument("--output-sections", type=int, required=True)
    parser.add_argument("--resolved-symbols", type=int, required=True)
    args = parser.parse_args()

    map_file = Path(args.map_file)
    if not map_file.is_file():
        return fail(f"map file does not exist: {map_file}")

    try:
        import DMFXPy  # type: ignore
    except ModuleNotFoundError as exc:
        return fail(f"failed to import DMFXPy: {exc}")

    header = DMFXPy.load_map_header(str(map_file))
    output_sections = DMFXPy.load_output_sections(str(map_file))
    resolved_symbols = DMFXPy.load_resolved_symbols(str(map_file))

    print(f"vendor={header.vendor_name}")
    print(f"output_sections={len(output_sections)}")
    print(f"resolved_symbols={len(resolved_symbols)}")

    if header.vendor_name != args.vendor:
        return fail(
            f"expected vendor '{args.vendor}', got '{header.vendor_name}'"
        )
    if len(output_sections) != args.output_sections:
        return fail(
            "unexpected output section count: "
            f"expected {args.output_sections}, got {len(output_sections)}"
        )
    if len(resolved_symbols) != args.resolved_symbols:
        return fail(
            "unexpected resolved symbol count: "
            f"expected {args.resolved_symbols}, got {len(resolved_symbols)}"
        )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
