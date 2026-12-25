#ifndef __TOOIE_KAZOOIE_MUMBO_HPP__
#define __TOOIE_KAZOOIE_MUMBO_HPP__

#include <cstdint>
#include <span>

#include "recomp.h"

// Mumbo in his skulls, the signs with his prices, and the places in the lair
// where his magic runs out.
namespace tooie::kazooie {

// Registers Mumbo and his signs. Call where the other objects are registered.
void register_mumbo();

// Mumbo's magic does not reach the whole lair. The places are in the maps'
// layouts: give each map's, unpacked, when the ROM is read.
bool add_magic_places(uint32_t kazooie_map, std::span<const uint8_t> layout);

// Every frame, for the player whose number this is.
void update_magic(uint8_t* rdram, recomp_context* ctx, uint32_t player);

} // namespace tooie::kazooie

#endif
