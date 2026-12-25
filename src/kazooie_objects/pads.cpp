#include "pads.hpp"

#include "lair.hpp"
#include "../kazooie_actors.hpp"

// Tooie has both of Kazooie's pads, and its player treats them as Kazooie's
// does, so its own are used. The lair's shock spring pad moves (lair_switches.cpp).
// Its flight pad should only come for a while after a switch, but is always there.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kShockSpringPads[] = {0x00B};
constexpr uint16_t kFlightPads[] = {0x0E4, 0x247};
constexpr uint16_t kTooieShockSpringPad = 0x210;
constexpr uint16_t kTooieFlightPad = 0x234;

} // namespace

void register_pads() {
    register_circling_pad();
    for (const uint16_t pad : kShockSpringPads) alias_actor(pad, kTooieShockSpringPad);
    for (const uint16_t pad : kFlightPads) alias_actor(pad, kTooieFlightPad);
}

} // namespace tooie::kazooie
