#ifndef KAZOOIE_ENEMIES_EYRIE_H
#define KAZOOIE_ENEMIES_EYRIE_H
// For the files of Click Clock Wood's eagle in ../decomp/enemies: Kazooie's functions
// that he needs in a way of his own. They are in eyrie_shim.c.
#include "eyrie_state.h"

// Whether the player comes down on it with a beak buster. Tooie doesn't always say so for
// something solid, and nothing else breaks the egg.
bool kz_eyrie_is_busted(Actor *egg);
// How many caterpillars he has had in this season, on this visit to the world.
s32 kz_eyrie_eaten(void);
void kz_eyrie_set_eaten(s32 count);
// Makes his Jiggy where he dropped it, if it is still there to be collected.
void kz_eyrie_jiggy_again(void);

void kz_eyrie_hold_player(f32 time, s32 how);
void kz_eyrie_lock_keys(bool locked);
bool kz_eyrie_jiggy_there(void);
void kz_eyrie_drop_jiggy(f32 at[3]);
bool kz_eyrie_say(s32 text, s32 mask, f32 *at, ActorMarker *marker,
                  void (*callback)(ActorMarker *, enum asset_e, s32),
                  void (*other)(ActorMarker *, enum asset_e, s32), ActorMarker *speaker);
void kz_eyrie_find_beak(f32 at[3]);
s32 kz_eyrie_caterpillars(void);
enum actor_e carriedObj_getActorId(void);
bool player_throwCarriedObject(void);

#define func_80324E38(time, how) kz_eyrie_hold_player(time, how)
#define func_8028F784(locked) kz_eyrie_lock_keys(locked)
#define jiggyscore_isSpawned(number) kz_eyrie_jiggy_there()
#define jiggy_spawn(number, at) kz_eyrie_drop_jiggy(at)
#define item_getCount(item) kz_eyrie_caterpillars()
#define vec3fArray_get_vec3f(points, index, at) kz_eyrie_find_beak(at)
#define gcdialog_showDialog(text, mask, at, speaker, callback, other)          \
    kz_eyrie_say(text, mask, at, speaker, callback, other, this->marker)
#endif
