#ifndef __TOOIE_KAZOOIE_EXTRA_HEALTH_HPP__
#define __TOOIE_KAZOOIE_EXTRA_HEALTH_HPP__

#include <cstdint>
#include <span>
#include <vector>

#include "game_call.hpp"

// Both games' health upgrades, added together and counting everywhere.
//
// Tooie: Honey B's, one unit each (func_800D517C). Kazooie: one for every six
// empty honeycombs, up to three, and the last picture of the lair doubles it all
// as if the three had been found (func_8034789C in src/core2/code_BEF20.c in the
// Banjo-Kazooie decompilation, github.com/n64decomp/banjo-kazooie, CC0). A file
// with nothing of Kazooie's keeps Tooie's numbers exactly.
namespace tooie::kazooie {

constexpr uint16_t kRedHealthSprite = 0x1B42; // the slot after the token's

// Tooie's honeycomb in the red of Kazooie's, unpacked. Empty if it can't be made.
std::vector<uint8_t> red_health_sprite(std::span<const uint8_t> tooie_honeycomb,
                                       std::span<const uint8_t> kazooie_rom);

// Outside the ring's own scene: whatever has been found counts.
void count_honeycombs();
// The ring of honeycombs is full: one more, and all of it.
void gain_health(Game& game, uint8_t* rdram);
// Shows the row of honeycombs.
void show_health(Game& game);
// After gain_health: the row on the screen gets longer by the new honeycomb.
void grow_health_row(Game& game, uint8_t* rdram, float seconds);
// For Banjo and Kazooie together: the most there can be now, and all of it.
int most_health(uint8_t* rdram);
void fill_health(uint8_t* rdram);
// Once a frame while a map is loaded.
void update_health(uint8_t* rdram);

} // namespace tooie::kazooie

#endif
