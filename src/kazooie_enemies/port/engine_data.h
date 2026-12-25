#ifndef KAZOOIE_ENEMIES_ENGINE_DATA_H
#define KAZOOIE_ENEMIES_ENGINE_DATA_H
// Types and data that go with the functions in engine.c. Copied from the same
// files of the decompilation (CC0): core2/gccube.c, core2/code_A4D00.c,
// core2/code_9E370.c, core2/code_6CD20.c, core2/dustemitter.c, core2/code_6D030.c,
// core2/code_66D90.c, core2/ch/drips.c, core2/spawnqueue.c, core1/ml.c.
#include "core2/particle.h"
#include "core2/spawnqueue.h"
#include "core2/dustemitter.h"
#include "../port/shim.h"

typedef struct {
    f32 unk0[3];
    f32 unkC[3];
    BKCollisionTriangle *unk18;
    f32 unk1C[3];
    f32 unk28[3];
    f32 unk34[3];
    s32 unk40;
    f32 unk44[3];
    u8 pad50[0x3C];
    s32 unk8C;
} Struct_A4D00;

bool func_8032BC90(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032BD88(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C280(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C2F0(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C404(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C4AC(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C660(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C6E0(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C79C(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C99C(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032C9C0(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3);

bool func_8032CA40(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3);


static int (*D_8036E5D0[][6])() = {
    {func_8032C404, func_8032C4AC, NULL,          func_8032C280, NULL,          func_8032C79C},
    {func_8032C404, func_8032C4AC, NULL,          func_8032BD88, NULL,          NULL},
    {func_8032C404, func_8032C4AC, NULL,          NULL,          NULL,          func_8032C79C},
    {func_8032C404, func_8032C4AC, NULL,          NULL,          NULL,          NULL},
    {func_8032C404, NULL,          NULL,          func_8032C280, NULL,          func_8032C79C},
    {func_8032C404, NULL,          NULL,          func_8032BD88, NULL,          NULL},
    {func_8032C404, NULL,          NULL,          NULL,          NULL,          func_8032C79C},
    {func_8032C404, NULL,          NULL,          NULL,          NULL,          NULL},
    {func_8032C2F0, func_8032C660, NULL,          func_8032C280, NULL,          func_8032C79C},
    {func_8032C2F0, func_8032C660, NULL,          func_8032BD88, NULL,          NULL},
    {func_8032C2F0, func_8032C660, NULL,          func_8032C280, func_8032CA40, func_8032C79C},
    {func_8032C2F0, func_8032C660, NULL,          func_8032BD88, func_8032CA40, NULL},
    {NULL,          NULL,          NULL,          func_8032BC90, NULL,          NULL},
    {func_8032C2F0, func_8032C4AC, NULL,          func_8032C280, NULL,          func_8032C6E0},
    {func_8032C2F0, func_8032C660, NULL,          NULL,          NULL,          func_8032C6E0},
    {func_8032C2F0, func_8032C660, NULL,          func_8032BD88, NULL,          func_8032C6E0},
    {NULL,          NULL,          NULL,          func_8032BC90, NULL,          func_8032C6E0},
    {func_8032C404, func_8032C4AC, func_8032C9C0, func_8032C280, NULL,          func_8032C79C},
    {func_8032C404, func_8032C4AC, func_8032C99C, func_8032C280, NULL,          func_8032C79C},
    {func_8032C404, NULL,          NULL,          NULL,          NULL,          func_8032C6E0}
};


Prop *D_803833D0;

f32 D_803833D8[3];


s16 D_80368D80[] = {
    ASSET_715_SPRITE_SPARKLE_RED,
    ASSET_716_SPRITE_SPARKLE_WHITE,
    ASSET_719_SPRITE_SPARKLE_GREEN_2,
};

ParticleSettingsVelocityAccelerationPosition  D_80368D88 = {
    {{-300.0f, -300.0f, -300.0f}, {300.0f, 300.0f, 300.0f}},
    {{0.0f, -100.0f, 0.0f}, {0.0f, -100.0f, 0.0f}},
    {{-25.0f, -25.0f, -25.0f}, {25.0f, 25.0f, 25.0f}}
};


s32 D_8036A9B8 = 0;
Struct_core2_7AF80_1 *D_8036A9BC = NULL;
Struct_core2_7AF80_1 *D_8036A9C0 = NULL;
s32 D_8036A9C4 = 0;
Struct_core2_7AF80_1 *D_8036A9C8 = NULL;
Struct_core2_7AF80_1 *D_8036A9CC = NULL;
s32 D_8036A9D0 = 0;
Struct_core2_7AF80_1 *D_8036A9D4 = NULL;
Struct_core2_7AF80_1 *D_8036A9D8 = NULL;

vector(Struct_core2_AD110_0) *D_803835C0;

ActorArray *suBaddieActorArray = NULL;
Actor *suLastBaddie;
s32 D_8036E564 = 0;
f32 D_8036E598[4] = {1000.f, 20.0f, 10.5f, 1.0f};
f32 D_8027EF30;
s32 D_80368850[3] = {0xFF, 0xFF, 0xFE};
s32 D_80368DE0[3] = {0xFF, 0XFF, 0XFE};
s32 D_80372AE4[3] = {0xff, 0xff, 0xfe};
s16 emitterAssets[EMITTER_COUNT] = {
    ASSET_700_SPRITE_DUST,
    ASSET_702_SPRITE_UNKNOWN,
    ASSET_70D_SPRITE_SMOKE_1
};
u8 emitterIndexes[EMITTER_COUNT];
u8 D_80380A70, D_80380A90, D_80380AA0, D_803808F0;

u8 spawnQueueLock = FALSE;
u8 spawnQueueLength = 0;
#define SPAWN_QUEUE_ROOM 50
SpawnQueueFunction spawnQueue[SPAWN_QUEUE_ROOM];

#endif
