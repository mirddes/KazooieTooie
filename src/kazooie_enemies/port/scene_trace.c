// With KT_SCENE_LOG set, says once a second where the camera, the door and what
// conducts a cutscene are on their paths and what they wait for. For finding out why one stands still.
#include "shim.h"

#include <stdio.h>
#include <stdlib.h>

#define CAMERA_MARKER 0x12
#define LAIR_DOOR 0xB2

void kz_trace_scene(void) {
    static s32 wanted = -1;
    static s32 steps = 0;
    s32 i;

    if (wanted < 0) wanted = getenv("KT_SCENE_LOG") != NULL;
    if (!wanted || level_get() != LEVEL_D_CUTSCENE || ++steps % 30 != 0) return;
    for (i = 0; i < suBaddieActorArray->cnt; i++) {
        const Actor *it = &suBaddieActorArray->data[i];
        if (it->marker == NULL || it->despawn_flag) continue;
        if (it->marker->id != CAMERA_MARKER && it->modelCacheIndex != LAIR_DOOR &&
            it->modelCacheIndex != ACTOR_6A_UNKNOWN) continue;
        fprintf(stderr, "[path] %d object 0x%X entrance %d: path %d at %.5f, speed %.2f, "
                        "waits %.2f s, music marker %d, turns from %.5f to %.5f",
                (int)i, (int)it->modelCacheIndex, (int)it->actorTypeSpecificField,
                (int)it->unk44_14, it->unk48, it->unk4C, it->unk54,
                it->unk138_3 != 0 ? (int)it->unk138_3 + 0x69 : 0, it->unk70, it->unk74);
        if (it->anctrl != NULL) {
            fprintf(stderr, ", animation 0x%X at %.2f, kind %d",
                    (int)anctrl_getIndex(it->anctrl), anctrl_getAnimTimer(it->anctrl),
                    (int)anctrl_getPlaybackType(it->anctrl));
        }
        fprintf(stderr, "\n");
    }
}
