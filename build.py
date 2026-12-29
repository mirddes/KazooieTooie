#!/usr/bin/env python3
"""Downloads what KazooieTooie is built on, adds this project to it and builds it.

    python build.py              everything; run it again after any change
    python build.py --prepare    stop before compiling
    python build.py --discard    throw away edits made inside build-tree/
    python build.py --jobs 4     compile with fewer processes at once

The first run downloads about 700 MB. No ROM is needed to build.
"""
import argparse
import hashlib
import json
import os
import runpy
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "tools"))
from common import (COMMIT, EXE, GIT_ENV, HOOK_TOOL, LIBRARY_PATCHES,  # noqa: E402
                    OWN_FOLDERS, PATCH, REPLACED_FILES, ROOT, TREE, UPSTREAM, git, upstream_files, write_if_changed)

STAMP = TREE / ".kazooietooie.json"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else ""


def download():
    if not (TREE / ".git").exists():
        print("Downloading Banjo-Tooie: Recompiled ...", flush=True)
        TREE.mkdir(exist_ok=True)
        git("init", "-q")
        git("remote", "add", "origin", UPSTREAM)
    if subprocess.run(["git", "cat-file", "-e", COMMIT + "^{commit}"], cwd=str(TREE),
                      stderr=subprocess.DEVNULL).returncode != 0:
        git("fetch", "-q", "--depth", "1", "origin", COMMIT)
    head = subprocess.run(["git", "rev-parse", "-q", "--verify", "HEAD"], cwd=str(TREE),
                          stdout=subprocess.PIPE).stdout.decode().strip()
    if head != COMMIT:
        git("checkout", "-q", "-f", "--detach", COMMIT)
        if STAMP.exists():
            STAMP.unlink()
    print("Preparing the libraries (long the first time) ...", flush=True)
    setup = [sys.executable, "tools/setup_deps.py"]
    if subprocess.run(setup + ["--check"], cwd=str(TREE), env=GIT_ENV,
                      stdout=subprocess.DEVNULL).returncode != 0:
        if subprocess.run(setup, cwd=str(TREE), env=GIT_ENV).returncode != 0:
            sys.exit("The libraries could not be prepared. See the messages above.")


def patch_libraries():
    """Puts patches/lib/ on the libraries. A copy of each patch is kept in
    build-tree/, to take the old one off again when it has changed."""
    done = TREE / "build" / "kazooietooie-lib"
    names = {path.name for folder in (LIBRARY_PATCHES, done) if folder.is_dir()
             for path in folder.glob("*.patch")}
    for name in sorted(names):
        ours, applied = LIBRARY_PATCHES / name, done / name
        library = TREE / "lib" / name[:-len(".patch")]
        if ours.exists() and digest(ours) == digest(applied):
            continue
        if applied.exists():
            git("apply", "--reverse", "--whitespace=nowarn", applied, cwd=library)
            applied.unlink()
        if ours.exists():
            git("apply", "--whitespace=nowarn", ours, cwd=library)
            write_if_changed(applied, ours.read_bytes())


def add_hooks():
    try:
        import tomllib  # noqa: F401
    except ImportError:  # Python 3.10 and older
        try:
            import tomli
        except ImportError:
            try:
                from pip._vendor import tomli
            except ImportError:
                sys.exit("Python 3.11 is needed, or: python -m pip install tomli")
        sys.modules["tomllib"] = tomli
    arguments, sys.argv = sys.argv, [HOOK_TOOL]
    try:
        runpy.run_path(str(TREE / HOOK_TOOL), run_name="__main__")
    except SystemExit as end:
        if end.code:
            sys.exit("A hook could not be put in place. See the messages above.")
    finally:
        sys.argv = arguments


def add_project(discard):
    """Copies src/ and include/ into the tree, and applies the patch and hooks."""
    ours = {}
    for folder in OWN_FOLDERS:
        for path in sorted((ROOT / folder).rglob("*")):
            if path.is_file():
                ours[path.relative_to(ROOT).as_posix()] = path.read_bytes()
    ours[HOOK_TOOL] = (ROOT / HOOK_TOOL).read_bytes()
    theirs = upstream_files()
    both = sorted(theirs & set(ours))
    if both:
        sys.exit("These belong to Banjo-Tooie: Recompiled, so change them through the "
                 "patch (see CONTRIBUTING.md): " + ", ".join(both))

    stamp = json.loads(STAMP.read_text()) if STAMP.exists() else {}
    edited = [name for name, known in stamp.get("files", {}).items()
              if digest(TREE / name) != known
              and not (name in ours and (TREE / name).exists()
                       and (TREE / name).read_bytes() == ours[name])]
    if edited and not discard:
        sys.exit("These were edited inside build-tree/:\n  %s\nKeep the edits with\n"
                 "    python tools/refresh.py build-tree\nor drop them with\n"
                 "    python build.py --discard" % "\n  ".join(edited))

    for name in stamp.get("files", {}):
        if name not in ours and name not in theirs and (TREE / name).exists():
            (TREE / name).unlink()
    for name, data in ours.items():
        write_if_changed(TREE / name, data)

    patched = sorted({line.split("\t")[2] for line in
                      git("apply", "--numstat", PATCH).splitlines()})
    recipe = hashlib.sha256(PATCH.read_bytes() + ours[HOOK_TOOL]).hexdigest()
    if edited or stamp.get("recipe") != recipe:
        # Everything is made again from the originals. A file that comes out the
        # same gets its old time back, so that it is not compiled again.
        generated = [name for name in theirs if name.startswith("RecompiledFuncs/")]
        touched = sorted(set(patched) | set(generated)
                         | {n for n in stamp.get("files", {}) if n in theirs})
        before = {n: ((TREE / n).read_bytes(), (TREE / n).stat())
                  for n in touched if (TREE / n).exists()}
        git("checkout", "-q", "-f", COMMIT, "--", *touched)
        git("apply", "--whitespace=nowarn", PATCH)
        add_hooks()
        for name, (data, info) in before.items():
            if (TREE / name).read_bytes() == data:
                os.utime(str(TREE / name), ns=(info.st_atime_ns, info.st_mtime_ns))
    files = {name: digest(TREE / name) for name in list(ours) + patched}
    STAMP.write_text(json.dumps({"recipe": recipe, "files": files}, indent=1))


def replace_files():
    for name in REPLACED_FILES:
        if write_if_changed(TREE / name, (ROOT / name).read_bytes()):
            # Ninja doesn't see that the .rc file uses the icon, and only copies
            # assets/ beside the program when it links that again.
            (TREE / "assets" / "icon.rc").touch()


def compile_all(jobs):
    parallel = ["--parallel"] + ([str(jobs)] if jobs else [])
    build = ["cmake", "--build", "build-cmake", "--target", "BanjoTooieRecompiled"] + parallel
    compilers = ("clang-cl", "clang-cl") if os.name == "nt" else ("clang", "clang++")
    configure = ["cmake", "-S", ".", "-B", "build-cmake", "-G", "Ninja",
                 "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_C_COMPILER=" + compilers[0],
                 "-DCMAKE_CXX_COMPILER=" + compilers[1]]
    env = dict(os.environ)
    if os.name == "nt":
        if shutil.which("clang-cl") is None:
            env["PATH"] += r";%s\LLVM\bin" % os.environ.get("ProgramFiles", r"C:\Program Files")
        # msvc_env_use.bat finds Visual Studio. Its settings only last as long as
        # the cmd that ran it, so both steps run in that same one.
        script = TREE / "build" / "kazooietooie.cmd"
        # CMake writes other commands the second time than the first, so a new
        # folder is configured twice, or the next build would compile it all again.
        times = 1 if (TREE / "build-cmake" / "build.ninja").exists() else 2
        lines = ["@echo off", "call .\\msvc_env_use.bat || exit /b 1"]
        lines += [subprocess.list2cmdline(configure) + " || exit /b 1"] * times
        lines += [subprocess.list2cmdline(build) + " || exit /b 1", ""]
        script.write_bytes("\r\n".join(lines).encode("utf-8"))
        steps = [["cmd", "/d", "/c", r"build\kazooietooie.cmd"]]
    else:
        missing = [tool for tool in ("cmake", "ninja", "clang", "clang++")
                   if shutil.which(tool) is None]
        if missing:
            sys.exit("Not installed: %s. See README.md." % ", ".join(missing))
        steps = [configure, build]
    for step in steps:
        if subprocess.run(step, cwd=str(TREE), env=env).returncode != 0:
            sys.exit("The build failed. The first error above is the one to look at.")
    if not EXE.exists():
        sys.exit("The build ended without making %s." % EXE)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--prepare", action="store_true", help="stop before compiling")
    parser.add_argument("--discard", action="store_true",
                        help="throw away edits made inside build-tree/")
    parser.add_argument("--jobs", type=int, help="how many files to compile at once")
    options = parser.parse_args()
    if shutil.which("git") is None:
        sys.exit("Git is not installed. See README.md.")
    download()
    patch_libraries()
    add_project(options.discard)
    replace_files()
    if options.prepare:
        print("Ready to compile in %s" % TREE)
        return
    compile_all(options.jobs)
    print("\nBuilt %s\nStart it with: python play.py" % EXE)


if __name__ == "__main__":
    main()
