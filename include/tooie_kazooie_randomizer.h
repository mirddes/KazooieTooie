#ifndef __TOOIE_KAZOOIE_RANDOMIZER_H__
#define __TOOIE_KAZOOIE_RANDOMIZER_H__

// Called from the `[[patches.hook]]` entries for the randomizer
// (src/kazooie_randomizer/hooks.cpp). Included by generated C, so valid C only. In a
// file that wasn't begun with it each of these does nothing and returns 0.

#include <stdint.h>

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// At the entry of func_800D0BD4, which collects number a0 of kind a1.
void tooie_kz_random_collect(uint8_t* rdram, recomp_context* ctx);
// At the entry of func_800D035C, which counts what has been collected of kind a0, and
// of func_800D1338, which counts the Jinjos found of family a0. Nonzero means the
// result is set: return at once.
int tooie_kz_random_count(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_random_family(uint8_t* rdram, recomp_context* ctx);
// Before a page, an empty honeycomb or a glowbo is put in the player's bag. Nonzero
// means that something else was there.
int tooie_kz_random_bag(void);
// Jamjars is about to ask whether the move in a0 is known: makes it ask whether this
// silo has been used.
void tooie_kz_random_silo(uint8_t* rdram, recomp_context* ctx);
// Jamjars is about to teach the move at a t3 + 0xA. Nonzero means it was something else.
int tooie_kz_random_lesson(uint8_t* rdram, recomp_context* ctx);
// Once a frame while playing: hands over what was found.
void tooie_kz_random_step(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
