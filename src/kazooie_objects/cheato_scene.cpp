#include "cheato_scene.hpp"

#include <cmath>
#include <cstdio>
#include <numbers>

#include "tooie_kazooie.h"

// When a Cheato page is found, Tooie cuts to Cheato in Gruntilda's lair, who
// says a few words, and then goes back. The scene plays camera 1 of the lair's
// layout. Kazooie's lobby has no such camera, so the view stayed at the middle of
// the floor and faced away from him.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kCurrentMap = 0x80132DC2; // u16
constexpr uint32_t kLairMap = 0xAD;

// The state of Tooie's cuts to another map (the glcutDll overlay).
constexpr uint32_t kCutMap = 0x801275E8;    // s16
constexpr uint32_t kCutReason = 0x801275EC; // s16, 0 when no cut is on
constexpr int32_t kPageFound = 1;           // set by chcheatopage

struct Point {
    float x, y, z;
};
// Across the room from his corner, on the way from the entrance to the painting.
// Tooie had him at (600, 0, -17). Seen from there he doesn't fit in the picture.
// From here Jamjars' silo (lair_silo.cpp) is in the picture too, and not before him.
constexpr Point kEye{-250.0F, 230.0F, -350.0F};
constexpr Point kCheato{615.0F, 130.0F, 503.0F}; // as in kazooie_layout.cpp
// To the right of him, so that the way in from Spiral Mountain is in the
// picture too, by its right edge.
constexpr float kTurnRight = 15.0F;

bool page_scene(uint8_t* rdram) {
    const auto half = [&](uint32_t at) {
        return MEM_H(0, static_cast<gpr>(static_cast<int32_t>(at)));
    };
    return half(kCutReason) == kPageFound && half(kCutMap) == kLairMap &&
           half(kCurrentMap) == kLairMap;
}

} // namespace

void update_cheato_scene(uint8_t* rdram, gpr position, gpr angles) {
    static bool showing = false;
    // The cut is over before the screen has gone dark, so the view stays until
    // the map changes.
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    const bool shown = page_scene(rdram) || (showing && map == kLairMap);
    if (shown && !showing) {
        std::fprintf(stderr, "[kazooie] Cheato's page scene: own view\n");
    }
    showing = shown;
    if (!showing) return;

    constexpr float kDegrees = 180.0F / std::numbers::pi_v<float>;
    const float x = kCheato.x - kEye.x;
    const float y = kCheato.y - kEye.y;
    const float z = kCheato.z - kEye.z;
    // A camera with no turn looks along -z.
    const float yaw = std::atan2(-x, -z) * kDegrees - kTurnRight;
    const float pitch = std::atan2(y, std::hypot(x, z)) * kDegrees;
    const auto turn = [](float angle) { return angle < 0 ? angle + 360 : angle; };
    write_float(rdram, position, kEye.x);
    write_float(rdram, position + 4, kEye.y);
    write_float(rdram, position + 8, kEye.z);
    write_float(rdram, angles, turn(pitch));
    write_float(rdram, angles + 4, turn(yaw));
    write_float(rdram, angles + 8, 0.0F);
}

} // namespace tooie::kazooie

// The name of a room comes up when it is entered. Not over Cheato's words.
extern "C" int tooie_kz_no_room_name(uint8_t* rdram, recomp_context*) {
    return tooie::kazooie::page_scene(rdram);
}
