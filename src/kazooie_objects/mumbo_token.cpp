#include <cstdio>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_save.hpp"
#include "collectable_places.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "pickup_counters.hpp"

// Mumbo tokens. From ch/mumbotoken.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kTokenMarker = 0x39;
constexpr int16_t kTokenSound = kazooie_sound(0x401);
constexpr float kShine = 0.1F;
constexpr uint32_t kTwinkle = 0x80088AA8;

SpriteAnimation g_animation;

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const gpr position = actor + actor::kPosition;
    const uint32_t number = collectable_places().number(
        Collectable::Token, current_kazooie_map(rdram),
        read_float(rdram, position), read_float(rdram, position + 4),
        read_float(rdram, position + 8));
    MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    if (number == 0) std::fprintf(stderr, "[kazooie] a token has no number\n");
    if (number == 0 || save().flag(kTokenFlags + number)) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
    }
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const float timer =
        read_float(rdram, actor + actor::kTimer) + game.seconds();
    write_float(rdram, actor + actor::kTimer, timer);
    const auto number = static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
    const SpriteFrame shown = sprite_frame(
        g_animation, static_cast<uint32_t>(timer * 30.0F), number * 7 % 32);
    show_frame(rdram, actor, shown.frame, shown.mirrored);
    if (game.chance(kShine)) {
        const float x = game.random(-30.0F, 30.0F);
        const float y = game.random(25.0F, 55.0F);
        const float z = game.random(-30.0F, 30.0F);
        const gpr position = actor + actor::kPosition;
        game.set_vector(read_float(rdram, position) + x,
                        read_float(rdram, position + 4) + y,
                        read_float(rdram, position + 8) + z);
        game.call(kTwinkle, game.vector());
    }
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        Game game(rdram, ctx);
        if (may_collect(game, rdram, ctx->r6)) {
            save().collect_token(
                static_cast<uint32_t>(MEM_W(actor::kNumber, actor)));
            sparkle(game, actor + actor::kPosition, kSparkleNote);
            play_sound_at(game, kTokenSound, 1.0F, 0x7FFF,
                          actor + actor::kPosition, 2000, 4000);
            remove_actor(game, actor);
            show_found(game, rdram, Found::Token);
            say_first_time(game, rdram, 0x4);
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

void register_token(const SpriteAnimation& animation) {
    g_animation = animation;
    ActorDef def;
    def.kazooie_id = kTokenId;
    def.marker = kTokenMarker;
    def.model = kTokenSprite;
    def.init = init;
    def.update = update;
    def.draw = 0x80089C10U; // Tooie's for sprites
    def.flags_24 = 4; // these three as for Tooie's empty honeycomb
    def.function_2c = 0x80108ED0U; // makes a touch send a message
    def.flags_3c = 0x88003000;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
