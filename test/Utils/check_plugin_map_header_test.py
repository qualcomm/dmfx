# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

from contextlib import redirect_stderr
from io import StringIO
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

import check_plugin_map_header


OPTIONAL_FIELDS = (
    "vendor_name",
    "version_info",
    "target_vendor_name",
    "os_name",
)
MANDATORY_FIELDS = (
    "map_file_major_minor_version",
    "architecture_name",
    "link_type",
    "cpu_arch_version",
    "target_triple",
    "linker_command_line",
    "target_emulation",
    "link_launch_directory",
)


class PluginMapHeaderCheckerTest(unittest.TestCase):
    def setUp(self):
        temporary_directory = TemporaryDirectory()
        self.addCleanup(temporary_directory.cleanup)
        self.map_file = Path(temporary_directory.name) / "test.map.bin"
        self.map_file.touch()
        self.header = SimpleNamespace(
            vendor_name="Qualcomm",
            version_info="23.0",
            map_file_major_minor_version="23.0",
            architecture_name="Hexagon",
            target_vendor_name="QTI",
            os_name="ELFOSABI_NONE",
            link_type="Static",
            cpu_arch_version="v73",
            target_triple="hexagon-unknown-elf",
            address_size=32,
            max_gp_size=8,
            abi_page_size=4096,
            linker_command_line="ld.eld --dmfx -Map test.map input.o",
            target_emulation="elf32hexagon",
            link_launch_directory="/build/test",
            entry_symbol_id=0,
        )

    def assert_result(self, expected_status, expected_error=""):
        load_map_header = Mock(return_value=self.header)
        dmfx_module = SimpleNamespace(load_map_header=load_map_header)
        stderr = StringIO()
        with patch.object(sys, "argv", ["checker", str(self.map_file)]):
            with patch.dict(sys.modules, {"DMFXPy": dmfx_module}):
                with redirect_stderr(stderr):
                    status = check_plugin_map_header.main()
        self.assertEqual(status, expected_status)
        self.assertEqual(
            stderr.getvalue(), f"error: {expected_error}\n" if expected_error else ""
        )
        load_map_header.assert_called_once_with(str(self.map_file))

    def test_fully_populated_header(self):
        self.assert_result(0)

    def test_empty_optional_fields_individually(self):
        for field_name in OPTIONAL_FIELDS:
            with self.subTest(field=field_name):
                original_value = getattr(self.header, field_name)
                setattr(self.header, field_name, "")
                self.assert_result(0)
                setattr(self.header, field_name, original_value)

    def test_empty_optional_fields_together(self):
        for field_name in OPTIONAL_FIELDS:
            setattr(self.header, field_name, "")
        self.header.target_triple = "hexagon--"
        self.assert_result(0)

    def test_non_string_optional_fields(self):
        for field_name in OPTIONAL_FIELDS:
            original_value = getattr(self.header, field_name)
            for value in (None, 0, False, [], b"vendor"):
                with self.subTest(field=field_name, value=value):
                    setattr(self.header, field_name, value)
                    self.assert_result(1, f"MapHeader.{field_name} must be a string")
            setattr(self.header, field_name, original_value)

    def test_empty_or_non_string_mandatory_fields(self):
        for field_name in MANDATORY_FIELDS:
            original_value = getattr(self.header, field_name)
            for value in ("", " \t\n", None, 0, False, [], b"value"):
                with self.subTest(field=field_name, value=value):
                    setattr(self.header, field_name, value)
                    self.assert_result(1, f"MapHeader.{field_name} is empty")
            setattr(self.header, field_name, original_value)

    def test_invalid_architecture_and_triple(self):
        for field_name in ("architecture_name", "target_triple"):
            with self.subTest(field=field_name):
                original_value = getattr(self.header, field_name)
                setattr(self.header, field_name, "aarch64-unknown-elf")
                self.assert_result(
                    1, f"MapHeader.{field_name} does not include expected target arch"
                )
                setattr(self.header, field_name, original_value)

    def test_address_sizes(self):
        for value in (32, 64):
            with self.subTest(value=value):
                self.header.address_size = value
                self.assert_result(0)
        for value in (0, 16, 128, "32", None):
            with self.subTest(value=value):
                self.header.address_size = value
                self.assert_result(1, f"MapHeader.address_size has invalid value: {value}")

    def test_zero_gp_and_abi_sizes(self):
        for field_name in ("max_gp_size", "abi_page_size"):
            with self.subTest(field=field_name):
                original_value = getattr(self.header, field_name)
                setattr(self.header, field_name, 0)
                self.assert_result(1, f"MapHeader.{field_name} must be non-zero")
                setattr(self.header, field_name, original_value)

    def test_link_types(self):
        for value in ("Dynamic and Bsymbolic set", "Dynamic and Bsymbolic not set"):
            with self.subTest(value=value):
                self.header.link_type = value
                self.assert_result(0)
        self.header.link_type = "Unknown"
        self.assert_result(1, "MapHeader.link_type has unexpected value: Unknown")

    def test_missing_linker_command_tokens(self):
        for command, missing in (
            ("ld.eld -Map test.map input.o", "--dmfx"),
            ("ld.eld --dmfx input.o", "-Map"),
            ("ld.eld input.o", "--dmfx, -Map"),
        ):
            with self.subTest(command=command):
                self.header.linker_command_line = command
                self.assert_result(
                    1,
                    "MapHeader.linker_command_line is missing expected tokens: "
                    + missing,
                )

    def test_nonzero_entry_symbol_id(self):
        for value in (1, -1):
            with self.subTest(value=value):
                self.header.entry_symbol_id = value
                self.assert_result(1, f"MapHeader.entry_symbol_id expected 0, got {value}")


if __name__ == "__main__":
    unittest.main()
