# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import ast
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock


def load_filter_runtime_library_paths(symbol_checker):
    config_path = Path(__file__).resolve().parents[1] / "lit.cfg.py"
    config_tree = ast.parse(config_path.read_text(), filename=str(config_path))
    helper_nodes = [
        node
        for node in config_tree.body
        if isinstance(node, ast.FunctionDef)
        and node.name == "_filter_runtime_library_paths"
    ]
    if len(helper_nodes) != 1:
        raise AssertionError("Expected one _filter_runtime_library_paths helper")
    helper_module = ast.Module(body=helper_nodes, type_ignores=[])
    namespace = {
        "os": os,
        "_has_required_libcpp_symbols": symbol_checker,
    }
    exec(compile(helper_module, str(config_path), "exec"), namespace)
    return namespace["_filter_runtime_library_paths"]


class LitRuntimeLibraryPathsTest(unittest.TestCase):
    def setUp(self):
        temporary_directory = TemporaryDirectory()
        self.addCleanup(temporary_directory.cleanup)
        self.root = Path(temporary_directory.name)
        self.compatible_directories = set()
        self.symbol_checker = Mock(
            side_effect=lambda directory: directory in self.compatible_directories
        )
        self.filter_paths = load_filter_runtime_library_paths(self.symbol_checker)

    def make_directory(self, relative_path, libcpp=False, compatible=False):
        directory = self.root / relative_path
        directory.mkdir(parents=True, exist_ok=True)
        if libcpp:
            (directory / "libc++.so.1").touch()
        directory_path = str(directory)
        if compatible:
            self.compatible_directories.add(directory_path)
        return directory_path

    def assert_paths(self, entries, expected):
        self.assertEqual(
            self.filter_paths(os.pathsep.join(entries)), os.pathsep.join(expected)
        )

    def test_preserves_python_and_qt_directories(self):
        python_directory = self.make_directory("python/lib")
        qt_directory = self.make_directory("qt/lib")
        compatible_directory = self.make_directory(
            "llvm/lib", libcpp=True, compatible=True
        )
        self.assert_paths(
            [python_directory, compatible_directory, qt_directory],
            [compatible_directory, python_directory, qt_directory],
        )

    def test_filters_incompatible_libcpp_directories(self):
        compatible_directory = self.make_directory(
            "compatible/lib", libcpp=True, compatible=True
        )
        incompatible_directory = self.make_directory("incompatible/lib", libcpp=True)
        self.assert_paths(
            [incompatible_directory, compatible_directory], [compatible_directory]
        )

    def test_drops_directory_with_broken_libcpp_symlink(self):
        broken_directory = self.make_directory("broken/lib")
        python_directory = self.make_directory("python/lib")
        libcpp_path = Path(broken_directory) / "libc++.so.1"
        try:
            libcpp_path.symlink_to("missing-libc++.so.1")
        except (OSError, NotImplementedError) as error:
            self.skipTest(f"Cannot create symlinks: {error}")
        self.assertTrue(os.path.lexists(libcpp_path))
        self.assertFalse(libcpp_path.exists())
        self.assert_paths([broken_directory, python_directory], [python_directory])
        self.assert_paths([broken_directory], [])

    def test_preserves_python_without_compatible_libcpp(self):
        python_directory = self.make_directory("python/lib")
        incompatible_directory = self.make_directory("llvm/lib", libcpp=True)
        self.assert_paths(
            [incompatible_directory, python_directory], [python_directory]
        )
        self.assert_paths([python_directory], [python_directory])
        self.assert_paths([incompatible_directory], [])

    def test_orders_and_deduplicates_directories(self):
        python_directory = self.make_directory("python/lib")
        qt_directory = self.make_directory("qt/lib")
        host_first = self.make_directory("a-host/lib", libcpp=True, compatible=True)
        host_last = self.make_directory("z-host/lib", libcpp=True, compatible=True)
        build_first = self.make_directory(
            "build_tools/llvm-18/lib", libcpp=True, compatible=True
        )
        build_last = self.make_directory(
            "build_tools/llvm-19/lib", libcpp=True, compatible=True
        )
        self.assert_paths(
            [
                qt_directory,
                host_last,
                build_last,
                python_directory,
                host_first,
                build_first,
                host_last,
                build_first,
                qt_directory,
                python_directory,
            ],
            [build_first, build_last, host_first, host_last, qt_directory, python_directory],
        )

    def test_drops_missing_and_blank_entries_but_preserves_empty_directory(self):
        empty_directory = self.make_directory("empty")
        missing_directory = str(self.root / "missing")
        regular_file = self.root / "not-a-directory"
        regular_file.touch()
        self.assert_paths(
            ["", missing_directory, "   ", str(regular_file), empty_directory, ""],
            [empty_directory],
        )
        self.assert_paths([missing_directory, str(regular_file)], [])

    def test_strips_whitespace_before_deduplicating(self):
        python_directory = self.make_directory("python/lib")
        compatible_directory = self.make_directory(
            "llvm/lib", libcpp=True, compatible=True
        )
        self.assert_paths(
            [
                f"  {python_directory}  ",
                f"\t{compatible_directory}\t",
                python_directory,
                compatible_directory,
            ],
            [compatible_directory, python_directory],
        )

    def test_empty_input(self):
        self.assertEqual(self.filter_paths(""), "")


if __name__ == "__main__":
    unittest.main()
