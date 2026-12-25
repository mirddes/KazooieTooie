#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "kazooie_import.hpp"
#include "kazooie_objects/game_call.hpp"
#include "kazooie_objects/lair_game.hpp"
#include "tooie_kazooie.h"

// Keeps the camera on Banjo's side of the walls in Kazooie's maps.
//
// Tooie puts the camera behind Banjo when he arrives and then only stops it
// from moving through walls, so where Kazooie has an entrance close to one the
// camera starts outside and stays there. Kazooie looks for a wall between the
// two (func_802BC640 in src/core2/nc/dynamicCamera.c in the Banjo-Kazooie
// decompilation, github.com/n64decomp/banjo-kazooie, CC0), and so does this.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kPlayerPosition = 0x800F5A00; // (player, float[3])
constexpr uint32_t kFindWall = 0x800BEF00; // (from, to, normal, ignored); moves `to`
constexpr uint32_t kMoveCamera = 0x80110770; // (camera, position)
constexpr uint32_t kCameraIgnores = 0x820020; // as in Tooie's own camera
constexpr uint32_t kCameraOf = 0x800A4CA8; // (player)
constexpr uint32_t kPlayerRegion = 0x2C; // then at 8 its number, or -1
constexpr uint32_t kCameraPlayer = 0x68;
constexpr uint32_t kCameraMode = 0x6C;
constexpr uint32_t kCameraPosition = 0x74;
// The modes of the cameras that a map places itself.
constexpr int32_t kFixedMode = 0x6;
constexpr int32_t kRailMode = 0xD;

constexpr uint32_t kVectors = 0x28; // keeps the stack on 8 bytes

constexpr float kLookHeight = 100.0F;
constexpr float kFromWall = 50.0F;
constexpr uint32_t kArriving = 30;    // updates after entering a map
constexpr uint32_t kOutsideFor = 15;  // updates before a camera region ends
constexpr uint32_t kBlockedFor = 45;  // updates before stepping in otherwise

struct State {
    uint32_t map = 0;
    uint32_t updates = 0;
    uint32_t blocked = 0;
    uint32_t outside = 0; // of the camera region that is still on, in a row
    uint32_t outside_at = 0; // the camera update it was last counted in
    Vector at; // the camera, one frame ago at most
} g_state;

uint32_t g_shown = 0; // the camera's updates, in every mode

void bring_inside(uint8_t* rdram, recomp_context* ctx, gpr camera, gpr from,
                  uint32_t map) {
    Game game(rdram, ctx);
    const gpr to = from + 0xC;
    const gpr normal = from + 0x18;
    game.call(kPlayerPosition, static_cast<uint32_t>(MEM_W(kCameraPlayer, camera)), from);
    write_float(rdram, from + 4, read_float(rdram, from + 4) + kLookHeight);
    float step[3];
    float length = 0.0F;
    for (int axis = 0; axis < 3; axis++) {
        const float at = read_float(rdram, camera + kCameraPosition + axis * 4);
        step[axis] = at - read_float(rdram, from + axis * 4);
        length += step[axis] * step[axis];
        write_float(rdram, to + axis * 4, at);
    }
    length = std::sqrt(length);
    if (length < 2 * kFromWall) return;

    game.call(kFindWall, from, to, normal, kCameraIgnores);
    if (game.result() == 0) {
        // Slowly, because corners and stairs come between now and then.
        g_state.blocked -= std::min(g_state.blocked, 2u);
        return;
    }
    g_state.blocked++;
    if (g_state.updates > kArriving && g_state.blocked < kBlockedFor) return;
    g_state.blocked = 0;
    for (int axis = 0; axis < 3; axis++) {
        write_float(rdram, to + axis * 4,
                    read_float(rdram, to + axis * 4) - step[axis] / length * kFromWall);
    }
    game.call(kMoveCamera, camera, to);
    std::fprintf(stderr, "[kazooie] camera brought back inside map 0x%X\n", map);
}

Vector read_vector(uint8_t* rdram, gpr at) {
    return {read_float(rdram, at), read_float(rdram, at + 4), read_float(rdram, at + 8)};
}

void write_vector(uint8_t* rdram, gpr at, const Vector& value) {
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}

} // namespace

bool camera_sees(Game& game, uint8_t* rdram, StackRoom& room, const Vector& point) {
    if (g_state.updates == 0) return true; // no camera yet in this map
    const gpr from = room.vector(0);
    const gpr to = room.vector(1);
    write_vector(rdram, from, g_state.at);
    write_vector(rdram, to, point);
    game.call(kFindWall, from, to, room.vector(2), kCameraIgnores);
    return game.result() == 0;
}

void keep_camera_inside(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (map != g_state.map) g_state = {map};
    if (kazooie_map(map) == 0) return;
    g_state.updates++;

    const gpr camera = ctx->r4;
    g_state.at = read_vector(rdram, camera + kCameraPosition);
    const int32_t mode = MEM_W(kCameraMode, camera);
    if (mode == kFixedMode || mode == kRailMode) return;
    const gpr from = ctx->r29 - kVectors; // three vectors of our own on the stack
    ctx->r29 = from;
    bring_inside(rdram, ctx, camera, from, map);
    ctx->r29 = from + kVectors;
}

// After the camera's update in every mode; `shown` is where the picture is taken
// from, a copy that Tooie doesn't read back.
void camera_updated(uint8_t* rdram, recomp_context* ctx, gpr camera, gpr shown) {
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (kazooie_map(map) == 0) return;
    static const bool listed = std::getenv("KT_LISTCAMERA") != nullptr; // for tests
    g_shown++;
    if (listed && g_shown % 10 == 0) {
        StackRoom room(ctx);
        Game game(rdram, ctx);
        game.call(kPlayerPosition, static_cast<uint32_t>(MEM_W(kCameraPlayer, camera)),
                  room.vector(0));
        const Vector player = read_vector(rdram, room.vector(0));
        const Vector at = read_vector(rdram, shown);
        std::fprintf(stderr, "[kazooie] camera mode 0x%X at %.0f, %.0f, %.0f, player at "
                             "%.0f, %.0f, %.0f\n", MEM_W(kCameraMode, camera), at.x, at.y,
                     at.z, player.x, player.y, player.z);
    }
}

// When Banjo is in no camera region, Tooie keeps the last one for as long as the
// camera itself is in it. Kazooie puts some cameras inside their own regions, and
// those stayed behind, looking at him through floors and walls. So the region
// ends when its camera no longer sees him, or when he has been out for a while.
bool leaves_region(uint8_t* rdram, recomp_context* ctx, gpr player) {
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (kazooie_map(map) == 0) return false;
    const gpr region = MEM_W(kPlayerRegion, player);
    if (MEM_W(8, region) == -1) return false;
    StackRoom room(ctx);
    Game game(rdram, ctx);
    game.call(kCameraOf, player);
    const gpr camera = static_cast<gpr>(static_cast<int32_t>(game.result()));
    if (camera == 0) return false;
    const gpr from = room.vector(0);
    const gpr to = room.vector(1);
    game.call(kPlayerPosition, static_cast<uint32_t>(MEM_W(kCameraPlayer, camera)), from);
    write_float(rdram, from + 4, read_float(rdram, from + 4) + kLookHeight);
    write_vector(rdram, to, read_vector(rdram, camera + kCameraPosition));
    game.call(kFindWall, from, to, room.vector(2), kCameraIgnores);
    if (g_shown != g_state.outside_at + 1) g_state.outside = 0; // he was back in it
    g_state.outside_at = g_shown;
    g_state.outside++;
    if (game.result() == 0 && g_state.outside < kOutsideFor) return false;
    std::fprintf(stderr, "[kazooie] left camera region %d of map 0x%X\n",
                 MEM_W(8, region), map);
    if (map == g_state.map) { // bring the camera to him at once, as on arriving
        g_state.updates = 1;
        g_state.blocked = 0;
    }
    return true;
}

} // namespace tooie::kazooie

extern "C" int tooie_kz_leaves_region(uint8_t* rdram, recomp_context* ctx) {
    return tooie::kazooie::leaves_region(rdram, ctx, ctx->r16);
}

extern "C" void tooie_kz_camera_shown(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::camera_updated(rdram, ctx, ctx->r16, ctx->r29 + 0x34);
}

// With a number below Tooie's first map they do nothing. Past the table they
// wrote over the game's own memory, and freed what they found there.
extern "C" void tooie_kz_kept_map(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (tooie::kazooie::kazooie_map(static_cast<uint32_t>(ctx->r4)) != 0 &&
        static_cast<uint32_t>(ctx->r4) >= 0x2900) {
        ctx->r4 = 0;
    }
}

extern "C" void tooie_kz_camera(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::keep_camera_inside(rdram, ctx);
}
