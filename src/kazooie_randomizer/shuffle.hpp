#ifndef __TOOIE_KAZOOIE_RANDOMIZER_SHUFFLE_HPP__
#define __TOOIE_KAZOOIE_RANDOMIZER_SHUFFLE_HPP__

#include <array>
#include <cstdint>
#include <optional>

#include "tables.hpp"

// Decides what is where. Nothing here touches the game, and the same seed always
// gives the same result for the same tables.
namespace tooie::kazooie::randomizer {

// The doors that are shuffled: those of Tooie's first eight worlds, by World, then
// Kazooie's nine in the order of its lair. Doors 8 and 9, to Mumbo's Mountain and
// Treasure Trove Cove, are shuffled with Tooie's; the other seven among themselves,
// because nothing says yet what is needed inside those worlds.
constexpr size_t kDoorCount = 17;
constexpr size_t kMixedDoors = 10;

struct Placement {
    std::array<Item, kLocationCount> items{};       // by location
    std::array<uint8_t, kDoorCount> behind_door{};  // the world, numbered as the doors
    uint8_t first_power = 0;                        // held from the start

    bool operator==(const Placement&) const = default;
};

Placement shuffle(uint64_t seed);

// Plays it through, taking whatever can be reached. Returns after how many rounds
// the last battle can be won, or nothing if it never can.
std::optional<uint32_t> finish(const Placement& placement);

// The usual number of a kind that the shuffle makes sure can be reached.
constexpr uint32_t kSureJiggies = 69; // and Jingaling's makes the 70 for the end
constexpr uint32_t kSureNests = 117;  // with the clefs, the 765 of the last silo
constexpr uint32_t kSureKazooieJiggies = 10;

} // namespace tooie::kazooie::randomizer

#endif
