#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"

// Grublins. Tooie's enemies that walk on land share one set of functions, which
// is Kazooie's humanoidBaddie grown up: walk about, notice the player, run at
// them, be hit and die. A Grublin is one of those with Kazooie's model and
// animations (MM/ch/grublin.c). The record is otherwise that of Tooie's
// warrior, which behaves the same.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kLandEnemyMarker = 0x15A;
constexpr uint32_t kLandEnemyInit = 0x8008A0F8;

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    game.call(kLandEnemyInit, actor, 0);
}

} // namespace

void register_grublin() {
    const uint16_t walk = tooie_asset(0x62);
    const uint16_t chase = tooie_asset(0x63);
    const uint16_t alert = tooie_asset(0x64);
    const uint16_t die = tooie_asset(0x94);

    ActorDef def;
    def.kazooie_id = mm::kGrublin;
    def.marker = kLandEnemyMarker;
    def.model = tooie_asset(0x3C5);
    // In the order of the states that the shared functions use.
    def.animations = {
        {},
        {4.0F, walk, 0},
        {4.0F, walk, 0},
        {0.7F, walk, 0},
        {0.7F, walk, 0},
        {0.9F, alert, 0},
        {0.9F, alert, 0},
        {0.9F, alert, kOnce},
        {0.7F, chase, 0},
        {0.5F, chase, kOnce},
        {0.5F, chase, 0},
        {0.8F, alert, kOnce},
        {1.0F, die, kOnce},
        {1.0F, die, kFrozenAtEnd},
        {1.5F, walk, 0},
        {1.5F, walk, 0x20},
        {},
        {1.5F, walk, 0},
        {0.7F, chase, 0},
    };
    def.init = init;
    def.update = 0x8008A108U;
    def.draw = 0x8008A198U;
    def.unknown_18 = 3000;
    def.shadow_scale = 1.0F;
    def.flags_24 = 0x43850321;
    def.function_28 = 0x8008A100U;
    def.function_2c = 0x8008A328U;
    def.flags_3c = 0x8432501D;
    def.on_message = 0x8008A1A0U;
    def.function_44 = 0x80124550U;
    register_actor(def);
}

} // namespace tooie::kazooie
