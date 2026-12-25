#ifndef __TOOIE_KAZOOIE_DIALOG_H__
#define __TOOIE_KAZOOIE_DIALOG_H__

// Called from the `[[patches.hook]]` entries for Kazooie's conversations
// (src/kazooie_dialog.cpp). Included by generated C, so valid C only. Each
// returns nonzero when it has done the function's work: return at once.

#include <stdint.h>

#include "recomp.h"

#ifdef __cplusplus
extern "C" {
#endif

// At the entry of gldialog_entrypoint_4 and 5, which load and free the words.
int tooie_kz_text_load(uint8_t* rdram, recomp_context* ctx);
int tooie_kz_text_free(uint8_t* rdram, recomp_context* ctx);
// At the entry of gczoomboxdata_entrypoint_`which`, 0 to 6, which answer
// questions about a portrait.
int tooie_kz_portrait(uint8_t* rdram, recomp_context* ctx, int which);

#ifdef __cplusplus
}
#endif

#endif
