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
first game, and from there into its worlds. **It is unfinished: Banjo-Kazooie can't be
finished yet.** [Progress](#progress) says what works, what is missing and what is new.

**There is no game data in this repository.** No ROM, graphics, sound, text, or code generated
from a ROM. You need your own copies of both games:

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

## Progress

This describes version 0.0.76. **Most of what was added lately has only been compiled and
started, not played**, so read "in place" as "the code is there", not as "it works".
[STATUS.md](STATUS.md) says what has been tested.

| Part | Jiggies with code | In place | Still missing |
|---|---|---|---|
| Banjo-Tooie | all | The whole game, as in Banjo-Tooie: Recompiled | |
| Spiral Mountain | | Bottles' lessons, enemies, honeycombs, Kazooie's opening | |
| Mumbo's Mountain | 10 of 10 | Conga, Chimpy, Juju, the huts, Mumbo, the termite | Mumbo's switch in his skull |
| Treasure Trove Cove | 8 of 10 | Captain Blubber, the red X hunt, Leaky, the sandcastle's water | Nipper, the sandcastle's letter floor and codes, Sharkfood Island, the pink egg |
| Clanker's Cavern | 4 of 10 | Sawblades, enemies, collectables | Clanker's key, bolt and teeth, the three grates, Gloop |
| Bubblegloop Swamp | 2 of 10 | Mr. Vile and his Yumblies game | Tanktup, Tiptup's choir, Croctus, the pink eggs, the breakable huts, the leaf boats, the maze and walkway switches, the yellow Flibbits challenge |
| Freezeezy Peak | 5 of 10 | Both races against Boggy, the scarf sled, the village | The Christmas tree and Twinklies, the presents and bear cubs, Boggy at home, Wozza, the giant snowman's buttons |
| Gobi's Valley | 3 of 10 | Enemies, collectables, steam off the hot sand | Gobi, Trunker, the Ancient Ones, Jinxy and the carpets, Rubee and Toots, Grabba's shadow, the sun, star and honeycomb switches and doors, the Sandybutt pyramid and its maze |
| Mad Monster Mansion | 6 of 10 | Napper, Motzhand and the other enemies, collectables | Loggo, the doors, gates and windows, the cellar hatch and barrels, the clock switch, the flower pots, the portraits |
| Rusty Bucket Bay | 6 of 10 | Enemies, collectables | The engine room, Snorkel and the anchor, the whistles, the TNT and cage switches, Boss Boom Box, the boats, windows and skylight |
| Click Clock Wood | 6 of 10 | Eyrie and the caterpillars, in all four seasons | The season doors and switches, Nabnut and the acorns, Gnawty, the Zubbas, the beanstalk, Gobi's last stop |
| Gruntilda's Lair | 10 of 10 | Note doors, puzzles, cauldrons, witch switches, water levels, Brentilda, Cheato | The flight pad switch, Dingpot |
| The ending | | The rooms load | **Furnace Fun and its prizes, the last battle, the ending** |
| Everywhere | | Notes, Jinjos, honeycombs, Mumbo Tokens, 62 kinds of enemies | Falling snow, rain and leaves, the Stop 'N' Swop eggs, the sparkling entrance into a level |

The Jiggy numbers and the missing parts were worked out from the code and the original's level
data, not by playing. "With code" means that something in the game gives that Jiggy.

### What this adds that neither game has
- **Five ways to start** a file, [below](#choosing-where-to-start).
- **A randomizer across both games**: Jiggies, Jinjos, honeycombs, moves and more from both, in one shuffle, with the doors to the worlds shuffled too. Type a seed under Settings, General, or leave it empty for a random one. A text file beside your save has the answers.
- **Shared health.** Health upgrades from both games add up, to at most 26.
- **Extra lives that do something.** Tooie has none, so each of Kazooie's golden Banjos is spent to bring you back on the spot when a hit takes your last health.
- **Ten of Jamjars' travel silos in Gruntilda's Lair**, one by each world's entrance and one by Furnace Fun.
- **Tooie's jigsaw game for Kazooie's pictures.** Jiggies are only used up when you win.
- **All of Tooie's egg types in Kazooie's worlds**: loose eggs take turns between the kinds you have learned.
- **Both title screens in one loop**, with a Kazooie-Tooie logo.
- **Hold Start** to hurry through any cutscene or conversation.

## Download and play (Windows)

Nothing to install or compile. You need two ROM files of your own, both the **USA** versions:
**Banjo-Tooie (USA)** and **Banjo-Kazooie (USA) 1.0**. European, Japanese and Kazooie 1.1 ROMs don't work.

1. **Download** `KazooieTooie-0.0.76-windows-x64.zip` from the [Releases page](https://github.com/mirddes/KazooieTooie/releases).
2. **Unzip it.** Right-click the file, choose **Extract All**, and open the new folder. Don't start the game from inside the zip.
3. **Add Banjo-Kazooie.** Copy its ROM into that folder, next to `KazooieTooie.exe`, and rename it to `kazooie.z64`. Rename it like that even if it ended in `.n64` or `.v64`.
4. **Start `KazooieTooie.exe`.** If Windows says it protected your PC, that is because the program isn't signed: click **More info**, then **Run anyway**.
5. **Add Banjo-Tooie.** Click **Select ROM** and pick its ROM, wherever it is. You only do this once.
6. Click **Start Game**.

**No question about where to start when you begin a new file?** Then Banjo-Kazooie wasn't found, and
you only have Banjo-Tooie. Check that it is the right version and the name is exactly `kazooie.z64`.
Windows may hide the ending, so that the file is really called `kazooie.z64.z64`. To see it, choose
**View**, **Show**, **File name extensions** in the folder's window.

It needs 64-bit Windows 10 or 11 and a graphics card with Direct3D 12 or Vulkan 1.2. Your saves and
settings stay in that folder. On Linux, [build it yourself](#build-it-yourself).

The download holds no ROM, and no graphics or sound taken from one. It does hold the game code
that Banjo-Tooie: Recompiled translated from Tooie's ROM, and that project's menu picture, as its
own downloads do.

## Build it yourself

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

## Play what you built

The first time, point it at your ROMs:
```
python play.py --tooie "path/to/Banjo-Tooie.z64" --kazooie "path/to/Banjo-Kazooie.z64"
```
After that, `python play.py` is enough. The ROMs are checked and copied to `play/`, next
to your saves, settings and log. Nothing outside this folder is touched, so another
Banjo-Tooie: Recompiled on your PC keeps its own saves.

To reach Kazooie's side, take the entrance in Spiral Mountain that leads to Cheato's room.

### Choosing where to start

Any new file, in A, B or C, asks where you want to start. The five choices, by their names in the game:

| Choice | What it does |
|---|---|
| **Kazooie Tooie Linear Progression** | Starts in Kazooie with no moves. Bottles teaches them. Tooie stays shut until Gruntilda is beaten, **and she can't be fought yet**. |
| **Kazooie Tooie Open Kazooie Moves** | Starts in Kazooie with no moves. Once you have been in Gruntilda's Lair, going into Banjo's house plays Tooie's opening and opens Tooie. You keep the moves you have learned. |
| **Kazooie Tooie Open Tooie Moves** | The same, but you also get all of Kazooie's moves when Tooie opens. |
| **Tooie Kazooie Backtracking** | The normal Tooie start, after both games' openings. Kazooie's side is open through Spiral Mountain. |
| **Tooie Kazooie Randomizer** | Starts like Backtracking, with both games shuffled together. |

Kazooie's opening runs for a little over five minutes. Hold Start to skip it. Once Tooie
has opened, Spiral Mountain is Tooie's for good.

### Known faults

Expect trouble anywhere in the newest parts. What is known:
- The camera can end up in a wall in the lair, and some of its rooms are too dark.
- Banjo often looks too dark in Kazooie's worlds.
- The hill by the Quarries' field in Kazooie's Spiral Mountain has no grass texture.

[STATUS.md](STATUS.md) has the details.

## If something goes wrong

- **`STL1000: Unexpected compiler version`**: LLVM is too old for your Visual Studio. Install a newer LLVM.
- **`clang-cl` or `cmake` not found**: open a new terminal after installing, so that it sees the new PATH.
- **`Dependencies are not in the required state.`**: nothing is wrong. The first build says this just before it downloads them.
- **The download stops**: run `python build.py` again. It goes on where it was.
- **The game stops**: if you built it yourself, `play/last_run.log` says what happened last. Please add it to your report, after checking that it holds nothing private.

## Help out

People who want to learn from this, take it further or fix something are very welcome.
[CONTRIBUTING.md](CONTRIBUTING.md) explains how it works and where to start.

## Licence

GPL-3.0, as Banjo-Tooie: Recompiled ([LICENSE](LICENSE)). The copied parts of the
Banjo-Kazooie decompilation stay CC0-1.0. This is a fan project, not made or approved by
Rare, Microsoft or Nintendo, who own the games.
