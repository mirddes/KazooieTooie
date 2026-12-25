#!/usr/bin/env python3
"""Starts the game you built with build.py.

The first time, say where your own two ROMs are:

    python play.py --tooie "Banjo-Tooie (USA).z64" --kazooie "Banjo-Kazooie (USA).z64"

After that, `python play.py` is enough. Copies of the ROMs, the saves, the settings
and the log are kept in play/, apart from any other Banjo-Tooie: Recompiled you have.
"""
import argparse
import hashlib
import os
import pathlib
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "tools"))
from common import EXE, ROOT  # noqa: E402

PLAY = ROOT / "play"
# The US versions, 1.0 of Kazooie. The checksums are of the .z64 byte order.
TOOIE = ("Banjo-Tooie (USA)", PLAY / "bt.n64.us.1.0.z64",
         "af1a89e12b638b8d82cc4c085c8e01d4cba03fb3")
KAZOOIE = ("Banjo-Kazooie (USA) 1.0", PLAY / "kazooie.z64",
           "1fe1632098865f639e22c11b9a81ee8f29c75d7a")


def in_z64_order(data):
    """N64 ROMs come in three byte orders; the first bytes tell which."""
    if len(data) % 4 != 0:
        return data
    if data[:4] == b"\x37\x80\x40\x12":  # .v64, pairs swapped
        swapped = bytearray(data)
        swapped[0::2], swapped[1::2] = data[1::2], data[0::2]
        return bytes(swapped)
    if data[:4] == b"\x40\x12\x37\x80":  # .n64, fours reversed
        swapped = bytearray(data)
        for i in range(4):
            swapped[i::4] = data[3 - i::4]
        return bytes(swapped)
    return data


def add_rom(source, game):
    name, target, checksum = game
    if not source.is_file():
        sys.exit("There is no file %s" % source)
    data = in_z64_order(source.read_bytes())
    if hashlib.sha1(data).hexdigest() != checksum:
        sys.exit("%s is not %s. Other versions and changed ROMs don't work."
                 % (source, name))
    target.write_bytes(data)
    print("Found %s." % name)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tooie", type=pathlib.Path, help="your Banjo-Tooie (USA) ROM")
    parser.add_argument("--kazooie", type=pathlib.Path,
                        help="your Banjo-Kazooie (USA) 1.0 ROM")
    parser.add_argument("--no-start", action="store_true",
                        help="only check the ROMs and prepare play/")
    options = parser.parse_args()

    PLAY.mkdir(exist_ok=True)
    # With this file in its working folder, the game keeps everything there.
    (PLAY / "portable.txt").touch()
    if options.tooie:
        add_rom(options.tooie, TOOIE)
    if options.kazooie:
        add_rom(options.kazooie, KAZOOIE)
    missing = [option for option, game in (("--tooie", TOOIE), ("--kazooie", KAZOOIE))
               if not game[1].exists()]
    if missing:
        sys.exit("Say where your ROM is with %s. See python play.py --help."
                 % " and ".join(missing))
    if options.no_start:
        return
    if not EXE.exists():
        sys.exit("The game isn't built yet. Run python build.py first.")
    assets = PLAY / "assets"
    if assets.exists():
        shutil.rmtree(str(assets))
    shutil.copytree(str(EXE.parent / "assets"), str(assets))

    env = dict(os.environ, KT_KAZOOIE_ROM=str(KAZOOIE[1]))
    log = PLAY / "last_run.log"
    if log.exists():
        os.replace(str(log), str(PLAY / "previous_run.log"))
    with open(str(log), "wb") as out:
        code = subprocess.run([str(EXE), "--game", "bt"], cwd=str(PLAY), env=env,
                              stdout=out, stderr=subprocess.STDOUT).returncode
    if code != 0:
        sys.exit("The game stopped because of a problem (code %d). Its log is %s"
                 % (code, log))


if __name__ == "__main__":
    main()
