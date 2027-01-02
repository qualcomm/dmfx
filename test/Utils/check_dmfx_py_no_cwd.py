#!/usr/bin/env python3

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""Verify dmfx.py never imports DMFXPy from the current working directory.

Creates an attacker directory containing dmfx_plugin/DMFXPy.so, runs
dmfx.py from there with PYTHONPATH scrubbed, and requires that the module
load fails without referencing the attacker's directory.
"""

import os
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <dmfx.py>")
    dmfx_py = Path(sys.argv[1]).resolve()

    with tempfile.TemporaryDirectory() as tmp:
        attacker = Path(tmp) / "attacker"
        (attacker / "dmfx_plugin").mkdir(parents=True)
        (attacker / "dmfx_plugin" / "DMFXPy.so").write_text("not a library\n")
        (attacker / "DMFXPy.so").write_text("not a library\n")

        env = dict(os.environ)
        env.pop("PYTHONPATH", None)
        result = subprocess.run(
            [sys.executable, str(dmfx_py), "--help"],
            cwd=str(attacker),
            env=env,
            capture_output=True,
            text=True,
            check=False,
        )

    output = result.stdout + result.stderr
    if result.returncode == 0:
        raise SystemExit("dmfx.py unexpectedly imported DMFXPy from CWD")
    if str(attacker) in output:
        raise SystemExit(f"CWD was searched for DMFXPy:\n{output}")
    if "DMFXPy" not in output:
        raise SystemExit(f"unexpected failure output:\n{output}")
    print("dmfx.py does not load DMFXPy from the current working directory")


if __name__ == "__main__":
    main()
