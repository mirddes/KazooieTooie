#include <cstdio>

#include "../kazooie_actors.hpp"
#include "../kazooie_save.hpp"
#include "collectable_places.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "pickup_counters.hpp"

// Kazooie's Jiggies. From ch/jiggy.c and ba/marker.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0). They look and sound
// like Tooie's, whose model and collecting effect they use.
//
// Not here yet: the Jiggies that a puzzle hides, times or moves. Those belong
// with their worlds.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kJiggyMarker = 0x52; // the same in both games
constexpr uint16_t kJiggyModel = 0x610; // Tooie's
constexpr float kTurn = 230.0F;         // degrees a second
constexpr float kShine = 0.015F;

constexpr uint32_t kMayCollectInSight = 0x8010A6B0;
constexpr uint32_t kCentre = 0x80103DFC;
constexpr uint32_t kTwinkle = 0x80088AA8;
constexpr uint32_t kCollectEffect = 0x800867B8;
constexpr uint32_t kSpawnObject = 0x80108474;

enum Step : int32_t { kWaiting = 0, kTaken = 1 };

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    auto number = static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
    if (number == 0) {
        const uint32_t map = current_kazooie_map(rdram);
        const gpr position = actor + actor::kPosition;
        const float x = read_float(rdram, position);
        const float y = read_float(rdram, position + 4);
        const float z = read_float(rdram, position + 8);
        number = collectable_places().number(Collectable::Jiggy, map, x, y, z);
        if (number == 0) {
            std::fprintf(stderr,
                         "[kazooie] map 0x%02X: no number for the Jiggy at "
                         "%.0f, %.0f, %.0f\n",
                         map, x, y, z);
        }
        MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    }
    if (number == 0 || save().flag(kJiggyFlags + number)) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
    }
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    if (MEM_W(actor::kStep, actor) == kTaken) {
        // The effect is an object too, and making one can move this one: the
        // game keeps the pointer we give it up to date.
        MEM_W(0, game.vector()) = static_cast<int32_t>(actor);
        game.call(kCollectEffect, game.vector(), MEM_W(actor::kNumber, actor),
                  MEM_W(0x70, actor) & 1);
        remove_actor(game, MEM_W(0, game.vector()));
        return;
    }
    float yaw = read_float(rdram, actor + actor::kYaw) + game.seconds() * kTurn;
    if (yaw >= 360.0F) yaw -= 360.0F;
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

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched && MEM_W(actor::kStep, actor) == kWaiting) {
        Game game(rdram, ctx);
        const gpr player = MEM_HU(0x1A, ctx->r6) >> 5;
        game.call(kMayCollectInSight, actor, player);
        if (game.result() != 0) {
            save().collect_jiggy(
                static_cast<uint32_t>(MEM_W(actor::kNumber, actor)));
            MEM_W(actor::kStep, actor) = kTaken;
            show_found(game, rdram, Found::Jiggy);
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

gpr spawn_jiggy(Game& game, uint8_t* rdram, uint32_t number, gpr position) {
    if (save().flag(kJiggyFlags + number)) return 0;
    game.call(kSpawnObject, layout_actor_id(kJiggyId), position, 0);
    const gpr actor = game.result();
    if (actor != 0) MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    return actor;
}

void register_jiggy() {
    ActorDef def;
    def.kazooie_id = kJiggyId;
    def.marker = kJiggyMarker;
    def.model = kJiggyModel;
    def.init = init;
    def.update = update;
    def.draw = 0x80101870U; // Tooie's for solid models
    def.shadow_scale = 0.9F;
    def.flags_24 = 0x00200004; // these three as for Tooie's own Jiggy
    def.function_2c = 0x80108ED0U;
    // Without Tooie's 0x2000, as in kUsualFlags: some of Kazooie's move.
    def.flags_3c = 0x88005004;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
