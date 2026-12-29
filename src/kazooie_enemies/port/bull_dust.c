// What only the bulls (decomp/enemies/bigbutt.c) need: the dust they raise, and
// which of their sides the camera sees, so that the dust comes from that one.
#include "shim.h"

#define FRAME (1.0f / 30.0f)
#define LASTS 20.0f // frames

// From core2/code_CBD10.c, where it is one of the "common particles", drawn here
// with an emitter. Its size goes from `first` to `last` (in hundredths) and it
// fades by 11 of 255 a frame.
void func_80352CF4(f32 at[3], f32 speed[3], f32 first, f32 last) {
    static s32 colour[3] = {250, 250, 250};
    ParticleEmitter *dust = partEmitMgr_newEmitter(1);

    particleEmitter_setSprite(dust, ASSET_70D_SPRITE_SMOKE_1);
    particleEmitter_setRGB(dust, colour);
    particleEmitter_setAlpha(dust, 255);
    particleEmitter_setPosition(dust, at);
    particleEmitter_setParticleVelocityRange(dust, speed[0], speed[1], speed[2],
                                             speed[0], speed[1], speed[2]);
    particleEmitter_setStartingScaleRange(dust, first / 100.0f, first / 100.0f);
    particleEmitter_setFinalScaleRange(dust, last / 100.0f, last / 100.0f);
    particleEmitter_setParticleFramerateRange(dust, 30.0f, 30.0f);
    particleEmitter_setSpawnIntervalRange(dust, 0.0f, 0.01f);
    particleEmitter_setParticleLifeTimeRange(dust, LASTS * FRAME, LASTS * FRAME);
    particleEmitter_setFade(dust, 0.0f, 0.01f);
    particleEmitter_emitN(dust, 1);
}

// From core1/ml.c.
bool ml_isViewportYawWithOffsetNormalized(f32 yaw) {
    f32 camera[3];
    s32 turn;

    viewport_getRotation_vec3f(camera);
    turn = (s32)(camera[1] - yaw) % 360;
    if (turn < 0) turn += 360;
    return turn < 180;
}
