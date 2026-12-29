#include "kazooie_title.hpp"

#include <array>
#include <cmath>
#include <cstdio>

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

// Tooie's list of what to show, in gsattract: {map, entrance, flags, ...}. Its title
// is every fourth, after three rooms played by themselves.
constexpr uint32_t kListOverlay = 731;
constexpr uint32_t kListOffset = 0x3D0;
constexpr uint32_t kListSize = 32;
constexpr uint32_t kListRowSize = 6;
constexpr uint32_t kTooieTitle = 0x18B;

constexpr std::array<uint16_t, 2> kSigns = {0x1DC, 0x1DD}; // the name, the copyright
constexpr std::array<uint16_t, 2> kModels = {0x54D, 0x54E};

// Kazooie draws both 860 units away from a camera of their own, 87 above the middle,
// over everything else. Here they are as large on the screen but close to the scene's
// own camera, so that nothing of the scene comes in front of them.
constexpr float kNearer = 0.1F;
constexpr float kAway = 860.0F * kNearer;
constexpr float kUp = 87.0F * kNearer;

bool g_made = false;
bool g_seen = false; // there is a view to put them in front of
Vector g_position;
Vector g_angles;

gpr address(uint32_t vram) { return static_cast<int32_t>(vram); }

void place(uint8_t* rdram, gpr actor) {
    const float pitch = g_angles.x * kDegrees;
    const float yaw = g_angles.y * kDegrees;
    const float level = -kAway * std::cos(pitch) + kUp * std::sin(pitch);
    set_position(rdram, actor,
                 {g_position.x + level * std::sin(yaw),
                  g_position.y + kAway * std::sin(pitch) + kUp * std::cos(pitch),
                  g_position.z + level * std::cos(yaw)});
    write_float(rdram, actor + actor::kPitch, g_angles.x);
    set_yaw(rdram, actor, g_angles.y);
    write_float(rdram, actor + actor::kScale, kNearer);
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

void register_title() {
    for (size_t i = 0; i < kSigns.size(); i++) {
        ActorDef def;
        def.kazooie_id = kSigns[i];
        def.marker = kPlainMarker;
        def.model = tooie_asset(kModels[i]);
        def.update = update;
        def.draw = draw;
        def.flags_24 = kReachesFar | kDrawnLast;
        def.flags_3c = kUsualFlags | kNoContact;
        register_actor(def);
    }
}

void put_title_in_loop(uint8_t* rdram, uint32_t overlay_index, uint32_t code_base) {
    if (overlay_index != kListOverlay) return;
    const gpr list = address(code_base + kListOffset);
    uint32_t titles = 0;
    for (uint32_t i = 0; i < kListSize; i++) {
        const gpr row = list + i * kListRowSize;
        if (MEM_HU(0, row) != kTooieTitle) continue;
        // The game begins with its own title, before the first in the list.
        if (titles++ % 2 == 0) MEM_H(0, row) = static_cast<int16_t>(tooie_map(kLogosMap));
    }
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
