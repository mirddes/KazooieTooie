#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_randomizer/randomizer.hpp"
#include "../kazooie_save.hpp"
#include "collectables.hpp"
#include "game_call.hpp"
#include "object_ids.hpp"
#include "pickup_counters.hpp"

// Kazooie's Jinjos, from ch/jinjo.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0). Tooie's own Jinjo is the same code
// with other numbers, which is where the functions called here come from. The
// sounds and tunes are Kazooie's own.
//
// Finding all five gives the world's Jiggy. Unlike in Kazooie, one that has been
// found stays found after leaving the world, so that it can be counted.
//
// Not here yet: the greeting from the first Jinjo, the row of Jinjos on the
// screen, and the sliding sound under its flight.
namespace tooie::kazooie {
namespace {

struct Colour {
    uint16_t id;
    uint16_t model;
};
constexpr std::array<Colour, 5> kColours{{
    {kJinjoBlueId, 0x3C0},
    {kJinjoGreenId, 0x3C2},
    {kJinjoOrangeId, 0x3BC},
    {kJinjoPinkId, 0x3C1},
    {kJinjoYellowId, 0x3BB},
}};

// Tooie has one marker for Jinjos of every colour. Kazooie's other four, 0x5B to
// 0x5E, are the last boss's or nobody's here: 0x5B and 0x5C hurt the player.
constexpr uint16_t kJinjoMarker = 0x5A;

enum State : uint32_t {
    kIdle = 1,
    kWaveOneHand = 2,
    kWaveTwoHands = 3,
    kTurn = 4,
    kCollected = 6,
    kFlyStart = 7,
    kFlyEnd = 8,
};

constexpr uint32_t kIsAt = 0x80101E14;    // (object, how far, 0 to 1)
constexpr uint32_t kProgress = 0x80101F24; // f0: how far the animation is
constexpr uint32_t kSetState = 0x80102424;
constexpr uint32_t kPlayOnce = 0x80102FE8;
constexpr uint32_t kDirection = 0x800F1E6C; // (from, to, f32 yaw*)
constexpr uint32_t kInView = 0x800901CC;    // (position, degrees)
constexpr uint32_t kPlayerVelocity = 0x8008FFBC;
constexpr uint32_t kMayCollectInSight = 0x8010A6B0;
constexpr uint32_t kUntouchable = 0x8010A570;
constexpr uint32_t kSetOpacity = 0x80089C98;
constexpr uint32_t kTwinkle = 0x80088AA8;

// Kazooie's enum comusic_e.
constexpr int kJinjoTune = 0xA;
constexpr int kLastJinjoTune = 0x30;
constexpr int kFlyingTune = 0x43;

// Kazooie's enum sfx_e.
constexpr int16_t kSoundWhistle = kazooie_sound(0x17);
constexpr int16_t kSoundHelp = kazooie_sound(0x27);
constexpr int16_t kSoundLand = kazooie_sound(0x8);
constexpr int16_t kSoundWhoosh = kazooie_sound(0xC7);
constexpr int16_t kSoundCheer = kazooie_sound(0x53);
constexpr int16_t kSoundGone = kazooie_sound(0x19);
constexpr uint32_t kGoneVolume = 22000;

constexpr uint32_t kStateAt = 0x72; // u16 >> 10

uint32_t colour_of(uint8_t* rdram, gpr actor) {
    return static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
}

// The world being played, or -1.
int current_world(uint8_t* rdram) {
    return world_of_level(level_of_map(current_kazooie_map(rdram)));
}

bool is_found(uint8_t* rdram, uint32_t colour) {
    const int world = current_world(rdram);
    return world >= 0 &&
           (save().jinjos_in_world(static_cast<uint32_t>(world)) >> colour & 1) != 0;
}

bool is_last(uint8_t* rdram, uint32_t colour) {
    const int world = current_world(rdram);
    return world >= 0 &&
           save().flag(kLastJinjoFlags +
                       static_cast<uint32_t>(world) * kJinjosPerWorld + colour);
}

bool world_jiggy_taken(uint8_t* rdram) {
    const uint32_t level = level_of_map(current_kazooie_map(rdram));
    // A randomized world gives its Jiggy while some of its places still hold something.
    return world_of_level(level) >= 0 && !randomizer::shuffled().on() &&
           save().flag(kJiggyFlags + jinjo_jiggy(level));
}

template <size_t Colour>
void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    MEM_W(actor::kNumber, actor) = Colour;
    MEM_W(actor::kStep, actor) = 0;
    const bool taken = world_jiggy_taken(rdram); // from before Jinjos were saved
    if (!taken && !is_found(rdram, Colour)) return;
    // The fifth one left the world's Jiggy here. If the player came back
    // without taking it, it has to be here still: update puts it out.
    if (!taken && is_last(rdram, Colour)) {
        MEM_W(actor::kStep, actor) = 1;
        return;
    }
    Game game(rdram, ctx);
    remove_actor(game, actor);
}

bool is_at(Game& game, gpr actor, float progress) {
    game.call(kIsAt, actor, std::bit_cast<int32_t>(progress));
    return game.result() != 0;
}

void set_state(Game& game, gpr actor, uint32_t state) {
    game.call(kSetState, actor, state);
}

void spawn_world_jiggy(Game& game, uint8_t* rdram, gpr actor) {
    const uint32_t level = level_of_map(current_kazooie_map(rdram));
    if (world_of_level(level) < 0) return;
    const gpr position = actor + actor::kPosition;
    game.set_vector(read_float(rdram, position),
                    read_float(rdram, position + 4) + 50.0F,
                    read_float(rdram, position + 8));
    spawn_jiggy(game, rdram, jinjo_jiggy(level), game.vector());
}

// Flies after the player, a little ahead of where they are going.
void follow(Game& game, uint8_t* rdram, gpr actor, const float (&player)[3],
            float seconds) {
    game.call(kPlayerVelocity, game.vector());
    for (uint32_t axis = 0; axis < 3; axis++) {
        const gpr at = actor + actor::kPosition + axis * 4;
        const float here = read_float(rdram, at);
        const float ahead =
            read_float(rdram, game.vector() + axis * 4) * seconds * 6.0F;
        write_float(rdram, at,
                    here + (player[axis] + ahead - here) * seconds * 3.0F);
    }
    for (int i = 0; i < 4; i++) {
        if (!game.chance(0.3F)) continue;
        const float x = game.random(-15.0F, 15.0F);
        const float y = game.random(15.0F, 45.0F);
        const float z = game.random(-15.0F, 15.0F);
        const gpr position = actor + actor::kPosition;
        game.set_vector(read_float(rdram, position) + x,
                        read_float(rdram, position + 4) + y,
                        read_float(rdram, position + 8) + z);
        game.call(kTwinkle, game.vector());
    }
}

void turn(uint8_t* rdram, gpr actor, float degrees) {
    float yaw = std::fmod(read_float(rdram, actor + actor::kYaw) + degrees, 360.0F);
    if (yaw < 0.0F) yaw += 360.0F;
    write_float(rdram, actor + actor::kYaw, yaw);
    write_float(rdram, actor + actor::kYawTarget, yaw);
}

void fly_start(Game& game, uint8_t* rdram, gpr actor, float behind,
               float seconds) {
    const gpr position = actor + actor::kPosition;
    game.call(kProgress, actor);
    if (game.float_result() < 0.2F) turn(rdram, actor, -behind * seconds * 4.0F);
    if (is_at(game, actor, 0.1F)) {
        play_tune(kFlyingTune, 0x7FFF);
        play_sound_at(game, kSoundWhoosh, 0.8F, 0x7FFF, position, 300, 2000);
    } else if (is_at(game, actor, 0.434F)) {
        play_sound_at(game, kSoundWhoosh, 0.9F, 0x7FFF, position, 300, 2000);
    } else if (is_at(game, actor, 0.811F)) {
        play_sound_at(game, kSoundWhoosh, 1.0F, 0x7FFF, position, 300, 2000);
    }
    if (is_at(game, actor, 0.96F) || is_at(game, actor, 0.99F)) {
        set_state(game, actor, kFlyEnd);
        game.call(kPlayOnce, actor, 0);
    }
}

// Returns false once the Jinjo has gone.
bool fly_end(Game& game, uint8_t* rdram, gpr actor) {
    const gpr position = actor + actor::kPosition;
    if (is_at(game, actor, 0.214F)) {
        play_sound_at(game, kSoundWhoosh, 1.1F, 0x7FFF, position, 300, 2000);
    }
    if (is_at(game, actor, 0.55F)) {
        play_sound_at(game, kSoundCheer, 1.5F, 0x7FFF, position, 300, 2000);
    }
    if (is_at(game, actor, 0.85F)) {
        play_sound_at(game, kSoundGone, 1.0F, kGoneVolume, position, 300, 2000);
        stop_tune(kFlyingTune);
    }
    game.call(kProgress, actor);
    const float progress = game.float_result();
    if (progress > 0.75F) {
        const float left = std::max(0.0F, 1.0F - (progress - 0.75F) / 0.24F);
        game.call(kSetOpacity, actor, static_cast<uint32_t>(left * 255.0F));
    }
    if (!is_at(game, actor, 0.999F) && progress < 0.999F) return true;
    stop_tune(kFlyingTune);
    remove_actor(game, actor);
    return false;
}

void sounds(Game& game, uint8_t* rdram, gpr actor, uint32_t state) {
    const gpr position = actor + actor::kPosition;
    if ((state == kTurn || state == kCollected) && is_at(game, actor, 0.6F)) {
        play_sound_at(game, kSoundLand, 1.8F, 18000, position, 120, 1200);
    } else if (state == kWaveOneHand && is_at(game, actor, 0.2F)) {
        play_sound_at(game, kSoundWhistle, 1.0F, 22000, position, 120, 1200);
    } else if (state == kWaveTwoHands && is_at(game, actor, 0.2F)) {
        play_sound_at(game, kSoundHelp, 1.0F, 22000, position, 120, 1200);
    }
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const gpr position = actor + actor::kPosition;
    if (MEM_W(actor::kStep, actor) != 0) {
        // It is taken away itself on the next frame. Making an object can move
        // this one, so nothing may touch it after that.
        MEM_W(actor::kStep, actor) = 0;
        spawn_world_jiggy(game, rdram, actor);
        return;
    }
    const uint32_t colour = colour_of(rdram, actor);
    const uint32_t state = MEM_HU(kStateAt, actor) >> 10;
    if (state < kCollected && is_found(rdram, colour)) {
        remove_actor(game, actor);
        return;
    }

    const float seconds = game.seconds();
    game.player_position(game.vector());
    float player[3];
    for (uint32_t axis = 0; axis < 3; axis++) {
        player[axis] = read_float(rdram, game.vector() + axis * 4);
    }
    game.call(kDirection, position, game.vector(), game.spare());
    // How far the Jinjo is turned from the player, -180 to 180.
    const float behind =
        std::remainder(read_float(rdram, actor + actor::kYaw) -
                           read_float(rdram, game.spare()),
                       360.0F);

    switch (state) {
    case kIdle:
        if (game.chance(0.015F)) {
            game.call(kInView, position, std::bit_cast<int32_t>(55.0F));
            set_state(game, actor,
                      game.result() != 0 ? kWaveTwoHands : kWaveOneHand);
        }
        break;
    case kWaveOneHand:
    case kWaveTwoHands:
        if (is_at(game, actor, 0.999F)) set_state(game, actor, kIdle);
        break;
    case kTurn:
        if (is_at(game, actor, 0.999F)) {
            set_state(game, actor, kIdle);
        } else {
            turn(rdram, actor, (behind >= 0.0F ? -80.0F : 80.0F) * seconds);
        }
        break;
    case kCollected:
        turn(rdram, actor, -behind * seconds * 4.0F);
        if (is_at(game, actor, 0.0F)) {
            set_state(game, actor, kFlyStart);
            game.call(kPlayOnce, actor, 0);
            const bool last = is_last(rdram, colour);
            play_tune(last ? kLastJinjoTune : kJinjoTune, 28000);
            // Last, as making an object can move this one.
            if (last) spawn_world_jiggy(game, rdram, actor);
            return;
        }
        break;
    case kFlyStart:
    case kFlyEnd:
        game.call(kProgress, actor);
        if (state == kFlyEnd ? game.float_result() < 0.8F
                             : game.float_result() > 0.1F) {
            follow(game, rdram, actor, player, seconds);
        }
        if (state == kFlyStart) {
            fly_start(game, rdram, actor, behind, seconds);
        } else if (!fly_end(game, rdram, actor)) {
            return;
        }
        break;
    default:
        break;
    }

    if (state < kTurn && std::abs(behind) > 22.5F) {
        set_state(game, actor, kTurn);
    }
    sounds(game, rdram, actor, state);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    const uint32_t colour = colour_of(rdram, actor);
    if (message == kTouched && MEM_HU(kStateAt, actor) >> 10 < kCollected &&
        !is_found(rdram, colour)) {
        Game game(rdram, ctx);
        const gpr player = MEM_HU(0x1A, ctx->r6) >> 5;
        game.call(kMayCollectInSight, actor, player);
        if (game.result() != 0) {
            const int world = current_world(rdram);
            if (world >= 0) {
                save().collect_jinjo(static_cast<uint32_t>(world), colour);
            }
            game.call(kUntouchable, actor);
            set_state(game, actor, kCollected);
            if (world >= 0) show_found(game, rdram, Found::Jinjo);
        }
    }
    ctx->r2 = message == kTouched;
}

template <size_t Colour>
void register_colour() {
    // 0x44 holds the first picture, 0x42 plays once and 0x41 repeats.
    const uint16_t idle = tooie_asset(0x2D);
    const uint16_t help = tooie_asset(0x2F);
    const uint16_t jump = tooie_asset(0x31);
    ActorDef def;
    def.kazooie_id = kColours[Colour].id;
    def.marker = kJinjoMarker;
    def.model = tooie_asset(kColours[Colour].model);
    def.animations = {
        {},
        {1.5F, idle, 0x44},
        {1.5F, idle, 0x42},
        {1.5F, help, 0x42},
        {0.75F, jump, 0x42},
        {1.5F, idle, 0x44},
        {0.4F, jump, 0x41},
        {1.75F, tooie_asset(0x130), 0x42},
        {2.13333F, tooie_asset(0x131), 0x42},
        {},
    };
    def.init = init<Colour>;
    def.update = update;
    def.draw = 0x80101870U; // Tooie's for solid models
    def.shadow_scale = 0.8F;
    def.flags_24 = 0x144; // 0x40 and 0x100 are Kazooie's, 4 as Tooie's
    def.function_2c = 0x80108ED0U;
    def.flags_3c = 0x84106000; // as for Tooie's Jinjo
    def.on_message = on_message;
    register_actor(def);
}

} // namespace

void register_jinjos() {
    register_colour<0>();
    register_colour<1>();
    register_colour<2>();
    register_colour<3>();
    register_colour<4>();
}

} // namespace tooie::kazooie
