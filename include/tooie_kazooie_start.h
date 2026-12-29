#ifndef __TOOIE_KAZOOIE_START_H__
#define __TOOIE_KAZOOIE_START_H__

// Called from the `[[patches.hook]]` entries for the ways to start a file
// (src/kazooie_start.cpp). Included by generated C, so valid C only. Without a
// Kazooie ROM each of these does nothing and returns 0.

#include <stdint.h>

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// The file select (chgameselect); its record is in a0. Nonzero means the
// result is set: return at once.
int tooie_kz_file_chosen(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_start_menu(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_start_picked(uint8_t* rdram, recomp_context* ctx);
void tooie_kz_start_cancelled(uint8_t* rdram, recomp_context* ctx);
// The file is about to open: settles on the room for one begun in Kazooie.
void tooie_kz_start_room(uint8_t* rdram, recomp_context* ctx);
// Then puts that room (a0, entrance a1) in place of Tooie's.
void tooie_kz_open_room(uint8_t* rdram, recomp_context* ctx);

// The file select has counted the Jiggies of a used file (in r2, its save block at
// 0x1C(sp)). Adds Kazooie's.
void tooie_kz_file_jiggies(uint8_t* rdram, recomp_context* ctx);

// At the entry of gldbstring_1, which finds a line (a1) of a table of strings.
int tooie_kz_start_words(uint8_t* rdram, recomp_context* ctx);

// At the end of func_800C6E60, which gives every new game its moves.
void tooie_kz_starting_moves(uint8_t* rdram, recomp_context* ctx);
// At the entry of func_800A7990, which leaves for another room (a0 and a1).
void tooie_kz_leave_room(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
