// Clanker's Cavern's sawblades (decomp/enemies/sawblade.c), as the list in
// CC/ccspawnqueue.c has them, and what only they need.
#include "shim.h"

extern ActorInfo chSawblade1;
extern ActorInfo chSawblade2;
extern ActorInfo chSawblade3;
extern ActorInfo chSawblade4;
extern ActorInfo chSawblade5;
extern ActorInfo chSawblade6;
extern ActorInfo chSawblade7;
extern ActorInfo chSawblade8;
extern ActorInfo chSawblade9;
extern ActorInfo chSawblade10;
extern ActorInfo chSawblade11;
extern ActorInfo chSawblade12;

// The light of the room, which Kazooie puts on them with 13 and 3, isn't in our rooms.
#define ROW(info)                                                              \
    {&info, actor_new, "sawblade",                                             \
     ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_10 |     \
         ACTOR_FLAG_UNKNOWN_13}

const KzRow kz_sawblade_rows[KZ_SAWBLADES] = {
    ROW(chSawblade1),
    ROW(chSawblade2),
    ROW(chSawblade3),
    ROW(chSawblade4),
    ROW(chSawblade5),
    ROW(chSawblade6),
    ROW(chSawblade7),
    ROW(chSawblade8),
    ROW(chSawblade9),
    ROW(chSawblade10),
    ROW(chSawblade11),
    ROW(chSawblade12),
};

// Attacks don't work on them and don't protect the player either. Only Wonderwing
// does. For others, Tooie lets an attack through instead of the harm.
bool kz_always_hurts(ActorMarker *marker) {
    return marker->id == MARKER_28_CLANKER_SAWBLADE;
}

// From core1/ml.c: to the nearest whole multiple of `step`.
f32 func_80256C60(f32 at[3], s32 step) {
    f32 half = (f32)step / 2;
    s32 i;
    for (i = 0; i < 3; i++) {
        at[i] += at[i] >= 0 ? half : -half;
        at[i] -= (s32)at[i] % step;
    }
    return half;
}
