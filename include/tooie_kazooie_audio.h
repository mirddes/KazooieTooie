#ifndef __TOOIE_KAZOOIE_AUDIO_H__
#define __TOOIE_KAZOOIE_AUDIO_H__

// Hooks for Kazooie's music and sounds, called from the recompiled game.
// See src/kazooie_audio.cpp.
#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

void tooie_kazooie_theme(uint8_t* rdram, recomp_context* ctx);
void tooie_kazooie_water(uint8_t* rdram, recomp_context* ctx);

// These take the place of the function they are on when they return 1.
int tooie_kazooie_sound_loops(uint8_t* rdram, recomp_context* ctx);
int tooie_kazooie_sound_start(uint8_t* rdram, recomp_context* ctx);
int tooie_kazooie_sound_change(uint8_t* rdram, recomp_context* ctx, int what);
int tooie_kazooie_sound_stop(uint8_t* rdram, recomp_context* ctx);
int tooie_kazooie_sound_state(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
