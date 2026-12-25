
#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "carried_object.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"

// Chimpy, who wants an orange, and the stump that he raises. From
// MM/ch/lmonkey.c and MM/ch/chimpystump.c.
//
// Different from Kazooie: Chimpy walks straight away from the player and is
// gone, where Kazooie has him follow a path up the hill; no camera moves; and
// the ground doesn't shake.
namespace tooie::kazooie {
namespace {

enum State : uint32_t { kIdle = 1, kJumping = 2, kWalking = 3, kTalking = 4 };

constexpr uint32_t kFromY = actor::kOwnA;  // where he stood at first
constexpr uint32_t kFromXz = actor::kOwnB; // and kOwnC
constexpr uint32_t kDone = actor::kStep;

constexpr float kGives = 345.0F;
constexpr float kShows = 800.0F; // Banjo takes the orange out this near
constexpr float kTooClose = 150.0F;
constexpr float kNoiseWithin = 700.0F;
constexpr float kJumps = 0.02F; // the chance each time round
constexpr float kPace = 5.0F;   // a frame
constexpr float kTurn = 12.0F;
// Frames after he sets off, as in Kazooie.
constexpr float kStumpRisesAt = 40.0F;
constexpr float kJiggyAt = 87.0F;
constexpr float kGoneAt = 150.0F;
constexpr float kShrinksFor = 15.0F;
constexpr float kJiggyHeight = 150.0F;

Vec first_place(const Thing& chimpy) {
    return {chimpy.number(kFromXz), chimpy.number(kFromY),
            chimpy.number(kFromXz + 4)};
}

void give_jiggy(Thing& chimpy) {
    Vec at = first_place(chimpy);
    at.y += kJiggyHeight;
    chimpy.give_jiggy(mm::kChimpyJiggy, at);
}

void set_off(Game&, uint8_t* rdram, gpr chimpy) {
    if (chimpy == 0) return;
    mm::set_level_flag(mm::kStumpShakes);
    MEM_W(kDone, chimpy) = 1;
    write_float(rdram, chimpy + actor::kTimer, 0.0F);
}

void wait_for_orange(Thing& chimpy) {
    if (take_carried(chimpy, mm::kOrange, kShows, kGives)) {
        chimpy.sound(0xC6);
        mm::set_level_flag(mm::kMetChimpy); // he need not ask any more
    }
    if (mm::level_flag(mm::kOrangeReturned)) { // the orange has landed
        chimpy.music(0x2D);
        chimpy.set_state(kTalking);
        return;
    }
    if (!mm::level_flag(mm::kMetChimpy) && !has_carried(mm::kOrange) && chimpy.player_within(kGives) &&
        !chimpy.player_within(kTooClose) && chimpy.say(0xB3F, 0xE)) {
        mm::set_level_flag(mm::kMetChimpy);
    }
    if (chimpy.player_within(kNoiseWithin) && chimpy.game().chance(0.02F) &&
        !chimpy.someone_talks()) {
        chimpy.sound(chimpy.game().chance(0.5F) ? 0x58 : 0x59);
    }
    if (chimpy.state() == kJumping) {
        if (chimpy.animation_done()) chimpy.set_state(kIdle, 0.0F);
    } else if (chimpy.animation_at(0.0F) && chimpy.game().chance(kJumps)) {
        chimpy.set_state(kJumping, 0.0F);
    }
}

// The stump lifts whatever stands on it, so he keeps to its height.
void walk_away(Thing& chimpy) {
    const float before = chimpy.number(actor::kTimer);
    const float frames = chimpy.frames();
    const float after = before + frames;
    chimpy.set_number(actor::kTimer, after);
    if (before == 0.0F) {
        chimpy.set_solid(false);
        chimpy.set_state(kWalking);
    }
    chimpy.turn_towards(chimpy.yaw_to_player() + 180.0F, kTurn);
    Vec at = ahead(chimpy.position(), chimpy.yaw(), kPace * frames);
    Vec floor;
    if (chimpy.find_floor(at, floor)) at.y = floor.y;
    chimpy.set_position(at);
    if (after >= kStumpRisesAt) mm::set_level_flag(mm::kStumpRaised);
    if (after > kGoneAt - kShrinksFor) {
        chimpy.set_scale(chimpy.scale() * 0.8F);
    }
    if (before < kJiggyAt && after >= kJiggyAt) give_jiggy(chimpy);
    if (after < kGoneAt) return;
    mm::set_level_flag(mm::kChimpyLeft);
    chimpy.remove();
}

void chimpy_init(uint8_t* rdram, recomp_context* ctx) {
    Thing chimpy(rdram, ctx);
    const Vec at = chimpy.position();
    chimpy.set_number(kFromXz, at.x);
    chimpy.set_number(kFromY, at.y);
    chimpy.set_number(kFromXz + 4, at.z);
}

void chimpy_update(uint8_t* rdram, recomp_context* ctx) {
    Thing chimpy(rdram, ctx);
    if (chimpy.word(kDone) != 0) {
        walk_away(chimpy);
        return;
    }
    // Gone earlier in this visit. The Jiggy may still be waiting.
    if (mm::level_flag(mm::kChimpyLeft) || mm::level_flag(mm::kStumpRaised)) {
        mm::set_level_flag(mm::kStumpRaised);
        give_jiggy(chimpy);
        chimpy.remove();
        return;
    }
    if (chimpy.state() != kTalking) {
        wait_for_orange(chimpy);
        return;
    }
    // Tried again each frame if someone else is talking.
    if (chimpy.word(actor::kNumber) != 0) return;
    if (mm::has_jiggy(mm::kChimpyJiggy)) {
        set_off(chimpy.game(), rdram, chimpy.actor());
    } else if (chimpy.say(0xB40, 0xE, set_off)) {
        chimpy.set_word(actor::kNumber, 1);
    }
}

// --- The stump

enum StumpStep : int32_t { kLow = 0, kRising = 1, kHigh = 2 };
constexpr float kStumpDepth = 134.0F;
constexpr float kStumpSpeed = 2.5F;
constexpr float kShake = 2.0F;
constexpr uint32_t kStumpTop = actor::kOwnA;
constexpr uint32_t kStumpX = actor::kOwnB;

void stump_init(uint8_t* rdram, recomp_context* ctx) {
    Thing stump(rdram, ctx);
    Vec at = stump.position();
    stump.set_number(kStumpTop, at.y);
    stump.set_number(kStumpX, at.x);
    if (mm::level_flag(mm::kStumpRaised)) { // on an earlier visit to the map
        stump.set_word(actor::kStep, kHigh);
        return;
    }
    at.y -= kStumpDepth;
    stump.set_position(at);
}

void stump_update(uint8_t* rdram, recomp_context* ctx) {
    Thing stump(rdram, ctx);
    if (stump.word(actor::kStep) == kHigh) return;
    Vec at = stump.position();
    if (mm::level_flag(mm::kStumpShakes)) {
        at.x = stump.number(kStumpX) + stump.game().random(-kShake, kShake);
    }
    if (mm::level_flag(mm::kStumpRaised)) {
        stump.set_word(actor::kStep, kRising);
        at.y += kStumpSpeed * stump.frames();
        if (at.y >= stump.number(kStumpTop)) {
            at.y = stump.number(kStumpTop);
            at.x = stump.number(kStumpX);
            stump.set_word(actor::kStep, kHigh);
        }
    }
    stump.set_position(at);
}

} // namespace

void register_chimpy() {
    const uint16_t idle = tooie_asset(0x5C);
    ActorDef chimpy;
    chimpy.kazooie_id = mm::kChimpy;
    chimpy.marker = kPlainMarker;
    chimpy.model = tooie_asset(0x35D);
    chimpy.start_state = kIdle;
    chimpy.animations = {
        {},
        {2.3F, idle, kLoop},
        {0.67F, tooie_asset(0x5B), kOnce},
        {0.5F, tooie_asset(0x5D), kLoop},
        {2.3F, idle, kLoop},
    };
    chimpy.init = chimpy_init;
    chimpy.update = chimpy_update;
    chimpy.unknown_18 = 2500;
    chimpy.shadow_scale = 0.8F;
    chimpy.flags_24 = kSolid;
    chimpy.flags_3c = kUsualFlags | kNoContact;
    register_actor(chimpy);

    ActorDef stump;
    stump.kazooie_id = mm::kStump;
    stump.marker = kPlainMarker;
    stump.model = tooie_asset(0x3C8);
    stump.init = stump_init;
    stump.update = stump_update;
    stump.draw = 0x80101870U;
    stump.flags_24 = kSolid;
    stump.flags_3c = kUsualFlags | kNoContact;
    register_actor(stump);
}

} // namespace tooie::kazooie
