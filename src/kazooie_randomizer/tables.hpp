#ifndef __TOOIE_KAZOOIE_RANDOMIZER_TABLES_HPP__
#define __TOOIE_KAZOOIE_RANDOMIZER_TABLES_HPP__

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

// Every place that the randomizer fills, and what each one needs (tables.cpp).
namespace tooie::kazooie::randomizer {

// What a place can hold: one of these, or one of the three rows after them.
using Item = uint8_t;
constexpr Item kNothing = 0; // a glowbo: what it paid for is a Power instead
constexpr Item kJiggy = 1;   // Tooie's, as are the next four
constexpr Item kHoneycomb = 2;
constexpr Item kCheatoPage = 3;
constexpr Item kNest = 4;   // of notes, worth 5
constexpr Item kTreble = 5; // worth 20
constexpr Item kKazooieJiggy = 6;
constexpr Item kKazooieHoneycomb = 7;
constexpr Item kKazooieToken = 8;
constexpr Item kTooieJinjo = 0x10;   // + family, 0 to 8; family f has f + 1 of them
constexpr Item kKazooieJinjo = 0x20; // + world, 0 to 8; five each
constexpr Item kPower = 0x40;        // + number in kPowers

constexpr uint32_t kFamilies = 9;
constexpr uint32_t kKazooieWorlds = 9;

// A move, or the help of a Mumbo or a Wumba. Having it is a flag of Tooie's.
struct Power {
    const char* name;
    uint16_t flag;
};
constexpr size_t kPowerCount = 60;
extern const std::array<Power, kPowerCount> kPowers;
// A place's number for a lesson is that of its move: the move's flag less this.
constexpr uint32_t kFirstMoveFlag = 0xED;

enum class Place : uint8_t {
    kTooieJinjo, // the first seven are Tooie's own kinds: func_800D0BD4's second argument
    kTooieJiggy,
    kTooieHoneycomb,
    kTooieGlowbo,
    kTooiePage,
    kTooieIdol, // left alone
    kTooieNest,
    kKazooieJiggy,
    kKazooieHoneycomb,
    kKazooieToken,
    kKazooieJinjo, // 5 * world + colour
    kLesson,       // Jamjars' and Bottles'
};

// Worlds, as bits of Need::worlds.
enum World : uint8_t {
    kMayahemTemple,
    kGlitterGulchMine,
    kWitchyworld,
    kJollyRogersLagoon,
    kTerrydactyland,
    kGruntyIndustries,
    kHailfirePeaks,
    kCloudCuckooland,
    kCauldronKeep,
    kMumbosMountain,
    kTreasureTroveCove,
};
constexpr size_t kTooieDoorCount = 9;

struct Need {
    uint64_t powers; // a bit for each of kPowers
    uint16_t worlds; // that can be got into
    uint8_t jiggies; // Tooie's
    uint16_t notes;  // Tooie's
};
// Any one of them will do. Empty: nothing is known, so nothing needed goes there.
using Needs = std::span<const Need>;

struct Location {
    Place place;
    uint16_t number;
    Item usual;
    Needs needs;
    const char* name;
};
constexpr size_t kLocationCount = 662;
extern const std::array<Location, kLocationCount> kLocations;

extern const std::array<Needs, kTooieDoorCount> kTooieDoors; // by World
extern const Needs kGoal; // the last battle on top of Cauldron Keep

} // namespace tooie::kazooie::randomizer

#endif
