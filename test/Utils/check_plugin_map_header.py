#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import sys
from pathlib import Path


def fail(message: str) -> int:
    print(f"error: {message}", file=sys.stderr)
    return 1


def require_non_empty_string(header: object, field_name: str) -> None:
    value = getattr(header, field_name)
    if not isinstance(value, str) or not value.strip():
        raise AssertionError(f"MapHeader.{field_name} is empty")


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_plugin_map_header.py <map-file>", file=sys.stderr)
        return 2

    map_file = Path(sys.argv[1])
    if not map_file.is_file():
        return fail(f"map file does not exist: {map_file}")

    try:
        import DMFXPy  # type: ignore
    except ModuleNotFoundError as exc:
        return fail(f"failed to import DMFXPy: {exc}")

    header = DMFXPy.load_map_header(str(map_file))

    optional_fields = [
        "vendor_name",
        "version_info",
        "target_vendor_name",
        "os_name",
    ]
    for field_name in optional_fields:
        if not isinstance(getattr(header, field_name), str):
            return fail(f"MapHeader.{field_name} must be a string")

    non_empty_fields = [
        "map_file_major_minor_version",
        "architecture_name",
        "link_type",
        "cpu_arch_version",
        "target_triple",
        "linker_command_line",
        "target_emulation",
        "link_launch_directory",
    ]
    for field_name in non_empty_fields:
        try:
            require_non_empty_string(header, field_name)
        except AssertionError as exc:
            return fail(str(exc))

    if "hexagon" not in header.architecture_name.lower():
        return fail(
            "MapHeader.architecture_name does not include expected target arch"
        )
    if "hexagon" not in header.target_triple.lower():
        return fail("MapHeader.target_triple does not include expected target arch")

    if header.address_size not in (32, 64):
        return fail(
            f"MapHeader.address_size has invalid value: {header.address_size}"
        )

    if header.max_gp_size == 0:
        return fail("MapHeader.max_gp_size must be non-zero")

    if header.abi_page_size == 0:
        return fail("MapHeader.abi_page_size must be non-zero")

    valid_link_types = {
        "Static",
        "Dynamic and Bsymbolic set",
        "Dynamic and Bsymbolic not set",
    }
    if header.link_type not in valid_link_types:
        return fail(
            f"MapHeader.link_type has unexpected value: "
            f"{header.link_type}"
        )

    required_command_tokens = ("--dmfx", "-Map")
    missing_tokens = []
    for token in required_command_tokens:
        if token not in header.linker_command_line:
            missing_tokens.append(token)
    if missing_tokens:
        return fail(
            "MapHeader.linker_command_line is missing expected tokens: "
            + ", ".join(missing_tokens)
        )

    if header.entry_symbol_id != 0:
        return fail(
            f"MapHeader.entry_symbol_id expected 0, got {header.entry_symbol_id}"
        )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
