"""Build the pinned wxMSW makefile's DLL dependency graph with Ninja."""

import argparse
import hashlib
from pathlib import Path
import os
import re
import shlex
import shutil
import subprocess
import tarfile

from BuildWin32 import CFLAGS, CXXFLAGS, SOURCE_SHA256, SOURCE_URL, TARGET, windres

BUILTIN_LIBS = ("wxregex", "wxzlib", "wxpng", "wxjpeg", "wxtiff", "wxexpat")
DLLS = {
    "base": "baseu", "xml": "baseu_xml", "core": "mswu_core",
    "adv": "mswu_adv", "html": "mswu_html", "xrc": "mswu_xrc",
}
WINDOWS_OPTIONS = {
    "BUILD": "release", "SHARED": "1", "UNICODE": "1",
    "USE_MEDIA": "0", "USE_AUI": "0", "USE_RICHTEXT": "0",
}
SETUP_DIR = "lib/wx/include/i686-w64-mingw32-msw-unicode-release-2.8"
VAR = re.compile(r"\$\(([A-Za-z_][A-Za-z_0-9]*)\)")


def write_if_changed(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text, encoding="utf-8")


def native_rules(source, overrides):
    """Read Bakefile's generated, pinned MSW variable groups and recipes."""
    variables = {}
    rules = {}

    def expand(text):
        result = VAR.sub(lambda m: expand(overrides.get(m[1], variables.get(m[1], ""))), text)
        return result.replace("\\", "/")

    for name in ("config.gcc", "makefile.gcc"):
        recipe = None
        active = [True]
        for line in (source / name).read_text().replace("\\\n", " ").splitlines():
            if line.startswith("ifeq"):
                lhs, rhs = re.fullmatch(r"ifeq\s*\((.*),(.*)\)", line).groups()
                active.append(active[-1] and expand(lhs) == expand(rhs))
            elif line == "endif":
                active.pop()
            elif active[-1]:
                match = re.fullmatch(r"([A-Za-z_][A-Za-z_0-9]*)\s*:?=\s*(.*)", line)
                if match:
                    variables[match[1]] = match[2]
                elif line.startswith("$(") and ":" in line:
                    target, inputs = line.split(":", 1)
                    recipe = (inputs, [])
                    rules[expand(target)] = recipe
                elif line.startswith("\t") and recipe:
                    recipe[1].append(line.strip())
                else:
                    recipe = None
        if active != [True]:
            raise ValueError(f"Unbalanced wxWidgets makefile conditions in {name}")
    return expand, rules


def ninja_value(text):
    return text.replace("$", "$$")


def ninja_path(path):
    return ninja_value(path).replace(" ", "$ ").replace(":", "$:")


def build(source, binary, zig, ninja, jobs, cflags, cxxflags, windres):
    # Run from wx's build/msw so the upstream ../.. paths remain literal.
    make_dir = source / "build/msw"
    build_dir = Path(os.path.relpath(binary, make_dir)).as_posix()
    obj_dir = f"{build_dir}/objects"
    lib_dir = f"{build_dir}/lib"
    setup_dir = f"{build_dir}/{SETUP_DIR}"
    setup = f"{setup_dir}/wx/setup.h"
    rcdefs = f"{setup_dir}/wx/msw/rcdefs.h"
    (binary / "objects").mkdir(parents=True, exist_ok=True)
    (binary / SETUP_DIR / "wx/msw").mkdir(parents=True, exist_ok=True)

    # The checked-in native MSW setup already enables the patched hotkey path.
    # Keep MediaCtrl off as with the existing cross-build.
    template = (source / "include/wx/msw/setup0.h").read_text()
    for define, old, new in (("wxUSE_MEDIACTRL", "1", "0"), ("wxUSE_UNICODE", "0", "1")):
        template, count = re.subn(rf"(#define {define}\s+){old}\b", rf"\g<1>{new}", template)
        if count != 1:
            raise ValueError(f"Unexpected wxMSW {define} configuration")
    write_if_changed(make_dir / setup, template)
    # This is the upstream MSW recipe for rcdefs.h.
    target = f"--target={TARGET}"
    rc_text = subprocess.check_output([zig, "cc", target, "-E", "-P",
                                      "../../include/wx/msw/genrcdefs.h"], cwd=make_dir, text=True)
    write_if_changed(make_dir / rcdefs, rc_text)

    expand, rules = native_rules(make_dir, dict(
        WINDOWS_OPTIONS, OBJS=obj_dir, LIBDIRNAME=lib_dir, SETUPHDIR=setup_dir,
        CFLAGS=cflags, CXXFLAGS=cxxflags, CPPDEPS="",
    ))
    quote = subprocess.list2cmdline if os.name == "nt" else shlex.join
    graph = [
        f"zig = {ninja_value(quote([zig]))}",
        "rule compile", "  command = $zig $args", "  depfile = $dep", "  deps = gcc",
        "rule rc", "  command = $zig $args",
        "rule archive", "  command = $zig ar rcs $out $in",
        "rule dll", "  command = $zig c++ @$rsp", "  rspfile = $rsp", "  rspfile_content = $args",
    ]

    def edge(outputs, rule, inputs, args=None, implicit=(), **variables):
        outputs = " ".join(map(ninja_path, outputs))
        inputs = " ".join(map(ninja_path, inputs))
        if implicit:
            inputs += " | " + " ".join(map(ninja_path, implicit))
        graph.append(f"build {outputs}: {rule} {inputs}")
        if args is not None:
            graph.append(f"  args = {ninja_value(quote(args))}")
        for name, value in variables.items():
            graph.append(f"  {name} = {ninja_value(value)}")

    archives = {}
    imports = {}
    built_objects = set()

    def build_objects(objects):
        for obj in objects:
            if obj in built_objects:
                continue
            path, recipes = rules[obj]
            src = expand(path.strip())
            if not (make_dir / src).is_file() or len(recipes) != 1:
                raise ValueError(f"Unexpected wxMSW recipe for {obj}")
            recipe = recipes[0].replace("$@", obj).replace("$<", src)
            args = shlex.split(expand(recipe))
            if args[0] == "windres":
                args = [arg for arg in args[1:] if arg != "--use-temp-file"]
                edge([obj], "rc", [src], windres(args), [setup, rcdefs])
            else:
                compiler = {"$(CC)": "cc", "$(CXX)": "c++"}[recipe.split()[0]]
                flags = shlex.split(expand(recipe.split(maxsplit=1)[1]))
                flags = [flag for flag in flags if flag != "-mthreads"]
                dep = f"{obj}.d"
                edge([obj], "compile", [src], [compiler, target, *flags, "-MD", "-MF", dep],
                     [setup], dep=dep)
            built_objects.add(obj)

    for lib in BUILTIN_LIBS:
        objects = expand(f"$({lib.upper()}_OBJECTS)").split()
        if not objects:
            raise ValueError(f"Missing wxMSW object group for {lib}")
        build_objects(objects)
        name = "wxregexu" if lib == "wxregex" else lib
        output = f"{lib_dir}/lib{name}.a"
        edge([output], "archive", objects)
        archives[f"-l{name}"] = output

    all_dlls = []
    for name, component in DLLS.items():
        dll = expand(f"$(__{name}dll___depname)")
        deps, recipes = rules[dll]
        objects = expand(f"$({name.upper()}DLL_OBJECTS)").split()
        build_objects(objects)
        if len(recipes) != 1:
            raise ValueError(f"Unexpected wxMSW link recipe for {dll}")
        # GNU Make produces libwxbase28u.a etc. Keep the already shipped
        # CMake consumer's .dll.a naming without rebuilding an import archive.
        lib = f"{lib_dir}/libwx_{component}-2.8-i686-w64-mingw32.dll.a"
        args = shlex.split(expand(recipes[0].replace("$@", dll).split(maxsplit=1)[1]))
        fixed_args = []
        for value in args:
            if value.startswith("-Wl,--out-implib="):
                imports[value.split("=", 1)[1]] = lib
                fixed_args.append(f"-Wl,--out-implib={lib}")
            elif value not in ("-mthreads", "-fPIC"):
                fixed_args.append(imports.get(value, archives.get(value, value)))
        inputs = [imports.get(arg, arg) for arg in expand(deps).split()]
        # Imports are implicit outputs of their DLL link, not separately made.
        edge([dll, lib], "dll", list(dict.fromkeys(inputs)), [target, *fixed_args],
             rsp=f"{obj_dir}/{name}.rsp")
        all_dlls.append(dll)

    graph.append("default " + " ".join(map(ninja_path, all_dlls)))
    build_file = binary / "wx-native.ninja"
    write_if_changed(build_file, "\n".join(graph) + "\n")
    subprocess.run([ninja, "-f", str(build_file), f"-j{jobs}"], cwd=make_dir, check=True)


def main():
    parser = argparse.ArgumentParser(description=f"Source-build Win32 wxWidgets from {SOURCE_URL}")
    parser.add_argument("archive", type=Path)
    parser.add_argument("workspace", type=Path)
    parser.add_argument("--zig", required=True)
    parser.add_argument("--ninja", required=True)
    parser.add_argument("--git", required=True)
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    if hashlib.sha256(args.archive.read_bytes()).hexdigest() != SOURCE_SHA256:
        parser.error("wxWidgets archive SHA-256 differs from the pinned v2.8.9 release")
    zig_path = shutil.which(args.zig)
    if not zig_path:
        parser.error(f"Zig not found: {args.zig}")
    zig = str(Path(zig_path).resolve(strict=True))
    if subprocess.check_output([zig, "version"], text=True).strip() != "0.15.2":
        parser.error("Win32 wxWidgets requires Zig 0.15.2")

    root = args.workspace.resolve()
    source = root / "wxWidgets-2.8.9"
    patch = Path(__file__).resolve().with_name("SteamEventLoop.patch")
    patch_hash = hashlib.sha256(patch.read_bytes()).hexdigest()
    stamp = source / ".retail-wx-patch"
    if not source.exists():
        root.mkdir(parents=True, exist_ok=True)
        source_tree = source.name + "/"
        source_dirs = ("build/msw/", "include/", "src/")
        source_files = {"docs/licence.txt", "setup.h.in"}
        # libtiff's metadata can shadow libc++ <version> on case-insensitive hosts.
        tiff_version_file = source_tree + "src/tiff/VERSION"
        with tarfile.open(args.archive) as archive:
            members = (m for m in archive
                       if m.name != tiff_version_file and m.name.startswith(source_tree)
                       and (m.name.removeprefix(source_tree).startswith(source_dirs)
                            or m.name.removeprefix(source_tree) in source_files))
            archive.extractall(root, members=members, filter="data")
        subprocess.run([args.git, f"--git-dir={root / '.wx-no-index'}",
                        f"--work-tree={source}", "apply", "--no-index", str(patch)],
                       cwd=source, check=True)
        stamp.write_text(patch_hash)
    elif not stamp.is_file() or stamp.read_text() != patch_hash:
        parser.error(f"{source} does not contain the checked-in wxWidgets patch; choose a clean workspace")

    build(source, root / "build", zig, args.ninja, args.jobs, CFLAGS, CXXFLAGS, windres)


if __name__ == "__main__":
    main()
