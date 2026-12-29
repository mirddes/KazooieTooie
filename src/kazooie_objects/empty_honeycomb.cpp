#include <cstdio>
#include <utility>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_save.hpp"
#include "collectable_places.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "pickup_counters.hpp"

// Empty honeycombs. From code_42CB0.c and ba/marker.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0), with the model and
// sound of Tooie's.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kHoneycombMarker = 0x53; // the same in both games
constexpr uint16_t kHoneycombModel = 0x612; // Tooie's
constexpr float kTurn = 200.0F;             // degrees a second, either way
constexpr float kShine = 0.03F;

constexpr int kHoneycombTune = 0x17; // Kazooie's enum comusic_e
constexpr uint32_t kCentre = 0x80103DFC;
constexpr uint32_t kTwinkle = 0x80088AA8;

constexpr float kUntilWords = 2.0F;       // seconds
constexpr uint32_t kWords = 0xB;          // Kazooie's file progress flag

uint32_t g_next = 0; // the number of one that something hid

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const gpr position = actor + actor::kPosition;
    uint32_t number = collectable_places().number(
        Collectable::Honeycomb, current_kazooie_map(rdram),
        read_float(rdram, position), read_float(rdram, position + 4),
        read_float(rdram, position + 8));
    // One that something hid, or that has moved to Tooie's Spiral Mountain.
    if (number == 0) number = static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
    if (number == 0) number = std::exchange(g_next, 0);
    MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    Game game(rdram, ctx);
    if (number == 0) std::fprintf(stderr, "[kazooie] a honeycomb has no number\n");
    if (number == 0 || save().flag(kHoneycombFlags + number)) {
        remove_actor(game, actor);
        return;
    }
    write_float(rdram, actor + actor::kTimer, game.chance(0.5F) ? kTurn : -kTurn);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    float yaw = read_float(rdram, actor + actor::kYaw) +
                game.seconds() * read_float(rdram, actor + actor::kTimer);
    if (yaw >= 360.0F) yaw -= 360.0F;
    if (yaw < 0.0F) yaw += 360.0F;
    write_float(rdram, actor + actor::kYaw, yaw);
    write_float(rdram, actor + actor::kYawTarget, yaw);
    for (int i = 0; i < 4; i++) {
        if (!game.chance(kShine)) continue;
        const float x = game.random(-40.0F, 40.0F);
        const float y = game.random(-40.0F, 40.0F);
        const float z = game.random(-40.0F, 40.0F);
        const gpr at = game.vector();
        game.call(kCentre, actor, at);
        game.set_vector(read_float(rdram, at) + x, read_float(rdram, at + 4) + y,
                        read_float(rdram, at + 8) + z);
        game.call(kTwinkle, at);
    }
}

// In every kind of file, unlike say_first_time: these are Kazooie's honeycombs, and
// Tooie's own say other things.
void say_words(uint8_t* rdram, recomp_context* ctx) {
    Game game(rdram, ctx);
    // The original drops them if something else is being said. Here they wait.
    say_once(game, rdram, kWords, kTalkQueue);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        Game game(rdram, ctx);
        if (may_collect(game, rdram, ctx->r6)) {
            save().collect_honeycomb(
                static_cast<uint32_t>(MEM_W(actor::kNumber, actor)));
            play_tune(kHoneycombTune, 28000);
            sparkle(game, actor + actor::kPosition, kSparkleHoneycomb);
            remove_actor(game, actor);
            show_found(game, rdram, Found::Honeycomb);
            static const GameFunction words(say_words);
            game.call_later(kUntilWords, words.address());
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

void set_next_honeycomb(uint32_t number) { g_next = number; }

void register_honeycomb() {
    ActorDef def;
    def.kazooie_id = kHoneycombId;
    def.marker = kHoneycombMarker;
    def.model = kHoneycombModel;
    def.init = init;
    def.update = update;
    def.draw = 0x80101870U; // Tooie's for solid models
    def.shadow_scale = 0.8F;
    def.flags_24 = 4; // these three as for Tooie's own
    def.function_2c = 0x80108ED0U;
    // Without Tooie's 0x2000, as in kUsualFlags: one that is dropped moves.
    def.flags_3c = 0x88001000;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
