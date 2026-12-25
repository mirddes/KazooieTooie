#!/usr/bin/env python3
"""Brings changes from a working copy of the game's sources into this project.

    python tools/refresh.py build-tree         keep edits made inside build-tree/
    python tools/refresh.py path/to/sources    a folder laid out like build-tree/
    python tools/refresh.py sources.tgz        or an archive of one

New files go to src/ and include/. Changes to files that belong to Banjo-Tooie:
Recompiled go into patches/banjo-tooie-recompiled.patch, and changes to its libraries
into patches/lib/ (only from build-tree/ itself). Generated code is never
taken, only the hooks in banjotooie.us.toml that change it. Needs build-tree/, so run
`python build.py --prepare` once before. Ends by running tools/check_package.py.
"""
import argparse
import pathlib
import subprocess
import sys
import tarfile
import tempfile

from common import (COMMIT, GIT_ENV, HOOK_TOOL, LIBRARY_PATCHES, OWN_FOLDERS, PATCH,
                    PATCHED_FILES, REPLACED_FILES, ROOT, TREE, git, lf, upstream_files, write_if_changed)

ENDINGS = {".c", ".cpp", ".h", ".hpp", ".inl", ".txt"}


def unpack(archive, folder):
    """Unpacks only plain files with safe names."""
    with tarfile.open(str(archive)) as tar:
        for member in tar:
            name = pathlib.PurePosixPath(member.name)
            if not member.isfile() or name.is_absolute() or ".." in name.parts:
                continue
            target = folder / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(tar.extractfile(member).read())


def original(path):
    return git("show", "%s:%s" % (COMMIT, path), text=False)


def with_patch(folder, names):
    """Banjo-Tooie: Recompiled's files with this project's present patch."""
    for name in names:
        write_if_changed(folder / name, original(name))
    if PATCH.exists():
        git("apply", "--whitespace=nowarn", PATCH, cwd=folder)


def patched_names():
    if not PATCH.exists():
        return set()
    return {line.split("\t")[2] for line in git("apply", "--numstat", PATCH).splitlines()}


def refresh(source):
    theirs = upstream_files()
    if not (source / "src").is_dir():
        sys.exit("%s has no src folder." % source)
    found = {}
    for folder in OWN_FOLDERS:
        for path in sorted((source / folder).rglob("*")):
            if path.is_file() and path.suffix in ENDINGS:
                found[path.relative_to(source).as_posix()] = lf(path.read_bytes())
    for name in PATCHED_FILES + (HOOK_TOOL,):
        if (source / name).is_file():
            found[name] = lf((source / name).read_bytes())

    ours = {n: d for n, d in found.items() if n not in theirs}
    count = 0
    for name, data in ours.items():
        if write_if_changed(ROOT / name, data):
            count += 1
            print("  " + name)
    for folder in OWN_FOLDERS:
        if not (source / folder).is_dir():
            continue
        for path in sorted((ROOT / folder).rglob("*")):
            name = path.relative_to(ROOT).as_posix()
            if path.is_file() and name not in ours:
                path.unlink()
                count += 1
                print("  removed " + name)

    # A file that the source doesn't have keeps the changes it has now.
    changed = {n: d for n, d in found.items() if n in theirs}
    names = sorted(set(changed) | patched_names())
    with tempfile.TemporaryDirectory() as temporary:
        work = pathlib.Path(temporary)
        git("init", "-q", cwd=work)
        for name in names:
            write_if_changed(work / name, original(name))
        git("add", "-A", "-f", cwd=work)
        with_patch(work, names)
        for name, data in changed.items():
            write_if_changed(work / name, data)
        patch = git("diff", "--no-color", "--no-ext-diff", "--full-index", cwd=work, text=False)
    if write_if_changed(PATCH, patch):
        count += 1
        print("  " + PATCH.relative_to(ROOT).as_posix())
    for name in REPLACED_FILES:
        if (source / name).is_file() and write_if_changed(ROOT / name, (source / name).read_bytes()):
            count += 1
            print("  " + name)
    print("%d files updated." % count)


def refresh_libraries():
    """Keeps what was changed in build-tree/lib/ beyond Banjo-Tooie: Recompiled's patches."""
    for library in sorted((TREE / "lib").iterdir()):
        if not (library / ".git").exists():
            continue
        names = set(git("diff", "--name-only", "--ignore-submodules", "HEAD",
                        cwd=library).splitlines())
        names |= set(git("ls-files", "--others", "--exclude-standard", cwd=library).splitlines())
        with tempfile.TemporaryDirectory() as temporary:
            work = pathlib.Path(temporary)
            git("init", "-q", cwd=work)
            known = set(git("ls-tree", "-r", "--name-only", "HEAD", cwd=library).splitlines())
            theirs = TREE / "patches" / (library.name + ".patch")
            if theirs.exists():
                names |= {line.split("\t")[2] for line in
                          git("apply", "--numstat", theirs, cwd=work).splitlines()}
            for name in sorted(names & known):
                write_if_changed(work / name, git("show", "HEAD:" + name, cwd=library, text=False))
            if theirs.exists():
                git("apply", "--whitespace=nowarn", theirs, cwd=work)
            git("add", "-A", "-f", cwd=work)
            for name in sorted(names):
                if (library / name).is_file():
                    write_if_changed(work / name, lf((library / name).read_bytes()))
                elif (work / name).exists():
                    (work / name).unlink()
            git("add", "-A", "-f", "-N", cwd=work)
            patch = git("diff", "--no-color", "--no-ext-diff", "--full-index", cwd=work, text=False)
        ours = LIBRARY_PATCHES / (library.name + ".patch")
        if patch and write_if_changed(ours, patch):
            print("  " + ours.relative_to(ROOT).as_posix())
        elif not patch and ours.exists():
            ours.unlink()
            print("  removed " + ours.relative_to(ROOT).as_posix())
        # build.py must know that these changes are in build-tree/ already.
        applied = TREE / "build" / "kazooietooie-lib" / ours.name
        if patch:
            write_if_changed(applied, patch)
        elif applied.exists():
            applied.unlink()


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=pathlib.Path)
    source = parser.parse_args().source.resolve()
    if not (TREE / ".git").exists():
        sys.exit("Run `python build.py --prepare` first.")
    if source.is_dir():
        refresh(source)
        if source == TREE.resolve():
            refresh_libraries()
    else:
        with tempfile.TemporaryDirectory() as temporary:
            unpack(source, pathlib.Path(temporary))
            refresh(pathlib.Path(temporary))
    sys.exit(subprocess.run([sys.executable, str(ROOT / "tools" / "check_package.py")],
                            env=GIT_ENV).returncode)


if __name__ == "__main__":
    main()
