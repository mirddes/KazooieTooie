# Where everything comes from

## In this repository

| Part | Origin | Licence |
|---|---|---|
| `src/`, `include/`, `tools/`, `docs/`, `build.py`, `play.py`, except as below | written for this project; many files follow the Banjo-Kazooie decompilation and say which part of it | GPL-3.0 ([LICENSE](LICENSE)) |
| `src/kazooie_enemies/decomp/` | copied from the [Banjo-Kazooie decompilation](https://github.com/n64decomp/banjo-kazooie), with small changes | CC0-1.0 ([text](licenses/CC0-1.0.txt)) |
| `patches/banjo-tooie-recompiled.patch` | changes to [Banjo-Tooie: Recompiled](https://github.com/Vidanox/BanjoTooieRecompiled); its unchanged lines are from there | GPL-3.0 |

CC0 lets anyone reuse the decompilers' work, also inside a GPL project. It only covers
their own rights: the decompilation reconstructs the original game's code, and its authors
can't give away rights that the game's owners may have in that. Every project built on a
decompilation shares this limit.

## Downloaded by `build.py`, not in this repository

| Project | Licence |
|---|---|
| [Banjo-Tooie: Recompiled](https://github.com/Vidanox/BanjoTooieRecompiled) | GPL-3.0 |
| [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) | GPL-3.0 |
| [N64Recomp](https://github.com/N64Recomp/N64Recomp) | MIT |
| [RT64](https://github.com/rt64/rt64) | MIT |
| [RecompFrontend](https://github.com/N64Recomp/RecompFrontend) | no licence file |
| [SDL2](https://github.com/libsdl-org/SDL) (on Windows) | zlib |

Before you share a **finished program** rather than this source, know that:
- it contains `RecompiledFuncs/`, which Banjo-Tooie: Recompiled generated from the game and publishes itself;
- RecompFrontend has no licence, so nothing says that you may pass it on;
- the menu font `Suplexmentary Comic NC.ttf` is marked "All rights reserved".

Publishing only the source, as here, avoids all three.
