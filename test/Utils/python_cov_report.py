#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def run(command, env=None):
    print("+ " + " ".join(str(part) for part in command), flush=True)
    subprocess.run(command, env=env, check=True)


def require_coverage():
    try:
        import coverage  # noqa: F401
    except ImportError as error:
        raise SystemExit(
            "coverage.py is required for dmfx-python-cov; "
            "install it for the Python interpreter used by CMake"
        ) from error


def write_text(path, contents):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(contents, encoding="utf-8")


def make_python_wrapper(bin_dir, real_python, site_dir, rcfile, coverage_file):
    wrapper = bin_dir / "python3"
    script = f"""#!/bin/sh
export COVERAGE_FILE=\"{coverage_file}\"
export COVERAGE_PROCESS_START=\"{rcfile}\"
export PYTHONPATH=\"{site_dir}${{PYTHONPATH:+:$PYTHONPATH}}\"
exec \"{real_python}\" \"$@\"
"""
    write_text(wrapper, script)
    wrapper.chmod(0o755)
    python = bin_dir / "python"
    if python.exists() or python.is_symlink():
        python.unlink()
    python.symlink_to(wrapper.name)


def make_coverage_config(rcfile, source_root):
    write_text(
        rcfile,
        f"""[run]
branch = True
parallel = True
source =
    {source_root / "dmfx_plugin"}
omit =
    */coverage_report.py
    */llvm_cov_report.py
    */python_cov_report.py

[report]
show_missing = True
skip_empty = True
""",
    )


def make_sitecustomize(site_dir):
    write_text(
        site_dir / "sitecustomize.py",
        """import coverage

coverage.process_startup()
""",
    )


def main():
    parser = argparse.ArgumentParser(
        description="Run DMFX tests and print Python coverage reports."
    )
    parser.add_argument("--build-root", required=True)
    parser.add_argument("--source-root", required=True)
    parser.add_argument("--lit-script", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--format", choices=["text", "html"], default="text")
    parser.add_argument("--fail-under", type=float, default=0.0)
    args = parser.parse_args()

    require_coverage()

    build_root = Path(args.build_root).resolve()
    source_root = Path(args.source_root).resolve()
    output_dir = Path(args.output_dir).resolve()
    bin_dir = output_dir / "bin"
    site_dir = output_dir / "site"
    coverage_file = output_dir / ".coverage"
    rcfile = output_dir / ".coveragerc"

    shutil.rmtree(output_dir, ignore_errors=True)
    bin_dir.mkdir(parents=True, exist_ok=True)
    site_dir.mkdir(parents=True, exist_ok=True)

    make_coverage_config(rcfile, source_root)
    make_sitecustomize(site_dir)
    make_python_wrapper(bin_dir, sys.executable, site_dir, rcfile, coverage_file)

    env = os.environ.copy()
    env["COVERAGE_FILE"] = str(coverage_file)
    env["COVERAGE_PROCESS_START"] = str(rcfile)
    env["PATH"] = f"{bin_dir}{os.pathsep}{env.get('PATH', '')}"

    run([sys.executable, args.lit_script, str(build_root / "test"), "-a", "-j8"], env=env)

    data_files = sorted(output_dir.glob(".coverage.*"))
    if not data_files:
        raise SystemExit("no Python coverage data files were generated")

    run([sys.executable, "-m", "coverage", "combine", "--data-file", coverage_file, output_dir])

    print("\nDMFX Python coverage summary")
    print("=================================")
    report_command = [
        sys.executable,
        "-m",
        "coverage",
        "report",
        "--data-file",
        coverage_file,
        "--rcfile",
        rcfile,
    ]
    if args.fail_under > 0.0:
        report_command.append(f"--fail-under={args.fail_under}")
    run(report_command)

    if args.format == "html":
        html_dir = output_dir / "html"
        run([
            sys.executable,
            "-m",
            "coverage",
            "html",
            "--data-file",
            coverage_file,
            "--rcfile",
            rcfile,
            f"--directory={html_dir}",
        ])
        print(f"HTML Python coverage report: {html_dir}")


if __name__ == "__main__":
    main()
