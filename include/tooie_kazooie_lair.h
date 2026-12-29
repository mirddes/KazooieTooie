#ifndef __TOOIE_KAZOOIE_LAIR_H__
#define __TOOIE_KAZOOIE_LAIR_H__

#include "recomp.h"

// Called from Tooie's code as it sets the view for each frame
// (src/kazooie_objects/door_scene.cpp). Included by generated C, so valid C only.
#ifdef __cplusplus
extern "C" {
#endif

void tooie_kz_view(uint8_t* rdram, recomp_context* ctx);
// Whether the player's air is left alone (src/kazooie_objects/cove_water.cpp).
int tooie_kz_air_rests(uint8_t* rdram, recomp_context* ctx);
// Whether an object goes without a shadow (src/kazooie_objects/music_note.cpp).
// Where the game makes a list: room for more objects (the same file).
void tooie_kz_object_room(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_no_shadow(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
