#include <cstdint>

#include "../kazooie_actors.hpp"
#include "tooies_mountain.hpp"

// Tooie's three flying enemies over Spiral Mountain. Tooie stops drawing them 2500
// units away and darkens them over the last 700, so they were black from the air and
// never seen from the ground. In this map they are drawn from anywhere.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint16_t kFlier = 0x134; // chdiggerfly
// Tooie takes 30000 to mean that the size of the model decides.
constexpr float kFar = 25000.0F;

} // namespace
} // namespace tooie::kazooie

// In func_80101970: $v0 is what defines the actor, $f12 how far away it is drawn.
extern "C" void tooie_kz_draw_distance(uint8_t* rdram, recomp_context* ctx) {
    using namespace tooie::kazooie;
    if (MEM_HU(2, ctx->r2) != kFlier) return;
    if (MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap))) != kTooiesMountain) return;
    ctx->f12.fl = kFar;
}
