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
// At the entry of gsmaker_entrypoint_2, which loads the layout of the map in a0.
void tooie_kz_layout(uint8_t* rdram, recomp_context* ctx);
// At the entry of func_800A7BB8, which begins the game in the map in a0.
void tooie_kz_begin(recomp_context* ctx);
int tooie_kz_far_from_cheato(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_no_room_name(uint8_t* rdram, recomp_context* ctx);
// src/kazooie_objects/lair_silo.cpp: the lair's stop of Jamjars' silos. The end of the
// numbers a loop goes through; whether number a1 is a stop to go to from the silo in a0;
// whether the silo in s0 has been found (in v0), and that it is now; the line and face of
// the stop in s0 in the list; a line of the list; and the trip itself.
int tooie_kz_silo_not_yet(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_silo_stops(gpr* end);
int tooie_kz_silo_known(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_silo_open(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_silo_found(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_silo_line(recomp_context* ctx);
void tooie_kz_silo_face(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_silo_chosen(recomp_context* ctx);
int tooie_kz_silo_words(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_silo_travel(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_room(uint8_t* rdram, recomp_context* ctx);
// Before a room is drawn, with its scale in a2.
void tooie_kz_room_size(uint8_t* rdram, recomp_context* ctx);
// In func_800A1968, where how dark the player can get (in t2) is looked at.
void tooie_kz_shade_player(uint8_t* rdram, recomp_context* ctx);
// In the same function, before the height above the floor is divided by f6.
void tooie_kz_shade_height(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_draw_distance(uint8_t* rdram, recomp_context* ctx);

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
// src/kazooie_objects/untaught_shoes.cpp. Each time a pair of shoes finds that the
// player hasn't learned to wear them.
void tooie_kz_shoes_untaught(uint8_t* rdram, recomp_context* ctx, gpr actor);
// Each step of a talk at Tooie's molehills in Spiral Mountain (the molehill in s0),
// with whether it is over in r2.
void tooie_kz_lesson_over(uint8_t* rdram, recomp_context* ctx);

// Where Tooie has chosen which honeycomb comes out (in r2).
void tooie_kz_honeycomb(uint8_t* rdram, recomp_context* ctx);

// Where an egg or an explosion (a0) has met something (a1).
void tooie_kz_egg_hit(uint8_t* rdram, recomp_context* ctx);

// Where Tooie has looked up what a hit does to something, before it does it.
void tooie_kz_own_hit(uint8_t* rdram, recomp_context* ctx);
// src/scene_skip.cpp: skipping scenes and conversations. Before each of the game's
// frames, and where a box of words has read the buttons.
void tooie_kz_skip_frame(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_skip_music(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_skip_words(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_skip_seen(uint8_t* rdram, recomp_context* ctx);

// src/kazooie_objects/ledge_grabs.cpp. In the function that looks for a ledge, at its
// entry and its end, with what it found in r2; where Tooie has decided whether the player
// can climb up, also in r2; and after the player (in s1) has met the walls and the floor.
void tooie_kz_ledge_look(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_ledge_found(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_ledge_climb(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_void(uint8_t* rdram, recomp_context* ctx);

int tooie_kz_hill_waits(uint8_t* rdram, recomp_context* ctx);

// src/kazooie_objects/hill_bridge.cpp: the third line of the molehill at the top. As the
// list is opened (the molehill in a0, lines in a1 and a2), once its other lines have
// their words (the list in s0), where any string is looked up (a1), when one of the lines
// (a2) has been picked, which move it is about (a0), and at each step of the talk (the
// molehill in s0).
void tooie_kz_hill_lines(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_hill_line(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_hill_words(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_hill_picked(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_hill_move(recomp_context* ctx);
void tooie_kz_hill_answers(uint8_t* rdram, recomp_context* ctx);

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
void tooie_kz_change_health(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_certain_death(void);
void tooie_kz_health_row(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_health_length(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_health_picture(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
