#include "kazooie_title.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

#include "kazooie_actors.hpp"
#include "kazooie_import.hpp"
#include "kazooie_models.hpp"
#include "kazooie_objects/object_tools.hpp"
#include "funcs.h"

// The sign is from gc/banjokazooiesign.c and ch/overlaycopyright.c in src/core2 of the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint32_t kSpawnObject = 0x80108474; // (id, position, yaw)

// Tooie's two lists of what to show, in gsattract: {u16 map, u8 recording, u8 flags, ...}.
// Its title is every fourth, after three rooms played by themselves. Here each round is
// Kazooie's title, Tooie's right after it, then as many of the rooms as two of Tooie's.
constexpr uint32_t kListOverlay = 731;
constexpr uint32_t kListOffset = 0x3D0;
constexpr uint32_t kLists = 2;
constexpr uint32_t kListSize = 16;
constexpr uint32_t kListRowSize = 6;
constexpr uint32_t kRounds = 2; // in a list
constexpr uint32_t kRowFlags = 3;
constexpr uint8_t kRowLogo = 1; // shows the logo
constexpr uint32_t kTooieTitle = 0x18B;

constexpr std::array<uint16_t, 2> kSigns = {0x1DC, 0x1DD}; // the name, the copyright
constexpr std::array<uint16_t, 2> kModels = {0x54D, 0x54E};

// Kazooie draws both 860 units away from a camera of their own, 87 above the middle,
// over everything else. Here they are as large on the screen but close to the scene's
// own camera, so that nothing of the scene comes in front of them.
constexpr float kNearer = 0.1F;
constexpr float kAway = 860.0F * kNearer;
constexpr float kUp = 87.0F * kNearer;
// The logo of both games is Tooie's model, whose tiles are 250 units wide to Kazooie's
// 100 (kazooie_title_logo.cpp).
constexpr float kLogoScale = 100.0F / 250.0F;
float g_name_scale = 1.0F;

bool g_made = false;
bool g_seen = false; // there is a view to put them in front of
Vector g_position;
Vector g_angles;

gpr address(uint32_t vram) { return static_cast<int32_t>(vram); }

void place(uint8_t* rdram, gpr actor) {
    const bool is_name = actor_id(rdram, actor) == layout_actor_id(kSigns[0]);
    const float pitch = g_angles.x * kDegrees;
    const float yaw = g_angles.y * kDegrees;
    const float level = -kAway * std::cos(pitch) + kUp * std::sin(pitch);
    set_position(rdram, actor,
                 {g_position.x + level * std::sin(yaw),
                  g_position.y + kAway * std::sin(pitch) + kUp * std::cos(pitch),
                  g_position.z + level * std::cos(yaw)});
    write_float(rdram, actor + actor::kPitch, g_angles.x);
    set_yaw(rdram, actor, g_angles.y);
    write_float(rdram, actor + actor::kScale,
                is_name ? kNearer * g_name_scale : kNearer);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    if (g_seen) place(rdram, ctx->r4);
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    if (!g_seen) return;
    const gpr actor = ctx->r4;
    const gpr list = ctx->r5;
    place(rdram, actor);
    Game(rdram, ctx).call(kDrawSolid, actor, list);
}

} // namespace

void register_title(uint16_t logo) {
    if (logo != 0) g_name_scale = kLogoScale;
    for (size_t i = 0; i < kSigns.size(); i++) {
        ActorDef def;
        def.kazooie_id = kSigns[i];
        def.marker = kPlainMarker;
        def.model = i == 0 && logo != 0 ? logo : tooie_asset(kModels[i]);
        def.update = update;
        def.draw = draw;
        def.flags_24 = kReachesFar | kDrawnLast;
        def.flags_3c = kUsualFlags | kNoContact;
        register_actor(def);
    }
}

void put_title_in_loop(uint8_t* rdram, uint32_t overlay_index, uint32_t code_base) {
    if (overlay_index != kListOverlay) return;
    for (uint32_t which = 0; which < kLists; which++) {
        const gpr list = address(code_base + kListOffset + which * kListSize * kListRowSize);
        using Row = std::array<uint8_t, kListRowSize>;
        std::array<Row, kListSize> rows;
        std::vector<Row> demos;
        const Row* title = nullptr;
        for (uint32_t i = 0; i < kListSize; i++) {
            const gpr from = list + i * kListRowSize;
            for (uint32_t k = 0; k < kListRowSize; k++) rows[i][k] = MEM_BU(k, from);
            if (MEM_HU(0, from) == kTooieTitle) title = &rows[i];
            else demos.push_back(rows[i]);
        }
        constexpr uint32_t kDemosEach = kListSize / kRounds - 2; // the rest are the titles
        if (title == nullptr || demos.size() != kDemosEach * kRounds) continue;

        // The game begins with Kazooie's title, before the first in the list.
        std::vector<Row> order;
        for (uint32_t round = 0; round < kRounds; round++) {
            order.push_back(*title);
            for (uint32_t i = 0; i < kDemosEach; i++) {
                Row demo = demos[round * kDemosEach + i];
                // Tooie shows its logo over what follows its title, and only there.
                demo[kRowFlags] = static_cast<uint8_t>((demo[kRowFlags] & ~kRowLogo) |
                                                       (i == 0 ? kRowLogo : 0));
                order.push_back(demo);
            }
            Row kazooie = *title;
            const uint32_t map = tooie_map(kLogosMap);
            kazooie[0] = static_cast<uint8_t>(map >> 8);
            kazooie[1] = static_cast<uint8_t>(map);
            order.push_back(kazooie);
        }
        for (uint32_t i = 0; i < kListSize; i++) {
            const gpr to = list + i * kListRowSize;
            for (uint32_t k = 0; k < kListRowSize; k++) {
                MEM_B(k, to) = static_cast<int8_t>(order[i][k]);
            }
        }
    }
}

uint32_t first_map(uint32_t map) {
    return map == kTooieTitle ? tooie_map(kLogosMap) : map;
}

bool title_on(uint8_t* rdram) {
    const uint32_t map = current_kazooie_map(rdram);
    return map == kLogosMap || map == kConcertMap;
}

void show_title_sign(Game& game, const Vector& position, const Vector& angles) {
    g_position = position;
    g_angles = angles;
    g_seen = true;
    if (g_made) return;
    g_made = true;
    for (const uint16_t sign : kSigns) {
        const uint16_t id = layout_actor_id(sign);
        if (id == 0) continue;
        game.set_vector(position.x, position.y, position.z);
        game.call(kSpawnObject, id, game.vector(), 0);
    }
}

void hide_title_sign() { g_seen = false; }

void forget_title_sign() {
    g_made = false;
    g_seen = false;
}

void go_on_from_title(uint8_t* rdram, recomp_context* ctx) {
    const recomp_context saved = *ctx;
    ctx->r4 = 0;
    _gsattract_entrypoint_5(rdram, ctx);
    *ctx = saved;
}

void open_files_from_title(uint8_t* rdram, recomp_context* ctx) {
    const recomp_context saved = *ctx;
    _gcfrontend_entrypoint_10(rdram, ctx);
    *ctx = saved;
}

} // namespace tooie::kazooie
