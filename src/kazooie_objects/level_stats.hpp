#ifndef __TOOIE_KAZOOIE_LEVEL_STATS_HPP__
#define __TOOIE_KAZOOIE_LEVEL_STATS_HPP__

#include <array>
#include <cstdint>

#include "../kazooie_save.hpp"
#include "collectable_places.hpp"

// How much of each kind has been found in each of Kazooie's levels, and how much
// there is. Only numbers: nothing here touches the game's memory.
namespace tooie::kazooie {

// In the order that Kazooie's levels are met. 6 is the lair, 0xB Spiral Mountain.
constexpr std::array<uint8_t, 11> kLevelsInOrder = {0xB, 6, 1, 2,   3, 4,
                                                    5,   7, 0xA, 9, 8};

struct Tally {
    uint32_t found = 0;
    uint32_t total = 0;

    Tally& operator+=(const Tally& other) {
        found += other.found;
        total += other.total;
        return *this;
    }
};

struct LevelStats {
    Tally jiggies;
    Tally honeycombs;
    Tally tokens;
    Tally notes;
    Tally jinjos;
    Tally lives; // extra ones
    uint32_t seconds = 0;

    LevelStats& operator+=(const LevelStats& other);
};

LevelStats level_stats(const Save& save, const CollectablePlaces& places,
                       uint32_t level);
LevelStats total_stats(const Save& save, const CollectablePlaces& places);

// Whether the player has been there, as far as the save can tell.
bool level_visited(const LevelStats& stats);

} // namespace tooie::kazooie

#endif
