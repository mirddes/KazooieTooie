#include <array>

#include "kazooie_dialog.hpp"
#include "kazooie_import.hpp"
#include "kazooie_objects/game_call.hpp"
#include "kazooie_objects/object_tools.hpp"
#include "kazooie_objects/tooies_mountain.hpp"
#include "kazooie_save.hpp"
#include "tooie_kazooie.h"

// What is said about things the first time, in Kazooie's maps. There it is
// Kazooie's own words, and only in a file that began in Kazooie; Tooie's
// characters, who explain the same things in Tooie, say nothing.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kLearned = 0x800C6E38; // (move)
constexpr uint32_t kFlight = 0x9;
constexpr uint32_t kHoneyKind = 0x79; // << 4, of Tooie's honeycombs
constexpr uint32_t kHoneyText = 0xA;  // file progress flags
constexpr uint32_t kTooieHoneyTip = 0x2F; // Tooie's file flag of Jamjars' words
constexpr uint32_t kShockSpringPadSeen = 0xC; // volatile flags
constexpr uint32_t kFlightPadSeen = 0xD;

// The tips that Kazooie has words of its own for: Tooie's file flag of each, and
// Kazooie's file progress flag.
constexpr std::array<std::array<uint32_t, 2>, 3> kSharedTips = {{
    {0x2B, 0x5}, // blue eggs
    {0x2C, 0x6}, // red feathers
    {0x2D, 0x7}, // gold feathers
}};

} // namespace

void say_first_time(Game& game, uint8_t* rdram, uint32_t flag) {
    if (save().begun_in_tooie()) return;
    say_once(game, rdram, flag);
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" int tooie_kz_no_tip(uint8_t* rdram, recomp_context* ctx) {
    if (current_kazooie_map(rdram) == 0) {
        // Kazooie's enemies drop the honeycombs there, so Jamjars keeps his words for
        // the first one elsewhere in Tooie.
        if (static_cast<uint32_t>(ctx->r4) != kTooieHoneyTip || !in_joined_mountain(rdram)) {
            return 0;
        }
        ctx->r2 = 1;
        return 1;
    }
    for (const auto& [tooie, kazooie] : kSharedTips) {
        if (static_cast<uint32_t>(ctx->r4) != tooie) continue;
        Game game(rdram, ctx);
        say_first_time(game, rdram, kazooie);
    }
    ctx->r2 = 1; // as if it had been said before
    return 1;
}

extern "C" void tooie_kz_honey(uint8_t* rdram, recomp_context* ctx) {
    if (current_kazooie_map(rdram) == 0) {
        if (!in_joined_mountain(rdram)) return;
        Game game(rdram, ctx);
        say_once(game, rdram, kHoneyText); // in every kind of file, like empty ones
        return;
    }
    // Tooie's honeycombs with other effects are plain ones here.
    const gpr honeycomb = ctx->r16;
    MEM_B(kHoneyKind, honeycomb) =
        static_cast<int8_t>(MEM_BU(kHoneyKind, honeycomb) & 0x0F);
    Game game(rdram, ctx);
    say_first_time(game, rdram, kHoneyText);
}

extern "C" int tooie_kz_pad_untaught(uint8_t* rdram, recomp_context* ctx, int move) {
    if (current_kazooie_map(rdram) == 0 || save().begun_in_tooie()) return 0;
    Game game(rdram, ctx);
    game.call(kLearned, static_cast<uint32_t>(move));
    if (game.result() != 0) return 0;
    say_once_this_session(
        game, rdram,
        static_cast<uint32_t>(move) == kFlight ? kFlightPadSeen : kShockSpringPadSeen,
        kTalkQueue);
    ctx->r2 = 1;
    return 1;
}
