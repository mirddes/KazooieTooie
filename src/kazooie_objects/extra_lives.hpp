#ifndef __TOOIE_KAZOOIE_EXTRA_LIVES_HPP__
#define __TOOIE_KAZOOIE_EXTRA_LIVES_HPP__

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

#include "../kazooie_save.hpp"
#include "game_call.hpp"

// Kazooie's extra lives, which the user asked to work as a fairy does in Zelda: when
// something hurts the player and takes the last of their health, one is spent, and
// they carry on where they are with all of it back. Nothing else spends one: not
// falling out of the world, running out of air or sinking in quicksand.
//
// Each can be found once in a file. The save keeps which ones were, and how many are
// held (Progress::lives_found and lives_held).
namespace tooie::kazooie {

// The statues have no numbers in Kazooie. Here they are numbered from 0, in the order
// that the maps and their layouts have them. These have no place in a layout:
constexpr uint32_t kFirstOtherLife = 56;
constexpr uint32_t kHutLife = 56;  // under the fifth hut in Mumbo's Mountain
constexpr uint32_t kVileScoreLife = 57; // for 35 points in Mr. Vile's game
constexpr uint32_t kFirstVileLife = 58; // what he drops when he gives up
constexpr uint32_t kVileLives = 3;
constexpr uint32_t kLifeNumbers = 64;
constexpr uint32_t kNoLife = kLifeNumbers;

class LifePlaces {
public:
    void add_map(uint32_t map, std::span<const uint8_t> layout);
    // The one that is placed here, or kNoLife.
    uint32_t number(uint32_t map, float x, float y, float z) const;
    // Kazooie's level that it is in, or 0 if there is no such life.
    uint32_t level(uint32_t number) const;
    size_t placed() const { return places_.size(); }

private:
    struct Place {
        uint32_t map;
        std::array<int16_t, 3> position;
    };
    std::vector<Place> places_;
};
LifePlaces& life_places();

// Beside the save there is a file for them, made like that of the notes.
void store_lives(const std::filesystem::path& save_path, uint32_t slot,
                 uint32_t file_id, const Progress& progress);
void load_lives(const std::filesystem::path& save_path, uint32_t slot,
                uint32_t file_id, Progress& progress);

// Once a frame, in both games' worlds.
void update_lives(uint8_t* rdram, recomp_context* ctx);
// Slides in how many are held, counting on from `before`.
void show_lives(Game& game, uint8_t* rdram, uint32_t before);

} // namespace tooie::kazooie

#endif
