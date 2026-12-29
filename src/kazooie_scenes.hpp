#ifndef __TOOIE_KAZOOIE_SCENES_HPP__
#define __TOOIE_KAZOOIE_SCENES_HPP__

#include "recomp.h"

// Kazooie's cutscenes that have a map of their own: what follows each, and the
// view while one runs. The scenes themselves are Kazooie's code, in
// kazooie_enemies/decomp/cutscenes.
namespace tooie::kazooie {

// Whether the current map is one of those, where nobody plays.
bool cutscene_map(uint8_t* rdram);

// Skips the one that is on.
void skip_scene();

// Whether a scene in a room where one plays has the camera.
bool scene_running(uint8_t* rdram);

// Moves on to what comes next, and puts a scene's view in place of the camera's:
// `position` and `angles` are three floats each. Once a frame, where there is a
// player.
void update_scenes(uint8_t* rdram, recomp_context* ctx, gpr position, gpr angles);

// The same for a scene's room without a player. Once a frame, everywhere.
void update_empty_scene(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
