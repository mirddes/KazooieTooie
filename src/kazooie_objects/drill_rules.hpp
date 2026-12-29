#ifndef __TOOIE_KAZOOIE_DRILL_RULES_HPP__
#define __TOOIE_KAZOOIE_DRILL_RULES_HPP__

#include <algorithm>
#include <array>
#include <cstdint>

namespace tooie::kazooie {

// Which of the things that a beak buster works on ignore Tooie's bill drill, by
// Kazooie's object number. Add or take away a line to change one.
//
// In Tooie (the callbacks in chswitch, and the table in glhittableDll) a beak buster
// presses switches and a drill doesn't, a drill breaks boulders, and crates and most
// enemies take both. So the lair's ice ball (0x224) and crate (0x225) take the drill,
// and so do the treasure hunt's red Xs (0x55), which are for digging.
constexpr std::array<uint16_t, 22> kIgnoreDrill = {
    // These give way under the player, who would go on drilling in the air.
    0x009,                      // Mumbo's Mountain's huts
    0x10E,                      // the hatch of Blubber's ship
    0x258,                      // the lid of the coffin in the crypt
    // The witch switch in each world.
    0x204, 0x208, 0x25B, 0x257, 0x239, 0x256, 0x206, 0x20B, 0x237,
    // The lair's switches, and the eyes of Grunty's picture.
    0x214, 0x217, 0x219, 0x221, 0x222, 0x223, 0x23C, 0x248, 0x259, 0x25A,
};

constexpr bool ignores_drill(uint32_t kazooie_id) {
    return std::ranges::find(kIgnoreDrill, kazooie_id) != kIgnoreDrill.end();
}

} // namespace tooie::kazooie

#endif
