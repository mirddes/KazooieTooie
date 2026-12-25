#include <algorithm>
#include <array>

#include "../kazooie_save.hpp"
#include "lair.hpp"
#include "lair_game.hpp"

// The water in the rooms around Rusty Bucket Bay, which three witch switches
// raise. The highest level only lasts a while. From func_802D5260 in
// src/core2/code_4C020.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// Not here yet: the clock on the screen, and the view of the water rising.
namespace tooie::kazooie {
namespace {

struct Room {
    uint8_t map;
    uint16_t mesh;                // of the map's model
    std::array<float, 4> heights; // for each level
};
constexpr std::array kRooms = {
    Room{0x76, 0x190, {0.0F, 600.0F, 1200.0F, 1900.0F}},
    Room{0x77, 0x191, {-580.0F, 0.0F, 1550.0F, 2200.0F}},
    Room{0x78, 0x192, {150.0F, 460.0F, 1625.0F, 2100.0F}},
};

constexpr uint32_t kLevel1 = kProgressFlags + 0x23;
constexpr uint32_t kLevel2 = kProgressFlags + 0x25;
constexpr uint32_t kSwitch3 = kProgressFlags + 0x26;
constexpr uint32_t kLevel3 = kProgressFlags + 0x27;

constexpr float kHighSeconds = 30.0F;
constexpr float kSpeed = 150.0F; // units a second

struct State {
    uint32_t map = 0;
    gpr mesh = 0;
    float height = 0.0F;
    float high_for = 0.0F; // seconds at the highest level
} g_water;

uint32_t level() {
    if (save().flag(kLevel3)) return 3;
    if (save().flag(kLevel2)) return 2;
    return save().flag(kLevel1) ? 1 : 0;
}

void end_highest() {
    save().set_flag(kSwitch3, false);
    save().set_flag(kLevel3, false);
    g_water.high_for = 0.0F;
}

} // namespace

void update_lair_water(uint8_t* rdram, recomp_context* ctx) {
    if (!lair_doors_on()) return;
    const uint32_t map = current_kazooie_map(rdram);
    const auto room = std::find_if(kRooms.begin(), kRooms.end(),
                                   [&](const Room& r) { return r.map == map; });
    if (room == kRooms.end()) {
        // Zero is no map of Kazooie's, or one still loading.
        if (map != 0 && save().flag(kLevel3)) end_highest();
        g_water.map = 0;
        return;
    }
    Game game(rdram, ctx);
    const gpr mesh = map_mesh_effect(game, rdram, room->mesh);
    if (mesh == 0) return;
    const float seconds = std::min(game.seconds(), 0.1F);
    if (save().flag(kLevel3)) {
        g_water.high_for += seconds;
        if (g_water.high_for > kHighSeconds) end_highest();
    }
    const float wanted = room->heights[level()];
    if (g_water.map != map || g_water.mesh != mesh) {
        g_water.map = map;
        g_water.mesh = mesh;
        g_water.height = wanted;
    } else if (g_water.height == wanted) {
        return;
    } else {
        const float step = kSpeed * seconds;
        g_water.height += std::clamp(wanted - g_water.height, -step, step);
    }
    raise_mesh(game, mesh, g_water.height);
}

} // namespace tooie::kazooie
