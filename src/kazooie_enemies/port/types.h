#ifndef KAZOOIE_ENEMIES_TYPES_H
#define KAZOOIE_ENEMIES_TYPES_H
// Types that the decompilation (CC0) declares inside single files: from
// core2/gccube.c, core2/ch/drips.c, core2/code_A5BC0.c,
// core2/code_AD110.c and core2/code_9E370.c.
#include <ultra64.h>
#include "structs.h"

typedef struct{
    s32 position[3];
    s32 radius;
    u32 unk10_31: 28;
    u32 unk10_3: 3; // is 1, 2, 4 or 7 (maybe a bitmask?)
    u32 unk10_0: 1;
} Struct_core2_7AF80_2;

typedef struct {
    s32 count;
    s32 unk4; // some sort of id or type?
    Struct_core2_7AF80_2 *unk8;
} Struct_core2_7AF80_1;

typedef struct {
    f32 unk0, unk4, unk8, unkC;
} struct_core2_D2AB0;

enum Prop1Category {
    PROP_1_CATEGORY_0_UNK,
    PROP_1_CATEGORY_1_UNK,
    PROP_1_CATEGORY_2_WARP_OR_TRIGGER,
    PROP_1_CATEGORY_3_CAMERA_CONTROLLER,
    PROP_1_CATEGORY_4_UNK,
    PROP_1_CATEGORY_5_UNK,
    PROP_1_CATEGORY_6_ACTOR,
    PROP_1_CATEGORY_7_ENEMY_BOUNDARY,
    PROP_1_CATEGORY_8_PATH,
    PROP_1_CATEGORY_9_CAMERA_TRIGGER,
    PROP_1_CATEGORY_A_FLAG
};

typedef struct {
    f32 unk0[3];
    f32 unkC[3];
    f32 unk18;
    u8 unk1C;
    u8 pad1D[3];
}Struct_core2_AD110_0;

#define _SQ3(x, y, z)  (((x) * (x)) + ((y) * (y)) + ((z) * (z)))
#define DIST_SQ_VEC3F(v1, v2) ((v1[0] - v2[0])*(v1[0] - v2[0]) + (v1[1] - v2[1])*(v1[1] - v2[1]) + (v1[2] - v2[2])*(v1[2] - v2[2]))
#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#endif
