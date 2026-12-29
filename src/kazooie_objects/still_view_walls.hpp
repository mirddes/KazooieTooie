#pragma once

#include "lair_game.hpp"

// Where Tooie should take the picture from for one of Kazooie's still cameras.
namespace tooie::kazooie {

// Usually exactly where the camera stands. Some stand behind a wall that Kazooie
// doesn't draw from that side; Tooie does, so those move along their own line of
// sight until they are past it. `turned` is pitch, yaw and roll in degrees.
Vector clear_of_walls(uint8_t* rdram, recomp_context* ctx, const Vector& camera,
                      const Vector& turned);

} // namespace tooie::kazooie
