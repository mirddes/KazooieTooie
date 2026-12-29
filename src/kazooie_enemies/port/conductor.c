// The object that conducts Kazooie's cutscenes: 0x6A, without a model. Its path
// waits for a beat of the music and then sets the map's flags, the one that ends the
// scene among them. From core2/code_4BE10.c of the Banjo-Kazooie decompilation (CC0,
// https://github.com/n64decomp/banjo-kazooie), without the sparks of its other state,
// which no path sets off.
#include "shim.h"

ActorInfo kz_conductor = {
    MARKER_16_UNKNOWN, ACTOR_6A_UNKNOWN, 0x0,
    0x1, NULL,
    NULL, func_80326244, func_80325340,
    0, 0, 0.0f, 0
};

// The beat that ends each scene of the opening comes at 11, 81, 88, 122, 136 and
// 172 seconds of its one tune. The scenes load faster here than on the N64, so a
// scene may begin before the last one's beat has come, and must not end by it. Half
// of the time between two beats tells them apart.
#define LAST_BEAT 0x6B
static const struct {
    s16 map;
    s16 seconds;
} s_not_before[] = {
    {MAP_85_CS_SPIRAL_MOUNTAIN_3, 5},     {MAP_7B_CS_INTRO_GL_DINGPOT_1, 35},
    {MAP_81_CS_INTRO_GL_DINGPOT_2, 5},    {MAP_7D_CS_SPIRAL_MOUNTAIN_1, 17},
    {MAP_7C_CS_INTRO_BANJOS_HOUSE_1, 7},  {MAP_86_CS_SPIRAL_MOUNTAIN_4, 18},
};
static s32 s_steps; // since the map began

void kz_conductor_new_map(void) { s_steps = 0; }
void kz_conductor_step(void) { s_steps++; }

bool kz_beat_of_last_scene(s32 marker) {
    const s32 map = gsworld_getMap();
    s32 i;
    if (marker != LAST_BEAT) return FALSE;
    for (i = 0; i < ARRLEN(s_not_before); i++) {
        if (s_not_before[i].map == map) return s_steps < s_not_before[i].seconds * 30;
    }
    return FALSE;
}
