#ifndef __TOOIE_KAZOOIE_CHEATO_SCENE_HPP__
#define __TOOIE_KAZOOIE_CHEATO_SCENE_HPP__

#include "game_call.hpp"

namespace tooie::kazooie {

// While Cheato speaks about a page that has just been found, puts a view of him in
// place of the camera's: `position` and `angles` are three floats each. Once a
// frame, for the game's camera.
void update_cheato_scene(uint8_t* rdram, gpr position, gpr angles);

} // namespace tooie::kazooie

#endif
