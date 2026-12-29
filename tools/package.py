#!/usr/bin/env python3
"""Collects a finished build into a folder that others can use without compiling:

    python tools/package.py 0.0.75          makes dist/KazooieTooie-0.0.75-windows-x64/

Run it after build.py, on Windows. Zipping the folder is left to you. It leaves out the
menu font that may not be passed on (see LICENSES.md), and adds the licence texts of
the libraries that are compiled in.
"""
import pathlib
import shutil
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from common import COMMIT, EXE, ROOT, TREE, UPSTREAM  # noqa: E402

NOT_OURS_TO_SHARE = "Suplexmentary Comic NC.ttf"
LIBRARIES = ("SDL2.dll", "dxcompiler.dll", "dxil.dll")
# Tools, tests, samples and other platforms' parts, none of which are in the program.
UNUSED = {"tests", "test", "samples", "examples", "doc", "docs", "cli", "texture_hasher",
          "premake-xbox360", "mupen64plus-win32-deps", "metal-cpp", "build", "data"}
NAMES = ("license", "licence", "copying", "notice")
HOW_TO = """KazooieTooie {version}

You need two ROM files of your own: Banjo-Tooie (USA) and Banjo-Kazooie (USA) 1.0.
Other versions don't work. Nobody here can give you ROMs.

1. Unzip everything first. Don't start the game from inside the zip.
2. Copy your Banjo-Kazooie ROM into this folder, next to KazooieTooie.exe, and rename
   it to kazooie.z64, even if it ended in .n64 or .v64.
3. Start KazooieTooie.exe. If Windows says it protected your PC, click More info, then
   Run anyway. The program isn't signed.
4. Click Select ROM and pick your Banjo-Tooie ROM. You only do this once.
5. Click Start Game.

If a new file doesn't ask where you want to start, Banjo-Kazooie wasn't found. Check its
version and its name. Windows may hide the ending, so that it is really kazooie.z64.z64.

Your saves and settings stay in this folder. Unpack a newer version into its own folder,
and copy your saves over if you want to keep them.

It is unfinished. What works, what is missing and what is new:
https://github.com/mirddes/KazooieTooie#progress

Free software under the GNU GPL, version 3 (LICENSE.txt). The source of this version:
https://github.com/mirddes/KazooieTooie/tree/v{version}
Built on Banjo-Tooie: Recompiled by Vidanox and contributors, and on the Banjo-Kazooie
decompilation. LICENSES.md and THIRD-PARTY-LICENSES.txt list everyone.
Not made or approved by Rare, Microsoft or Nintendo.
"""


def library_licences():
    """Every licence text in the libraries, equal ones once."""
    seen = {}
    for path in sorted((TREE / "lib").rglob("*")):
        inside = path.relative_to(TREE / "lib")
        if (not path.is_file() or not path.name.lower().startswith(NAMES)
                or path.suffix.lower() not in ("", ".txt", ".md")
                or UNUSED & {part.lower() for part in inside.parts[:-1]}):
            continue
        text = path.read_text("utf-8", "replace").replace("\r\n", "\n").strip()
        seen.setdefault(text, []).append(inside.parent.as_posix())
    parts = ["The licences of what is compiled into KazooieTooie, or comes with it.\n"
             "The overview is in LICENSES.md. Banjo-Tooie: Recompiled is from\n"
             "%s at %s." % (UPSTREAM, COMMIT)]
    parts += ["%s\n%s\n\n%s" % ("=" * 78, "\n".join(sorted(set(where))), text)
              for text, where in seen.items()]
    # These two have no licence file beside their code.
    extra = ROOT / "licenses" / "for-the-program"
    parts += ["%s\n%s" % ("=" * 78, path.read_text("utf-8").strip())
              for path in sorted(extra.glob("*.txt"))]
    return "\n\n".join(parts) + "\n"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    version = sys.argv[1]
    if not EXE.exists():
        sys.exit("Run python build.py first.")
    target = ROOT / "dist" / ("KazooieTooie-%s-windows-x64" % version)
    if target.exists():
        shutil.rmtree(str(target))
    target.mkdir(parents=True)
    for name in (EXE.name,) + LIBRARIES:
        if not (EXE.parent / name).exists():
            print("Not here, so left out: " + name)  # as on Linux
            continue
        shutil.copy2(str(EXE.parent / name), str(target / name))
    shutil.copytree(str(EXE.parent / "assets"), str(target / "assets"),
                    ignore=shutil.ignore_patterns(NOT_OURS_TO_SHARE))
    (target / "portable.txt").touch()  # keeps saves and settings in this folder
    shutil.copy2(str(ROOT / "LICENSE"), str(target / "LICENSE.txt"))
    shutil.copy2(str(ROOT / "LICENSES.md"), str(target / "LICENSES.md"))
    (target / "README.txt").write_text(HOW_TO.format(version=version), "utf-8")
    (target / "THIRD-PARTY-LICENSES.txt").write_text(library_licences(), "utf-8")
    print("Made %s" % target)


if __name__ == "__main__":
    main()
