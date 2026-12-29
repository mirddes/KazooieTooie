#include <cmath>
#include <cstdint>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "collectables.hpp"
#include "extra_lives.hpp"
#include "object_ids.hpp"
#include "object_tools.hpp"
#include "tooies_mountain.hpp"

// Extra lives, the gold Banjo statues. From code_41F30.c and ba/marker.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Not as in Kazooie: each is there once in a file, and what a life does is in
// extra_lives.hpp.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kStatue = 0x36E; // a flat picture, not a model
// From its header. Some turn one way and some the other.
constexpr SpriteAnimation kTurning{.frames = 16, .ticks = 2, .mode = 3, .backwards = 1};
constexpr float kSize = 0.8F;
constexpr int kLifeTune = 0x15; // Kazooie's enum comusic_e
constexpr uint32_t kLifeText = 0xC; // file progress flag
constexpr uint32_t kSpiralMountain = 1; // Kazooie's maps
constexpr uint32_t kMumbosMountain = 2;

// Which life this is. One that is in no layout came out of the fifth hut, or is one of
// Mr. Vile's: the first of his that has not been found, and kNoLife after the last.
uint32_t number_of(uint8_t* rdram, gpr actor) {
    const gpr at = actor + actor::kPosition;
    // Tooie's Spiral Mountain has the one from Kazooie's in its cave.
    const uint32_t map = in_joined_mountain(rdram) ? kSpiralMountain
                                                   : current_kazooie_map(rdram);
    const uint32_t placed = life_places().number(map, read_float(rdram, at),
                                                 read_float(rdram, at + 4),
                                                 read_float(rdram, at + 8));
    if (placed != kNoLife) return placed;
    if (map == kMumbosMountain) return kHutLife;
    for (uint32_t i = 0; i < kVileLives; i++) {
        if (!save().life_found(kFirstVileLife + i)) return kFirstVileLife + i;
    }
    return kNoLife;
}

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const uint32_t number = number_of(rdram, actor);
    if (number == kNoLife || save().life_found(number)) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
        return;
    }
    write_float(rdram, actor + actor::kScale, kSize);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    if (number_of(rdram, actor) == kNoLife) { // more of Mr. Vile's than are left to find
        remove_actor(game, actor);
        return;
    }
    const float timer = read_float(rdram, actor + actor::kTimer) + game.seconds();
    write_float(rdram, actor + actor::kTimer, timer);
    // Not all in step or the same way round, as in Kazooie.
    const gpr at = actor + actor::kPosition;
    const auto seed = static_cast<uint32_t>(std::lround(read_float(rdram, at)) +
                                            std::lround(read_float(rdram, at + 8))) % 32;
    const SpriteFrame shown =
        sprite_frame(kTurning, static_cast<uint32_t>(timer * 30.0F), seed);
    show_frame(rdram, actor, shown.frame, shown.mirrored);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        Game game(rdram, ctx);
        if (may_collect(game, rdram, ctx->r6)) {
            const uint32_t before = save().lives_held();
            save().collect_life(number_of(rdram, actor));
            play_tune(kLifeTune, 0x7FFF);
            sparkle(game, actor + actor::kPosition, kSparkleNote);
            remove_actor(game, actor);
            say_first_time(game, rdram, kLifeText);
            if (save().lives_held() != before) show_lives(game, rdram, before);
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

void register_extra_life() {
    ActorDef def;
    def.kazooie_id = kExtraLifeId;
    def.marker = kPlainMarker;
    def.model = tooie_asset(kStatue);
    def.init = init;
    def.update = update;
    def.draw = 0x80089C10U; // Tooie's for sprites
    def.shadow_scale = 0.7F;
    def.flags_24 = 4; // these three as for the empty honeycomb
    def.function_2c = kDefaultMessages;
    def.flags_3c = 0x88001000;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
