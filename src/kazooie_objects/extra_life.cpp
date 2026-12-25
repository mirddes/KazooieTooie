#include <array>
#include <cmath>
#include <cstdint>
#include <set>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "object_tools.hpp"

// Extra lives, the gold Banjo statues. From code_41F30.c and ba/marker.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Tooie has no lives, and dying costs nothing in this port, so picking one up
// gives nothing: only its tune, its sparkles and, the first time, its words.
// A count of lives would start in on_message.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kStatue = 0x36E; // a flat picture, not a model
// From its header. Some turn one way and some the other.
constexpr SpriteAnimation kTurning{.frames = 16, .ticks = 2, .mode = 3, .backwards = 1};
constexpr float kSize = 0.8F;
constexpr int kLifeTune = 0x15; // Kazooie's enum comusic_e
constexpr uint32_t kLifeText = 0xC; // file progress flag

// Kazooie keeps each room as it was left until the player leaves the world, so a
// statue that was taken is back on the next visit. This level flag is ours, and
// says that g_taken is of this visit.
constexpr uint32_t kTakenThisVisit = kLevelFlags + 0xBF;

// The room and the place. Some rooms of Click Clock Wood differ only by season.
using Place = std::array<int32_t, 4>;
std::set<Place> g_taken;

Place place_of(uint8_t* rdram, gpr actor) {
    const gpr position = actor + actor::kPosition;
    Place place{static_cast<int32_t>(current_kazooie_map(rdram))};
    for (uint32_t axis = 0; axis < 3; axis++) {
        place[axis + 1] =
            static_cast<int32_t>(std::lround(read_float(rdram, position + axis * 4)));
    }
    return place;
}

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    if (!save().flag(kTakenThisVisit)) g_taken.clear();
    if (g_taken.contains(place_of(rdram, actor))) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
        return;
    }
    write_float(rdram, actor + actor::kScale, kSize);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const float timer = read_float(rdram, actor + actor::kTimer) + game.seconds();
    write_float(rdram, actor + actor::kTimer, timer);
    // Not all in step or the same way round, as in Kazooie.
    const Place place = place_of(rdram, actor);
    const uint32_t seed = static_cast<uint32_t>(place[1] + place[3]) % 32;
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
            if (!save().flag(kTakenThisVisit)) g_taken.clear();
            g_taken.insert(place_of(rdram, actor));
            save().set_flag(kTakenThisVisit, true);
            play_tune(kLifeTune, 0x7FFF);
            sparkle(game, actor + actor::kPosition, kSparkleNote);
            remove_actor(game, actor);
            say_first_time(game, rdram, kLifeText);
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
