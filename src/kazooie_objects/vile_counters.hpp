#ifndef __TOOIE_KAZOOIE_VILE_COUNTERS_HPP__
#define __TOOIE_KAZOOIE_VILE_COUNTERS_HPP__

#include <cstdint>
#include <span>

#include "recomp.h"

// The time and the two scores of Mr. Vile's game in Bubblegloop Swamp. What they
// say is counted in ../kazooie_enemies/port/vile_shim.c.
namespace tooie::kazooie {

// Reads the pictures from Kazooie's ROM.
void start_vile_counters(std::span<const uint8_t> rom);

// Does nothing outside Mr. Vile's room.
void draw_vile_counters(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
