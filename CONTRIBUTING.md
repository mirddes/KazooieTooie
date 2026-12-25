# Taking part

You don't need to know N64 programming to help. Playing and reporting what differs from the
original is as useful as code. [STATUS.md](STATUS.md) lists what is unfinished.

## Asking questions
Ask on the project's [Discord](https://discord.gg/bKYYGmt4Be).

## Reporting a problem
Say where you were (world, room, what you had just done), what happened, and what Kazooie does
there. Add a picture and `play/last_run.log` if you can. Never attach a ROM or anything taken from one.

## How it works
Banjo-Tooie: Recompiled is Tooie's machine code translated to C, which runs on a small copy of
the N64's memory. This project leaves that code alone except for **hooks**: single calls put
in front of an instruction. Through them, when a Kazooie ROM is present:

1. `src/kazooie_import.cpp` reads the ROM at start-up, converts Kazooie's levels, models, sprites and object lists to Tooie's formats, and adds them to Tooie's in memory.
2. Tooie loads them as if they were its own maps. Kazooie's map *m* becomes Tooie's map `0x2900 + m`. The lair's lobby takes the place of Tooie's own map `0xAD`. Kazooie's Spiral Mountain is `0x2901`, and Tooie's is still `0xAF`.
3. When Tooie makes an object, `src/kazooie_actors.cpp` answers with ours. Objects are C++ functions that Tooie calls each frame.

Without a Kazooie ROM, all of it does nothing and you have plain Banjo-Tooie: Recompiled.

## Where things are

| Place | What |
|---|---|
| `src/kazooie_import.cpp`, `kazooie_models`, `kazooie_layout`, `kazooie_rooms` | converting levels, models and object lists |
| `src/kazooie_actors`, `src/kazooie_objects/object_tools` | making objects; read these two headers first |
| `src/kazooie_objects/` | one file for each character, switch, door or collectable |
| `src/kazooie_objects/mumbos_mountain.hpp`, `src/kazooie_mm.cpp` | one world's own parts: the pattern for the others |
| `src/kazooie_enemies/decomp/` | Kazooie's own enemy code, almost unchanged |
| `src/kazooie_enemies/port/` | what stands in for the rest of Kazooie's engine (`shim.c`), and the link to Tooie (`bridge.cpp`) |
| `src/kazooie_mumbo/`, `src/kazooie_forms/` | Mumbo and the transformations |
| `src/kazooie_audio`, `kazooie_synth`, `kazooie_voices` | music and sounds, played from the ROM |
| `src/kazooie_dialog`, `kazooie_text` | talking; the words come from the ROM |
| `src/kazooie_save`, `kazooie_progress`, `kazooie_pause` | what is saved and counted |
| `src/kazooie_start`, `kazooie_scenes` | the ways to begin a new file, and Kazooie's opening. `kAsks` says which save files ask |
| `src/kazooie_enemies/decomp/cutscenes/` | Kazooie's own code for the opening's scenes |
| `include/` | the functions that hooks may call |
| `patches/banjo-tooie-recompiled.patch` | our changes to Banjo-Tooie: Recompiled's own files: the hooks and a few calls |
| `patches/lib/` | our changes to its libraries, on top of the patches it has for them |
| `assets/icon.ico` | the program's icon, in place of theirs |
| `docs/` | [porting a world](docs/porting-a-world.md), [Tooie's level layout format](docs/tooie-layout-format.md) |

## Making a change
1. `python build.py` once.
2. Edit files in `src/` or `include/`, then run `python build.py` again. It compiles only what changed.
3. New `.cpp` files need a line in `build-tree/CMakeLists.txt` (C files among the enemies don't).
4. That file, `banjotooie.us.toml` and everything else of Banjo-Tooie: Recompiled's are edited **inside `build-tree/`**, and so are the libraries in `build-tree/lib/`. Then run `python tools/refresh.py build-tree`, which puts your changes into the patches.
5. `python tools/check_package.py` before you commit.

Both ways of editing work, but don't mix them: `refresh.py` makes `src/` and `include/` equal
to those in `build-tree/`. `build.py` warns before it would lose an edit made there.

### Adding a hook
Put it in `build-tree/banjotooie.us.toml`:
```toml
[[patches.hook]]
func = "func_800C73E4"
before_vram = 0x800C73E4
text = "tooie_kz_example(rdram, ctx);"
```
Its text must begin with `tooie_kz_`, or `if (tooie_kz_`. Declare the function in
`include/tooie_kazooie.h` and write it in `src/kazooie_hooks.cpp`. Run `refresh.py`, then
`build.py`, which puts the call into the generated code. The place must be an instruction
that isn't in a branch's delay slot.

## Rules
- **Nothing from a ROM goes in**, ever: no models, sounds, pictures, text, memory dumps, or code from `RecompiledFuncs/`. Read it from the player's ROM while the game runs.
- **Tooie stays as it was.** A hook does nothing in Tooie's own maps.
- **Kazooie's parts behave as in Kazooie.** Look the behaviour up in the [decompilation](https://github.com/n64decomp/banjo-kazooie) and name the file you followed in a comment.
- Say what you tested in play, and what you didn't.
- By contributing you agree to publish your work under GPL-3.0.

## Switches for testing
All are off unless you set them in the environment before `python play.py`.

| Variable | What it does |
|---|---|
| `KT_LAIR_DOORS=0` | holds every door in the lair open |
| `KT_ALL_NOTES=1` | note doors count all 900 notes |
| `KT_ALL_JIGGIES=1`, `KT_ALL_TOKENS=1` | gives each file 50 Jiggies or 25 Mumbo Tokens once; **saved in that file** |
| `KT_OFF=music,enemies` | leaves out parts, to find which one is at fault: `models`, `collectables`, `music`, `dialogue`, `mumbo`, `mountain`, `cameras`, `enemies` |
| `KT_ENEMIES_OFF=snowman,crab` | leaves out enemies, by file name |
| `KT_LISTDOORS=1` | logs every door between maps |
| `KT_SCENE_LOG=1` | logs the opening's scene, time and camera, and placed objects that aren't ported |
| `KT_LIST_BOTTLES=1` | logs where Bottles and the moved honeycombs are |
| `BT_WARP=AD:1@17` | goes to a map (hex) and entrance after so many seconds |

`BT_WARP`, `BT_POS`, `BT_AUTOPAD` and the rest are described in `build-tree/src/test_harness.cpp`.

## For whoever keeps this repository
- `python tools/refresh.py <folder or .tgz>` also takes a whole newer set of sources from elsewhere, laid out like `build-tree/`.
- To move to a newer Banjo-Tooie: Recompiled, change `COMMIT` in `tools/common.py`, delete `build-tree/`, and mend the patch if it no longer fits.
