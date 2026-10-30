#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def run(command, cwd=None, env=None, check=True):
    print("+ " + " ".join(str(part) for part in command), flush=True)
    return subprocess.run(command, cwd=cwd, env=env, check=check)


def collect_objects(build_root):
    executable_suffix = ".exe" if os.name == "nt" else ""
    candidates = sorted((build_root / "dmfx_app" / "tools").glob(f"*{executable_suffix}"))
    candidates.extend(sorted((build_root / "test").glob(f"*-probe{executable_suffix}")))
    candidates.extend(sorted((build_root / "test").glob(f"*-test{executable_suffix}")))
    for directory in (build_root / "dmfx_plugin", build_root / "dmfx_app" / "lib" / "Plugin", build_root / "test"):
        for pattern in ("*.so", "*.dylib", "*.dll", "DMFXPy*.pyd"):
            candidates.extend(sorted(directory.glob(pattern)))
    return [path for path in candidates if path.is_file() and (path.suffix in {".so", ".dylib", ".dll", ".pyd", ".exe"} or os.access(path, os.X_OK))]


def main():
    parser = argparse.ArgumentParser(
        description="Run DMFX tests and print llvm-cov coverage reports."
    )
    parser.add_argument("--build-root", required=True)
    parser.add_argument("--source-root", required=True)
    parser.add_argument("--lit-script", required=True)
    parser.add_argument("--llvm-profdata", required=True)
    parser.add_argument("--llvm-cov", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--format", choices=["text", "html"], default="text")
    parser.add_argument("--lit-arg", action="append", default=[])
    args = parser.parse_args()

    build_root = Path(args.build_root).resolve()
    source_root = Path(args.source_root).resolve()
    output_dir = Path(args.output_dir).resolve()
    profile_dir = output_dir / "profiles"
    merged_profile = output_dir / "dmfx.profdata"

    shutil.rmtree(output_dir, ignore_errors=True)
    profile_dir.mkdir(parents=True, exist_ok=True)

    env = os.environ.copy()
    env["LLVM_PROFILE_FILE"] = str(profile_dir / "dmfx-%p-%m.profraw")

    test_result = run([sys.executable, args.lit_script, str(build_root / "test"), "-a", "-j8", *args.lit_arg], env=env, check=False)

    profraw_files = sorted(profile_dir.glob("*.profraw"))
    if not profraw_files:
        raise SystemExit("no llvm-cov .profraw files were generated")

    run([args.llvm_profdata, "merge", "-sparse", *profraw_files, "-o", merged_profile])

    objects = collect_objects(build_root)
    if not objects:
        raise SystemExit("no coverage-enabled DMFX objects were found")

    object_args = []
    for obj in objects[1:]:
        object_args.extend(["-object", obj])

    ignore_regex = [
        r".*/test/.*",
        r".*/CMakeFiles/.*",
        r".*/_deps/.*",
        r".*/usr/include/.*",
    ]
    ignore_args = []
    for regex in ignore_regex:
        ignore_args.extend(["-ignore-filename-regex", regex])

    common_args = [
        args.llvm_cov,
        "report",
        objects[0],
        *object_args,
        "-instr-profile",
        merged_profile,
        *ignore_args,
        str(source_root / "dmfx_app"),
        str(source_root / "dmfx_plugin"),
        str(source_root / "dmfx_schema"),
    ]

    print("\nDMFX llvm-cov summary")
    print("==========================")
    summary = subprocess.check_output([str(part) for part in common_args], text=True)
    print(summary, end="")
    (output_dir / "summary.txt").write_text(summary, encoding="utf-8")
    run([args.llvm_cov, "export", objects[0], *object_args, "-instr-profile", merged_profile, *ignore_args, "-format=lcov", *common_args[-3:]])

    if args.format == "html":
        html_dir = output_dir / "html"
        run([
            args.llvm_cov,
            "show",
            objects[0],
            *object_args,
            "-instr-profile",
            merged_profile,
            *ignore_args,
            "-format=html",
            f"-output-dir={html_dir}",
            str(source_root / "dmfx_app"),
            str(source_root / "dmfx_plugin"),
            str(source_root / "dmfx_schema"),
        ])
        print(f"HTML llvm-cov report: {html_dir}")

    if test_result.returncode:
        raise SystemExit("lit tests failed; coverage artifacts are diagnostic, not a passing result")


if __name__ == "__main__":
    main()
