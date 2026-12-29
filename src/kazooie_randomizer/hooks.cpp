#include "tooie_kazooie_randomizer.h"

#include <string>

#include "../kazooie_objects/game_call.hpp"
#include "../kazooie_save.hpp"
#include "randomizer.hpp"

// Words at the top of the screen for a few seconds (main.cpp).
extern "C" void tooie_show_message(const char* words);

using namespace tooie::kazooie;
using namespace tooie::kazooie::randomizer;

namespace {

constexpr uint32_t kSetFlag = 0x800DA3B8;       // (flag, value)
constexpr uint32_t kFlag = 0x800DA298;          // (flag)
constexpr uint32_t kIsCollected = 0x800D0B68;   // (number, kind)
constexpr uint32_t kPutInBag = 0x800D1844;      // (item), one of them
constexpr uint32_t kHoneycombInBag = 0x49;
constexpr uint32_t kPageInBag = 0x4A;
constexpr uint32_t kJingalingsJiggy = 90; // not shuffled

void give_power(Game& game, uint32_t flag) {
    game.call(kFlag, flag);
    if (game.result() == 0) game.call(kSetFlag, flag, 1);
}

// The powers are kept by Tooie's own save. This is for a new file, and for any that
// was lost because the two files were saved apart.
void give_all_powers(Game& game) {
    const Placement& placement = shuffled().placement();
    for (uint32_t move = 0; move < 32; move++) {
        if ((kAlwaysMoves >> move & 1) != 0) give_power(game, kFirstMoveFlag + move);
    }
    give_power(game, kPowers[placement.first_power].flag);
    for (size_t i = 0; i < kLocationCount; i++) {
        const Item item = placement.items[i];
        if (item >= kPower && shuffled().emptied(i)) {
            give_power(game, kPowers[item - kPower].flag);
        }
    }
}

void give(Game& game, Item item) {
    if (item >= kPower) {
        give_power(game, kPowers[item - kPower].flag);
    } else if (item >= kKazooieJinjo) {
        const uint32_t world = item - kKazooieJinjo;
        if (shuffled().found(item) == kJinjosPerWorld) {
            save().set_flag(kJiggyFlags + world_jiggy(world), true);
        }
    } else if (item == kHoneycomb) {
        game.call(kPutInBag, kHoneycombInBag);
    } else if (item == kCheatoPage) {
        game.call(kPutInBag, kPageInBag);
    } else if (item == kKazooieToken) {
        save().add_token();
    }
    // The rest is only ever counted.
}

} // namespace

extern "C" void tooie_kz_random_collect(uint8_t*, recomp_context* ctx) {
    if (!shuffled().on()) return;
    const auto kind = static_cast<uint32_t>(ctx->r5);
    if (kind > static_cast<uint32_t>(Place::kTooieNest)) return;
    shuffled().empty(static_cast<Place>(kind), static_cast<uint32_t>(ctx->r4));
}

extern "C" int tooie_kz_random_count(uint8_t* rdram, recomp_context* ctx) {
    if (!shuffled().on()) return 0;
    const Randomizer& random = shuffled();
    uint32_t count = 0;
    switch (static_cast<Place>(ctx->r4)) {
    case Place::kTooieJiggy: {
        Game game(rdram, ctx);
        game.call(kIsCollected, kJingalingsJiggy, 1);
        count = random.found(kJiggy) + (game.result() != 0);
        break;
    }
    case Place::kTooieHoneycomb: count = random.found(kHoneycomb); break;
    case Place::kTooiePage: count = random.found(kCheatoPage); break;
    case Place::kTooieNest: count = 5 * random.found(kNest) + 20 * random.found(kTreble); break;
    default: return 0;
    }
    ctx->r2 = count;
    return 1;
}

extern "C" int tooie_kz_random_family(uint8_t*, recomp_context* ctx) {
    const auto family = static_cast<uint32_t>(ctx->r4);
    if (!shuffled().on() || family >= kFamilies) return 0;
    ctx->r2 = shuffled().found(static_cast<Item>(kTooieJinjo + family));
    return 1;
}

extern "C" int tooie_kz_random_bag(void) { return shuffled().on(); }

extern "C" void tooie_kz_random_silo(uint8_t*, recomp_context* ctx) {
    const auto move = static_cast<uint32_t>(ctx->r4);
    ctx->r4 = lesson_for(move);
}

extern "C" int tooie_kz_random_lesson(uint8_t* rdram, recomp_context* ctx) {
    if (!shuffled().on()) return 0;
    const auto move = static_cast<uint32_t>(MEM_B(0xA, ctx->r11));
    if (shuffled().find(Place::kLesson, move) < 0) return 0;
    shuffled().empty(Place::kLesson, move);
    return 1;
}

extern "C" void tooie_kz_random_step(uint8_t* rdram, recomp_context* ctx) {
    if (!shuffled().on()) return;
    const bool opened = shuffled().take_opened();
    const auto found = shuffled().take_new();
    if (!opened && found.empty()) return;
    Game game(rdram, ctx);
    if (opened) give_all_powers(game);
    for (const uint16_t location : found) {
        const Item item = shuffled().placement().items[location];
        give(game, item);
        // A thing that is what it looked like needs no words.
        if (item == kLocations[location].usual && item < kTooieJinjo) continue;
        tooie_show_message((std::string("You found ") + name_of(item) + "!").c_str());
    }
}
