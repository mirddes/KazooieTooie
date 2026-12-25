#include "world_exit.hpp"

#include <cstdio>

#include "../kazooie_actors.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_models.hpp"
#include "game_call.hpp"

// Ported from gWorldExitPad (src/core2/code_4C020.c) and the list of ways out in
// src/core2/gc/pauseMenu.c of the Banjo-Kazooie decompilation (CC0).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kWorldExitPad = 0x2E4;
// (map, entrance, transition), as Tooie's own doors ask for it. Not 0x800A791C:
// that starts the game again, which forgets everything not yet saved.
constexpr uint32_t kGoToMap = 0x800A7990;
constexpr uint32_t kPlayerPointers = 0x80135490;
constexpr uint32_t kPlayerIndex = 0x801354DF;
constexpr uint32_t kPlayerPosition = 0xE4;
constexpr uint32_t kShowPart = 0x800DF744; // (part, shown), for the next draw
constexpr uint32_t kDrawObject = 0x80101870;
constexpr uint32_t kLayoutRadius = 0x76; // Kazooie keeps the picture's number here
constexpr uint32_t kPictures = 9;
constexpr float kRadius = 55.0F;

struct WayOut {
    uint8_t map; // the one that holds the world's pad
    uint8_t lair_map;
    uint8_t lair_entrance;
};
constexpr WayOut kWaysOut[] = {
    {0x02, 0x69, 0x02}, {0x07, 0x6D, 0x04}, {0x0B, 0x70, 0x02},
    {0x0D, 0x72, 0x02}, {0x27, 0x6F, 0x06}, {0x12, 0x6E, 0x03},
    {0x40, 0x79, 0x06}, {0x31, 0x77, 0x02}, {0x1B, 0x75, 0x02},
};

enum Step { kArriving = 0, kReady = 1, kLeaving = 2 };

gpr guest(uint32_t address) { return static_cast<int32_t>(address); }

bool player_on_pad(uint8_t* rdram, gpr pad) {
    const uint32_t index = MEM_BU(0, guest(kPlayerIndex));
    const gpr player = MEM_W(0, guest(kPlayerPointers + index * 4));
    if (player == 0) return false;
    const gpr at = MEM_W(kPlayerPosition, player);
    if (at == 0) return false;
    const gpr centre = pad + actor::kPosition;
    const float x = read_float(rdram, at) - read_float(rdram, centre);
    const float y = read_float(rdram, at + 4) - read_float(rdram, centre + 4);
    const float z = read_float(rdram, at + 8) - read_float(rdram, centre + 8);
    return y >= -5.0F && y <= 30.0F && x * x + z * z < kRadius * kRadius;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr pad = ctx->r4;
    const int32_t step = MEM_W(actor::kStep, pad);
    const bool on_pad = player_on_pad(rdram, pad);
    // Banjo arrives on the pad, so it only works once he has stepped off it.
    if (step == kArriving && !on_pad) MEM_W(actor::kStep, pad) = kReady;
    if (step != kReady || !on_pad) return;
    const uint32_t here = current_kazooie_map(rdram);
    for (const WayOut& way : kWaysOut) {
        if (way.map != here) continue;
        MEM_W(actor::kStep, pad) = kLeaving;
        std::fprintf(stderr, "[kazooie] leaving world map 0x%X\n", here);
        Game game(rdram, ctx);
        game.call(kGoToMap, tooie_map(way.lair_map), way.lair_entrance, 1);
        return;
    }
}

// The pad has a different picture for each world.
void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr pad = ctx->r4;
    const gpr list = ctx->r5;
    const uint32_t picture = MEM_HU(kLayoutRadius, pad) >> 7;
    Game game(rdram, ctx);
    for (uint32_t i = 1; i <= kPictures; i++) game.call(kShowPart, i, i == picture);
    game.call(kDrawObject, pad, list);
}

} // namespace

void register_world_exit() {
    ActorDef def;
    def.kazooie_id = kWorldExitPad;
    def.marker = 0x158; // Tooie's for objects that nothing reacts to
    def.model = tooie_asset(0x55A);
    def.update = update;
    def.draw = draw;
    register_actor(def);
}

} // namespace tooie::kazooie
