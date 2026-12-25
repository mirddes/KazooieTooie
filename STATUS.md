# What works, and what doesn't yet

The goal: both games in one, playable from start to finish in either order, with progress
counted across all worlds. Where Kazooie's parts are concerned, the rule is that they
behave as in the original game, except where that can't work inside Tooie.

## How far this version has been tested
- **This version** was checked by unpacking it fresh, downloading everything and putting the hooks and patches in place. The result matches the development sources. It hasn't been compiled from this package yet. The same sources were compiled in the development copy, on Windows and Linux.
- The development copy's Windows build was run with both ROMs by scripts, not played by a person. What that covered of the Kazooie start is [below](#the-kazooie-start-save-file-c).
- The first published version (1204005) was downloaded from GitHub onto a Windows PC, compiled by following the README, and started with both ROMs. The title screen, the lair's lobby and all nine worlds loaded. Each ran for a few seconds with nobody playing, so this shows that they load, not that they can be finished.
- The README's steps for installing the build tools haven't been tried on a PC without them.
- **Nobody has played a build made from this package yet.** What the list below says about Kazooie's side comes from the code and from playing builds made from the development copy.
- Nobody has played either game from start to finish in it.

## Works
- Banjo-Tooie itself, as in Banjo-Tooie: Recompiled. It keeps its own save file; the combined game starts from a copy.
- Gruntilda's Lair: rooms, note doors, Jiggy puzzles, cauldrons, switches, water levels, breakable walls, Brentilda, Cheato, Grunty's rhymes.
- All nine worlds can be entered, with their music, scenery and collectables.
- Mumbo's Mountain is the furthest along: Conga, Chimpy, Juju, the huts, Mumbo and the termite form.
- 62 kinds of Kazooie's enemies, running their own code.
- Notes, Jiggies, Jinjos, honeycombs and Mumbo Tokens are saved, and counted on the pause screen.
- Health upgrades from both games add up, in both games: Honey B's, Kazooie's honeycombs, and the double health picture in the lair. Up to 26. The totals and the honeycombs on screen were tested with set values, not yet by earning the upgrades in play.

## The Kazooie start (save file C)
A new file in C asks where to start. Files A and B always start in Tooie.
The [README](README.md#starting-in-kazooie-use-save-file-c) explains the three choices.

**Seen working, in scripted runs on Windows with both ROMs**

All but the last point were seen in earlier test builds than this version.

- The question. After one press of Start in the opening, Banjo is in Kazooie's own Spiral Mountain, can walk, and can use a door.
- The whole opening, with nothing pressed: seven scenes in a little over five minutes, and then Banjo can move in Spiral Mountain.
- Saving and loading a file begun in Kazooie.
- A new Tooie file in A still starts normally.
- Bottles talking at one molehill in Mumbo's Mountain.
- Kazooie's six Spiral Mountain honeycombs move to Tooie's Spiral Mountain if you didn't find them. One of the six was tried, and could be collected.
- In this version, started from a jump straight into them: the opening's three scenes 0x7C, 0x86 and 0x89 run through, and Kazooie is whole in Banjo's house.

**Broken**
- The third and fifth scenes never say that they are over. They end a second after their camera stops.
- A test that put Bottles in the lair's lobby crashed on Linux. That hasn't been seen in play, or explained.

**Unfinished**
- "Kazooie, then Tooie" can't reach Tooie, because the last battle doesn't exist yet.
- "Kazooie, Tooie open" has no way back from Tooie's Spiral Mountain to Kazooie's.
- Bottles doesn't comment on the first swim. The opening's colour tint isn't shown.
- Kazooie's title sequences aren't started.
- A few of Kazooie's placed objects aren't ported: purple sparkles in the opening, and two extra lives in Spiral Mountain, among others.

**Written, but untried**
- In this version: file C from the beginning, skipping the opening, and the skies of the cutscene rooms.
- Bottles' lessons in Spiral Mountain and skipping them, the Quarries, the rock and the bridge sign.
- Bottles talking at his other nine molehills. All ten were seen in place.
- The other five moved honeycombs, and changing between the two Spiral Mountains in play.

## What stands between now and "core features complete"

The aim for the first public version: both games can be played from start to finish, and only
rough edges remain. This list was made by reading the code and comparing it with the
[Banjo-Kazooie decompilation](https://github.com/n64decomp/banjo-kazooie), not by playing through.

- **(code)** means it was checked in the source.
- **(inferred)** means it follows from the source or the notes, but nobody has tried it.

### The short version
Kazooie can't be finished yet. **(inferred)** Opening all nine worlds takes 69 Jiggies and the
last door takes 25 more, so 94 of the 100 **(code)**. Only about 45 of the 100 look obtainable
today, because the others are given by characters and puzzles that don't exist here yet.
Counted in the order the worlds open, Jiggies should run out around Freezeezy Peak or Gobi's Valley.
`KT_ALL_JIGGIES` is a test switch that hands out Jiggies to get past this.

### Blocks finishing the games

**Kazooie's worlds.** In every world the Jinjos, notes, honeycombs, tokens, enemies, and Jiggies
that simply lie in the level have code **(code)**. What is missing:

| World | Jiggies with no code yet (code) | What has to be made |
|---|---|---|
| Mumbo's Mountain | none | Nothing known. All ten should be obtainable (inferred). |
| Treasure Trove Cove | 4 | Sandcastle, the red X treasure hunt, Nipper, Captain Blubber. Leaky too. Lockup's is uncertain. |
| Clanker's Cavern | 6 | Clanker himself: raising him, the bolt, the tooth, the rings, the two sawblade Jiggies. |
| Bubblegloop Swamp | 9 | The two timed switches, the pink egg, Croctus, the huts, the flibbits' Jiggy, Tanktup, Tiptup's choir, Mr. Vile. |
| Freezeezy Peak | 8 | Boggy's three, the snowman's buttons, the presents, the tree, Sir Slush's Jiggy, Wozza. |
| Gobi's Valley | 7 | Matching game, maze, water pyramid, Histup, Gobi's two, the Ancient Ones. Magic carpets and Jinxy too. Grabba's is uncertain. |
| Mad Monster Mansion | 4 | Motzhand's organ, Tumblar, the flower pots, Loggo. Napper's is uncertain. |
| Rusty Bucket Bay | 4 | The dolphin and anchor, the whistles, Boss Boom Box, the propellers. The engine room's switches too. |
| Click Clock Wood | 5 | Eyrie, Nabnut, Gnawty, the Zubbas, the flower. The season switches too, though the seasons' doors probably stand open without them (inferred). |

**Gruntilda's Lair**
- Eight worlds' witch switches are missing. Only Mumbo's Mountain's is registered (code). The Jiggy that appears in the lair is ready for six worlds (code). For Bubblegloop Swamp, Freezeezy Peak and Gobi's Valley the lair's side still needs checking.
- Furnace Fun: the room loads, the board game doesn't exist (code).
- The last battle: the arena loads, the fight doesn't exist (code). The ending after it doesn't either.

**Starting the game and learning moves**
- Both exist now, and are being tried out in save file C. [What is broken and untried](#the-kazooie-start-save-file-c) is above.

**Tooie after Kazooie**
- Tooie can be played as normal, and its own story isn't changed (inferred; its start was tested, not a whole game).
- In a file begun with "Kazooie, then Tooie", beating Gruntilda is what opens Tooie (code). It can't happen until the last battle exists.

### A sensible order
1. The witch switches: they use code that exists, and each gives a Jiggy in the lair.
2. Trying out Bottles' lessons.
3. The worlds, in the order the lair opens them. Each can be a separate contribution.
4. Furnace Fun, the last battle, then the ending.

## Only jank
None of these stops you finishing. They come from play notes unless marked.
- One thing to watch: falling twice in the lava bridge room froze the game once. It hasn't been seen since, nor explained. If it comes back, it belongs in the list above.
- The camera can end up outside the level on the lair's stairs, and is poor in Mumbo's skull and on arriving in some lobbies.
- The puzzle podiums are awkward to walk off, and Banjo's legs can vanish on them.
- The scenes that show a world opening can show Banjo standing in the shot.
- Some lair rooms are too dark. Freezeezy Peak has two of its three sky layers.
- Broken doors and walls fade away instead of flying apart. Some splashes and quicksand effects are missing.
- Click Clock Wood's podium is always raised, without its switch (code).
- Kazooie's short camera views of what a switch or cauldron did are incomplete (code).

## Extras, not needed for a first version
- Kazooie's title screen, and its cutscenes other than the opening.
- Button prompts that show your own keys, a mouse camera, a randomizer.
- macOS. Linux is built and hardly played.

To help with a world, start with [docs/porting-a-world.md](docs/porting-a-world.md).
