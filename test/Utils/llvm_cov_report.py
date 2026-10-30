#!/usr/bin/env python3

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def run(command, cwd=None, env=None):
    print("+ " + " ".join(str(part) for part in command), flush=True)
    subprocess.run(command, cwd=cwd, env=env, check=True)


def collect_objects(build_root):
    candidates = [
        build_root / "dmfx_app" / "tools" / "dmfx-query",
        build_root / "test" / "mapdata-api-probe",
    ]
    candidates.extend(sorted((build_root / "dmfx_plugin").glob("DMFXPy*.so")))
    return [path for path in candidates if path.exists()]


def main():
    parser = argparse.ArgumentParser(
        description="Run DMFXQT tests and print llvm-cov coverage reports."
    )
    parser.add_argument("--build-root", required=True)
    parser.add_argument("--source-root", required=True)
    parser.add_argument("--lit-script", required=True)
    parser.add_argument("--llvm-profdata", required=True)
    parser.add_argument("--llvm-cov", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--format", choices=["text", "html"], default="text")
    args = parser.parse_args()

    build_root = Path(args.build_root).resolve()
    source_root = Path(args.source_root).resolve()
    output_dir = Path(args.output_dir).resolve()
    profile_dir = output_dir / "profiles"
    merged_profile = output_dir / "dmfxqt.profdata"

    shutil.rmtree(output_dir, ignore_errors=True)
    profile_dir.mkdir(parents=True, exist_ok=True)

    env = os.environ.copy()
    env["LLVM_PROFILE_FILE"] = str(profile_dir / "dmfxqt-%p.profraw")

    run([sys.executable, args.lit_script, str(build_root / "test"), "-a", "-j4"], env=env)

    profraw_files = sorted(profile_dir.glob("*.profraw"))
    if not profraw_files:
        raise SystemExit("no llvm-cov .profraw files were generated")

    run([args.llvm_profdata, "merge", "-sparse", *profraw_files, "-o", merged_profile])

    objects = collect_objects(build_root)
    if not objects:
        raise SystemExit("no coverage-enabled DMFXQT objects were found")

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

    print("\nDMFXQT llvm-cov summary")
    print("==========================")
    run(common_args)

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


if __name__ == "__main__":
    main()
