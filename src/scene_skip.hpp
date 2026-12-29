#ifndef __TOOIE_SCENE_SKIP_HPP__
#define __TOOIE_SCENE_SKIP_HPP__

#include <cstdint>

#include "recomp.h"

// Skips the scenes and conversations that have no skip of their own, in both games.
//
// Nothing is left out: the game itself runs on to the end of the scene, many steps for
// every picture that is shown, with the screen dark and the sound down. So whatever a
// scene gives, sets or opens comes from the game's own code, in its own order. A
// question stops it, and so does the player getting control back.
//
// cutscene_skip.cpp has the hold of Start and the honeycomb, and starts this.
namespace tooie::scene_skip {

// Whether something is on now that can be skipped this way. Once a frame.
bool possible(uint8_t* rdram, recomp_context* ctx);
void start(uint8_t* rdram, recomp_context* ctx);

// Start doesn't count again until it is let go: the hold is over, or what it was for is,
// and it would open the pause menu.
void ignore_start();

// While it runs, and how dark the screen is: 0 to 1.
bool running();
float darkness();

} // namespace tooie::scene_skip

// Whether the game is in one of the steps between two pictures. No sound begins in them:
// they'd come by the hundred, and all at once.
bool tooie_scene_skip_stepping();

// Asked before a sound that plays is changed (pitch, volume, reverb and pan, from 0) or
// stopped. True between two pictures if that has to wait or has been done: the game's list
// of such orders is short, and one that doesn't fit is lost. Then a sound never stops, and
// the next change of rooms waits for it for ever.
bool tooie_scene_skip_holds_change(uint32_t sound, int what, uint32_t value);
bool tooie_scene_skip_holds_stop(uint32_t sound);

// The volume of everything, 0 to 1. Called for each buffer of sound, from its thread.
float tooie_scene_skip_volume();

#endif
