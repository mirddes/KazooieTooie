<p align="center">
  <img src="docs/logo.png" alt="KazooieTooie" width="560">
</p>

# KazooieTooie

**Banjo-Kazooie's world inside Banjo-Tooie, as one native PC game.**

> ## Built on the work of others
> Nearly all of the credit belongs to these projects. Without them, none of this would be possible.
>
> ### [Banjo-Tooie: Recompiled](https://github.com/Vidanox/BanjoTooieRecompiled) by Vidanox and contributors
> The whole Banjo-Tooie port that this adds to. GPL-3.0.
>
> ### [The Banjo-Kazooie decompilation](https://github.com/n64decomp/banjo-kazooie)
> The source of nearly everything here that behaves like Banjo-Kazooie, enemies above all. CC0-1.0.

Under them are [N64Recomp](https://github.com/N64Recomp/N64Recomp),
[N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime),
[RT64](https://github.com/rt64/rt64) and
[RecompFrontend](https://github.com/N64Recomp/RecompFrontend).
Banjo-Tooie: Recompiled also builds on
[BanjoRecomp](https://github.com/BanjoRecomp/BanjoRecomp), the Banjo-Kazooie port whose
structure it follows and whose menu assets it borrows, and on the
[Banjo-Tooie decompilation](https://github.com/Mr-Wiseguy/banjo-tooie), whose symbol tables
its recompiled code is made with. The button icons are
[PromptFont](https://shinmera.com/projects/promptfont) by Yukari "Shinmera" Hafner.
[LICENSES.md](LICENSES.md) has the full list, down to the smaller libraries and fonts.

<a href="https://discord.gg/bKYYGmt4Be"><img src="docs/badge.png" alt="KazooieTooie on Discord" width="48" align="middle"></a>
**Questions, or just want to follow along? [Join the Discord](https://discord.gg/bKYYGmt4Be).**

In place of Tooie's Cheato room in Spiral Mountain you walk into Gruntilda's Lair from the
first game, and from there into its worlds. **It is unfinished.** [STATUS.md](STATUS.md)
says what works and what doesn't yet.

**There is no game data here.** No ROM, graphics, sound, text, or code generated from a
ROM. You need your own copies of both games:

| Game | Version | SHA-1 of the `.z64` |
|---|---|---|
| Banjo-Tooie | USA | `af1a89e12b638b8d82cc4c085c8e01d4cba03fb3` |
| Banjo-Kazooie | USA, 1.0 | `1fe1632098865f639e22c11b9a81ee8f29c75d7a` |

`.z64`, `.v64` and `.n64` files are all fine. Please don't ask anyone here for ROMs.

## Made with Claude

Claude, Anthropic's AI, wrote much of this project's own code, its documentation and its
commit notes. The enemy code in `src/kazooie_enemies/decomp/` isn't Claude's: it is copied
from the decompilation credited above, with small changes. Expect mistakes, and please
report them.

## Build it

You need about 3 GB of free space, and a graphics card with Direct3D 12 or Vulkan 1.2 to play.

**Windows 10 or 11:** install
- [Git](https://git-scm.com/download/win) and [Python](https://www.python.org/downloads/) 3.11 or newer (tick "Add python.exe to PATH")
- [Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/) or its Build Tools, with "Desktop development with C++"
- [LLVM](https://github.com/llvm/llvm-project/releases) 19 or newer, with "Add LLVM to the system PATH"
- [CMake](https://cmake.org/download/) and [Ninja](https://github.com/ninja-build/ninja/releases), if Visual Studio did not install its own ("C++ CMake tools for Windows")

**Linux (Ubuntu 24.04 or like it):**
```bash
sudo apt install git python3 cmake ninja-build clang pkg-config \
    libsdl2-dev libfreetype-dev libdbus-1-dev
```

Then (on Linux, write `python3`):
```
git clone https://github.com/mirddes/KazooieTooie
cd KazooieTooie
python build.py
```
It downloads Banjo-Tooie: Recompiled at the exact version this was made for, with its
libraries (about 700 MB), adds this project's code, and compiles everything into
`build-tree/`. No ROM is needed for that.

**Never compiled anything before?** An AI assistant such as Claude or Gemini can guide you
through it. Give it this README, and any error message you get.

## Play it

The first time, point it at your ROMs:
```
python play.py --tooie "path/to/Banjo-Tooie.z64" --kazooie "path/to/Banjo-Kazooie.z64"
```
After that, `python play.py` is enough. The ROMs are checked and copied to `play/`, next
to your saves, settings and log. Nothing outside this folder is touched, so another
Banjo-Tooie: Recompiled on your PC keeps its own saves.

To reach Kazooie's side, take the entrance in Spiral Mountain that leads to Cheato's room.

### Choosing where to start

Any new file, in A, B or C, asks where you want to start. The four choices, by their names in the game:

| Choice | What it does |
|---|---|
| **Kazooie Tooie locked progression** | Starts in Kazooie with no moves. Bottles teaches them. Tooie stays shut until Gruntilda is beaten, **and she can't be fought yet**. |
| **Tooie Kazooie backtracking** | The normal Tooie start. Kazooie's side is open through Spiral Mountain. |
| **Kazooie Tooie Kazooie Moves** | Starts in Kazooie with no moves. Going into Gruntilda's Lair for the first time plays Tooie's opening and opens Tooie. You keep the moves you have learned. |
| **Kazooie Tooie Tooie Moves** | The same, but you also get all of Kazooie's moves when Tooie opens. |

Kazooie's opening runs for a little over five minutes. Press Start once to skip it. Once Tooie
has opened, Spiral Mountain is Tooie's for good.

### Known faults

**Most of the newest parts have only been compiled and started, not played.** Expect trouble, above all here:
- Treasure Trove Cove: Leaky, the bucket by the sandcastle, may ignore your eggs, so the castle may not drain. Banjo can get stuck inside the flooded castle.
- Captain Blubber's gold, the red X treasure hunt and the Gruntilda buttons in the worlds are untested.

[STATUS.md](STATUS.md) has the details.

## If something goes wrong

- **`STL1000: Unexpected compiler version`**: LLVM is too old for your Visual Studio. Install a newer LLVM.
- **`clang-cl` or `cmake` not found**: open a new terminal after installing, so that it sees the new PATH.
- **`Dependencies are not in the required state.`**: nothing is wrong. The first build says this just before it downloads them.
- **The download stops**: run `python build.py` again. It goes on where it was.
- **The game stops**: `play/last_run.log` says what happened last. Please add it to your report, after checking that it holds nothing private.

## Help out

People who want to learn from this, take it further or fix something are very welcome.
[CONTRIBUTING.md](CONTRIBUTING.md) explains how it works and where to start.

## Licence

GPL-3.0, as Banjo-Tooie: Recompiled ([LICENSE](LICENSE)). The copied parts of the
Banjo-Kazooie decompilation stay CC0-1.0. This is a fan project, not made or approved by
Rare, Microsoft or Nintendo, who own the games.
