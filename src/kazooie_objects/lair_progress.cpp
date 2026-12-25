#include "lair_progress.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace tooie::kazooie {
namespace {

constexpr std::array<uint16_t, kNoteDoors> kNoteDoorCosts = {
    50, 180, 260, 350, 450, 640, 765, 810, 828, 846, 864, 882};
constexpr uint32_t kNoteDoorFlags = kProgressFlags + 0x39; // + door, from 1

// Set for the session by the cheats in Treasure Trove Cove's sandcastle. The
// first is for note door 2.
constexpr uint32_t kCheatNoteDoorFlags = kVolatileFlags + 0x66;
constexpr uint32_t kCheatNoteDoors = 6;

struct Picture {
    uint8_t cost;
    uint8_t bits;
    uint8_t placed_flag; // the first of the bits, a file progress flag
    uint8_t open_flag;   // file progress; 0 for none
    uint8_t cheat_flag;  // volatile; 0 for none
};
constexpr std::array<Picture, kPictures> kPictureInfo = {{
    {1, 1, 0x5D, 0x31, 0},     // Mumbo's Mountain
    {2, 2, 0x5E, 0x32, 0},     // Treasure Trove Cove
    {5, 3, 0x60, 0x33, 0x7F},  // Clanker's Cavern
    {7, 3, 0x63, 0x34, 0x84},  // Bubblegloop Swamp
    {8, 4, 0x66, 0x35, 0x8B},  // Freezeezy Peak
    {9, 4, 0x6A, 0x36, 0x87},  // Gobi's Valley
    {10, 4, 0x6E, 0x37, 0x8C}, // Mad Monster Mansion
    {12, 4, 0x72, 0x38, 0x90}, // Rusty Bucket Bay
    {15, 4, 0x76, 0x39, 0x93}, // Click Clock Wood
    {25, 5, 0x7A, 0xE2, 0},    // the door to the final battle
    {4, 3, 0x7F, 0, 0},        // double health
}};

const Picture* info(uint32_t picture) {
    return picture >= 1 && picture <= kPictures ? &kPictureInfo[picture - 1]
                                                : nullptr;
}

void write_placed(Save& save, uint32_t picture, uint32_t placed) {
    const Picture& at = kPictureInfo[picture - 1];
    save.set_flag_bits(kProgressFlags + at.placed_flag, placed, at.bits);
}

// Kazooie's random numbers (src/core2/rand.c), needed only for their order.
class Random {
public:
    explicit Random(uint32_t seed) {
        for (; seed > 0; seed--) next();
    }

    uint32_t below(uint32_t limit) {
        const float value = next() * static_cast<float>(limit);
        return value <= 0.0F ? 0 : static_cast<uint32_t>(value);
    }

private:
    static int32_t wrap(uint32_t value) { return static_cast<int32_t>(value); }

    float next() {
        const auto u = [](int32_t value) { return static_cast<uint32_t>(value); };
        if ((b_ & 3) != 0) {
            b_ = wrap(u(c_) + u(b_ >> 2) + u(a_ >> 6));
            c_ = wrap(u(c_) + 1);
            return static_cast<float>(wrap(u(a_) + u(b_)) % 10000 / 10000.0);
        }
        a_ = wrap(u(a_) * 0xCDD) / 100;
        b_ = wrap(u(b_) + u(a_ >> 8) + u(c_ >> 13));
        c_ = wrap(u(c_) * (u(b_) & 0x30F1));
        c_ = ((c_ ^ 0x3FFFFFFF) >> 2) & 0x7FFFFF;
        b_ = wrap(u(b_) + u(c_)) & 0xFFFFF;
        a_ ^= b_;
        a_ = (a_ >> (c_ & 3)) & 0x3FFFFFFF;
        return static_cast<float>(a_ % 100000 / 100000.0);
    }

    int32_t a_ = 0x86D;
    int32_t b_ = 0x2C060731;
    int32_t c_ = 0x19F0458B;
};

} // namespace

uint32_t note_door_cost(uint32_t door) {
    return door >= 1 && door <= kNoteDoors ? kNoteDoorCosts[door - 1] : 0;
}

bool note_door_open(const Save& save, uint32_t door) {
    if (note_door_cost(door) == 0) return true;
    if (save.flag(kNoteDoorFlags + door)) return true;
    return door >= 2 && door < 2 + kCheatNoteDoors &&
           save.flag(kCheatNoteDoorFlags + door - 2);
}

void open_note_door(Save& save, uint32_t door) {
    if (note_door_cost(door) != 0) save.set_flag(kNoteDoorFlags + door, true);
}

uint32_t picture_cost(uint32_t picture) {
    const Picture* const at = info(picture);
    return at == nullptr ? 0 : at->cost;
}

uint32_t jiggies_placed(const Save& save, uint32_t picture) {
    const Picture* const at = info(picture);
    if (at == nullptr) return 0;
    // An open door is a finished picture, whatever the count says.
    if (at->open_flag != 0 && save.flag(kProgressFlags + at->open_flag)) {
        return at->cost;
    }
    const uint32_t placed =
        save.flag_bits(kProgressFlags + at->placed_flag, at->bits);
    return std::min<uint32_t>(placed, at->cost);
}

bool picture_complete(const Save& save, uint32_t picture) {
    const uint32_t cost = picture_cost(picture);
    return cost != 0 && jiggies_placed(save, picture) == cost;
}

uint32_t jiggies_held(const Save& save) {
    uint32_t placed = 0;
    for (uint32_t i = 1; i <= kPictures; i++) placed += jiggies_placed(save, i);
    const uint32_t had = save.jiggies() + save.progress().supplied_jiggies;
    return had > placed ? had - placed : 0;
}

void give_test_supply(Save& save) {
    static const bool jiggies = std::getenv("KT_ALL_JIGGIES") != nullptr;
    static const bool tokens = std::getenv("KT_ALL_TOKENS") != nullptr;
    if (jiggies && !save.supply_given(kJiggySupply)) {
        uint32_t placed = 0;
        for (uint32_t i = 1; i <= kPictures; i++) placed += jiggies_placed(save, i);
        const uint32_t found = save.jiggies();
        // Earlier test builds let Jiggies be placed that were never found.
        const uint32_t owed = placed > found ? placed - found : 0;
        save.supply_jiggies(kSuppliedJiggies + owed);
    }
    if (tokens) save.supply_tokens(kSuppliedTokens);
}

uint32_t place_jiggies(Save& save, uint32_t picture, uint32_t count) {
    const uint32_t placed = jiggies_placed(save, picture);
    count = std::min({count, picture_cost(picture) - placed, jiggies_held(save)});
    if (count != 0) write_placed(save, picture, placed + count);
    return count;
}

uint32_t remove_jiggies(Save& save, uint32_t picture, uint32_t count) {
    const uint32_t placed = jiggies_placed(save, picture);
    count = std::min(count, placed);
    if (count != 0) write_placed(save, picture, placed - count);
    return count;
}

uint32_t picture_squares(uint32_t picture, uint32_t placed) {
    const uint32_t cost = picture_cost(picture);
    placed = std::min(placed, cost);
    if (picture >= kFinalDoorPicture) return (1U << placed) - 1;
    Random random(picture);
    uint32_t filled = 0;
    for (uint32_t i = 0; i < placed; i++) {
        uint32_t square = 0;
        do {
            square = 1U << random.below(cost);
        } while ((filled & square) != 0);
        filled |= square;
    }
    return filled;
}

uint32_t square_mesh(uint32_t picture, uint32_t square) {
    switch (picture) {
        case 3: return 0x192 + square;
        case 7: return (square == 2 ? 0x1A4 : 0x190) + square;
        case 8: return 0x19A + square;
        case kDoubleHealthPicture: return 0x1AE + square;
        default: return 0x190 + square;
    }
}

uint32_t door_open_flag(uint32_t picture) {
    const Picture* const at = info(picture);
    if (at == nullptr || at->open_flag == 0) return 0;
    return kProgressFlags + at->open_flag;
}

bool world_open(const Save& save, uint32_t picture) {
    const Picture* const at = info(picture);
    if (at == nullptr) return false;
    return (at->open_flag != 0 && save.flag(kProgressFlags + at->open_flag)) ||
           (at->cheat_flag != 0 && save.flag(kVolatileFlags + at->cheat_flag));
}

uint32_t just_completed_flag(uint32_t picture) {
    return kLevelFlags + (picture == kFinalDoorPicture ? 0x3F : 0x1B + picture);
}

} // namespace tooie::kazooie
