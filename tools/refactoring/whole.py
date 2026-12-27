#!/usr/bin/env python
"""Runs a compiler and writes all that it says in one piece.

    make -j8 CXX="python tools/refactoring/whole.py clang++"

Compilers that run at the same time write into the same output, bit by bit: a warning then stands in the middle of another
one, and reads like one that nobody has seen before. machine.build() lets make start the compilers through this script and
collects the output in a file that is only appended to, where one write is never cut in two."""

import os
import subprocess
import sys


def main(command):
    p = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if p.stdout:
        sys.stderr.flush()
        os.write(sys.stderr.fileno(), p.stdout)
    return p.returncode if p.returncode >= 0 else 128 - p.returncode  # stopped by a signal


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
