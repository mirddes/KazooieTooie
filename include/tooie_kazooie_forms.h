#ifndef __TOOIE_KAZOOIE_FORMS_H__
#define __TOOIE_KAZOOIE_FORMS_H__

// Called from the `[[patches.hook]]` entries for Kazooie's transformations
// (src/kazooie_forms/form_hooks.cpp). Included by generated C, so valid C only.
// All sit at the entry of a function of Tooie's. Nonzero means that it was
// asked about one of Kazooie's forms and has its answer: return at once.

#include <stdint.h>

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// The table of the player's states. `query` is 0 to 3 for the function that
// ends, starts, runs or interrupts a state, 4 for its flags, 5 for its group.
int tooie_kz_form_state(uint8_t* rdram, recomp_context* ctx, int query);

// badata: which state and animation a form uses for something. `entry` is the
// entry point's number, or -1 for the two functions that pick a table row.
int tooie_kz_form_data(uint8_t* rdram, recomp_context* ctx, int entry);

// bapreload: the model of a form.
int tooie_kz_form_model(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_form_shadow_model(uint8_t* rdram, recomp_context* ctx);

// The player's size: 3 or 2 floats to write, or 0 to return its scale.
int tooie_kz_form_size(uint8_t* rdram, recomp_context* ctx, int count);

// In func_800A0714, after it has hidden the parts of the player's model that come and
// go: shows the walrus's sled. The player is in s0, the model's number on the stack.
void tooie_kz_form_parts(uint8_t* rdram, recomp_context* ctx);

// Kazooie's forms share Banjo's health.
void tooie_kz_form_health(recomp_context* ctx);
int tooie_kz_form_health_moves(recomp_context* ctx);

#ifdef __cplusplus
}
#endif

#endif
