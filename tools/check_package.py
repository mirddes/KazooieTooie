#!/usr/bin/env python3
"""Looks for things that must not be published: game data, generated code,
personal details and leftovers of debugging.

    python tools/check_package.py [--private WORD ...]

Give your own name, user name or email address with --private to look for them
too. They are not stored. Run it before every commit.
"""
import argparse
import re
import sys

from common import ROOT

SKIP = {".git", "build-tree", "dist", "play", "__pycache__"}
TEXT = {".c", ".cpp", ".h", ".hpp", ".py", ".md", ".txt", ".patch", ".toml", ".yml", ""}
LARGEST = 400_000
LARGEST_PICTURE = 1_500_000
# The project's own logos and its menu picture, and no others, with how such a file begins.
PICTURES = {"docs/logo.png": b"\x89PNG\r\n\x1a\n", "docs/badge.png": b"\x89PNG\r\n\x1a\n",
            "assets/icon.ico": b"\0\0\1\0", "assets/menu.png": b"\x89PNG\r\n\x1a\n"}

FORBIDDEN = [
    (re.compile(rb"[A-Za-z]:\\+Users\\|/home/[a-z]|/Users/[A-Za-z]"), "a personal folder"),
    (re.compile(rb"[\w.+-]+@[\w-]+\.(com|net|org|io|dev)\b"), "an email address"),
    (re.compile(rb"^\+?RECOMP_FUNC void func_", re.M), "generated game code"),
    (re.compile(rb"KT_PROBE"), "a debugging probe"),
    (re.compile(rb"(?:0x[0-9A-Fa-f]{2},\s*){96}"), "a long run of bytes, perhaps game data"),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--private", nargs="*", default=[])
    private = [word.encode() for word in parser.parse_args().private]
    problems = checked = 0
    for path in sorted(ROOT.rglob("*")):
        name = path.relative_to(ROOT)
        if not path.is_file() or SKIP & set(name.parts):
            continue
        checked += 1
        data = path.read_bytes()
        found = []
        picture = name.as_posix() in PICTURES and data.startswith(PICTURES[name.as_posix()])
        if not picture and path.suffix not in TEXT and path.name not in (".gitignore", ".gitattributes"):
            found.append("not a kind of file that belongs here")
        if not picture and b"\0" in data:
            found.append("not text")
        if len(data) > (LARGEST_PICTURE if picture else LARGEST):
            found.append("larger than expected")
        if path != ROOT / "tools" / "check_package.py":
            found += [what for pattern, what in FORBIDDEN if pattern.search(data)
                      # Licence texts name their authors, and must stay as they are.
                      and not (what == "an email address" and name.parts[0] == "licenses")]
        found += ["a private word" for word in private if word.lower() in data.lower()]
        for what in found:
            problems += 1
            print("%s: %s" % (name.as_posix(), what))
    print("%d files checked, %d problems." % (checked, problems))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
