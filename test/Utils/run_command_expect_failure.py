# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import argparse
import os
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--stdout", required=True)
    parser.add_argument("--stderr", required=True)
    parser.add_argument("--result", required=True)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()

    if not args.command or args.command[0] != "--":
        parser.error("expected '--' before the command")

    environment = os.environ.copy()
    environment["QT_QPA_PLATFORM"] = "offscreen"
    with open(args.stdout, "w", encoding="utf-8") as stdout_file, open(
        args.stderr, "w", encoding="utf-8"
    ) as stderr_file:
        result = subprocess.run(
            args.command[1:],
            env=environment,
            stdout=stdout_file,
            stderr=stderr_file,
            check=False,
        )

    if result.returncode == 0:
        print("command unexpectedly succeeded", file=sys.stderr)
        return 1

    with open(args.result, "w", encoding="utf-8") as result_file:
        result_file.write(f"exit_code={result.returncode}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
