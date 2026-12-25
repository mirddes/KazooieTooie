# What works, and what doesn't yet

The goal: both games in one, playable from start to finish in either order, with progress
counted across all worlds. Where Kazooie's parts are concerned, the rule is that they
behave as in the original game, except where that can't work inside Tooie.

## How far this version has been tested
- **This version** hasn't been compiled from this package yet, and hasn't been compiled on Windows. `build.py --prepare`, run over an earlier version's folder, put the hooks and patches in place, and the result matches the development sources.
- On Linux the development copy compiles and links, but wasn't run. The newest build seen to start on Windows is the one just before this version, and it was only followed to the file select.
- The first published version (1204005) was downloaded from GitHub onto a Windows PC, compiled by following the README, and started with both ROMs. The title screen, the lair's lobby and all nine worlds loaded. Each ran for a few seconds with nobody playing, so this shows that they load, not that they can be finished.
- The README's steps for installing the build tools haven't been tried on a PC without them.
- **Nobody has played a build made from this package yet.** What the list below says about Kazooie's side comes from the code and from playing earlier builds made from the development copy.
- Nobody has played either game from start to finish in it.

## Works
- Banjo-Tooie itself, as in Banjo-Tooie: Recompiled. It keeps its own save file; the combined game starts from a copy.
- Gruntilda's Lair: rooms, note doors, Jiggy puzzles, cauldrons, switches, water levels, breakable walls, Brentilda, Cheato, Grunty's rhymes.
- All nine worlds can be entered, with their music, scenery and collectables.
- Mumbo's Mountain is the furthest along: Conga, Chimpy, Juju, the huts, Mumbo and the termite form.
- 62 kinds of Kazooie's enemies, running their own code.
- Notes, Jiggies, Jinjos, honeycombs and Mumbo Tokens are saved, and counted on the pause screen.
- Health upgrades from both games add up, in both games: Honey B's, Kazooie's honeycombs, and the double health picture in the lair. Up to 26. The totals and the honeycombs on screen were tested with set values, not yet by earning the upgrades in play.

## New in this version, mostly untested
Written from the decompilation and compiled. Unless it says otherwise, nobody has tried it in play.
- Gruntilda's buttons (witch switches) in all nine worlds, with their camera scenes and what they open in the lair. Mumbo's Mountain's is older.
- Treasure Trove Cove: Captain Blubber and his gold, the red X treasure hunt, Leaky and draining the sandcastle.
- Eggs now count against Kazooie's enemies as in Kazooie. Before, blue eggs often did nothing.
- Extra lives. Neither game's port counts lives, so they only play their tune and sparkle.
- Clanker's Cavern's sawblades, flames that burn, dripping water, and steam off Gobi's Valley's hot sand.

**Known faults**
- Leaky ignored eggs in a test, and the cause wasn't found. Eggs that land beside him now count too, but that is untried. Until he works, the sandcastle can't be drained.
- Banjo can get stuck in the flooded sandcastle. Swimming out worked from near its entrance, and wasn't shown from deep inside.
- Bigbutt falls after three blue eggs, and the original's table says five.
- Tooie has room for 200 objects in a map. The drips add to that in Clanker's Cavern and the lair.

## Starting in Kazooie
Any new file asks where to start. The [README](README.md#choosing-where-to-start) explains the four choices.

**Seen working, in scripted runs on Windows with both ROMs**

All of this was seen in earlier builds than this version.

- Going through the lair with "Kazooie Tooie Kazooie Moves": Tooie's opening plays, and the file saves and loads.
- The question. After one press of Start in the opening, Banjo is in Kazooie's own Spiral Mountain, can walk, and can use a door.
- The whole opening, with nothing pressed: seven scenes in a little over five minutes, and then Banjo can move in Spiral Mountain.
- Saving and loading a file begun in Kazooie.
- A new Tooie file in A still starts normally.
- Bottles talking at one molehill in Mumbo's Mountain.
- Kazooie's six Spiral Mountain honeycombs move to Tooie's Spiral Mountain if you didn't find them. One of the six was tried, and could be collected.
- Started from a jump straight into them: the opening's three scenes 0x7C, 0x86 and 0x89 run through, and Kazooie is whole in Banjo's house.

**Broken**
- The third and fifth scenes never say that they are over. They end a second after their camera stops.
- A test that put Bottles in the lair's lobby crashed on Linux. That hasn't been seen in play, or explained.

**Unfinished**
- "Kazooie Tooie locked progression" can't reach Tooie, because the last battle doesn't exist yet.
- Bottles doesn't comment on the first swim. The opening's colour tint isn't shown.
- Kazooie's title sequences aren't started.
- A few of Kazooie's placed objects aren't ported: purple sparkles in the opening, and others that aren't identified yet.

**Written, but untried**
- "Kazooie Tooie Tooie Moves", and the skies of the cutscene rooms.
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
last door takes 25 more, so 94 of the 100 **(code)**. About 45 of the 100 looked obtainable
before this version, and about ten more now have code that is untested. The rest can't be had, because the others are given by characters and puzzles that don't exist here yet.
`KT_ALL_JIGGIES` is a test switch that hands out Jiggies to get past this.

### Blocks finishing the games

**Kazooie's worlds.** In every world the Jinjos, notes, honeycombs, tokens, enemies, and Jiggies
that simply lie in the level have code **(code)**. What is missing:

| World | Jiggies with no code yet (code) | What has to be made |
|---|---|---|
| Mumbo's Mountain | none | Nothing known. All ten should be obtainable (inferred). |
| Treasure Trove Cove | 2 | Nipper, and the sandcastle, which waits for Leaky to work. Sharkfood Island too. Lockup's is uncertain. |
| Clanker's Cavern | 6 | Clanker himself: raising him, the bolt, the tooth, the rings, the two sawblade Jiggies. |
| Bubblegloop Swamp | 9 | The two timed switches, the pink egg, Croctus, the huts, the flibbits' Jiggy, Tanktup, Tiptup's choir, Mr. Vile. |
| Freezeezy Peak | 8 | Boggy's three, the snowman's buttons, the presents, the tree, Sir Slush's Jiggy, Wozza. |
| Gobi's Valley | 7 | Matching game, maze, water pyramid, Histup, Gobi's two, the Ancient Ones. Magic carpets and Jinxy too. Grabba's is uncertain. |
| Mad Monster Mansion | 4 | Motzhand's organ, Tumblar, the flower pots, Loggo. Napper's is uncertain. |
| Rusty Bucket Bay | 4 | The dolphin and anchor, the whistles, Boss Boom Box, the propellers. The engine room's switches too. |
| Click Clock Wood | 5 | Eyrie, Nabnut, Gnawty, the Zubbas, the flower. The season switches too, though the seasons' doors probably stand open without them (inferred). |

**Gruntilda's Lair**
- All nine worlds' witch switches and what they open in the lair have code (code). Eight of them are untested.
- Furnace Fun: the room loads, the board game doesn't exist (code).
- The last battle: the arena loads, the fight doesn't exist (code). The ending after it doesn't either.

**Starting the game and learning moves**
- Both exist now, and are being tried out. [What is broken and untried](#starting-in-kazooie) is above.

**Tooie after Kazooie**
- Tooie can be played as normal, and its own story isn't changed (inferred; its start was tested, not a whole game).
- In a file begun with "Kazooie Tooie locked progression", beating Gruntilda is what opens Tooie (code). It can't happen until the last battle exists.

### A sensible order
1. Trying out what is new in this version, Leaky first.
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
