#!/usr/bin/env python3
import argparse
import hashlib
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tarfile

# Official wxWidgets tag v2.8.9.
SOURCE_URL = "https://codeload.github.com/wxWidgets/wxWidgets/tar.gz/refs/tags/v2.8.9"
SOURCE_SHA256 = "47cc799469c00fd86408a3805416385a4acb749107ef3d228533d17222d15ec7"
PREFIX = "i686-w64-mingw32-"
TARGET = "x86-windows-gnu"
TOOLS = {"gcc": "cc", "g++": "c++", "ar": "ar", "ranlib": "ranlib", "dlltool": "dlltool"}
SDK = "-DWINVER=0x0600 -D_WIN32_WINNT=0x0600 -D_WIN32_IE=0x0700"
CFLAGS = f"-O1 {SDK}"
CXXFLAGS = f"-O1 -std=c++03 {SDK} -Wno-error=date-time"


def windres(args):
    options = ["/:target", TARGET, "/:output-format", "coff"]
    paths = {}
    stream = iter(args)
    for arg in stream:
        if arg in ("--include-dir", "--define"):
            options += ["/i" if arg == "--include-dir" else "/d", next(stream)]
        elif arg[:2] in ("-i", "-o"):
            paths[arg[:2]] = arg[2:] or next(stream)
        else:
            raise ValueError(f"Unsupported wxWidgets resource argument: {arg}")
    return ["rc", *options, "--", paths["-i"], paths["-o"]]


def tool(name, args):
    if name == "windres":
        zig_args = windres(args)
    elif name in ("gcc", "g++"):
        lib = Path.cwd() / "lib"
        # wx's makefiles emit GNU library names; Zig needs the generated .dll.a.
        mapped = [str(lib / f"lib{arg[2:]}.dll.a") if arg.startswith("-lwx_") else arg
                  for arg in args if arg != "-mthreads"]
        zig_args = [TOOLS[name], f"--target={TARGET}", *mapped]
    else:
        zig_args = [TOOLS[name], *args]
    zig = os.environ["RETAIL_WX_ZIG"]
    os.execv(zig, [zig, *zig_args])


def main():
    parser = argparse.ArgumentParser(description=f"Source-build Win32 wxWidgets from {SOURCE_URL}")
    parser.add_argument("archive", type=Path, help="official wxWidgets v2.8.9 tar.gz")
    parser.add_argument("workspace", type=Path, help="directory for extracted source and build output")
    parser.add_argument("--zig", default="zig")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()

    source_hash = hashlib.sha256(args.archive.read_bytes()).hexdigest()
    if source_hash != SOURCE_SHA256:
        parser.error(f"wxWidgets archive SHA-256 differs: {source_hash}")

    zig_path = shutil.which(args.zig)
    if not zig_path:
        parser.error(f"Zig not found: {args.zig}")
    zig = str(Path(zig_path).resolve(strict=True))
    if subprocess.check_output([zig, "version"], text=True).strip() != "0.15.2":
        parser.error("Win32 wxWidgets requires Zig 0.15.2")

    root = args.workspace.resolve()
    source = root / "wxWidgets-2.8.9"
    binary = (root / "build").resolve()
    patch = Path(__file__).resolve().with_name("SteamEventLoop.patch")
    patch_hash = hashlib.sha256(patch.read_bytes()).hexdigest()
    stamp = source / ".retail-wx-patch"
    if not source.exists():
        root.mkdir(parents=True, exist_ok=True)
        with tarfile.open(args.archive) as package:
            package.extractall(root, filter="data")
        subprocess.run(["patch", "--batch", "-p1", "-i", str(patch)], cwd=source, check=True)
        stamp.write_text(patch_hash)
    elif not stamp.exists() or stamp.read_text() != patch_hash:
        parser.error(f"{source} does not contain the checked-in wxWidgets patch; choose a clean workspace")

    tools = binary / "zig-tools"
    tools.mkdir(parents=True, exist_ok=True)
    for name in (*TOOLS, "windres"):
        link = tools / (PREFIX + name)
        if not link.is_symlink():
            link.symlink_to(Path(__file__).resolve())
    env = dict(os.environ, RETAIL_WX_ZIG=zig, PATH=f"{tools}{os.pathsep}{os.environ['PATH']}")
    if not (binary / "config.status").exists():
        build_host = subprocess.check_output([str(source / "config.guess")], text=True).strip()
        env.update(wx_cv_cflags_mthread="no", CFLAGS=CFLAGS, CXXFLAGS=CXXFLAGS)
        subprocess.run([str(source / "configure"), f"--build={build_host}", f"--host={PREFIX[:-1]}",
                        "--with-msw", "--enable-shared", "--enable-unicode",
                        "--disable-precomp-headers", "--enable-xrc", "--disable-mediactrl",
                        "--with-expat=builtin", "--with-zlib=builtin", "--with-libpng=builtin",
                        "--with-libjpeg=builtin", "--with-libtiff=builtin"],
                       cwd=binary, env=env, check=True)
    # XRC's actual make prerequisites include base, core, html, adv and base_xml.
    xrc = binary / "lib" / "wxmsw28u_xrc_gcc_custom.dll"
    subprocess.run(["make", f"-j{args.jobs}", f"CFLAGS={CFLAGS}", f"CXXFLAGS={CXXFLAGS}", str(xrc)],
                   cwd=binary, env=env, check=True)
    print(f"-DwxWidgets_CONFIG_EXECUTABLE={binary / 'wx-config'}")


if __name__ == "__main__":
    called_as = Path(sys.argv[0]).name
    if called_as.startswith(PREFIX):
        tool(called_as.removeprefix(PREFIX), sys.argv[1:])
    else:
        main()
