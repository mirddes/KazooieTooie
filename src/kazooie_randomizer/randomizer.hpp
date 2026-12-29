#ifndef __TOOIE_KAZOOIE_RANDOMIZER_HPP__
#define __TOOIE_KAZOOIE_RANDOMIZER_HPP__

#include <array>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

#include "recomp.h"
#include "shuffle.hpp"

// The randomizer: a file begun with it has the collectables, the moves and the ways
// into the worlds of both games shuffled together.
//
// Every place keeps its own flag, which says that it has been emptied, so objects go
// away as they always did. What it gave is worked out from the list of emptied places,
// and that is what the games are told when they count or ask.
namespace tooie::kazooie::randomizer {

// Whether a new file can be begun with it, and its seed chosen in the options menu.
// Off until it is ready; files already begun with it still play.
constexpr bool kOffered = false;

constexpr size_t kEmptiedBytes = (kLocationCount + 7) / 8;

class Randomizer {
public:
    // For the file being played. False in every file begun another way.
    bool on() const;

    // A new file is starting. The same seed again costs nothing.
    void begin(uint64_t seed);
    // Of a file in slot `slot`, kept beside the save, tied to it by `file_id`.
    // False if there is none; then the file goes on unshuffled.
    bool load(const std::filesystem::path& save, uint32_t slot, uint32_t file_id);
    void store(const std::filesystem::path& save, uint32_t slot, uint32_t file_id) const;

    // The location's index, or -1.
    int find(Place place, uint32_t number) const;
    // A place was emptied, whatever was in it. Emptying it again does nothing.
    void empty(Place place, uint32_t number);
    bool emptied(size_t location) const;
    // How many of these have been found.
    uint32_t found(Item item) const;

    // The locations emptied since this was last asked.
    std::vector<uint16_t> take_new();
    // Whether the powers have to be given again, because a file was opened.
    bool take_opened();

    const Placement& placement() const { return placement_; }
    uint64_t seed() const { return seed_; }

private:
    void write_list(const std::filesystem::path& save, uint32_t slot) const;

    Placement placement_;
    uint64_t seed_ = 0;
    bool ready_ = false;
    bool opened_ = false;
    std::vector<uint16_t> new_;
};

Randomizer& shuffled();

// "a Jiggy (Tooie)", or the name of a move.
const char* name_of(Item item);

// Kazooie's world of a location or an Item + world, 0 to 8, has this Jiggy for its
// five Jinjos. It isn't shuffled: it comes when the fifth is found.
constexpr uint32_t world_jiggy(uint32_t world) {
    return 10 * (world < 5 ? world : world + 1) + 1;
}

// The player leaves `from` for `map` and `entrance`: changes both if that is a way
// into or out of a world that has been shuffled.
void redirect(uint32_t from, gpr& map, gpr& entrance);

// What the options menu has for the seed of the next new file. Digits are the seed
// itself, any other text makes one, and nothing means a new one each time.
void set_wanted_seed(std::string_view text);

// The seed for a new file: KT_SEED from the environment, or the one wanted in the
// options menu, or a random one.
uint64_t new_seed();

// The move to ask Tooie about, to know whether the lesson for `move` has been used. It
// is `move` itself unless this file's lessons are shuffled.
uint32_t lesson_for(uint32_t move);

// The powers that every file begins with, besides Placement::first_power.
constexpr uint32_t kAlwaysMoves = 1U << 0x3 | 1U << 0x13; // the camera, note doors

} // namespace tooie::kazooie::randomizer

#endif
