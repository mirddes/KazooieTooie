#include <algorithm>

#include "lair.hpp"
#include "lair_game.hpp"
#include "lair_progress.hpp"

// The signs with the worlds' names, which appear when their world opens. From
// func_803870DC and lair_func_80387560 in src/lair/lairspawnqueue.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

// Ours, in the object's own space.
constexpr uint32_t kShown = 0x20; // f32, 0 to 255

constexpr uint32_t kSignParts = 10;
constexpr float kAppearStep = 8.0F * kFrames; // a second
constexpr float kWidth = 120.0F;              // each way from the middle
constexpr float kHeight = 120.0F;

void show(uint8_t* rdram, gpr actor, float shown) {
    write_float(rdram, actor + kShown, shown);
    set_opacity(rdram, actor, shown);
}

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    show(rdram, actor,
         world_open(save(), lair_layout_number(rdram, actor)) ? 255.0F : 0.0F);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const float before = read_float(rdram, actor + kShown);
    if (before >= 255.0F || !world_open(save(), lair_layout_number(rdram, actor))) {
        return;
    }
    Game game(rdram, ctx);
    show(rdram, actor, std::min(before + kAppearStep * game.seconds(), 255.0F));
    const float across = game.random(-kWidth, kWidth);
    const Vector from = position(rdram, actor);
    const Vector to = turn({across, 0.0F, 0.0F}, yaw(rdram, actor));
    twinkle(game, {from.x + to.x, from.y + game.random(0.0F, kHeight),
                   from.z + to.z});
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const gpr list = ctx->r5;
    if (read_float(rdram, actor + kShown) <= 0.0F) return;
    Game game(rdram, ctx);
    show_only_part(game, lair_layout_number(rdram, actor), kSignParts);
    game.call(kDrawSolid, actor, list);
}

} // namespace

void register_level_sign(uint16_t model) {
    ActorDef def;
    def.kazooie_id = 0x2E3;
    def.marker = kDoorMarker;
    def.model = model;
    def.init = init;
    def.update = update;
    def.draw = draw;
    def.flags_3c = kDoorFlags3c;
    register_actor(def);
}

} // namespace tooie::kazooie
