#include <algorithm>
#include <bit>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <map>

#include "kazooie_import.hpp"
#include "kazooie_models.hpp"
#include "kazooie_objects/game_call.hpp"
#include "kazooie_save.hpp"
#include "librecomp/addresses.hpp"
#include "librecomp/game.hpp"
#include "tooie_kazooie.h"

// What a room shows besides its model.
//
// Some of Kazooie's rooms share a model and show different parts of it: all of
// Mumbo's skulls are one model with eight interiors. From mapModel_opa_draw in
// src/core2/mapModel.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0). Tooie has the same choice, made
// each time before the room is drawn.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kChoosePart = 0x800DF744; // (which, choice)
constexpr uint32_t kWaterPyramidJiggy = kJiggyFlags + 0x42;

struct Part {
    uint8_t which;
    uint8_t choice; // 0 shows nothing
};

void choose(uint8_t* rdram, recomp_context* ctx, std::initializer_list<Part> parts) {
    Game game(rdram, ctx);
    for (const Part& part : parts) game.call(kChoosePart, part.which, part.choice);
}

void skull(uint8_t* rdram, recomp_context* ctx, uint8_t interior) {
    choose(rdram, ctx, {{1, interior}, {5, interior}});
}

struct SkyLayer {
    uint16_t model; // Kazooie's asset, 0 for none
    float size;
    float turn; // degrees a second
};
struct Sky {
    uint8_t map;
    SkyLayer layers[2]; // Kazooie has room for three, but only one map uses it
};

// From src/core2/gc/sky.c.
constexpr Sky kSkies[] = {
    {0x01, {{0x7C4, 1.0F, 0.0F}}},
    {0x02, {{0x7BD, 1.0F, 0.0F}, {0x7BE, 1.0F, 1.0F}}},
    {0x07, {{0x7BF, 1.0F, 0.0F}, {0x7C0, 2.0F, 0.5F}}},
    {0x0C, {{0x7BD, 1.0F, 0.5F}}},
    {0x12, {{0x7C1, 1.0F, 0.0F}}},
    {0x1B, {{0x7C2, 1.0F, 0.0F}, {0x7C3, 1.0F, 0.0F}}},
    {0x27, {{0x7C6, 1.0F, 1.0F}, {0x7C7, 1.0F, 1.5F}}}, // without its last clouds
    {0x31, {{0x7C5, 1.0F, 0.0F}}},
    {0x75, {{0x7CB, 1.0F, 0.5F}, {0x7CA, 1.0F, 6.0F}}},
    {0x8C, {{0x7C4, 1.0F, 0.0F}}},
    // Cutscenes.
    {0x1F, {{0x7C9, 1.0F, 0.0F}}},
    {0x20, {{0x7CD, 1.0F, 0.0F}}},
    {0x7D, {{0x7C4, 1.0F, 0.0F}}},
    {0x85, {{0x7C4, 1.0F, 0.0F}}},
    {0x86, {{0x7C4, 1.0F, 0.0F}}},
    {0x87, {{0x7CC, 1.0F, 0.0F}}},
    {0x88, {{0x7C4, 1.0F, 0.0F}}},
    {0x89, {{0x7C4, 1.0F, 0.0F}}},
    {0x94, {{0x7C4, 1.0F, 0.0F}}},
    {0x95, {{0x7CD, 1.0F, 0.0F}}},
    {0x96, {{0x7CD, 1.0F, 0.0F}}},
    {0x97, {{0x7CD, 1.0F, 0.0F}}},
    {0x98, {{0x7C4, 1.0F, 0.0F}}},
    {0x99, {{0x7C4, 1.0F, 0.0F}}},
};

constexpr uint32_t kSkyRecordSize = 0x24; // one of Tooie's
constexpr uint32_t kSkyLayerSize = 0x10;

// Tooie's record of a map's sky, made the first time it is asked for.
gpr sky_record(uint8_t* rdram, uint32_t map, const Sky& sky) {
    static std::map<uint32_t, gpr> made;
    if (const auto known = made.find(map); known != made.end()) return known->second;
    void* const memory = recomp::alloc(rdram, kSkyRecordSize);
    if (memory == nullptr) return 0;
    const gpr at = static_cast<int32_t>(
        static_cast<uint32_t>(static_cast<uint8_t*>(memory) - rdram) + 0x80000000U);
    for (uint32_t i = 0; i < kSkyRecordSize; i += 4) MEM_W(i, at) = 0;
    MEM_H(0, at) = static_cast<int16_t>(map);
    gpr layer = at + 4;
    for (const SkyLayer& from : sky.layers) {
        const uint16_t model = from.model == 0 ? 0 : tooie_asset(from.model);
        if (from.model != 0 && model == 0) {
            std::fprintf(stderr, "[kazooie] no sky model 0x%X\n", from.model);
        }
        MEM_H(0, layer) = static_cast<int16_t>(model);
        write_float(rdram, layer + 4, from.size);
        write_float(rdram, layer + 8, from.turn);
        layer += kSkyLayerSize;
    }
    made[map] = at;
    return at;
}

} // namespace

bool find_sky(uint8_t* rdram, recomp_context* ctx) {
    const auto map = static_cast<uint32_t>(ctx->r4) & 0xFFFF;
    const uint32_t ours = kazooie_map(map);
    for (const Sky& sky : kSkies) {
        if (ours == 0 || sky.map != ours) continue;
        const gpr record = sky_record(rdram, map, sky);
        if (record == 0) return false;
        ctx->r2 = record;
        return true;
    }
    return false;
}

void choose_room_parts(uint8_t* rdram, recomp_context* ctx) {
    switch (current_kazooie_map(rdram)) {
    // Spiral Mountain: the ground by the Quarries, whole, or with the hole that Grunty
    // makes in it. Kazooie shows the hole only at the end of the last of these scenes,
    // once she has landed. Tooie shows neither unless told to, and the sky's plain
    // green is seen through the gap.
    case 0x01: case 0x7D: case 0x7E: case 0x85: case 0x86: case 0x88: case 0x94:
        return choose(rdram, ctx, {{1, 0}, {2, 1}});
    case 0x0E: return skull(rdram, ctx, 1); // Mumbo's Mountain
    case 0x47: return skull(rdram, ctx, 2); // Bubblegloop Swamp
    case 0x48: return skull(rdram, ctx, 3); // Freezeezy Peak
    case 0x30: return skull(rdram, ctx, 4); // Mad Monster Mansion
    case 0x4A: return skull(rdram, ctx, 5); // Click Clock Wood, spring
    case 0x4B: return skull(rdram, ctx, 6);
    case 0x4C: return skull(rdram, ctx, 7);
    case 0x4D: return skull(rdram, ctx, 8); // winter
    case 0x12: { // Gobi's Valley: the water pyramid, drained or not
        const bool drained = save().flag(kWaterPyramidJiggy);
        return choose(rdram, ctx, {{1, 0},
                                   {2, static_cast<uint8_t>(drained ? 0 : 1)},
                                   {5, static_cast<uint8_t>(drained ? 1 : 0)}});
    }
    case 0x5E: case 0x5F: case 0x60: // Nabnut's house
        return choose(rdram, ctx, {{1, 1}, {2, 0}});
    case 0x61: // and in winter
        return choose(rdram, ctx, {{1, 0}, {2, 1}});
    case 0x1D: // the mansion's cellar
        return choose(rdram, ctx, {{1, 1}});
    case 0x7C: case 0x89: case 0x8A: case 0x91: // Banjo's house in the cutscenes
    case 0x8C: // and to walk in
        return choose(rdram, ctx, {{5, 1}});
    case 0x7B: case 0x81: // Dingpot's room in the opening
        return choose(rdram, ctx, {{4, 0}, {5, 0}, {6, 0}});
    case 0x82: case 0x83: case 0x84: // and with the machine
        return choose(rdram, ctx, {{4, 1}, {5, 1}, {6, 1}});
    case 0x93:
        return choose(rdram, ctx, {{4, 1}, {5, 1}, {6, 0}});
    default: return;
    }
}

// The cutscenes in Banjo's house and in Dingpot's room are made for larger rooms:
// Kazooie draws the same models at 5/3 of their size there. Tooie draws every room
// at its own size. At that size the wall in front of Kazooie's rack hides her.
void size_room(uint8_t* rdram, recomp_context* ctx) {
    switch (current_kazooie_map(rdram)) {
    case 0x7B: case 0x7C: case 0x81: case 0x89: case 0x8A: case 0x91:
        ctx->r6 = static_cast<int32_t>(std::bit_cast<uint32_t>(5.0F / 3.0F));
        return;
    default: return;
    }
}

// Both games darken the player like the floor below. In these rooms of Kazooie's it
// can get as dark as 50 of 255, elsewhere only 200. Tooie does the first in every
// room it doesn't know. From src/core2/code_12F30.c of the Banjo-Kazooie
// decompilation (CC0).
constexpr uint8_t kDarkRooms[] = {
    0x07, 0x02, 0x1B, 0x0B, 0x21, 0x22, 0x23, 0x28, 0x29, 0x2A, 0x2C, 0x2D,
    0x2E, 0x2B, 0x26, 0x1C, 0x1D, 0x31, 0x34, 0x35, 0x36, 0x3A, 0x37, 0x3E,
    0x38, 0x39, 0x3F, 0x3B, 0x3C, 0x3D, 0x8B, 0x43, 0x44, 0x45, 0x46, 0x5A,
    0x5B, 0x5C, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x11, 0x10, 0x0C, 0x8F, 0x8D, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x70,
    0x71, 0x72, 0x6E, 0x6F, 0x74, 0x75, 0x7A, 0x76, 0x77, 0x78, 0x79, 0x80,
    0x90, 0x93, 0x92, 0x8C,
};

void shade_player(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t map = current_kazooie_map(rdram);
    if (map == 0) return;
    constexpr int kDark = 1;
    constexpr int kUsual = 2;
    ctx->r10 = std::ranges::find(kDarkRooms, map) != std::end(kDarkRooms) ? kDark : kUsual;
    // Kazooie never takes the floor's colour, only its brightness. In Tooie a floor
    // with this flag does the same.
    constexpr int32_t kFloorFlags = 0xF4; // on the stack
    MEM_W(kFloorFlags, ctx->r29) |= 0x04000000;
}

// The floor's shade is gone this far above it, and ten times higher in Tooie.
void shade_height(uint8_t* rdram, recomp_context* ctx) {
    constexpr float kShadeHeight = 100.0F;
    if (current_kazooie_map(rdram) != 0) ctx->f6.fl = kShadeHeight;
}

} // namespace tooie::kazooie

extern "C" void tooie_kz_shade_height(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::shade_height(rdram, ctx);
}

extern "C" void tooie_kz_shade_player(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::shade_player(rdram, ctx);
}

extern "C" void tooie_kz_room_size(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::size_room(rdram, ctx);
}

extern "C" void tooie_kz_room(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::choose_room_parts(rdram, ctx);
}

// Takes the place of Tooie's search through its own list of skies.
extern "C" int tooie_kz_sky(uint8_t* rdram, recomp_context* ctx) {
    return tooie::kazooie::find_sky(rdram, ctx) ? 1 : 0;
}
