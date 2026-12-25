#include <algorithm>
#include <array>
#include <cmath>

#include "../kazooie_audio.hpp"
#include "../kazooie_save.hpp"
#include "lair.hpp"
#include "lair_game.hpp"

// The cauldrons that carry the player across the lair, two and two. Coming near
// one wakes it for good. Once both of a pair are awake, jumping into one comes
// out of the other. Until then it only spits the player out. From
// src/lair/ch/cauldron.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// Not here yet: the camera's view of a cauldron waking, the glance at its
// partner, and Dingpot, who is number 7.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kCauldron = 0x23B;
constexpr uint16_t kCauldronModel = 0x4DF;
constexpr uint32_t kLiquid = 0x1C3; // mesh
constexpr uint32_t kEyesOpen = 3;   // parts of the model
constexpr uint32_t kEyesShut = 4;
constexpr uint32_t kShowPart = 0x800DF744; // (part, shown), for the next draw

enum State : uint32_t { kAsleep = 1, kWaking, kBubbling, kSwallowing, kThrowing };

// Where each one is, and its entrance. Numbers go in pairs from 1.
struct Place {
    uint8_t map;
    uint8_t entrance;
};
constexpr std::array kPlaces = {
    Place{0x6A, 8}, Place{0x6F, 8}, Place{0x6F, 9}, Place{0x77, 8},
    Place{0x6C, 8}, Place{0x79, 8}, Place{0x93, 8}, Place{0x8E, 5},
    Place{0x8E, 8}, Place{0x93, 8},
};
constexpr std::array<Vector, 5> kColours = {{
    {1.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 1.0F}, {1.0F, 0.4F, 0.0F},
    {0.3F, 0.6F, 1.0F}, {1.0F, 1.0F, 0.0F},
}};
constexpr Vector kWhite{1.0F, 1.0F, 1.0F};

constexpr uint32_t kAwakeFlags = kProgressFlags + 0x49; // + number - 1
constexpr uint32_t kExplained = kProgressFlags + 0xF5;
constexpr uint32_t kFirstAwakeText = 0xF79;
constexpr uint32_t kPairAwakeText = 0xF7A;
constexpr uint32_t kTextMask = 4;

constexpr float kWakesWithin = 400.0F;
constexpr float kMouth = 62.0F; // radius
constexpr float kTop = 200.0F;
constexpr float kInside = 26.0F; // height of its floor
constexpr float kSteppedAway = 140.0F;
constexpr float kSinkSeconds = 0.5F;
constexpr float kFlightSeconds = 0.7F;
constexpr float kFlightHeight = 250.0F;
constexpr float kFlightStart = 187.0F; // the rim
constexpr float kThrowsAt = 0.63F;

// Our own words in the object.
constexpr uint32_t kReady = actor::kOwnA;    // the player has been away from it
constexpr uint32_t kTinted = actor::kOwnB;
constexpr uint32_t kSeconds = actor::kOwnC;  // f32, sinking or flying
constexpr uint32_t kFlying = actor::kOwnD;

enum Step : int32_t { kNew = 0, kIdle, kHolding };

struct Landing {
    Vector at;
    bool known = false;
};
std::array<Landing, kPlaces.size() + 1> g_landings; // by number
uint32_t g_going_to = 0; // the cauldron that the player is on the way to

uint32_t partner_of(uint32_t number) { return ((number - 1) ^ 1) + 1; }
bool awake(uint32_t number) { return save().flag(kAwakeFlags + number - 1); }

uint32_t number_of(uint8_t* rdram, gpr actor) {
    const uint32_t number = lair_layout_number(rdram, actor);
    return number >= 1 && number <= kPlaces.size() ? number : 1;
}

Vector centre_of(const Thing& pot) {
    const Vec at = pot.position();
    return {at.x, at.y, at.z};
}

void sound(Thing& pot, uint32_t id, float pitch = 1.0F) {
    lair_sound(pot.game(), id, pitch, centre_of(pot));
}

void hold(Thing& pot) {
    if (pot.word(actor::kStep) == kHolding) return;
    hold_player(pot.game());
    pot.set_word(actor::kStep, kHolding);
}

void release(Thing& pot) {
    if (pot.word(actor::kStep) != kHolding) return;
    release_player(pot.game());
    pot.set_word(actor::kStep, kIdle);
}

void tint(Thing& pot, StackRoom& room, uint32_t number, float seconds) {
    const gpr liquid = mesh_effect(pot.game(), pot.memory(), pot.actor(), kLiquid);
    if (liquid == 0) return; // not made yet: try again next time
    const Vector& colour = kColours[(number - 1) / 2];
    tint_mesh(pot.game(), pot.memory(), room, liquid,
              seconds > 1.0F ? kWhite : colour, colour, seconds);
    pot.set_word(kTinted, 1);
}

void throw_out(Thing& pot) {
    hold(pot);
    pot.set_solid(false);
    pot.set_word(kReady, 0);
    pot.set_word(kFlying, 0);
    pot.set_number(kSeconds, 0.0F);
    sound(pot, 0x7C);
    pot.set_state(kThrowing);
}

void swallow(Thing& pot) {
    hold(pot);
    pot.set_solid(false);
    pot.set_word(kReady, 0);
    pot.set_number(kSeconds, 0.0F);
    sound(pot, 0x7C);
    play_tune(0x3F);
    pot.set_state(kSwallowing);
}

// Back to work, with the player free to move.
void settle(Thing& pot) {
    pot.set_solid(true);
    release(pot);
    pot.set_state(kBubbling);
}

void start(Thing& pot, uint32_t number) {
    pot.set_word(actor::kStep, kIdle);
    const bool arriving = g_going_to == number;
    g_going_to = 0;
    if (!awake(number)) return;
    if (!save().flag(kExplained) && awake(partner_of(number)) &&
        pot.remark(kPairAwakeText, kTextMask)) {
        save().set_flag(kExplained, true);
    }
    if (arriving) {
        throw_out(pot);
    } else {
        pot.set_state(kBubbling);
    }
}

bool comes_near(Thing& pot, uint32_t number) {
    const Vec at = pot.position();
    const Vec player = pot.player_position();
    const float above = player.y - at.y;
    // Number 3 stands below a ledge that the player comes along.
    const float reach = number == 3 ? 500.0F : kWakesWithin;
    const float highest = number == 3 ? 260.0F : 90.0F;
    return flat_distance(player, at) < reach && above < highest && above > -90.0F;
}

void wake(Thing& pot, uint32_t number) {
    const bool pair = awake(partner_of(number));
    hold(pot);
    sound(pot, pair ? 0x107 : 0x108);
    pot.set_state(kWaking);
    if (!pair && !save().flag(kExplained)) pot.remark(kFirstAwakeText, kTextMask);
}

bool player_on_top(Thing& pot) {
    const Vec at = pot.position();
    const Vec player = pot.player_position();
    const float away = flat_distance(player, at);
    if (away > kSteppedAway) pot.set_word(kReady, 1);
    const float above = player.y - at.y;
    return pot.word(kReady) != 0 && away < kMouth && above > 0.0F && above < kTop;
}

float count_seconds(Thing& pot) {
    const float seconds = pot.number(kSeconds) + pot.frames() / kFrames;
    pot.set_number(kSeconds, seconds);
    return seconds;
}

void keep_inside(Thing& pot, float sunk) {
    Vector at = centre_of(pot);
    at.y += kInside + (kFlightStart - kInside) * (1.0F - std::min(sunk, 1.0F));
    move_player(pot.memory(), at);
}

// Carries the player over the rim. True once they are on the ground.
bool fly(Thing& pot, uint32_t number) {
    const float part = std::min(count_seconds(pot) / kFlightSeconds, 1.0F);
    Vector from = centre_of(pot);
    from.y += kFlightStart;
    Vector to = g_landings[number].at;
    if (!g_landings[number].known) {
        const Vec ahead_of = ahead(pot.position(), pot.yaw(), 220.0F);
        to = {ahead_of.x, ahead_of.y, ahead_of.z};
    }
    to.y += 10.0F; // they fall the rest of the way
    move_player(pot.memory(),
                {std::lerp(from.x, to.x, part),
                 std::lerp(from.y, to.y, part) +
                     kFlightHeight * 4.0F * part * (1.0F - part),
                 std::lerp(from.z, to.z, part)});
    return part >= 1.0F;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    StackRoom room(ctx);
    Thing pot(rdram, ctx);
    const uint32_t number = number_of(rdram, pot.actor());
    if (pot.word(actor::kStep) == kNew) start(pot, number);
    if (pot.word(kTinted) == 0 && pot.state() != kAsleep) {
        tint(pot, room, number, pot.state() == kWaking ? 3.0F : 0.3F);
    }

    switch (pot.state()) {
        case kAsleep:
            if (!pot.someone_talks() && comes_near(pot, number)) wake(pot, number);
            break;
        case kWaking:
            if (pot.animation_time() < 0.95F) break;
            save().set_flag(kAwakeFlags + number - 1, true);
            settle(pot);
            break;
        case kBubbling:
            if (!player_on_top(pot)) break;
            if (awake(partner_of(number))) {
                swallow(pot);
            } else {
                throw_out(pot);
            }
            break;
        case kSwallowing:
            keep_inside(pot, count_seconds(pot) / kSinkSeconds);
            if (pot.animation_at(0.76F)) sound(pot, 0xA6);
            if (pot.animation_time() < 0.99F || g_going_to != 0) break;
            g_going_to = partner_of(number);
            release(pot);
            go_to_map(pot.game(), kPlaces[g_going_to - 1].map,
                      kPlaces[g_going_to - 1].entrance);
            break;
        case kThrowing:
            if (pot.word(kFlying) == 0) {
                keep_inside(pot, 1.0F);
                if (pot.animation_time() < kThrowsAt) break;
                sound(pot, 0x2D);
                pot.set_number(kSeconds, 0.0F);
                pot.set_word(kFlying, 1);
            }
            if (fly(pot, number)) settle(pot);
            break;
        default: break;
    }
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr list = ctx->r5;
    Thing pot(rdram, ctx);
    bool open = false;
    switch (pot.state()) {
        case kBubbling:
        case kThrowing: open = true; break;
        case kWaking: { // the eyes flicker first
            constexpr std::array kChanges = {0.03F, 0.09F, 0.2F,  0.25F,
                                             0.32F, 0.4F,  0.45F};
            const float time = pot.animation_time();
            for (const float change : kChanges) open ^= time >= change;
            break;
        }
        default: break;
    }
    pot.game().call(kShowPart, kEyesOpen, open);
    pot.game().call(kShowPart, kEyesShut, !open);
    pot.game().call(kDrawSolid, pot.actor(), list);
}

} // namespace

void set_cauldron_landing(uint32_t kazooie_map, const Record& marker) {
    const Vector at{static_cast<float>(marker.position[0]),
                    static_cast<float>(marker.position[1]),
                    static_cast<float>(marker.position[2])};
    // The second kind belongs to numbers 3 and 10, which share their rooms.
    const bool second = marker.id == kSecondCauldronLanding;
    for (uint32_t i = 1; i <= kPlaces.size(); i++) {
        if (i == 7 || i == 8) continue;
        if (kPlaces[i - 1].map != kazooie_map) continue;
        if (second == (i == 3 || i == 10)) g_landings[i] = {at, true};
    }
}

bool register_cauldron(const AssetFor& asset_for) {
    const uint16_t model = asset_for(kCauldronModel);
    if (model == 0) return false;
    ActorDef def;
    def.kazooie_id = kCauldron;
    def.marker = kPlainMarker;
    def.model = model;
    def.start_state = kAsleep;
    def.animations = {{},
                      {2.66F, asset_for(0x213), kLoop},
                      {2.0F, asset_for(0x212), kOnce},
                      {6.4F, asset_for(0x214), kLoop},
                      {3.4F, asset_for(0x215), kOnce},
                      {1.0F, asset_for(0x216), kOnce}};
    def.update = update;
    def.draw = draw;
    def.flags_24 = kSolid | kHasMeshEffects;
    def.flags_3c = kUsualFlags | kNoContact;
    register_actor(def);
    return true;
}

} // namespace tooie::kazooie
