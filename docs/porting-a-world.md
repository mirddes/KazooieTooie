# Porting a Kazooie world

Every world already loads with its scenery, music, enemies and collectables. What is missing
is what belongs to that world alone. Mumbo's Mountain shows how it is done.

1. Read `src/kazooie_objects/object_tools.hpp`. `Thing` covers moving, turning, animations, talking, making other objects, Jiggies and notes. Then read `orange_pad.cpp`, a small object, and `juju.cpp`, a larger one.
2. Find the world in the [decompilation](https://github.com/n64decomp/banjo-kazooie), such as `src/TTC` for Treasure Trove Cove. Each character has a file in `ch/`.
3. Write one file for each object, with a function that registers it by Kazooie's object number.
4. Call those functions from one like `start_mumbos_mountain` in `src/kazooie_mm.cpp`, and call that from `start_pieces` in `src/kazooie_import.cpp`.
5. Add the files to `CMakeLists.txt` (see CONTRIBUTING.md) and try them in play.

## Pieces for any world
- `carried_object`: something Banjo carries to someone (`register_carried`, `take_carried`).
- `switches`: witch switches, `register_witch_switch(object, progress flag)`.
- `UsedPlaces`: remembers which of several like objects are used up until Banjo leaves the world.
- `alias_actor(kazooie, tooie)`: when Tooie already has the object.
- `player_form(rdram, player)`: for characters that treat a transformed Banjo differently.
- `door_scene`: shows another room for a moment.

## What decides whether an object works
- Use `kUsualFlags` for `flags_3c`. With 0x800 in it Tooie never runs the object; with 0x2000 it is touched where it was made, not where it is.
- `flags_24 = kSolid` to stand on it; `kReachesFar` if it is large; `kDrawnLast` if it is see-through. `kNoContact` lets Banjo pass through, and then no messages about touching or hitting come.
- Message 0x91 means that the player *stands* on it, not a beak buster. For those use `Thing::watch_for_buster` or `buster_lands`.
- The marker decides what hurts it: 0x155 only eggs, 0x15A every attack, 0x380 nothing; 0x15A and 0x300 also hurt Banjo. 0x5B and 0x5C belong to Tooie's last boss. A hit that counts arrives as `kKilled`; call `restore_health` if the object counts hits itself.
- Leave `draw_distance` alone. Tooie reads units, Kazooie a fraction, and the object disappears.
- Making an object can move all the others in memory. Keep markers, not addresses.
- Tooie has room for 200 objects in a map and crashes beyond that. Shadows and notes count too.
- Change rooms with `0x800A7990`. `0x800A791C`, with the same arguments, starts a new game and clears all progress.
- The decompilation sometimes declares one `f32` where a call fills in three. Copied as it is, that overruns the stack.
