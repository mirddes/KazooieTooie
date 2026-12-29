# What works, and what doesn't yet

The goal: both games in one, playable from start to finish in either order, with progress
counted across all worlds. Where Kazooie's parts are concerned, the rule is that they
behave as in the original game, except where that can't work inside Tooie.

The [README](README.md#progress) has the progress of each world. This page says how sure that is.

## How far version 0.0.79 has been tested
- **New since 0.0.77**: Bottles can fix the bridge in Tooie's ruined Spiral Mountain, and the start menu has three starts instead of five. Files begun with the two that are gone still load.
- The bridge wasn't tried on Windows after saving and loading, nor was jumping its gap.
- 0.0.77 was the first release, with the launcher's Kazooie Tooie logo, Kazooie's title first, and a button to add the Kazooie ROM. Its maker played it for a short time and it worked.
- Build 75 was compiled on Windows and started with both ROMs. Spiral Mountain and Mumbo's Mountain ran for a short time without a crash. Nobody had played it through when this was written.
- `build.py` compiled this package on Linux. It wasn't played there.
- Since the last version on GitHub (cb9498f) about thirty builds were made. Their maker played some of them, and many of the changes since then fix what they reported.
- Nobody has played either game from start to finish in it.

## New since cb9498f
Unless it says otherwise, these were compiled and at most started, not tried in play.

**Worlds**
- Freezeezy Peak: both races against Boggy, his Jiggy, the scarf sled, and the village.
- Bubblegloop Swamp: Mr. Vile, his three rounds and the extra challenges.
- Click Clock Wood: Eyrie through all four seasons, and the caterpillars.
- Treasure Trove Cove: the water goes down when Leaky has his eggs, the flooded castle can be left at any height, and the red X hunt's arrows stay visible.
- Spiral Mountain: Kazooie's trees, enemies and honeycombs in Tooie's mountain too, and Bottles' lessons.
- Doors that could not be used: behind the 450 note door, and on the way out of Click Clock Wood's seasons.
- Bigbutt now runs the original's own code.

**Both games**
- The randomizer is **hidden, because it crashed**. Its shuffle was tested outside the game: 3,000 seeds can all be finished by the rules it follows. Nobody has played a seed.
- "Tooie Kazooie Backtracking" plays both openings in a row.
- Extra lives, kept and counted. They don't help against falling, drowning or quicksand.
- Ten travel silos in the lair. Seen standing flat; travelling between them wasn't tried on Windows.
- Kazooie's pictures as Tooie's jigsaw. One was opened on Windows; winning and coming back wasn't tried.
- Hold Start to hurry any scene or talk. Seen working in Kazooie's opening.
- The Kazooie-Tooie logo on both titles, and Kazooie's title, then Tooie's, then Tooie's demos, in a loop.
- Things that a beak buster works on, such as huts and switches, ignore Tooie's bill drill, and Banjo grabs ledges.
- Loose eggs use Tooie's own pictures.

## Works, from earlier play
- Mumbo's Mountain's scenery, its orange buttons, and the termite.
- Going into all nine worlds.
- Brentilda.

## Known faults
- The third and fifth scenes of Kazooie's opening never say that they are over. They end a second after their camera stops.
- "Kazooie Tooie Linear Progression" can't reach Tooie, because the last battle doesn't exist yet.
- Tooie has room for 200 objects in a map, and crashes beyond that. Boggy's race therefore shows about five gates at a time.
- Falling twice in the lava bridge room froze the game once. It hasn't been seen since, nor explained.
- The camera can end up outside the level on the lair's stairs, and is poor in Mumbo's skull and in some lobbies.
- Some lair rooms are too dark, and Banjo often is in Kazooie's worlds. Freezeezy Peak has two of its three sky layers.
- The hill by the Quarries' field in Kazooie's Spiral Mountain has no grass texture.
- Broken doors and walls fade away instead of flying apart.
- Click Clock Wood's podium is always raised, without its switch.

## What stands between now and finishing Kazooie
Opening all nine worlds takes 69 Jiggies and the last door takes 25 more, so 94 of the 100. About
60 have code so far. The others are given by the characters and puzzles that the README lists as
missing. Then come Furnace Fun, the last battle and the ending.

A sensible order:
1. Trying out what is new.
2. The worlds, in the order the lair opens them. Each can be a separate contribution. Nipper, the sandcastle and Sharkfood Island are being worked on.
3. Furnace Fun, the last battle, then the ending.

## Extras, not needed for a first version
- Button prompts that show your own keys, and a mouse camera.
- macOS. Linux is built and hardly played.

To help with a world, start with [docs/porting-a-world.md](docs/porting-a-world.md).
