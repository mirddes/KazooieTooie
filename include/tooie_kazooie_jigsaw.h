#ifndef __TOOIE_KAZOOIE_JIGSAW_H__
#define __TOOIE_KAZOOIE_JIGSAW_H__

#include "recomp.h"

// Called from Tooie's jigsaw (src/kazooie_objects/jigsaw_game.cpp). They do nothing
// in Tooie's own challenges. Included by generated C, so valid C only.
#ifdef __cplusplus
extern "C" {
#endif

void tooie_kz_jigsaw_room(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_jigsaw_leave(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_jigsaw_back(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_jigsaw_picture(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_jigsaw_title(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_jigsaw_number(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
