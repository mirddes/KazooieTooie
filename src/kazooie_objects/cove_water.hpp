#ifndef __TOOIE_KAZOOIE_COVE_WATER_HPP__
#define __TOOIE_KAZOOIE_COVE_WATER_HPP__

#include "recomp.h"

namespace tooie::kazooie {

void register_leaky();

// Every frame, with the camera's place and angles, as update_scenes.
void update_cove_water(uint8_t* rdram, recomp_context* ctx, gpr position, gpr angles);

} // namespace tooie::kazooie

#endif
