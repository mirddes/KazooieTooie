#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

#include "kazooie_dialog.hpp"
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
//
// The tunnels between the lair's rooms have no wall at their far end, so there
// the edge of the floor counts as one.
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
constexpr uint32_t kCameraFirstPerson = 0x71; // u8
constexpr uint32_t kCameraInScript = 0x72;    // u8, something else places it
// The modes of the cameras that a map places itself.
constexpr int32_t kFixedMode = 0x6;
constexpr int32_t kRailMode = 0xD;

constexpr uint32_t kVectors = 0x28; // keeps the stack on 8 bytes

constexpr float kLookHeight = 100.0F;
constexpr float kFromWall = 50.0F;
constexpr float kNearest = 150.0F;    // to Banjo, as in Kazooie
constexpr float kDeepest = 4000.0F;   // how far down a room's floor can be
constexpr int kHalvings = 14;         // to find the edge of the floor
constexpr uint32_t kArriving = 30;    // updates after entering a map
constexpr uint32_t kOutsideFor = 15;  // updates before a camera region ends
constexpr uint32_t kBlockedFor = 45;  // updates before stepping in otherwise

// For a camera that a wall hides Banjo from, whatever put it there.
constexpr uint32_t kHiddenFor = 15; // updates before the picture steps in
constexpr uint32_t kSeenFor = 10;   // and before it goes back to the camera
constexpr int kMostWalls = 4;       // looked at on the way to him
constexpr float kPastWall = 5.0F;
constexpr float kGoodDistance = 500.0F; // from him, for the picture's own place
constexpr float kFairDistance = 300.0F;
constexpr float kInPicture = 0.5F; // cosine of 60 degrees, past a wide picture's edge
constexpr float kRise = 0.25F; // for each step away from him
constexpr float kRadians = std::numbers::pi_v<float> / 180.0F;

struct State {
    uint32_t map = 0;
    uint32_t updates = 0;
    uint32_t blocked = 0;
    uint32_t outside = 0; // of the camera region that is still on, in a row
    uint32_t outside_at = 0; // the camera update it was last counted in
    bool past_floor = false; // the camera has been past the room's floor
    Vector at; // the camera, one frame ago at most
    uint32_t hidden = 0; // updates in a row that a wall has hidden Banjo
    uint32_t seen = 0;   // and that none has, while the picture is taken from inside
    bool inside = false;
    float side = 0.0F; // of Banjo that it is taken from, in radians
} g_state;

uint32_t g_shown = 0; // the camera's updates, in every mode

Vector read_vector(uint8_t* rdram, gpr at) {
    return {read_float(rdram, at), read_float(rdram, at + 4), read_float(rdram, at + 8)};
}

void write_vector(uint8_t* rdram, gpr at, const Vector& value) {
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}

// Gruntilda's lair, where every room has a floor under all of it. Kazooie's maps
// 0x69 to 0x7A, 0x80 (the way to Grunty's quiz) and 0x93 (Dingpot).
bool in_lair(uint32_t map) {
    const uint32_t kazooie = kazooie_map(map);
    return (kazooie >= 0x69 && kazooie <= 0x7A) || kazooie == 0x80 || kazooie == 0x93;
}

// `room` has three vectors. Water counts too, so nothing is ignored.
bool floor_below(Game& game, uint8_t* rdram, gpr room, const Vector& point) {
    const gpr to = room + 0xC;
    write_vector(rdram, room, point);
    write_vector(rdram, to, {point.x, point.y - kDeepest, point.z});
    game.call(kFindWall, room, to, room + 0x18, 0);
    return game.result() != 0;
}

// Stops the camera at the open end of a tunnel.
void keep_over_floor(uint8_t* rdram, recomp_context* ctx, gpr camera, gpr room,
                     uint32_t map) {
    Game game(rdram, ctx);
    const Vector at = read_vector(rdram, camera + kCameraPosition);
    if (floor_below(game, rdram, room, at)) return;
    game.call(kPlayerPosition, static_cast<uint32_t>(MEM_W(kCameraPlayer, camera)), room);
    Vector player = read_vector(rdram, room);
    player.y += kLookHeight;
    if (!floor_below(game, rdram, room, player)) return;
    const Vector step{at.x - player.x, at.y - player.y, at.z - player.z};
    const float length = std::sqrt(step.x * step.x + step.y * step.y + step.z * step.z);
    if (length <= kNearest) return;
    // Past a wall there can be other rooms, with a floor of their own.
    write_vector(rdram, room, player);
    write_vector(rdram, room + 0xC, at);
    game.call(kFindWall, room, room + 0xC, room + 0x18, kCameraIgnores);
    if (game.result() != 0) {
        const Vector hit = read_vector(rdram, room + 0xC);
        const float back = kFromWall / length;
        write_vector(rdram, room, {hit.x - step.x * back, hit.y - step.y * back,
                                   hit.z - step.z * back});
        game.call(kMoveCamera, camera, room);
        return;
    }
    const auto along = [&](float part) {
        return Vector{player.x + step.x * part, player.y + step.y * part,
                      player.z + step.z * part};
    };
    float inside = 0.0F; // parts of the way to the camera
    float outside = 1.0F;
    for (int i = 0; i < kHalvings; i++) {
        const float middle = (inside + outside) / 2;
        (floor_below(game, rdram, room, along(middle)) ? inside : outside) = middle;
    }
    const float distance = std::max(inside * length - kFromWall, kNearest);
    write_vector(rdram, room, along(distance / length));
    game.call(kMoveCamera, camera, room);
    if (g_state.past_floor) return;
    g_state.past_floor = true;
    std::fprintf(stderr, "[kazooie] camera stopped at the end of the floor in map 0x%X, "
                         "%.0f from the player instead of %.0f\n", map, distance, length);
}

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

// Whether a wall is in front of Banjo in the picture. One seen from its back isn't
// drawn, and some of Kazooie's cameras look into a room that way.
bool wall_hides(Game& game, uint8_t* rdram, gpr room, const Vector& camera,
                const Vector& player) {
    const Vector way{player.x - camera.x, player.y - camera.y, player.z - camera.z};
    const float length = std::hypot(way.x, way.y, way.z);
    if (length < 2 * kFromWall) return false;
    Vector from = camera;
    for (int wall = 0; wall < kMostWalls; wall++) {
        write_vector(rdram, room, from);
        write_vector(rdram, room + 0xC, player);
        game.call(kFindWall, room, room + 0xC, room + 0x18, kCameraIgnores);
        if (game.result() == 0) return false;
        const Vector normal = read_vector(rdram, room + 0x18);
        if (normal.x * way.x + normal.y * way.y + normal.z * way.z < 0.0F) return true;
        const Vector hit = read_vector(rdram, room + 0xC);
        const float on = kPastWall / length;
        from = {hit.x + way.x * on, hit.y + way.y * on, hit.z + way.z * on};
    }
    return false;
}

// Whether a camera with these angles, in degrees, is turned away from Banjo.
bool faces_away(const Vector& camera, const Vector& angles, const Vector& player) {
    const Vector way{player.x - camera.x, player.y - camera.y, player.z - camera.z};
    const float length = std::hypot(way.x, way.y, way.z);
    if (length < 2 * kFromWall) return false;
    const float pitch = angles.x * kRadians;
    const float yaw = angles.y * kRadians;
    const float ahead = way.y * std::sin(pitch) -
                        (way.x * std::sin(yaw) + way.z * std::cos(yaw)) * std::cos(pitch);
    return ahead < length * kInPicture;
}

// How far from Banjo there is room for the camera on that side of him.
float room_beside(Game& game, uint8_t* rdram, gpr room, const Vector& player,
                  float side) {
    const Vector way{std::sin(side), kRise, std::cos(side)};
    const float reach = kGoodDistance + kFromWall;
    write_vector(rdram, room, player);
    write_vector(rdram, room + 0xC, {player.x + way.x * reach, player.y + way.y * reach,
                                     player.z + way.z * reach});
    game.call(kFindWall, room, room + 0xC, room + 0x18, kCameraIgnores);
    if (game.result() == 0) return kGoodDistance;
    const Vector hit = read_vector(rdram, room + 0xC);
    return std::hypot(hit.x - player.x, hit.z - player.z) - kFromWall;
}

// The side nearest to the camera's with enough room, or else the one with most.
float best_side(Game& game, uint8_t* rdram, gpr room, const Vector& player,
                float camera_side) {
    constexpr std::array<float, 8> kTurns = {0, 45, -45, 90, -90, 135, -135, 180};
    float best = camera_side;
    float most = 0.0F;
    for (const float turn : kTurns) {
        const float side = camera_side + turn * kRadians;
        const float space = room_beside(game, rdram, room, player, side);
        if (space >= kFairDistance) return side;
        if (space > most) {
            most = space;
            best = side;
        }
    }
    return best;
}

// In the lair, when a wall has hidden Banjo for a while, or the camera has been turned
// away from him, takes the picture from his
// side of it, looking at him. The camera itself is left where it is, so the picture
// goes back to it as soon as it sees him again.
void show_player_again(uint8_t* rdram, recomp_context* ctx, gpr camera, gpr shown,
                       gpr angles, uint32_t map) {
    if (!in_lair(map)) return;
    if (map != g_state.map) g_state = {map};
    if (MEM_BU(kCameraFirstPerson, camera) != 0 || MEM_BU(kCameraInScript, camera) != 0 ||
        !player_in_room(rdram)) {
        g_state.hidden = 0;
        g_state.inside = false;
        return;
    }
    StackRoom space(ctx);
    Game game(rdram, ctx);
    const gpr room = space.vector(0); // three vectors, one after the other
    game.call(kPlayerPosition, static_cast<uint32_t>(MEM_W(kCameraPlayer, camera)), room);
    Vector player = read_vector(rdram, room);
    player.y += kLookHeight;
    const Vector at = read_vector(rdram, shown);
    const Vector facing = read_vector(rdram, angles);
    const bool away = faces_away(at, facing, player);
    if (away || wall_hides(game, rdram, room, at, player)) {
        g_state.hidden++;
        g_state.seen = 0;
    } else {
        g_state.hidden = 0;
        g_state.seen++;
    }
    const float camera_side = std::atan2(at.x - player.x, at.z - player.z);
    if (!g_state.inside) {
        if (g_state.hidden < kHiddenFor) return;
        g_state.inside = true;
        g_state.side = best_side(game, rdram, room, player, camera_side);
        std::fprintf(stderr, "[kazooie] %s the player in map 0x%X: camera mode 0x%X at "
                             "%.0f, %.0f, %.0f, angles %.0f, %.0f, player at %.0f, %.0f, "
                             "%.0f, conversation 0x%X\n",
                     away ? "the camera faced away from" : "a wall hid", map,
                     MEM_W(kCameraMode, camera), at.x, at.y, at.z, facing.x, facing.y,
                     player.x, player.y - kLookHeight, player.z,
                     static_cast<uint32_t>(current_conversation(game)));
    } else if (g_state.seen >= kSeenFor) {
        g_state.inside = false;
        return;
    }
    float distance = room_beside(game, rdram, room, player, g_state.side);
    if (distance < kNearest) {
        g_state.side = best_side(game, rdram, room, player, camera_side);
        distance = room_beside(game, rdram, room, player, g_state.side);
    }
    distance = std::max(distance, kFromWall);
    write_vector(rdram, shown, {player.x + std::sin(g_state.side) * distance,
                                player.y + kRise * distance,
                                player.z + std::cos(g_state.side) * distance});
    const auto turn = [](float angle) {
        const float degrees = std::fmod(angle / kRadians, 360.0F);
        return degrees < 0.0F ? degrees + 360.0F : degrees;
    };
    write_vector(rdram, angles, {turn(-std::atan(kRise)), turn(g_state.side), 0.0F});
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
    if (in_lair(map)) keep_over_floor(rdram, ctx, camera, from, map);
    bring_inside(rdram, ctx, camera, from, map);
    ctx->r29 = from + kVectors;
}

// After the camera's update in every mode; `shown` is where the picture is taken
// from, a copy that Tooie doesn't read back.
void camera_updated(uint8_t* rdram, recomp_context* ctx, gpr camera, gpr shown,
                    gpr angles) {
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (kazooie_map(map) == 0) return;
    show_player_again(rdram, ctx, camera, shown, angles, map);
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
    tooie::kazooie::camera_updated(rdram, ctx, ctx->r16, ctx->r29 + 0x34, ctx->r29 + 0x28);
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
