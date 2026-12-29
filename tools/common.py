"""What build.py, play.py and the tools share."""
import os
import pathlib
import subprocess
import sys

if sys.version_info < (3, 8):
    sys.exit("Python 3.8 or newer is needed.")

ROOT = pathlib.Path(__file__).resolve().parent.parent
TREE = ROOT / "build-tree"
PATCH = ROOT / "patches" / "banjo-tooie-recompiled.patch"
# Our changes to the libraries in build-tree/lib/, one file for each library. They go
# on top of the patches that Banjo-Tooie: Recompiled has for the same libraries.
LIBRARY_PATCHES = ROOT / "patches" / "lib"
UPSTREAM = "https://github.com/Vidanox/BanjoTooieRecompiled"
COMMIT = "b5c4b5fcd6abb0f217bddf942a99eb0043f2bade"
EXE = TREE / "build-cmake" / ("KazooieTooie.exe" if os.name == "nt" else "KazooieTooie")

# Files of Banjo-Tooie: Recompiled that this project may change. Changes to them
# are kept in PATCH. Everything else we add is a whole file in src/ or include/.
OWN_FOLDERS = ("src", "include")
HOOK_TOOL = "tools/insert_hooks.py"
PATCHED_FILES = ("CMakeLists.txt", "banjotooie.us.toml")
# Whole files that take the place of its own.
REPLACED_FILES = ("assets/icon.ico", "assets/menu.png")

# The patches only fit files with the line endings they have on GitHub, so
# every git command here switches line ending conversion off.
GIT_ENV = dict(os.environ, GIT_CONFIG_COUNT="3",
               GIT_CONFIG_KEY_0="core.autocrlf", GIT_CONFIG_VALUE_0="false",
               GIT_CONFIG_KEY_1="core.longpaths", GIT_CONFIG_VALUE_1="true",
               GIT_CONFIG_KEY_2="core.eol", GIT_CONFIG_VALUE_2="lf")


def git(*args, cwd=TREE, text=True):
    """Runs git and returns what it prints. Stops the program if it fails."""
    done = subprocess.run(["git", *map(str, args)], cwd=str(cwd), env=GIT_ENV,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode != 0:
        sys.exit("git %s failed:\n%s" % (" ".join(map(str, args)),
                                         done.stderr.decode("utf-8", "replace")))
    return done.stdout.decode("utf-8", "replace") if text else done.stdout


def upstream_files():
    """The files that Banjo-Tooie: Recompiled has itself, as a set of paths."""
    return set(git("ls-tree", "-r", "--name-only", COMMIT).splitlines())


def write_if_changed(path, data):
    """Leaves an equal file alone, so that it is not compiled again."""
    if path.exists() and path.read_bytes() == data:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return True


def lf(data):
    return data.replace(b"\r\n", b"\n")
