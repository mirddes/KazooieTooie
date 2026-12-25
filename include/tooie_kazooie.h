#ifndef __TOOIE_KAZOOIE_H__
#define __TOOIE_KAZOOIE_H__

// Called from the `[[patches.hook]]` entries for Kazooie's progress and
// objects (src/kazooie_hooks.cpp). Included by generated C, so valid C only.
// Without a Kazooie ROM each of these does nothing and returns 0.

#include <stdint.h>

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// At the entry of Tooie's flag functions. Nonzero means the flag was Kazooie's
// and has been dealt with: return at once.
int tooie_kz_flag_get(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_flag_set(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_flag_get_bits(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_flag_set_bits(uint8_t* rdram, recomp_context* ctx);

// The finished save block is at `block`, before its checksum is worked out.
void tooie_kz_save(uint8_t* rdram, gpr block);
// Tooie has read its own part of the save block at `block`.
void tooie_kz_load(uint8_t* rdram, gpr block);
void tooie_kz_new_game(void);

// At the entry of gemarkersDll_entrypoint_0. Nonzero means the object is one of
// ours and the result is set: return at once.
int tooie_kz_actor(uint8_t* rdram, recomp_context* ctx);

// At the entry of func_8011329C, which every kind of camera calls each time it
// has moved: brings it back to the player's side of the wall.
void tooie_kz_camera(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_camera_shown(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_leaves_region(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_far_from_cheato(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_room(uint8_t* rdram, recomp_context* ctx);
// Before a room is drawn, with its scale in a2.
void tooie_kz_room_size(uint8_t* rdram, recomp_context* ctx);
// In func_800A1968, where how dark the player can get (in t2) is looked at.
void tooie_kz_shade_player(uint8_t* rdram, recomp_context* ctx);

// At the entry of cosectionstor's two functions that keep and bring back the
// state of a map (its number is in a0). Their table ends with Tooie's last map.
void tooie_kz_kept_map(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_sky(uint8_t* rdram, recomp_context* ctx);

// src/kazooie_first_times.cpp. Tooie's first-time tips, at the entry of sudialog's
// first function: nonzero means that there is none, and the result is set.
int tooie_kz_no_tip(uint8_t* rdram, recomp_context* ctx);
// Where Tooie gives a honeycomb (in s0) to the player who touched it.
void tooie_kz_honey(uint8_t* rdram, recomp_context* ctx);
// At a pad when the player uses it. Nonzero means that they haven't learned the
// move, so nothing happens, and the result is set.
int tooie_kz_pad_untaught(uint8_t* rdram, recomp_context* ctx, int move);

// Where Tooie has chosen which honeycomb comes out (in r2).
void tooie_kz_honeycomb(uint8_t* rdram, recomp_context* ctx);

// Where an egg or an explosion (a0) has met something (a1).
void tooie_kz_egg_hit(uint8_t* rdram, recomp_context* ctx);

// At the entry of the two functions that look up the asset of a piece of
// scenery (in a0), a model or a sprite. Nonzero means it is one of Kazooie's and
// the result is set: return at once.
int tooie_kz_prop(uint8_t* rdram, recomp_context* ctx, int is_model);

// Kazooie's pages in the pause menu, and the time in its levels; all are
// described in src/kazooie_pause.cpp. Nonzero means the result is set: return at
// once.
void tooie_kz_pause_room(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_pause_next(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_pause_last(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_pause_first(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_pause_page(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_pause_title(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_pause_count(uint8_t* rdram, recomp_context* ctx, int kind);
void tooie_kz_play_time(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_counters(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_most_health(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_health_row(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_health_length(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_health_picture(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
