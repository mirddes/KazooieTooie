#ifndef __TOOIE_KAZOOIE_TOOIES_MOUNTAIN_HPP__
#define __TOOIE_KAZOOIE_TOOIES_MOUNTAIN_HPP__

#include <cstdint>
#include <span>
#include <vector>

// Tooie's Spiral Mountain with the trees, the enemies and Bottles' lessons of
// Kazooie's.
namespace tooie::kazooie {

constexpr uint32_t kTooiesMountain = 0xAF; // Tooie's map number
// What enemy_records knows Kazooie's enemies in it by. No map of Kazooie's has it.
constexpr uint32_t kMountainGuests = 0x100;

// Both maps have the same middle and scale, but Tooie's has craters, and a few
// things are not at the same height. This is where something at a place in
// Kazooie's mountain belongs in Tooie's: mostly at the same one.
void to_tooies_mountain(int16_t position[3]);
// The same for one of Kazooie's still cameras: it goes with the Bottles it shows.
void move_lesson_view(uint32_t camera, float position[3]);

// Tooie's layout of its mountain as it is in the ROM, and Kazooie's of its own.
// Returns the first with what comes over from the second, unpacked and in whole
// 16s of bytes, or nothing if either isn't understood.
std::vector<uint8_t> join_mountains(std::span<const uint8_t> tooie,
                                    std::span<const uint8_t> kazooie);

// The layout is in the slot of Kazooie's map 0, which Kazooie doesn't have.
void use_joined_mountain(uint32_t map);
uint32_t joined_mountain(); // that slot, or 0 if nothing is in it
// Whether the map is Tooie's mountain with Kazooie's objects in it.
bool in_joined_mountain(uint8_t* rdram);

} // namespace tooie::kazooie

#endif
