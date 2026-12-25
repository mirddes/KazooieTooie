#include <algorithm>
#include <array>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_forms/forms.hpp"
#include "../kazooie_models.hpp"
#include "carried_object.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"

// Conga, and the oranges that he throws. From MM/ch/conga.c and MM/ch/orange.c.
// Tooie's own Conga only talks, so nothing of his is used.
//
// He throws at the player on the ground near him. From the tree opposite, the
// player can hit him with eggs: he throws one orange back for each, and three
// eggs beat him.
//
// Different from Kazooie: no camera moves, and a landed orange shrinks where
// Kazooie draws a splat.
namespace tooie::kazooie {
namespace {

enum State : uint32_t {
    kIdle = 1,
    kOw = 2,
    kBeaten = 3,
    kThrowAtGround = 4,
    kBeatChest = 5,
    kRaiseArms = 6,
    kThrowAtTree = 7,
    kRoar = 8,
};

// Tooie's marker for its golden snake head, which only eggs can hurt.
constexpr uint16_t kEggTargetMarker = 0x155;

// His own words.
constexpr uint32_t kReady = actor::kNumber; // whether an egg counts now
constexpr uint32_t kEggs = actor::kStep;
constexpr uint32_t kThrowsLeft = actor::kOwnA; // at the tree
constexpr uint32_t kPrize = actor::kOwnB;
enum Prize : int32_t { kNoPrize = 0, kPrizeSoon = 1, kPrizeGiven = 2 };

constexpr float kActive = 2100.0F;
constexpr float kNear = 1000.0F;
constexpr float kTurn = 3.0F;
constexpr int32_t kEggsToWin = 3;
constexpr int32_t kMostThrows = 10;
constexpr float kPrizeAfter = 9.0F; // frames
constexpr float kPrizeHeight = 60.0F;
constexpr uint32_t kThrowingHand = 5; // reference point
constexpr float kHandHeight = 300.0F; // when it can't be read

// The tree where he can be hit from, as in conga.c.
constexpr Vec kTree{-5011.0F, 0.0F, 5029.0F};
constexpr float kTreeRadius = 230.0F;
constexpr float kTreeLow = 300.0F;
constexpr float kTreeHigh = 600.0F;
constexpr float kFootOfTree = 200.0F; // he leaves the player alone here

constexpr float kGravity = 5.0F; // a frame
constexpr float kThrowUp = 60.0F;

bool in_tree(const Vec& player) {
    return player.y >= kTreeLow && player.y <= kTreeHigh &&
           flat_distance(player, kTree) <= kTreeRadius;
}

// He waits while one of these is on screen.
bool busy_talking(Thing& conga) {
    constexpr std::array<int32_t, 5> kTexts{0xB37, 0xB38, 0xB3B, 0xB45, 0xB51};
    return std::ranges::find(kTexts, conga.text_shown()) != kTexts.end();
}

void grunt(Thing& conga) {
    if (conga.game().chance(0.01F) && !conga.someone_talks()) {
        conga.sound(conga.game().chance(0.5F) ? 0x22 : 0x23);
    }
}

void throw_orange(Thing& conga) {
    Vec hand;
    if (!conga.reference_point(kThrowingHand, hand)) {
        hand = conga.position();
        hand.y += kHandHeight;
    }
    const bool at_tree = conga.state() == kThrowAtTree;
    if (at_tree && conga.word(kThrowsLeft) > 0) {
        conga.set_word(kThrowsLeft, conga.word(kThrowsLeft) - 1);
    }
    const Vec player = conga.player_position();
    const bool too_close = flat_distance(player, conga.position()) < 200.0F;
    const gpr orange = conga.spawn(mm::kThrownOrange, hand, conga.yaw());
    if (orange == 0) return;

    Vec speed{player.x - hand.x, at_tree ? kThrowUp * 0.5F : kThrowUp,
              player.z - hand.z};
    Game& game = conga.game();
    if (too_close) { // throws wildly
        const float x = game.random(2.4F, 4.4F);
        const float z = game.random(2.4F, 4.4F);
        speed.x *= game.chance(0.5F) ? x : -x;
        speed.y = game.random(1.8F, 2.2F) * kThrowUp;
        speed.z *= game.chance(0.5F) ? z : -z;
    }
    // It comes down at the player's height just as it gets to them.
    float height = hand.y;
    float rising = speed.y;
    float frames = 0.0F;
    while (height >= player.y || rising >= 0.0F) {
        rising -= kGravity;
        height += rising;
        frames++;
    }
    speed.x /= frames;
    speed.z /= frames;
    uint8_t* const rdram = conga.memory();
    write_float(rdram, orange + actor::kOwnA, speed.x);
    write_float(rdram, orange + actor::kOwnB, speed.y);
    write_float(rdram, orange + actor::kOwnC, speed.z);
}

void prize_soon(Game&, uint8_t* rdram, gpr conga) {
    if (conga == 0) return;
    MEM_W(kPrize, conga) = kPrizeSoon;
    write_float(rdram, conga + actor::kTimer, 0.0F);
}

// Beaten earlier in this visit, or just now. Gives the Jiggy once.
void give_prize(Thing& conga) {
    if (conga.word(kPrize) == kPrizeSoon) {
        conga.set_number(actor::kTimer,
                         conga.number(actor::kTimer) + conga.frames());
        if (conga.number(actor::kTimer) < kPrizeAfter) return;
        mm::set_level_flag(mm::kCongaBeaten);
    }
    if (conga.word(kPrize) == kPrizeGiven || !mm::level_flag(mm::kCongaBeaten)) {
        return;
    }
    conga.set_word(kPrize, kPrizeGiven);
    Vec at = conga.position();
    at.y += kPrizeHeight;
    conga.give_jiggy(mm::kCongaJiggy, at);
}

void hit_by_egg(Thing& conga) {
    conga.restore_health();
    if (conga.word(kReady) == 0 || conga.word(kThrowsLeft) != 0) return;
    conga.set_word(kReady, 0);
    if (mm::level_flag(mm::kWarnedAtTree)) {
        conga.set_word(kEggs, conga.word(kEggs) + 1);
    }
    const int32_t eggs = conga.word(kEggs);
    conga.set_word(kThrowsLeft, std::min(eggs, kMostThrows));
    if (eggs == kEggsToWin && conga.word(kPrize) == kNoPrize &&
        !mm::has_jiggy(mm::kCongaJiggy)) {
        conga.set_state(kRoar, 0.0F);
        conga.sound(0x84, 0.8F);
    } else if (conga.state() != kBeaten && conga.state() != kRoar) {
        conga.set_state(kOw, 0.0F);
        conga.sound(0x24);
        if (eggs == 1) conga.say(0xB39, kTalkQueue);
    }
}

void idle(Thing& conga, const Vec& player, bool near) {
    conga.turn_towards(conga.yaw_to_player(), kTurn);
    grunt(conga);
    if ((conga.animation_at(0.0F) || conga.animation_at(0.45F)) &&
        conga.game().chance(0.2F)) {
        conga.play_forwards(!conga.plays_forwards());
    }
    if (conga.animation_at(0.66F) && conga.game().chance(0.38F)) {
        conga.set_state(kRaiseArms, 0.0F);
    }
    if (busy_talking(conga)) return;
    if (in_tree(player)) {
        if (conga.word(kEggs) != 0) conga.set_state(kThrowAtTree, 0.0F);
    } else if (near && flat_distance(player, kTree) > kFootOfTree) {
        conga.set_state(kThrowAtGround, 0.0F);
    }
}

void act(Thing& conga, const Vec& player, bool near) {
    switch (conga.state()) {
    case kIdle: idle(conga, player, near); break;
    case kRaiseArms:
        conga.set_word(kReady, 1);
        grunt(conga);
        if (conga.plays_forwards()) {
            if (conga.animation_done()) conga.set_state(kBeatChest, 0.0F);
        } else if (conga.animation_time() <= 0.02F) {
            conga.set_state(kIdle, 0.76F);
        }
        break;
    case kBeatChest:
        conga.set_word(kReady, 1);
        grunt(conga);
        if (conga.animation_at(0.99F) && conga.game().chance(near ? 1.0F : 0.4F)) {
            conga.set_state(kRaiseArms, 0.99F, false);
        }
        break;
    case kThrowAtGround:
        conga.turn_towards(conga.yaw_to_player(), kTurn);
        if (!near || in_tree(player) || busy_talking(conga)) {
            conga.set_state(kIdle, 0.0F);
        } else if (conga.animation_at(0.56F)) {
            conga.sound(0x2, 0.7F);
            throw_orange(conga);
        }
        break;
    case kThrowAtTree:
        if (conga.animation_at(0.468F)) {
            throw_orange(conga);
        } else if (conga.word(kThrowsLeft) == 0 && conga.animation_at(0.97F)) {
            conga.set_word(kReady, 1);
            conga.set_state(kRaiseArms, 0.0F);
        }
        break;
    case kOw:
        if (conga.animation_done()) conga.set_state(kIdle, 0.0F);
        break;
    case kRoar:
        // Tried again each frame if someone else is talking.
        if (conga.animation_done() && conga.say(0xB38, 0xE, prize_soon)) {
            conga.set_state(kBeaten, 0.0F);
        }
        break;
    case kBeaten:
        if (mm::has_jiggy(mm::kCongaJiggy)) conga.set_state(kIdle, 0.0F);
        break;
    default: break;
    }
}

void init(uint8_t* rdram, recomp_context* ctx) {
    Thing conga(rdram, ctx);
    conga.set_word(kReady, 1);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing conga(rdram, ctx);
    give_prize(conga);
    const uint32_t state = conga.state();
    if (!conga.player_within(kActive) && state != kOw && state != kRoar) {
        if (state >= kThrowAtGround && state <= kThrowAtTree) {
            conga.set_state(kIdle, 0.76F);
        }
        return;
    }
    const bool near = conga.player_within(kNear);
    const Vec player = conga.player_position();
    if (!mm::level_flag(mm::kWarnedAtTree) &&
        flat_distance(player, kTree) < kFootOfTree && conga.remark(0xB37)) {
        mm::set_level_flag(mm::kWarnedAtTree);
    }
    if (near && !mm::level_flag(mm::kMetConga)) {
        const bool termite =
            player_form(rdram, static_cast<uint32_t>(conga.player())) ==
            static_cast<uint32_t>(Form::Termite);
        if (conga.say(termite ? 0xB3E : 0xB3C, 0)) {
            mm::set_level_flag(mm::kMetConga);
        }
    }
    act(conga, player, near);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kKilled) {
        Thing conga(rdram, ctx);
        hit_by_egg(conga);
    }
    ctx->r2 = message == kTouched || message == kKilled;
}

// --- A thrown orange

// Tooie's marker for its boss's fireballs: it hurts the player that it touches.
constexpr uint16_t kFireballMarker = 0x300;

enum OrangeStep : int32_t { kFlying = 0, kLanded = 1 };
constexpr float kLandedFrames = 12.0F;
constexpr float kLost = -6000.0F; // below every part of the world

void orange_update(uint8_t* rdram, recomp_context* ctx) {
    Thing orange(rdram, ctx);
    const float frames = orange.frames();
    if (orange.word(actor::kStep) == kLanded) {
        const float left = orange.number(actor::kTimer) - frames;
        orange.set_number(actor::kTimer, left);
        orange.set_scale(std::max(0.0F, left / kLandedFrames));
        if (left <= 0.0F) orange.remove();
        return;
    }
    const Vec from = orange.position();
    const float rising = orange.number(actor::kOwnB) - kGravity * frames;
    orange.set_number(actor::kOwnB, rising);
    const Vec to{from.x + orange.number(actor::kOwnA) * frames,
                 from.y + rising * frames,
                 from.z + orange.number(actor::kOwnC) * frames};
    Vec where;
    if (!orange.meets_map(from, to, where)) {
        orange.set_position(to);
        if (to.y < kLost) orange.remove();
        return;
    }
    orange.set_position(where);
    orange.set_word(actor::kStep, kLanded);
    orange.set_number(actor::kTimer, kLandedFrames);
    orange.sound(0x2F);
    orange_lands(orange, where);
}

void orange_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kKilled) {
        Thing orange(rdram, ctx);
        orange.restore_health(); // it stays whole when it hits the player
        if (!mm::level_flag(mm::kHitByOrange) && orange.remark(0xB3A)) {
            mm::set_level_flag(mm::kHitByOrange);
        }
    }
    ctx->r2 = message == kTouched || message == kKilled;
}

} // namespace

void register_conga() {
    const uint16_t ow = tooie_asset(0x52);
    ActorDef conga;
    conga.kazooie_id = mm::kConga;
    conga.marker = kEggTargetMarker;
    conga.model = tooie_asset(0x35C);
    conga.start_state = kIdle;
    conga.animations = {
        {},
        {3.8F, tooie_asset(0x51), kLoop},
        {1.0F, ow, kOnce},
        {2.0F, tooie_asset(0x53), kLoop},
        {1.4F, tooie_asset(0x54), kLoop},
        {0.4F, tooie_asset(0x55), kLoop},
        {0.9F, tooie_asset(0x56), kOnce},
        {1.6F, tooie_asset(0xA2), kLoop},
        {1.0F, ow, kOnce},
    };
    conga.init = init;
    conga.update = update;
    conga.flags_24 = kSolid | kReferencePoints;
    conga.function_2c = kDefaultMessages;
    conga.flags_3c = kUsualFlags;
    conga.on_message = on_message;
    register_actor(conga);

    ActorDef thrown;
    thrown.kazooie_id = mm::kThrownOrange;
    thrown.marker = kFireballMarker;
    thrown.model = tooie_asset(0x2D2);
    thrown.update = orange_update;
    thrown.draw = 0x80101870U;
    thrown.shadow_scale = 0.6F;
    thrown.function_2c = kDefaultMessages;
    thrown.flags_3c = kUsualFlags;
    thrown.on_message = orange_message;
    register_actor(thrown);

    // The one in his tree, for Chimpy.
    register_carried({.kazooie_id = mm::kOrange,
                      .model = 0x2D2,
                      .level_flag_given = mm::kOrangeReturned,
                      .level_flag_held = mm::kOrangeCarried,
                      .first_time_flag = 0x8,
                      .pick_up_sound = 0xB3});
}

} // namespace tooie::kazooie
