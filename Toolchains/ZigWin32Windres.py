#!/usr/bin/env python3
import os
import subprocess
import sys

options = ["/:target", "x86-windows-gnu", "/:output-format", "coff"]
operands = []
args = iter(sys.argv[1:])
for arg in args:
    if arg == "-O":
        if next(args) != "coff":
            raise SystemExit("expected a COFF resource")
    elif arg == "-I":
        options += ["/i", next(args)]
    elif arg.startswith("-D"):
        options += ["/d", arg[2:]]
    else:
        operands.append(arg)
if len(operands) != 2:
    raise SystemExit(f"expected input and output paths: {operands!r}")
subprocess.run([os.environ["RETAIL_ZIG"], "rc", *options, "--", *operands], check=True)
