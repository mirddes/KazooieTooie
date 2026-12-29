#include "still_view_walls.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>

#include "../kazooie_actors.hpp"

namespace tooie::kazooie {
namespace {

// (from, to, normal, ignored); moves `to` to the first thing the line meets. The
// normal is that of the side which is drawn, or, for what has two sides, of the one
// that `from` is on.
constexpr uint32_t kLineMeetsMap = 0x800BEF00;
constexpr uint32_t kIgnored = 0x004A0021;
constexpr float kHead = 100.0F;
constexpr float kPastWall = 60.0F;
// A wall further along than this is beside the player, and nothing to do with where
// the camera stands. Going past it would leave the player out of the picture.
constexpr float kNearCamera = 0.5F; // of the way to the player
constexpr int kMostWalls = 4;
constexpr float kRadians = std::numbers::pi_v<float> / 180.0F;

Vector minus(const Vector& a, const Vector& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vector along(const Vector& from, const Vector& way, float distance) {
    return {from.x + way.x * distance, from.y + way.y * distance,
            from.z + way.z * distance};
}
float dot(const Vector& a, const Vector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void write(uint8_t* rdram, gpr at, const Vector& value) {
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}
Vector read(uint8_t* rdram, gpr at) {
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

} // namespace

Vector clear_of_walls(uint8_t* rdram, recomp_context* ctx, const Vector& camera,
                      const Vector& turned) {
    StackRoom room(ctx);
    Game game(rdram, ctx);
    const gpr start = room.vector(0);
    const gpr end = room.vector(1);
    const gpr normal = room.vector(2);
    Vector player = player_position(game, rdram);
    player.y += kHead;
    const float pitch = turned.x * kRadians;
    const float yaw = turned.y * kRadians;
    const Vector sight{-std::sin(yaw) * std::cos(pitch), std::sin(pitch),
                       -std::cos(yaw) * std::cos(pitch)};
    const float most = dot(minus(player, camera), sight) * kNearCamera;

    float forward = 0.0F;
    for (int wall = 0; wall < kMostWalls; wall++) {
        const Vector from = along(camera, sight, forward);
        write(rdram, start, from);
        write(rdram, end, player);
        write(rdram, normal, {});
        game.call(kLineMeetsMap, start, end, normal, kIgnored);
        if (game.result() == 0) break;
        const Vector meets = read(rdram, end);
        // Its drawn side faces the camera: Kazooie shows it too, and so do we.
        if (dot(read(rdram, normal), minus(player, from)) <= 0.0F) break;
        const float next = dot(minus(meets, camera), sight) + kPastWall;
        if (next <= forward || next > most) break;
        forward = next;
    }
    std::fprintf(stderr, "[kazooie] still camera at %.0f, %.0f, %.0f, player at "
                         "%.0f, %.0f, %.0f, moved %.0f past a wall\n",
                 camera.x, camera.y, camera.z, player.x, player.y - kHead, player.z,
                 forward);
    return along(camera, sight, forward);
}

} // namespace tooie::kazooie
