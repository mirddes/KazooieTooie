// Functions copied from the Banjo-Kazooie decompilation (CC0),
// https://github.com/n64decomp/banjo-kazooie. Written by tools/pull.py; the
// file each group came from is named above it. Changes for this port are made
// in tools/pull.py, not here.
#include <ultra64.h>
#include "functions.h"
#include "variables.h"
#include "core2/anctrl.h"
#include "animation.h"
#include "../port/engine_data.h"

// --- src/core1/code_3250.c

void core1_3250_guRotateRPYF(float mf[4][4], float r, float p, float h) {
    static float dtor = 3.1415926 / 180.0;
    s32 pad;
    float sinp, sinh, sinr;
    float cosp, cosh, cosr;

    r *= dtor;
    p *= dtor;
    h *= dtor;
    sinr = sinf(r);
    cosr = cosf(r);
    sinp = sinf(p);
    cosp = cosf(p);
    sinh = sinf(h);
    cosh = cosf(h);
    { s32 i, j; for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) mf[i][j] = i == j; };
    mf[0][0] = cosp * cosh;
    mf[0][1] = cosp * sinh;
    mf[0][2] = -sinp;

    mf[1][0] = (sinr*sinp*cosh - cosr*sinh);
    mf[1][1] = (sinr*sinp*sinh + cosr*cosh);
    mf[1][2] = (sinr*cosp);


    mf[2][0] = (cosr*sinp*cosh + sinr*sinh);
    mf[2][1] = (cosr*sinp*sinh - sinr*cosh);
    mf[2][2] = (cosr*cosp);
}

// --- src/core1/code_72B0.c

void func_80244CD0(f32 arg0[3], u32 arg1) {
    f32 sp34[3];
    f32 sp28[3];
    f32 sp1C[3];
    BKCollisionTriangle *temp_v0;

    ml_vec3f_copy(sp28, arg0);
    ml_vec3f_copy(sp1C, arg0);
    sp28[1] += 100.0f;
    sp1C[1] -= 500.0f;
    temp_v0 = func_80320B98(sp28, sp1C, sp34, arg1);
    if ((temp_v0 != NULL) && (!(sp34[1] < 0.0f) || (temp_v0->flags & 0x10000)) && (arg0[1] < sp1C[1])) {
        arg0[1] = sp1C[1];
    }
}

BKCollisionTriangle *func_80244D94(f32 arg0[3], f32 arg1[3], f32 arg2[3], u32 arg3, f32 arg4) {
    f32 sp2C[3];
    f32 sp20[3];
    BKCollisionTriangle *sp1C;

    ml_vec3f_copy(sp20, arg1);
    ml_vec3f_diff_copy(sp2C, sp20, arg0);
    ml_vec3f_set_length_copy(sp2C, sp2C, arg4);
    sp20[0] += sp2C[0];
    sp20[1] += sp2C[1];
    sp20[2] += sp2C[2];
    sp1C = func_80320B98(arg0, sp20, arg2, arg3);
    if (sp1C == NULL) {
        return 0;
    }
    ml_vec3f_diff(sp20, sp2C);
    ml_vec3f_copy(arg1, sp20);
    return sp1C;
}

BKCollisionTriangle *func_80244E54(f32 arg0[3], f32 arg1[3], f32 arg2[3], u32 arg3, f32 arg4, f32 arg5){
    f32 sp34[3];
    f32 sp28[3];
    BKCollisionTriangle *sp24;

    ml_vec3f_copy(sp34, arg0);
    ml_vec3f_copy(sp28, arg1);

    sp34[1] += arg5;
    sp28[1] += arg5;
    sp24 = func_80244D94(sp34, sp28, arg2, arg3, arg4);
    if(sp24 == NULL)
        return 0;
    
    sp28[1] -= arg5;
    ml_vec3f_copy(arg1, sp28);
    return sp24;
}

void func_80244F00(f32 arg0[3], f32 arg1, f32 arg2, s32 arg3, u32 arg4){
    f32 sp34[3];
    f32 sp28[3];
    f32 pad;

    sp28[0] = arg0[0];
    sp28[1] = arg0[1] + arg2;
    sp28[2] = arg0[2];
    if(func_80320DB0(sp28, arg1, sp34, arg4)){
        arg0[0] += 1.3f*sp34[0];
        arg0[1] += 1.3f*sp34[1];
        arg0[2] += 1.3f*sp34[2];
        if(arg3){
            func_80244CD0(arg0, arg4);
        }
    }
}

void func_802451A4(f32 arg0[3], f32 arg1[3], f32 arg2[3], f32 arg3[3], f32 arg4[3], s32 arg5) {
    f32 sp6C[3];
    f32 sp60[3];
    f32 sp54[3];
    f32 sp48[3];
    f32 sp3C[3];
    f32 sp30[3];
    s32 phi_v0;
    f32 sp28;
    f32 phi_f12;

    ml_vec3f_diff_copy(sp6C, arg1, arg0);
    ml_vec3f_diff_copy(sp60, arg3, arg2);
    ml_vec3f_diff_copy(sp54, sp6C, sp60);
    ml_vec3f_normalize_copy(sp3C, sp54);
    ml_vec3f_yaw_rotate_copy(sp30, sp3C, 90.0f);
    sp28 = ml_vec3f_dot_product(arg4, sp3C);
    if (arg5 != 0) {
        D_8027EF30 = ml_vec3f_dot_product(arg4, sp30);
    }
    phi_v0 = (D_8027EF30 < 0.0f) ? -1 : 1;
    ml_vec3f_yaw_rotate_copy(sp48, arg4,(phi_v0 * sp28) * 45.0);
    phi_f12 = -ml_vec3f_dot_product(sp48, sp54);
    phi_f12 = MAX(5.0f, phi_f12);
    arg1[0] += phi_f12 * sp48[0];
    arg1[1] += phi_f12 * sp48[1];
    arg1[2] += phi_f12 * sp48[2];
}

s32 func_8024559C(f32 arg0[3], s32 *arg1, f32 *arg2){
    void *var_v0;
    f32 sp18[3];
    
    *arg1 = 0;
    *arg2 = arg0[1];
    ml_vec3f_copy(sp18, arg0);
    var_v0 = func_8024549C(sp18, 20.0f);
    if(var_v0 == 0){
        return 0;
    }
    return func_80245524(sp18, var_v0, arg1, arg2);
}

// --- src/core1/ml.c

void ml_vec3f_interpolate_fast(f32 dst[3], f32 start[3], f32 end[3], f32 t) {
    dst[0] = start[0] + (end[0] - start[0]) * t;
    dst[1] = start[1] + (end[1] - start[1]) * t;
    dst[2] = start[2] + (end[2] - start[2]) * t;
}

f32 ml_vec3f_dot_product(f32 vec1[3], f32 vec2[3]) {
    return TUPLE_DOT_PRODUCT(vec1, vec2);
}

f32 ml_vec3f_distance(f32 vec1[3], f32 vec2[3]) {
    f32 diff[3];
    TUPLE_DIFF_COPY(diff, vec1, vec2)
    return LENGTH_VEC3F(diff);
}

f32 ml_distanceSquared_vec3f(f32 vec1[3], f32 vec2[3])
{
    f32 diff[3];

    TUPLE_DIFF_COPY(diff, vec1, vec2)
    return LENGTH_SQ_VEC3F(diff);
}

void ml_vec3f_normalize_copy(f32 arg0[3], f32 arg1[3])
{
    f32 length_squared = LENGTH_SQ_VEC3F(arg1);
    f32 inverse;

    if (length_squared != 0)
    {
        inverse = 1.0 / sqrtf(length_squared);
        ml_vec3f_scale_copy(arg0, arg1, inverse);
    }
    else
    {
        ml_vec3f_copy(arg0, arg1);
    }
}

void ml_vec3f_normalize(f32 vec[3])
{
    f32 length_squared = LENGTH_SQ_VEC3F(vec);

    if (length_squared != 0)
    {
        f32 inverse = 1.0 / sqrtf(length_squared);
        TUPLE_SCALE(vec, inverse)
    }
}

void ml_vec3f_set_length_copy(f32 dst[3], f32 src[3], f32 len)
{
    f32 mag = LENGTH_VEC3F(src);

    if (mag != 0)
        ml_vec3f_scale_copy(dst, src, len / mag);
    else
        ml_vec3f_copy(dst, src);
}

void ml_vec3f_yaw_rotate_copy(f32 dst[3], f32 src[3], f32 yaw)
{
    f32 cos, sin;
    f32 val;

    yaw *= BAD_DTOR; // M_DTOR

    cos = cosf(yaw);
    sin = sinf(yaw);

    // weird temp needed for match
    val    = (src[2] * sin) + (src[0] * cos);
    dst[1] =  src[1];
    dst[2] = (src[2] * cos) - (src[0] * sin);
    dst[0] = val;
}

void ml_vec3f_set_length(f32 vec[3], f32 length) {
    f32 vec_length = LENGTH_VEC3F(vec);

    if (vec_length != 0) {
        f32 inv_length = length / vec_length;
        TUPLE_SCALE_COPY(vec, vec, inv_length)
    }
}

f32 func_80256AB4(f32 x1, f32 y1, f32 x2, f32 y2)
{
    f32 val = sqrtf(y1 * y1 + x1 * x1) * sqrtf(x2 * x2 + y2 * y2);

    if (val)
        return (y1 * x2 - x1 * y2) / val;

    return 0;
}

void func_80256E24(f32 dst[3], f32 theta, f32 phi, f32 x, f32 y, f32 z)
{
    f32 tmp;

    theta *= BAD_DTOR; // M_DTOR
    phi *= BAD_DTOR;

    tmp     = y  * sinf(theta) + cosf(theta) * z;

    dst[0] = tmp * sinf(phi) + cosf(phi) * x;
    dst[1] = y   * cosf(theta) - sinf(theta) * z;
    dst[2] = tmp * cosf(phi) - sinf(phi) * x;
}

f32 func_8025715C(f32 val1, f32 val2)
{
    f32 tmp = ml_acosf(func_80256AB4(0, 100, val1, val2));

    if (val1 >= 0)
    {
        if (val2 < 0)
            return 180 - tmp;
    }
    else
    {
        if (val2 < 0)
            return tmp + 180;
        else
            return 360 - tmp;
    }

    return tmp;
}

f32 func_80257204(f32 val1, f32 val2, f32 val3, f32 val4)
{
    return func_8025715C(val3 - val1, val4 - val2);
}

f32 func_80257248(f32 vec1[3], f32 vec2[3])
{
    return func_8025715C(vec2[0] - vec1[0], vec2[2] - vec1[2]);
}

void ml_horizontal_and_vertical_angles(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2, f32 *o1, f32 *o2)
{
    f32 dz;
    f32 dy; // unused
    f32 dx; //these 3 are probably a f32[3]^
    f32 ft2;
    f32 horz_dist;
    f32 dist; // unused

    dx = x2 - x1;
    dy = y2 - y1;
    dz = z2 - z1;
    ft2 = (dx * dx) + (dz * dz);

    horz_dist = sqrtf(ft2);

    if (horz_dist > 0.01)
    {
        *o2 = ml_acosf(dx / horz_dist);

        if (dz < 0)
            *o2 = 180 - *o2;

        if (dx < 0)
            *o2 = 360 - *o2;
    }
    else
    {
        *o2 = 0;
    }


    dist = sqrtf((dy * dy) + ft2);

    if (dist > 0.01)
    {
        *o1 = ml_acosf(dy / dist);

        if (horz_dist < 0)
            *o1 = 180 - *o1;

        if (dy < 0)
            *o1 = 360 - *o1;
    }
    else
    {
        *o1 = 0;
    }
}

f32 func_802575BC(f32 val)
{
    return (sinf(val * BAD_PI + -BAD_PI/2) + 1) / 2.0;
}

bool ml_timer_update(f32 *timer, f32 delta) {
    if (*timer > 0) {
        *timer -= delta;

        if (*timer <= 0) {
            *timer = 0;
            return TRUE;
        }
    }

    return FALSE;
}

f32 ml_map_f(f32 val, f32 in_min, f32 in_max, f32 out_min, f32 out_max)
{
    f32 result;

    if (in_max != in_min)
    {
        if (out_min < out_max)
        {
            result = (((val - in_min) / (in_max - in_min)) * (out_max - out_min)) + out_min;

            if (result > out_max)
                return out_max;

            if (result < out_min)
                return out_min;
        }
        else
        {
            result = (((val - in_min) / (in_max - in_min)) * (out_max - out_min)) + out_min;

            if (result < out_max)
                return out_max;

            if (result > out_min)
                return out_min;
        }

        return result;
    }

    return out_max;
}

bool ml_isNonzero_vec3f(f32 vec[3])
{
    return vec[0] != 0 || vec[1] != 0 || vec[2] != 0;
}

f32 ml_min_f(f32 arg0, f32 arg1)
{
    return arg0 < arg1 ? arg0 : arg1;
}

f32 mlAbsF(f32 arg0)
{
    return arg0 > 0 ? arg0 : -arg0;
}

void func_80258A4C(
    f32 this_position[3], f32 this_yaw, f32 target_position[3],
    f32 *horizontal_distance, f32 *distance_in_front, f32 *side_angle_radian)
{
    f32 dst[3];
    f32 direction[3];

    TUPLE_DIFF_COPY(dst, target_position, this_position)
    dst[1] = 0;

    *horizontal_distance = sqrtf(_SQ3(dst[0], dst[1], dst[2]));

    direction[2] = 0;
    direction[1] = 0;
    direction[0] = 100;

    ml_vec3f_yaw_rotate_copy(direction, direction, this_yaw);

    *distance_in_front = TUPLE_DOT_PRODUCT(dst, direction);

    *side_angle_radian = func_80256AB4(direction[0], direction[2], dst[0], dst[2]);

    if (*distance_in_front < 0)
        *side_angle_radian = *side_angle_radian < 0 ? -1 : 1;
}

void ml_vec3f_clear(f32 dst[3])
{
    dst[2] = 0;
    dst[1] = 0;
    dst[0] = 0;
}

void ml_vec3f_copy(f32 dst[3], f32 src[3])
{
    TUPLE_COPY(dst, src)
}

void ml_vec3f_diff_copy(f32 dst[3], f32 src1[3], f32 src2[3])
{
    TUPLE_DIFF_COPY(dst, src1, src2)
}

void ml_vec3f_diff(f32 dst[3], f32 src[3])
{
    TUPLE_DIFF(dst, src)
}

void ml_vec3f_add(f32 dst[3], f32 src1[3], f32 src2[3])
{
    TUPLE_ADD_COPY(dst, src1, src2)
}

void ml_vec3f_scale(f32 vec[3], f32 scale)
{
    TUPLE_SCALE(vec, scale)
}

void ml_vec3f_scale_copy(f32 dst[3], f32 src[3], f32 scale)
{
    TUPLE_SCALE_COPY(dst, src, scale)
}

f32 mlDiffDegF(f32 arg0, f32 arg1)
{
    f32 diff = arg0 - arg1;

    while (diff > 180)
        diff -= 360;
    
    while (diff <= -180)
        diff += 360;
    
    return diff;
}

bool ml_vec3f_point_within_horizontal_distance(f32 vec[3], f32 x, f32 z, f32 distance)
{
    f32 diff[3];

    diff[0] = x - vec[0];
    diff[1] = 0;
    diff[2] = z - vec[2];

    return _SQ3(diff[0], 0, diff[2]) <= distance * distance;
}

bool ml_vec3f_within_horizontal_distance(f32 vec1[3], f32 vec2[3], f32 distance)
{
    f32 diff[3];

    diff[0] = vec1[0] - vec2[0];
    diff[2] = vec1[2] - vec2[2];

    return _SQ3(diff[0], 0, diff[2]) < distance * distance;
}

bool ml_vec3f_within_distance(f32 vec1[3], f32 vec2[3], f32 distance)
{
    f32 t[3];

    TUPLE_DIFF_COPY(t, vec2, vec1)
    return LENGTH_SQ_VEC3F(t) <= distance * distance;
}

// --- src/core2/ch/drips.c

void func_80359A40(f32 position[3], struct_core2_D2AB0 *arg1, s32 cnt){
    ParticleEmitter *pCtrl = partEmitMgr_newEmitter(cnt);
    particleEmitter_setSprite(pCtrl, ASSET_70C_SPRITE_RIPPLE);
    particleEmitter_setDrawMode(pCtrl, PART_EMIT_ROTATABLE);
    particleEmitter_setRGB(pCtrl, D_80372AE4);
    particleEmitter_setPosition(pCtrl, position);
    particleEmitter_setStartingScaleRange(pCtrl, 0.1f, 0.1f);
    particleEmitter_setFinalScaleRange(pCtrl, 1.0f, 1.4f);
    particleEmitter_setSpawnIntervalRange(pCtrl, arg1->unk0, arg1->unk4);
    particleEmitter_setParticleLifeTimeRange(pCtrl, arg1->unk8, arg1->unkC);
    particleEmitter_setFade(pCtrl, 0.0f, 0.5f);
    particleEmitter_emitN(pCtrl, cnt);
}

// --- src/core2/code_66D90.c

void func_802EDD68(ParticleEmitter *caller, f32 pos[3]){
    fxRipple_802F3554(0, pos);
}

ParticleEmitter *func_802EDD8C(f32 pos[3], f32 xz_range, f32 arg2){
    ParticleEmitter *pCtrl = pem_getEmitterByIndex(D_803808F0);
    particleEmitter_setSprite(pCtrl, ASSET_70A_SPRITE_BUBBLE_1);
    particleEmitter_setDrawMode(pCtrl, 4);
    particleEmitter_setAlpha(pCtrl, 0xff);
    particleEmitter_setAccelerationRange( pCtrl,
        0.0f, 150.0f, 0.0f,
        0.0f, 150.0f, 0.0f
    );
    particleEmitter_func_802EFA18(pCtrl, 1);
    func_802EFA34(pCtrl, arg2);
    particleEmitter_setParticleCallback(pCtrl, func_802EDD68);
    particleEmitter_setFade(pCtrl, 0.0f, 0.8f);
    particleEmitter_setParticleLifeTimeRange(pCtrl, 4.0f, 4.0f);
    particleEmitter_setSpawnPositionRange( pCtrl,
        -xz_range, 0.0f, -xz_range,
        xz_range, 0.0f, xz_range
    );
    particleEmitter_setPosition(pCtrl, pos);
    particleEmitter_setRGB(pCtrl, D_80368850);
    particleEmitter_setStartingScaleRange(pCtrl, 0.05f, 0.09f);
    particleEmitter_setFinalScaleRange(pCtrl, 0.05f, 0.09f);
    func_802EFF50(pCtrl, 10.0f);
    func_802EFF5C(pCtrl, 0.25f, 0.25f, 0.0f);
    func_802EFF7C(pCtrl, 0.0f, 0.1f, 0.0f);
    func_802EFF9C(pCtrl, 0.2f);

    return pCtrl;
}

// --- src/core2/code_6CD20.c

void func_802F3CF8(f32 arg0[3], s32 arg1, s32 arg2){
    ParticleEmitter *pCtrl;
    if(arg2 < 3){
        pCtrl = pem_getEmitterByIndex(D_80380A70);
        particleEmitter_setSprite(pCtrl, D_80368D80[arg2]);
        particleEmitter_setFade(pCtrl, 0.4f, 0.8f);
        particleEmitter_setPosition(pCtrl, arg0);
        particleEmitter_setAngularVelocityRange(pCtrl, 
            0.0f, 0.0f, 200.0f,
            0.0f, 0.0f, 240.0f
        );
        func_802EFF50(pCtrl, 1.0f);
        particleEmitter_setFade(pCtrl, 0.1f, 0.5f);
        particleEmitter_setStartingScaleRange(pCtrl, 0.1f, 0.2f);
        particleEmitter_setFinalScaleRange(pCtrl, 0.4f, 0.5f);
        particleEmitter_setParticleLifeTimeRange(pCtrl, 0.75f, 0.75f);
        particleEmitter_setVelocityAccelerationAndPositionRanges(pCtrl, &D_80368D88);
        if(arg1 == 0){
            particleEmitter_setDrawMode(pCtrl, PART_EMIT_NO_DEPTH);
        }
        particleEmitter_emitN(pCtrl, 12);
    }
}

// --- src/core2/code_6D030.c

void func_802F3FC0(ParticleEmitter *this, f32 pos[3]){
    fxRipple_802F3554(0, pos);
}

void func_802F3FE4(f32 pos[3]){
    ParticleEmitter *pCtrl;
    pCtrl = func_802F4094(pos, 20.0f);
    particleEmitter_setParticleVelocityRange(pCtrl,
        -180.0f, 400.0f, -180.0f,
        180.0f, 700.0f, 180.0f
    );
    particleEmitter_emitN(pCtrl, 20);
}

ParticleEmitter *func_802F4094(f32 pos[3], f32 arg1){
    ParticleEmitter *pCtrl;
    static s32 D_80368DD0[3] = {0xff, 0xff, 0xfe};


    pCtrl = pem_getEmitterByIndex(D_80380A90);
    particleEmitter_setSprite(pCtrl, ASSET_70B_SPRITE_BUBBLE_2);
    particleEmitter_setAlpha(pCtrl, 180);
    particleEmitter_setAccelerationRange(pCtrl,
        0.0f, -1300.0f, 0.0f,
        0.0f, -1300.0f, 0.0f
    );
    particleEmitter_func_802EFA18(pCtrl, 1);
    func_802EFA04(pCtrl, pos[1]);
    particleEmitter_setParticleCallback(pCtrl, func_802F3FC0);
    particleEmitter_setFade(pCtrl, 0.0f, 0.8f);
    particleEmitter_setSpawnPositionRange(pCtrl,
        -arg1, 0.0f, -arg1,
        arg1, 0.0f, arg1
    );
    particleEmitter_setPosition(pCtrl, pos);
    particleEmitter_setRGB(pCtrl, D_80368DD0);
    particleEmitter_setStartingScaleRange(pCtrl, 0.02f, 0.04f);
    particleEmitter_setFinalScaleRange(pCtrl, 0.01f, 0.01f);
    particleEmitter_setParticleLifeTimeRange(pCtrl, 2.0f, 2.0f);
    func_802EFF50(pCtrl, 10.0f);
    return pCtrl;
}

// --- src/core2/code_6D270.c

void func_802F4200(f32 arg0[3]){
    particleEmitter_emitN(func_802F4274(arg0), 1);
}

ParticleEmitter *func_802F4274(f32 arg0[3]) {
    f32 sp44[3];
    f32 sp38[3];
    f32 sp2C[3];
    f32 sp28;
    ParticleEmitter *temp_v0;
    s32 sp20;

    ml_vec3f_copy(sp2C, arg0);
    func_8024559C(sp2C, &sp20, &sp28);
    sp2C[1] = sp28 + 14.0f;
    viewport_getPosition_vec3f(sp38);
    sp44[0] = sp38[0] - sp2C[0];
    sp44[2] = sp38[2] - sp2C[2];
    sp44[1] = 0.0f;
    ml_vec3f_set_length_copy(sp44, sp44, 20.0f);
    sp2C[0] += sp44[0];
    sp2C[1] += sp44[1];
    sp2C[2] += sp44[2];
    temp_v0 = pem_getEmitterByIndex(D_80380AA0);
    if (sp20 != 0) {
        func_802EFAB0(temp_v0, sp20, sp2C[1]);
    }
    particleEmitter_setSprite(temp_v0, ASSET_42A_UNKNOWN);
    particleEmitter_setAlpha(temp_v0, 0xFF);
    particleEmitter_setFade(temp_v0, 0, 0.78f);
    particleEmitter_setStartingFrameRange(temp_v0, 0, 0);
    particleEmitter_setParticleFramerateRange(temp_v0, 25.7142868f, 25.7142868f);
    particleEmitter_setParticleLifeTimeRange(temp_v0, 0.7f, 0.7f);
    particleEmitter_setPosition(temp_v0, sp2C);
    particleEmitter_setRGB(temp_v0, D_80368DE0);
    particleEmitter_setStartingScaleRange(temp_v0, 0.8, 0.8);
    particleEmitter_setFinalScaleRange(temp_v0, 0.8, 0.8);
    return temp_v0;
}

// --- src/core2/code_7060.c

void func_8028E9C4(s32 arg0, f32 arg1[3]) {
    switch(arg0){
        case 1: //L8028E9EC
            baModel_getPosition(arg1);
            break;

        case 2: //L8028E9FC
            baModel_802924E8(arg1);
            break;

        case 3: //L8028EA0C
            baModel_8029223C(arg1);
            break;

        case 4: //L8028EA1C
            baModel_80292260(arg1);
            break;

        case 5: //L8028EA2C
            playerPosition_get(arg1);
            switch(bsStoredState_getTransformation()){
                case TRANSFORM_3_PUMPKIN: //L8028EA68
                    if(gsworld_getMap() == MAP_1B_MMM_MAD_MONSTER_MANSION){
                        arg1[1] += 100.0f;
                    }
                    else{
                        arg1[1] += 70.0f;
                    }
                    break;

                case TRANSFORM_2_TERMITE: //L8028EAAC
                    arg1[1] += 110.0f;
                    break;

                case TRANSFORM_5_CROC: //L8028EAC4
                    arg1[1] += 40.0f;
                    break;

                case TRANSFORM_4_WALRUS: //L8028EADC
                    arg1[1] += 75.0f;
                    break;

                case TRANSFORM_6_BEE: //L8028EAF4
                    arg1[1] += 85.0f;
                    break;

                case TRANSFORM_1_BANJO: //L8028EB0C
                default:
                    arg1[1] += 100.0f;
                    break;
            }   
            break;

        case 0: //L8028EB24
        default:
            player_getPosition(arg1);
            break;
    }
}

// --- src/core2/code_9E370.c

Actor * marker_getActorAndRotation(ActorMarker *marker,f32 rotation[3])
{   Actor *actor = &suBaddieActorArray->data[marker->actrArrayIdx];
    rotation[0] = actor->pitch;
    rotation[1] = actor->yaw;
    rotation[2] = actor->roll;
    return actor;
}

void func_803255FC(Actor *this) {
    switch (this->unk124_5) {
    default:
        break;

    case 0:
        if (randf() < 0.03) {
            this->unk124_5 = 1;
        }
        break;

    case 1:
        if (this->unk124_3 == 3) {
            this->unk124_5 = 2;
        } else {
            this->unk124_3++;
        }
        break;

    case 2:
        this->unk124_3--;
        if (this->unk124_3 == 0) {
            this->unk124_5 = 0;
        }
        break;
    }
    modelRender_setAppendageVisibility(1, this->unk124_3 + 1);
    modelRender_setAppendageVisibility(2, this->unk124_3 + 1);
}

void func_80325760(Actor *this) {
    modelRender_setAppendageVisibility(1, 4);
    modelRender_setAppendageVisibility(2, 4);
}

void actor_update_func_80326224(Actor *this){
    func_80343DEC(this);
}

void actor_setOpacity(Actor *this, s32 alpha){
    this->unk124_11 = 3; //blend mode?
    this->alpha_124_19 = alpha;
}

void func_803262B8(Actor *this){
    this->unk124_11 = 0;
    this->alpha_124_19 = 0xff;
}

void func_803262E4(Actor *this){
    this->alpha_124_19 = 0;
    this->unk124_11 = 1;
}

void func_80326310(Actor *this){
    this->unk124_11 = 2;
}

void func_80326324(Actor *this) {
    if (this->marker->unk2C_2) {
        this->unk1C[1] += time_getDelta();
        if (this->unk1C[0] < this->unk1C[1]) {
            this->unk1C[1] = this->unk1C[0];
        }
        switch (this->unk124_11) {                  /* switch 1; irregular */
            case 1:                                 /* switch 1 */
                this->alpha_124_19 = (this->unk1C[0] != 0.0f) ? (s32)(255.0f *(this->unk1C[1] / this->unk1C[0])) : 0xFF;
                if (255.0 == this->alpha_124_19) {
                    this->unk124_11 = 0;
                }
                break;

            case 2:                                 /* switch 1 */
                this->alpha_124_19 = (this->unk1C[0] != 0.0f) ? (0xFF - (s32) ((this->unk1C[1] / this->unk1C[0]) * 255.0f)) : 0;
                if (this->alpha_124_19 == 0) {
                    this->unk124_11 = 0;
                }
                break;
        }
    } else {
        switch (this->unk124_11) {                        /* irregular */
            case 1:
                this->alpha_124_19 = MIN(255.0,this->alpha_124_19 + 7.0);
                if (255.0 == this->alpha_124_19) {
                    this->unk124_11 = 0;
                }
                break;

            case 2:
                this->alpha_124_19 = MAX(0.0, this->alpha_124_19 - 7.0);
                if (this->alpha_124_19 == 0) {
                    marker_despawn(this->marker);
                }
                break;
            }
    }
}

Actor *actorArray_findClosestActorFromActorId(f32 position[3], enum actor_e actor_id, s32 exclude_state, f32 *min_distance_ptr) {
    Actor *begin;
    Actor *i_actor;
    f32 i_dist;
    f32 min_dist;
    s32 *closest_actor;

    if (suBaddieActorArray != NULL) {
        begin = suBaddieActorArray->data;
        closest_actor = NULL;
        min_dist = 1e+10f;
        for(i_actor = begin; (i_actor - begin) < suBaddieActorArray->cnt; i_actor++){
            if ( ((actor_id == i_actor->modelCacheIndex) || (actor_id < 0)) 
                 && (exclude_state != i_actor->state) 
                 && (i_actor->modelCacheIndex != ACTOR_17_PLAYER_SHADOW) 
                 && (i_actor->modelCacheIndex != 0x108) 
                 && !i_actor->despawn_flag
            ) {
                i_dist = ml_vec3f_length(position, i_actor->position);
                if (i_dist < min_dist) {
                    min_dist = i_dist;
                    closest_actor = i_actor;
                }
            }
        }
        if (min_distance_ptr != NULL) {
            *min_distance_ptr = min_dist;
        }
        return closest_actor;
    }
    return NULL;
}

s32 actorArray_actorCount(enum actor_e actor_id) {
    Actor *begin;
    Actor *end;
    Actor *i_actor;
    s32 var_v1;

    var_v1 = 0;
    begin = suBaddieActorArray->data;
    end = begin + suBaddieActorArray->cnt;
    for(i_actor = begin; i_actor < end; i_actor++){
        if ((actor_id == i_actor->modelCacheIndex) && !i_actor->despawn_flag) {
            var_v1 += 1;
        }
    }
    return var_v1;
}

Actor *actorArray_findActorFromActorId(enum actor_e actor_id) {
    Actor *begin;
    Actor *end;
    Actor *i_actor;

    begin = suBaddieActorArray->data;
    end = begin + suBaddieActorArray->cnt;
    for(i_actor = begin; i_actor < end; i_actor++){
        if ((actor_id == i_actor->modelCacheIndex) && !i_actor->despawn_flag) {
            return i_actor;
        }
    }
    return NULL;
}

bool func_803270B8(f32 arg0[3], f32 arg1, enum marker_collision_func_type_e arg2, int (*arg3)(Actor *), ActorMarker * arg4){
    bool var_s4;
    Actor * start;
    Actor * i_ptr;

    var_s4 = FALSE;
    start = &suBaddieActorArray->data[0];
    for(i_ptr = start; (suBaddieActorArray != NULL) && (i_ptr - start < suBaddieActorArray->cnt); i_ptr++){
        if( !i_ptr->despawn_flag 
            && i_ptr->marker->collidable 
            && ((arg3 == NULL) || arg3(i_ptr)) 
            && ml_vec3f_within_distance(i_ptr->position, arg0, arg1)
        ) {
            if (i_ptr->marker->unk58 == NULL || i_ptr->marker->unk58(i_ptr->marker, arg4)
            ) {
                var_s4 = TRUE;
                if (!func_8033D410(arg4, i_ptr->marker)) {
                    marker_callCollisionFunc(i_ptr->marker, arg4, arg2);
                }
            }
        }
    }
    return var_s4;
}

void func_8032728C(f32 arg0[3], f32 arg1, s32 arg2, int (*arg3)(Actor *)){
    func_803270B8(arg0, arg1, arg2, arg3, baMarker_get());
}

Actor *actor_new(s32 position[3], s32 yaw, ActorInfo* actorInfo, u32 flags){
    ActorAnimationInfo * sp54;
    s32 i;
    f32 sp44[3];
    s32 slot = kz_free_slot(); /* port: they never move */

    if (slot < 0) return NULL;
    suLastBaddie = &suBaddieActorArray->data[slot];
    bzero(suLastBaddie, sizeof(Actor));
#if 0
    
    if(suBaddieActorArray == NULL){
        suBaddieActorArray = (ActorArray *)bk_malloc(sizeof(ActorArray) + 20*sizeof(Actor));
        suBaddieActorArray->cnt = 0;
        suBaddieActorArray->max_cnt = 20;
    }
    
    if(suBaddieActorArray->cnt + 1 > suBaddieActorArray->max_cnt){
        suBaddieActorArray->max_cnt = suBaddieActorArray->cnt + 5;
        suBaddieActorArray = (ActorArray *)bk_realloc(suBaddieActorArray, sizeof(ActorArray) + suBaddieActorArray->max_cnt*sizeof(Actor));
    }

    ++suBaddieActorArray->cnt;
    suLastBaddie = &suBaddieActorArray->data[suBaddieActorArray->cnt - 1];
#endif

    suLastBaddie->actor_info = actorInfo;
    suLastBaddie->unk10_25 = 0;
    suLastBaddie->unk10_18 = 0;
    suLastBaddie->state = actorInfo->startAnimation;
    suLastBaddie->position_x = (f32)position[0];
    suLastBaddie->position_y = (f32)position[1];
    suLastBaddie->position_z = (f32)position[2];
    suLastBaddie->actorTypeSpecificField = 0;
    suLastBaddie->yaw = (f32) yaw;
    suLastBaddie->yaw_ideal = (f32) yaw;
    suLastBaddie->pitch = 0.0f;
    suLastBaddie->roll = 0.0f;
    suLastBaddie->unk6C = 0.0f;
    suLastBaddie->actor_specific_1_f = 0.0f;
    suLastBaddie->unk10_12 = 0;
    suLastBaddie->unk38_0 = 0;
    suLastBaddie->unk38_31 = 0;
    suLastBaddie->unk58_0 = 1;
    suLastBaddie->unk40 = 0;
    suLastBaddie->unk44_31 = 0;
    suLastBaddie->despawn_flag = 0;
    suLastBaddie->unk44_14 = -1;
    suLastBaddie->unk48 = 0.0f;
    suLastBaddie->unk4C = 100.0f;
    suLastBaddie->unk10_1 = 1;
    suLastBaddie->unkF4_30 = 0;
    suLastBaddie->unkF4_29 = 0;
    suLastBaddie->scale = 1.0f;
    suLastBaddie->unk124_7 = 0;
    suLastBaddie->unk124_6 = 1;
    suLastBaddie->modelCacheIndex = actorInfo->actorId;
    suLastBaddie->unk44_2 = FALSE;
    suLastBaddie->marker = kz_new_marker(slot, position, actorInfo);
    suLastBaddie->marker->unk3E_0 = 1;
    suLastBaddie->unk138_28 = 1;
#if VERSION != VERSION_USA_1_0
    suLastBaddie->unk3C = flags;
#endif
    suLastBaddie->unk10_3 = -1;
    suLastBaddie->unk10_4 = 0;
    suLastBaddie->unk10_8 = 0;
    suLastBaddie->unk10_7 = 0;
    suLastBaddie->unk10_6 = 0;
    suLastBaddie->unk54 = 0.0f;
    suLastBaddie->anctrl_asset_id = 0;
    suLastBaddie->unk5C = 0.0f;
    suLastBaddie->unkF4_31 = 0;
    suLastBaddie->unk138_30 = 0;
    suLastBaddie->unk138_3 = 0;
    suLastBaddie->unk38_21 = 0;
    suLastBaddie->unk38_13 = 0;
    suLastBaddie->unk78_22 = 0;
    suLastBaddie->unk78_31 = 0;
    suLastBaddie->unk74 = 0.0f;
    suLastBaddie->unk70 = 0.0f;
    suLastBaddie->unkF4_24 = 0;
    suLastBaddie->unk140 = 0.0f;
    suLastBaddie->unk144 = 0.0f;
    suLastBaddie->unk44_1 = 0;
    suLastBaddie->unk44_0 = 0;
    suLastBaddie->initialized = FALSE;
    suLastBaddie->volatile_initialized = FALSE;
    suLastBaddie->lifetime_value = 0.0f;
    suLastBaddie->is_bundle = FALSE;
    suLastBaddie->unk104 = NULL;
    suLastBaddie->partnerActor = NULL;
    suLastBaddie->unk158[0] = NULL;
    suLastBaddie->unk158[1] = NULL;
    suLastBaddie->secondaryId = 0;
    suLastBaddie->unk124_31 = 0;
    suLastBaddie->unkF4_20 = 0;
    suLastBaddie->sound_timer = 0.0f;
    marker_setModelId(suLastBaddie->marker, actorInfo->modelId);
    marker_setActorUpdateFunc(suLastBaddie->marker, actorInfo->update_func);
    marker_setActorUpdate2Func(suLastBaddie->marker, actorInfo->update2_func);
    ml_vec3f_clear(suLastBaddie->unk1C);
    ml_vec3f_clear(suLastBaddie->velocity);
    ml_vec3f_clear(suLastBaddie->spawn_position);
    suLastBaddie->stored_anctrl_index = 0;
    suLastBaddie->unk58_2 = 1;
    suLastBaddie->stored_anctrl_playbackType_ = 0;
    suLastBaddie->stored_anctrl_forwards = 0;
    suLastBaddie->stored_anctrl_smoothTransistion = 0;
    suLastBaddie->stored_anctrl_duration = 0.0f;
    suLastBaddie->stored_anctrl_timer = 0.0f;
    suLastBaddie->unk138_19 = 0;
    suLastBaddie->stored_anctrl_subrangeMin = 0.0f;
    suLastBaddie->stored_anctrl_subrangeMax = 1.0f;
    suLastBaddie->unkF4_22 = 0;
    suLastBaddie->unk58_1 = 0;
    suLastBaddie->unk138_29 = 0;
    suLastBaddie->unk18 = actorInfo->animations;
    suLastBaddie->anctrl = NULL;
    suLastBaddie->stored_anctrl_timer = 0.0f;
    suLastBaddie->unk130 = 0;
    suLastBaddie->unk124_5 = 0;
    suLastBaddie->unk124_3 = 0;
    suLastBaddie->unk138_9 = 0;
    suLastBaddie->unk138_8 = 0;
    suLastBaddie->unk138_25 = 0;
    suLastBaddie->unk16C_3 = 0;
    suLastBaddie->unk16C_2 = 0;
    suLastBaddie->unk16C_1 = 0;
    suLastBaddie->unk16C_0 = 0;
    suLastBaddie->unk17C_31 = 0;
    suLastBaddie->unk14C[0] = NULL;
    suLastBaddie->unk14C[1] = NULL;
    suLastBaddie->unk138_27 = 0;
    suLastBaddie->has_met_before = FALSE;
    suLastBaddie->unk138_23 = 0;
    suLastBaddie->unk138_22 = 0;
    suLastBaddie->unk138_21 = 0;
    suLastBaddie->unk138_20 = 0;
    suLastBaddie->unk174 = 0.0f;
    suLastBaddie->unk178 = 0.0f;
    if( actorInfo->animations){
        sp54 = &suLastBaddie->unk18[suLastBaddie->state];
        if(sp54->index != 0){
            suLastBaddie->anctrl = anctrl_new(0);
            anctrl_reset(suLastBaddie->anctrl);
            anctrl_setIndex(suLastBaddie->anctrl, sp54->index);
            anctrl_setDuration(suLastBaddie->anctrl, sp54->duration);
            anctrl_start(suLastBaddie->anctrl, "subaddie.c", VER_SELECT(0x4A5, 0x4A6, 0, 0));
        }
    }//L80327BA8
    suLastBaddie->unk124_11 = 0;
    suLastBaddie->alpha_124_19 = 0xff;
    suLastBaddie->depth_mode = MODEL_RENDER_DEPTH_FULL;
    suLastBaddie->unk124_0 = suLastBaddie->unk138_31 = 1;
    for(i = 0; i < 0; i++){
        ((s32 *)suLastBaddie->unk7C)[i] = 0;
    }
    for(i = 0; i < 0; i++){
        ((s32 *)suLastBaddie->unkBC)[i] = 0;
    }
    if(flags & ACTOR_FLAG_UNKNOWN_0){
        suLastBaddie->unk10_25 = func_80306DDC(position) + 1;
        if(suLastBaddie->unk10_25 == 0){
            suLastBaddie->unk10_25 = 0;
        }else{
            sp44[0] = (f32)position[0];
            sp44[1] = (f32)position[1];
            sp44[2] = (f32)position[2];
            suLastBaddie->unk10_18 = func_80307258(&sp44, suLastBaddie->unk10_25 - 1, 0) + 1;
        }
    }//L80327D30

    if(flags & ACTOR_FLAG_UNKNOWN_2){
        suLastBaddie->unk10_1 = 0;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_3){
        suLastBaddie->unkF4_30 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_1){
        suLastBaddie->marker->unk44 = &kz_shared_points;
    }
    else if(flags & ACTOR_FLAG_UNKNOWN_6){
        suLastBaddie->marker->unk44 = &kz_points[slot];
    }

    if(flags & ACTOR_FLAG_UNKNOWN_12){
    }

    suLastBaddie->unk148 = 0;
    if(flags & ACTOR_FLAG_UNKNOWN_11){
        suLastBaddie->unk148 = skeletalAnim_new();
    }

    if(flags & ACTOR_FLAG_UNKNOWN_14){
    }

    if (flags & ACTOR_FLAG_UNKNOWN_4) {
        suLastBaddie->unk124_31 = 0xFFF;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_7){
        suLastBaddie->unkF4_22 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_19){
        suLastBaddie->unk58_1 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_8){
        suLastBaddie->unk130 = func_803255FC;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_9){
        suLastBaddie->marker->unk40_21 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_15){
        suLastBaddie->marker->unk40_20 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_17){
        suLastBaddie->marker->unk40_22 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_22){
        suLastBaddie->marker->unk40_19 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_16){
        suLastBaddie->unk138_9 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_18){
        suLastBaddie->unk138_8 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_21){
        suLastBaddie->unk138_25 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_23){
        suLastBaddie->unk16C_3 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_24){
        suLastBaddie->unk16C_2 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_25){
        suLastBaddie->unk16C_1 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_26){
        suLastBaddie->unk17C_31 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_13){
        suLastBaddie->unk138_29 = 1;
    }

    if(flags & ACTOR_FLAG_UNKNOWN_20){
        suLastBaddie->unk58_2 = 0;
    }

    suLastBaddie->unk154 = 0x005e0000;
    suLastBaddie->marker->unk54 = func_8032B5C0;

    
    for(i = 0; i < 3; ++i){
        suLastBaddie->unk164[i] = 0x63;
    }

    suLastBaddie->unk170 = -10.0f;
    suLastBaddie->unk138_7 = 0;
    suLastBaddie->unk3C = flags;
    
    kz_made(slot, position, yaw);
    return suLastBaddie;
}

Actor *actor_spawnWithYaw_s32(enum actor_e id, s32 pos[3], s32 rot){
    return __actor_spawnWithYaw_s32(id, pos, rot);
}

Actor *actor_spawnWithYaw_f32(enum actor_e id, f32 pos[3], s32 rot){
    s32 pos_float[3];
    int i;

    for(i = 0; i< 3; i++){
        pos_float[i] = pos[i];
    }

    return __actor_spawnWithYaw_s32(id, &pos_float, rot);
}

Actor * spawn_child_actor(enum actor_e id, Actor ** parent){
    Actor *child;
    ActorMarker * sp28 =  (*parent)->marker;
    s32 sp1C[3];
    sp1C[0] = (*parent)->position_x;
    sp1C[1] = (*parent)->position_y;
    sp1C[2] = (*parent)->position_z;
    child = __actor_spawnWithYaw_s32(id, sp1C, (*parent)->yaw);
    *parent = marker_getActor(sp28);
    return child;
}

void func_80328478(f32 arg0[3], f32 arg1, f32 arg2){
    f32 sp1C[3];
    sp1C[0] = arg2;
    sp1C[1] = 0.0f;
    sp1C[2] = 0.0f;
    ml_vec3f_yaw_rotate_copy(sp1C, sp1C, arg1 - 90.0);

    arg0[0] += sp1C[0]; 
    arg0[1] += sp1C[1]; 
    arg0[2] += sp1C[2]; 
}

static bool __subaddie_set_state(Actor *this, s32 state)
{
    ActorAnimationInfo *animInfo;
    s32 index;
    this->state = state;
    if (this->unk18 == 0)
        return FALSE;
    
    animInfo = this->unk18 + state;
    index = animInfo->index;
    if (1);

    if (index != 0){
        if (this->anctrl == NULL){
            this->anctrl = anctrl_new(0);
            anctrl_reset(this->anctrl);
        }
        anctrl_setIndex(this->anctrl, animInfo->index);
        anctrl_setDuration(this->anctrl, animInfo->duration);
        anctrl_setDirection(this->anctrl, mvmt_dir_forwards);
    }
    else if (this->anctrl) {
        anctrl_setPlaybackType(this->anctrl, ANIMCTRL_STOPPED);
        anctrl_setDirection(this->anctrl, mvmt_dir_forwards);
    }
    return TRUE;
}

void func_803285E8(Actor *this, f32 anim_start_position, int direction){
    anctrl_setStart(this->anctrl, anim_start_position);

    if (direction != -1) {
        anctrl_setDirection(this->anctrl, direction);
    }

    this->sound_timer = anim_start_position;
}

int func_8032863C(AnimCtrl *anim_ctrl, f32 min, f32 max) {
    f32 timer;
    s32 sp18;

    timer = anctrl_getAnimTimer(anim_ctrl);
    if ((timer < min) || (max <= timer)) {
        return -1;
    }
    sp18 = anctrl_isPlayedForwards(anim_ctrl);
    if( ((sp18 == 0) && (min <= timer) && (timer < (min + 0.015))) 
        || ((sp18 == 1) && (timer < max) && ((max - 0.015) <= timer))
    ) {
        sp18 = (sp18) ? 0 : 1;
        anctrl_setDirection(anim_ctrl, sp18);
        return sp18 + 2;
    }
    return sp18;
}

s32 func_80328748(AnimCtrl *anim_ctrl, f32 min, f32 max) {
    s32 sp24;
    f32 sp20;

    sp24 = func_8032863C(anim_ctrl, min, max);
    if (sp24 != -1) {
        return sp24;
    }
    sp20 = anctrl_getAnimTimer(anim_ctrl);
    if (anctrl_isPlayedForwards(anim_ctrl) == TRUE) {
        if (max <= sp20) {
            anctrl_setAnimTimer(anim_ctrl, max);
            anctrl_setDirection(anim_ctrl, 0);
            sp24 = 2;
        }
    } else if (sp20 < min) {
        anctrl_setAnimTimer(anim_ctrl, min);
        anctrl_setDirection(anim_ctrl, 1);
        sp24 = 3;
    }
    return sp24;
}

int func_8032881C(Actor *this){
    if(this->anctrl){
        if(anctrl_getPlaybackType(this->anctrl) == ANIMCTRL_ONCE){
            return anctrl_isStopped(this->anctrl);
        }
    }
    return 0;
}

int actor_animationIsAt(Actor *this, f32 arg1){
    f32 f2 = anctrl_getAnimTimer(this->anctrl);
    if(f2 == this->sound_timer){
        return 0;
    }
    else {
        if(anctrl_isPlayedForwards(this->anctrl)){
            if(this->sound_timer < f2){
                return this->sound_timer <= arg1 && arg1 < f2;
            }
            else{//L8032892C
                return this->sound_timer <= arg1 || arg1 < f2;
            }
        }
        else{
            if(f2 < this->sound_timer){
                return arg1 <= this->sound_timer && f2 < arg1;
            }
            else{//L8032892C
                return arg1 <= this->sound_timer || f2 < arg1;
            }
        }
    }
}

void func_803289EC(Actor *this , f32 anim_start_position, int direction){
    func_803285E8(this, anim_start_position, direction);
    anctrl_start(this->anctrl, "subaddie.c", VER_SELECT(0x6B1, 0x6B2, 0, 0));
}

int func_80328A2C(Actor *this, f32 arg1, s32 direction, f32 probability){
    if(randf() < probability){
        func_803289EC(this, arg1, direction);
        return 1;
    }
    else{
        return 0;
    }
}

void subaddie_set_state(Actor * this, u32 arg1){
    if(__subaddie_set_state(this, arg1) && this->anctrl){
        anctrl_start(this->anctrl, "subaddie.c", VER_SELECT(0x6CA, 0x6CB, 0, 0));
    }
}

void subaddie_set_state_forward(Actor * this, s32 arg1){
    subaddie_set_state_with_direction(this, arg1, 0.0f, 1);
}

void subaddie_set_state_looped(Actor * this, u32 arg1){
    if(__subaddie_set_state(this, arg1) && this->anctrl){
        anctrl_setPlaybackType(this->anctrl,  ANIMCTRL_LOOP);
        func_803289EC(this, 0.0f, 1);
    }
}

bool subaddie_maybe_set_state(Actor *this, s32 myAnimId, f32 chance){
    if(randf() < chance){
        subaddie_set_state(this, myAnimId);
        return TRUE;
    }
    return FALSE;
}

void subaddie_set_state_with_direction(Actor * this, s32 state, f32 anim_start_position, s32 direction){
    if (__subaddie_set_state(this, state) && this->anctrl) {
        func_803289EC(this, anim_start_position, direction);
    }
}

bool subaddie_maybe_set_state_position_direction(Actor *this, s32 state, f32 start_position, s32 direction, f32 probability) {
    if (randf() < probability) {
        if (__subaddie_set_state(this, state) && this->anctrl) {
            func_803285E8(this, start_position, direction);
            anctrl_start(this->anctrl, "subaddie.c", VER_SELECT(0x705, 0x706, 0, 0));
        }
        return TRUE;
    }
    return FALSE;
}

void subaddie_set_ideal_yaw(Actor * this, int arg1){
    int retVal = arg1;
    while(retVal < 0) retVal += 0x168;
    while(retVal >= 0x168) retVal -= 0x168;
    this->yaw_ideal = retVal;
}

void func_80328CA8(Actor *this, s32 angle) {
    s32 fixedAngle = angle;
    while (fixedAngle < 0) {
        fixedAngle += 360;
    }
    while (fixedAngle >= 360) {
        fixedAngle -= 360;
    }
    this->unk6C = fixedAngle;
}

void func_80328CEC(Actor * this, s32 arg1, s32 min, s32 max){
    f32 f12;
    int abs;
    f12 = (randf() - 0.5)*(max - min)*2;
    abs = (0.0f <= f12) ? min : -min;
    subaddie_set_ideal_yaw(this, abs + (arg1 + f12));
}

f32 func_80328DAC(Actor *this){
    return D_8036E598[this->unk10_3];
}

f32 func_80328DCC(Actor *this, f32 angle, f32 angle_ideal, s32 arg3) {
    f32 var_f2;
    s32 var_t16;

    if (angle_ideal == angle) {
        return angle;
    }

    var_f2 = angle_ideal - angle;
    if (var_f2 >= 180.0f) {
        var_f2 -= 360.0f;
    }
    if (var_f2 < -180.0f) {
        var_f2 += 360.0f;
    }

    if ((this->marker->id != 0x12) && (this->marker->unk2C_2 == 1) && ((var_f2 >= 50.0f) || (var_f2 < -50.0f))) {
        return angle_ideal;
    }
    var_f2 = var_f2 / func_80328DAC(this);
    var_t16 = arg3;
    var_f2 = (0.0f < var_f2) ? MIN(var_f2, var_t16) : MAX(var_f2, -arg3) ;

    var_f2 += angle;
    while (var_f2 < 0.0f) {
        var_f2 += 360.0f;
    }
    while (var_f2 >= 360.0f) {
            var_f2 -= 360.0f;
    }
    return var_f2;
}

void subaddie_turnToYaw(Actor *this, f32 arg1){
    this->yaw = func_80328DCC(this, this->yaw, this->yaw_ideal, (s32)arg1);
}

void func_80328FF0(Actor *arg0, f32 arg1) {
    arg0->pitch = func_80328DCC(arg0, arg0->pitch, arg0->unk6C, (s32) arg1);
}

int func_80329030(Actor *arg0, s32 arg1) {
    return !func_8032CA80(arg0, arg1);
}

s32 func_80329054(s32 arg0, s32 arg1) {
    return !func_8032CA80(arg0, arg1 + 4);
}

bool func_80329078(Actor *this, s32 arg1, s32 arg2){
    f32 sp1C[3];

    if(this->unk10_25 == 0)
        return TRUE;

    sp1C[0] = this->position[0];
    sp1C[1] = this->position[1];
    sp1C[2] = this->position[2];
    func_80328478(sp1C, arg1, arg2);
    if(func_80307258(sp1C, this->unk10_25 - 1, this->unk10_18 - 1) == -1){
        return FALSE;
    }
    return TRUE;
}

bool func_80329140(Actor *this, s32 arg1, s32 arg2){
    s32 var_v0;
    f32 sp20[3];

    sp20[0] = this->position[0];
    sp20[1] = this->position[1];
    sp20[2] = this->position[2];
    func_80328478(sp20, arg1, arg2);
    var_v0 = func_80309D58(sp20, this->unk10_18);
    if(this->unk10_18 == 0){
        this->unk10_18 = var_v0;
    }
    if(var_v0 == 0){
        if (this->unk10_18 != 0) 
            return FALSE;
    }
    return TRUE;
}

int func_80329210(Actor * arg0, f32 (* arg1)[3]){
    return arg0->unk10_25 < 1 
        || func_80307258(arg1, arg0->unk10_25 - 1, arg0->unk10_18-1) != -1;
}

bool func_80329260(Actor *this, f32 p1[3]){
    s32 var_v0;
    var_v0 = func_80309D58(p1, this->unk10_18);
    if(this->unk10_18 == 0){
        this->unk10_18 = var_v0;
    }
    if(var_v0 == 0 && this->unk10_18 != 0){
        return FALSE;
    }
    return TRUE;
}

bool func_803292E0(Actor *this){
    f32 player_position[3];
    if(this->unk10_25 == 0){
        return TRUE;
    }

    playerPosition_get(player_position);
    return func_80307258(player_position, this->unk10_25 - 1, this->unk10_18 - 1) != -1;
}

bool func_80329354(Actor *this){
    f32 sp1C[3];

    playerPosition_get(sp1C);
    return func_80329260(this, sp1C);
}

bool func_80329384(Actor *this, f32 arg1){
    f32 sp1C[3];

    if(this->unk10_25 == 0)
        return TRUE;

    playerPosition_get(sp1C);

    return func_80307258(sp1C, this->unk10_25 - 1, this->unk10_18 - 1) != -1
        && (sp1C[1] < (this->position[1] + arg1))
        && ((this->position[1] - arg1) < sp1C[1]);
}

bool func_8032944C(Actor *this){
    s32 v1;
    
    v1 = this->pitch - this->unk6C;
    return ((-3 <= v1) && (v1 <= 3));
}

bool func_80329480(Actor *this){
    s32 v1;

    v1 = this->yaw - this->yaw_ideal;
    return ((-3 <= v1) && (v1 <= 3));
}

bool func_803294B4(Actor *this, s32 arg1){
    s32 v1;

    v1 = this->yaw - this->yaw_ideal;
    return ((-arg1 <= v1) && (v1 <= arg1));
}

bool func_803294F0(Actor *this, s32 arg1, s32 arg2){
    s32 v1;

    v1 = this->yaw - arg2;
    return ((-arg1 <= v1) && (v1 <= arg1));
}

bool subaddie_playerIsWithinSphereAndActive(Actor *this, s32 dist) {
    if (func_8028F098()
        && !volatileFlag_get(VOLATILE_FLAG_BF)
        && subaddie_playerIsWithinSphere(this, dist)) {

        return TRUE;
    }

    return FALSE;
}

bool subaddie_playerIsWithinSphere(Actor *this, s32 dist){
    f32 sp24[3];
    f32 player_position[3];

    func_8028E964(sp24);
    playerPosition_get(player_position);
    sp24[1] = player_position[1];
    if( ( (this->position_x - sp24[0]) * (this->position_x - sp24[0])
          + (this->position_y - sp24[1]) * (this->position_y - sp24[1])
          + (this->position_z - sp24[2]) * (this->position_z - sp24[2]) 
        ) < dist*dist
    ){
        return TRUE;
    }
    return FALSE;
}

bool subaddie_playerIsWithinAsymmetricCylinder(Actor *this, s32 radius, s32 d_upper, s32 d_lower){
    f32 sp1C[3];

    player_getPosition(sp1C);

    if(((this->position[1] + d_upper) < sp1C[1]) || (sp1C[1] < (this->position[1] - d_lower))){
        return FALSE;
    }
    return subaddie_playerIsWithinSphere(this, radius);

}

bool subaddie_playerIsWithinCylinder(Actor *this, s32 radius, s32 d_y){
    return subaddie_playerIsWithinAsymmetricCylinder(this, radius, d_y, d_y);
}

bool func_803296D8(Actor *this, s32 dist){
    if(!this->unk124_7){
        return TRUE;
    }
    else{
        return subaddie_playerIsWithinSphereAndActive(this, dist);
    }
}

s32 func_8032970C(Actor *this){
    f32 sp24[3];
    f32 plyr_pos[3];

    func_8028E964(sp24);
    playerPosition_get(plyr_pos);
    sp24[1] = plyr_pos[1];
    return (s32) DIST_SQ_VEC3F(this->position, sp24);
}

s32 subaddie_getYawToPlayer(Actor *this){
    f32 sp1C[3];

    func_8028E964(sp1C);
    return (s32)func_80257204(this->position[0], this->position[2], sp1C[0], sp1C[2]);
}

s32 subaddie_getYawToPosition(Actor *arg0, f32 arg1[3]){
    return (s32)func_80257204(arg0->position[0], arg0->position[2], arg1[0], arg1[2]);
}

void func_803297FC(Actor *arg0, f32 *o1, f32 *o2){
    f32 player_pos[3];

    playerPosition_get(player_pos);
    ml_horizontal_and_vertical_angles(
        arg0->position[0], arg0->position[1], arg0->position[2],
        player_pos[0], player_pos[1], player_pos[2],
        o1, o2
    );
    *o1 = 360.0f - *o1;
}

void func_80329878(Actor *arg0, f32 arg1){
    arg0->actor_specific_1_f -= arg1;

    if (arg0->actor_specific_1_f < 0.0f) {
        arg0->actor_specific_1_f = 0.0f;
    }
}

void actor_playAnimationOnce(Actor *this){
    if(this->anctrl)
        anctrl_setPlaybackType(this->anctrl, ANIMCTRL_ONCE);
}

void actor_loopAnimation(Actor *this){
    if(this->anctrl)
        anctrl_setPlaybackType(this->anctrl,  ANIMCTRL_LOOP);
}

s32 func_80329904(ActorMarker *marker, s32 arg1, f32 *arg2) {
    vec3fArray_get_vec3f(marker->unk44, arg1, arg2);
    return marker->unk14_21;
}

Actor *marker_getActor(ActorMarker *this){
    return &(suBaddieActorArray->data[this->actrArrayIdx]);
}

Actor *subaddie_getLinkedActor(Actor *this){
    if(this->partnerActor == NULL)
        return NULL;
    return marker_getActor(this->partnerActor);
}

void actor_collisionOff(Actor* this){
    this->marker->collidable = FALSE;
}

void actor_collisionOn(Actor* this){
    this->marker->collidable = TRUE;
}

bool func_8032B38C(NodeProp *node, s32 arg1){
    return node->actorId == 0xF7;
}

void func_8032B3A0(Actor *this, ActorMarker *arg1) {
    f32 sp54[3];
    static s32 D_8036E5B0[4] = {0xFF, 0xFF, 0xFF, 0xC8};


    if (arg1 != NULL) {
        sp54[0] = this->position[0];
        sp54[1] = this->position[1] + func_8033229C(this->marker)*((this->unk16C_0) ? 0.5 : 1.0);
        sp54[2] = this->position[2];
        dustEmitter_emit(sp54, 0, D_8036E5B0, !this->unk16C_0, 0.75f, 0.0f, 125, 250, DUST_EMITTER_TYPE_DUST);
        func_802F3CF8(sp54, !this->unk16C_0, 
            (arg1->id == 1) ? 1 
            : (player_getTransformation() == TRANSFORM_5_CROC) ? 2
            : 0
        );
    }
}

void func_8032B4DC(Actor *this, ActorMarker *arg1, s32 arg2) {
    f32 sp3C[3];
    static s32 D_8036E5C0[4] = {0xFF, 0xFF, 0xFF, 0xC8};

    if (arg1 != NULL) {
        vec3fArray_get_vec3f(this->marker->unk44, arg2, &sp3C);
        dustEmitter_emit(sp3C, NULL, D_8036E5C0, !this->unk16C_0, 0.75f, 0.0f, 125, 250, DUST_EMITTER_TYPE_DUST);
        func_802F3CF8(sp3C, !this->unk16C_0, 
            (arg1->id == 1) ? 1 
            : (player_getTransformation() == TRANSFORM_5_CROC) ? 2
            : 0
        );
    }
}

// Port: func_803048E0 with func_8032B38C. An enemy inside a wall has a place marked in
// front of it, where its honeycomb comes out. At the enemy itself it sticks in the wall.
static NodeProp *prize_place(Actor *this) {
    NodeProp *place = nodeprop_findByActorIdAndActorPosition(0xF7, this);
    f32 reach = func_8033229C(this->marker) * 4.0f;
    f32 away[3];

    if (place == NULL) return NULL;
    away[0] = place->position_x - this->position[0];
    away[1] = place->position_y - this->position[1];
    away[2] = place->position_z - this->position[2];
    return away[0] * away[0] + away[1] * away[1] + away[2] * away[2] < reach * reach ? place : NULL;
}

void func_8032B5C0(ActorMarker *arg0, ActorMarker *arg1, CollisionParams *arg2) {
    Actor *this;
    s32 drop_bundle_num;
    s32 unk_bit_7;
    s32 hits_to_trigger;
    enum marker_collision_func_type_e sp64;
    s32 remaining_health;
    f32 player_yaw;
    f32 sp50[3];
    s32 sp4C;
    NodeProp *sp48;
    s32 sp3C[3];
    f32 sp38;
    s32 pad;

    this = marker_getActor(arg0);
    drop_bundle_num = collision_getDropBundleNum(arg2);
    unk_bit_7 = collision_getUnkBit7(arg2);
    hits_to_trigger = collision_getHitsToTrigger(arg2);
    sp64 = collision_getNextState(arg2);
    if (((baiFrame_getState() != 3) && func_8028F1E0()) || (collision_getDamageToPlayer(arg2) == 0)) {
        if (sp64 == 0) {
            if ((hits_to_trigger != 0) || (arg1->id == 0)) {
                if (hits_to_trigger <= 0) {
                    hits_to_trigger = 1;
                }
            } else{
                return;
            }
        }

        if (hits_to_trigger != 0) {
            remaining_health = MAX(0 , (this->unk164[sp64] - (100 / hits_to_trigger)));
            if ((this->unk164[sp64] = remaining_health) && (hits_to_trigger >= 2)) {
                unk_bit_7 /= 2;
            }
        }
        if (unk_bit_7 != 0) {
            bundle_setYaw(func_80257204(arg0->propPtr->position_x, arg0->propPtr->position_z, arg1->propPtr->position_x, arg1->propPtr->position_z) + 90.0f);
            D_8036E564 = unk_bit_7;
            if (this->unk138_25) {
                __bundle_spawnFromFirstActor(unk_bit_7 + BUNDLE_21__ICECUBE_B, this);
            } else {
                if ((this->marker->id < MARKER_1A1_BOSS_BOOM_BOX_LARGEST) ||
                    (this->marker->id >= MARKER_1A5_SANDYBUTT_EGG_TOLL))
                {
                    __bundle_spawnFromFirstActor(unk_bit_7 + BUNDLE_18__HONEYCOMB, this);
                }
            }
        }
        if (hits_to_trigger != 0) {
            if ((sp64 == 2) && this->unk16C_1) {
                func_8032B3A0(this, arg1);
            }
            if ((sp64 == 1) && this->unk16C_2) {
                func_8032B3A0(this, arg1);
            }

            if ((this->unk164[sp64] == 0) || ((sp64 != 0) && this->unk138_9)) {
                if (this->unk164[sp64] != 0) {
                    sp64 -= 1;
                }
                if (sp64 != 2) {
                    this->unk164[sp64] = 0x63;
                }
                if ((sp64 == 2) && (drop_bundle_num != 0)) {
                    player_yaw = player_getYaw();
                    sp3C[0] = (s32) this->position[0];
                    sp3C[1] = (s32) this->position[1];
                    sp3C[2] = (s32) this->position[2];
                    if (kz_has_points(arg0)) {
                        vec3fArray_get_vec3f(arg0->unk44, 0x20, sp50);
                    }
                    if (kz_has_points(arg0) && ((sp50[0] != 0.0f) || (sp50[1] != 0.0f) || (sp50[2] != 0.0f))) {
                        SPAWNQUEUE_ADD_BUNDLE_WITH_YAW_F32(drop_bundle_num + BUNDLE_15__JIGGY, sp50[0], sp50[1], sp50[2], player_yaw);
                    } else if (this->unk16C_3 && (sp48 = prize_place(this)) != NULL) {
                        sp50[0] = (f32) sp48->position_x;
                        sp50[1] = (f32) sp48->position_y;
                        sp50[2] = (f32) sp48->position_z;
                        SPAWNQUEUE_ADD_BUNDLE_WITH_YAW_F32(drop_bundle_num + BUNDLE_15__JIGGY, sp50[0], sp50[1], sp50[2], player_yaw);
                    } else {
                        sp38 = this->position[1] + func_8033229C(arg0);
                        SPAWNQUEUE_ADD_BUNDLE_WITH_YAW_F32(drop_bundle_num + BUNDLE_15__JIGGY, this->position[0], sp38, this->position[2], player_yaw);
                    }
                }
                marker_callCollisionFunc(arg0, arg1, sp64);
            }
            if ((sp64 != 0) && (unk_bit_7 != 0)) {
                sfx_playFadeShorthandDefault(SFX_1D_HITTING_AN_ENEMY_1, 1.0f, 25984, this->position, (s32)((500.0f + func_8033229C(arg0)) * 0.5), (s32)((500.0f + func_8033229C(arg0)) * 5));
            }
        }
    }
}

void func_8032BB88(Actor *this, s32 arg1, s32 arg2){
    s32 sp1C;

    sp1C = this->unk138_7;
    func_8025A4C4(arg1, arg2, &sp1C);
    this->unk138_7 = sp1C;
}

void func_8032BC18(Actor *this){
    func_80287784(this->anctrl, 0);
}

// --- src/core2/code_A4D00.c

bool func_8032BC90(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3) {
    f32 sp44[3];
    bool sp40;
    s32 phi_v0;
    f32 sp30[3];

    sp40 = actor->marker->propPtr->unk8_3;
    func_8028E964(sp30);

    actor->marker->propPtr->unk8_3 = 0;
    phi_v0 = func_80320B98(&sp30, actor->position, &sp44, actor->unk154);
    if (phi_v0 == 0) {
        phi_v0 = func_80320DB0(actor->position, func_8033229C(actor->marker), &sp44, actor->unk154);
    }

    actor->marker->propPtr->unk8_3 = sp40;
    return (phi_v0) ? 1 : 0;
}

void func_8032BD64(f32 arg0[3]) {
    ml_vec3f_copy(arg0, D_803833D8);
}

bool func_8032BD88(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    s32 i;
    s32 temp_s7;
    Struct_A4D00 *var_fp;
    Struct_A4D00 *var_s2;
    s32 sp29C;
    f32 var_f22;
    f32 var_f24;
    u32 sp290;
    f32 sp284[3];
    f32 sp278[3];
    f32 sp26C[3];
    Struct_A4D00 spBC[3];
    f32 temp_f20;
    s32 pad8C;
    f32 sp88;
    f32 sp84;

    temp_s7 = arg0->unk154;
    var_f24 = func_8033229C(arg0->marker);
    var_fp = NULL;
    sp290 = arg0->marker->propPtr->unk8_3;
    arg0->marker->propPtr->unk8_3 = 0;
    ml_vec3f_diff_copy(sp278, arg0->position, arg1);
    sp284[0] = arg1[0] - arg0->position[0];
    sp284[1] = arg1[1] - arg0->position[1];
    sp284[2] = arg1[2] - arg0->position[2];
    if (&func_8032C4AC == D_8036E5D0[arg2][1]) {
        sp29C = TRUE;
        var_f24 = var_f24 * 0.6;
        var_f22 = MAX(arg0->marker->unk38[1], var_f24 * 1.25);
    }
    else {
        if (!spBC[i].unk44) {}
        sp29C = FALSE;
        var_f24 = var_f24 * 0.5;
        var_f22 = arg0->marker->unk38[1];
    }
    func_80244F00(arg1, var_f24, var_f22, sp29C, temp_s7);
    sp88 = ((var_f24 * 2) - 4);
    sp84 = sp88 * sp88;

    for (i = 0; i < 3; i++) {
        var_s2 = (i != 0) ? &spBC[i - 1] : NULL;
        if (i != 0) {
            ml_vec3f_copy(spBC[i].unk0, var_s2->unk0);
            ml_vec3f_copy(spBC[i].unkC, var_s2->unkC);
        }
        else {
            ml_vec3f_copy(spBC[i].unk0, arg0->position);
            ml_vec3f_copy(spBC[i].unkC, arg1);
        }
        if (sp84 < ml_distanceSquared_vec3f(spBC[i].unkC, spBC[i].unk0)) {
            temp_f20 = spBC[i].unk0[1];
            spBC[i].unk40 = func_80244E54(spBC[i].unkC, spBC[i].unk0, spBC[i].unk44, temp_s7, var_f24 - 1.0f, var_f22);
            if (spBC[i].unk40 != 0) {
                if ((spBC[i].unk44[1] >= 0.0) && (spBC[i].unk44[1] < 0.02)) {
                    spBC[i].unk0[1] = temp_f20;
                }
            }
        }
        else {
            spBC[i].unk40 = 0;
        }

        spBC[i].unk8C = sp29C;
        spBC[i].unk34[0] = spBC[i].unkC[0];\
        spBC[i].unk34[1] = spBC[i].unkC[1] + var_f22;\
        spBC[i].unk34[2] = spBC[i].unkC[2];

        spBC[i].unk28[0] = spBC[i].unk0[0];\
        spBC[i].unk28[1] = spBC[i].unk0[1] + var_f22;\
        spBC[i].unk28[2] = spBC[i].unk0[2];

        spBC[i].unk18 = func_80320C94(spBC[i].unk34, spBC[i].unk28, var_f24, spBC[i].unk1C, 3, temp_s7);

        if (spBC[i].unk18 == NULL)
            break;

        var_fp = &spBC[i];
        if ((i == 2) && (spBC[i].unk18 == spBC[0].unk18) && (var_s2->unk18 != spBC[i].unk18)) {
            ml_vec3f_add(sp26C, spBC[i].unk1C, var_s2->unk1C);
            ml_vec3f_normalize(sp26C);
            ml_vec3f_copy(spBC[i].unk1C, sp26C);
        }
        if (ml_isNonzero_vec3f(spBC[i].unk1C) != 0) {
            func_802451A4(spBC[i].unkC, spBC[i].unk0, spBC[i].unk34, spBC[i].unk28, spBC[i].unk1C, (i == 0));
        }

    }

    if (i == 3) {
        ml_vec3f_copy(arg0->position, arg1);
    }
    else if (var_fp != NULL) {
        temp_f20 = sqrtf((sp284[0] * sp284[0]) + (sp284[1] * sp284[1]) + (sp284[2] * sp284[2]));
        arg0->position[0] = var_fp->unk0[0];
        arg0->position[1] = var_fp->unk0[1];
        arg0->position[2] = var_fp->unk0[2];
        if ((temp_f20 != 0.0f) && ((ml_vec3f_dot_product(var_fp->unk1C, sp284) / temp_f20) < 0.93969262)) {
            var_fp = NULL;
        }
    }
    arg0->marker->propPtr->unk8_3 = sp290;
    if (var_fp != NULL) {
        ml_vec3f_copy(D_803833D8, var_fp->unk1C);
    }

    return BOOL(var_fp != NULL);
}

bool func_8032C280(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    if ((arg0->unk10_25 != 0) && !func_80307390(arg0->unk10_25 - 1, arg0->unk10_18 - 1)) {
        return FALSE;
    }
    return func_8032BD88(arg0, arg1, arg2, arg3);
}

bool func_8032C2F0(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    f32 sp6C[3];
    f32 sp60[3];
    f32 sp20[4][4];

    sp6C[0] = arg0->actor_specific_1_f;
    sp6C[1] = 0.0f;
    sp6C[2] = 0.0f;
    core1_3250_guRotateRPYF(sp20[0], arg0->roll, 90.0f - arg0->yaw, arg0->pitch);
    sp60[0] = (sp20[0][0] * sp6C[0]) + (sp20[0][1] * sp6C[1]) + (sp20[0][2] * sp6C[2]);
    sp60[1] = (sp20[1][0] * sp6C[0]) + (sp20[1][1] * sp6C[1]) + (sp20[1][2] * sp6C[2]);
    sp60[2] = (sp20[2][0] * sp6C[0]) + (sp20[2][1] * sp6C[1]) + (sp20[2][2] * sp6C[2]);
    arg0->position[0] += sp60[0];
    arg0->position[1] += sp60[1];
    arg0->position[2] += sp60[2];
    return FALSE;
}

bool func_8032C404(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    f32 sp1C[3];

    sp1C[0] = arg0->actor_specific_1_f;
    sp1C[1] = 0.0f;
    sp1C[2] = 0.0f;
    ml_vec3f_yaw_rotate_copy(sp1C, sp1C, arg0->yaw - 90.0);
    arg0->position[0] += sp1C[0];
    arg0->position[1] += sp1C[1];
    arg0->position[2] += sp1C[2];
    return FALSE;
}

bool func_8032C4AC(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    f32 sp4C[3];
    f32 sp40[3];
    f32 sp34[3];
    f32 sp30;

    if (arg0->unk138_8) {
        arg0->position[1] = mapModel_getFloorY(arg0->position);
    }
    else {
        sp30 = func_8033229C(arg0->marker) / 3.0;
        sp4C[0] = arg0->position[0];
        sp4C[1] = arg0->position[1];
        sp4C[2] = arg0->position[2];
        sp4C[1] += sp30;
        sp40[0] = arg0->position[0];
        sp40[1] = arg0->position[1];
        sp40[2] = arg0->position[2];
        sp40[1] += arg0->unk170;
        arg0->unk170 = (-sp30 < time_getDelta() * (arg0->unk170 * 40.0)) ? time_getDelta() * (arg0->unk170 * 40.0)
                                                                         : -sp30;
        if (mapModel_intersectLine(sp4C, sp40, sp34, 0x5E0000)) {
            arg0->unk170 = -10.0f;
            arg0->position[0] = sp40[0];
            arg0->position[1] = sp40[1];
            arg0->position[2] = sp40[2];
        }
        else {
            arg0->position[1] = MAX(-100000.0f, arg0->position[1] + arg0->unk170);
        }
    }
    return FALSE;
}

bool func_8032C660(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    f32 temp_f12;
    f32 temp_f2;

    temp_f2 = mapModel_getWaterSurfaceY(arg0->position) - 130.0f;
    arg0->position[1] = (temp_f2 > arg0->position[1]) ? arg0->position[1] : temp_f2;
    return (temp_f2 == arg0->position[1]);
}

bool func_8032C6E0(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3) {
    s32 temp_v0;
    u32 temp_v1;

    temp_v0 = func_80309D58(actor->position, actor->unk10_18);
    if (actor->unk10_18 == 0) {
        actor->unk10_18 = temp_v0;
    }
    if ((temp_v0 == 0) && (actor->unk10_18 != 0)) {
        actor->position[0] = arg1[0];
        actor->position[1] = arg1[1];
        actor->position[2] = arg1[2];
        return TRUE;
    }
    return FALSE;
}

bool func_8032C79C(Actor *arg0, f32 arg1[3], s32 arg2, s32 arg3) {
    s32 temp_v0;

    if (arg0->unk10_25 != 0) {
        temp_v0 = func_80307258(arg0->position, arg0->unk10_25 - 1, arg0->unk10_18 - 1);
        if (temp_v0 == -1) {
            arg0->position[0] = arg1[0];
            arg0->position[1] = arg1[1];
            arg0->position[2] = arg1[2];
            return TRUE;
        }
        arg0->unk10_18 = temp_v0 + 1;
        return FALSE;
    }
    return func_8032C6E0(arg0, arg1, arg2, arg3);
}

bool func_8032C850(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3, bool nonactor) {
    Prop *var_v1;
    f32 temp_f0;
    s32 stored_collidability;

    temp_f0 = func_8033229C(actor->marker);
    stored_collidability = actor->marker->collidable;
    D_803833D0 = NULL;
    actor->marker->collidable = TRUE;
    func_80320ED8(actor->marker, temp_f0 / 2, 2);
    actor->marker->collidable = stored_collidability;
    for (var_v1 = func_8032F528(); var_v1 != NULL; var_v1 = func_8032F528()) {
        if (nonactor || (var_v1->isActorProp && (var_v1->actorProp.marker->id == actor->marker->id))) {
            D_803833D0 = var_v1;
            actor->position[0] = (f32) arg1[0];
            actor->position[1] = (f32) arg1[1];
            actor->position[2] = (f32) arg1[2];
            while (func_8032F528() != NULL) {}
            return TRUE;
        }
    }
    return FALSE;
}

bool func_8032C99C(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3) {
    return func_8032C850(actor, arg1, arg2, arg3, 1);
}

bool func_8032C9C0(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3) {
    return func_8032C850(actor, arg1, arg2, arg3, 0);
}

void func_8032C9E0(f32 arg0[3]) {
    if (D_803833D0 != NULL) {
        arg0[0] = (f32) D_803833D0->position_x;
        arg0[1] = (f32) D_803833D0->position_y;
        arg0[2] = (f32) D_803833D0->position_z;
    }
}

bool func_8032CA40(Actor *actor, f32 arg1[3], s32 arg2, s32 arg3) {
    bool var_v1 = BOOL(arg3 & 8);

    if (var_v1) {
        TUPLE_COPY(actor->position, arg1)
    }

    return var_v1;
}

s32 func_8032CA80(Actor *actor, s32 arg1) {
    s32 temp_v0_2;
    s32 var_s0;
    s32 var_s1;
    f32 sp40[3];

    sp40[0] = actor->position[0];
    sp40[1] = actor->position[1];
    sp40[2] = actor->position[2];
    var_s1 = 0;
    for (var_s0 = 0; var_s0 < 6; var_s0++) {
        if (D_8036E5D0[arg1][var_s0] != NULL) {
            temp_v0_2 = D_8036E5D0[arg1][var_s0](actor, sp40, arg1, var_s1);
            if (temp_v0_2 != 0) {
                var_s1 |= temp_v0_2 << var_s0;
            }
        }
    }
    return var_s1;
}

// --- src/core2/code_A5BC0.c

void marker_callCollisionFunc(ActorMarker *this, ActorMarker *other, enum marker_collision_func_type_e type){
    switch(type){
        case MARKER_COLLISION_FUNC_0: //ow
            if(this->collisionFunc)
                this->collisionFunc(this, other); 
            break;
        case MARKER_COLLISION_FUNC_1:
            if(this->collision2Func)
                this->collision2Func(this, other);
            break;
        case MARKER_COLLISION_FUNC_2_DIE: //die
            if(this->dieFunc)
                this->dieFunc(this, other);
            break;
    }
}

void func_80330078(ActorMarker *marker, ActorMarker *other_marker, u16 *arg2){
    if(marker != NULL && marker->unk54 != NULL){
        marker->unk54(marker, other_marker, arg2);
    }
}

void marker_setCollisionScripts(ActorMarker *this, MarkerCollisionFunc ow_func, MarkerCollisionFunc arg2, MarkerCollisionFunc die_func){
    this->collisionFunc = ow_func;
    this->collision2Func = arg2;
    this->dieFunc = die_func;
}

void func_803300C0(ActorMarker *marker, bool (*method)(ActorMarker *, ActorMarker *)){
    marker->unk58 = method;
}

void marker_setActorUpdateFunc(ActorMarker *marker, ActorUpdateFunc method){
    marker->actorUpdateFunc = method;
}

void marker_setActorUpdate2Func(ActorMarker *marker, ActorUpdateFunc method){
    marker->actorUpdate2Func = method;
}

void marker_setFreeMethod(ActorMarker *marker, ActorFreeFunc method){
    marker->actorFreeFunc = method;
}

void marker_setModelId(ActorMarker *this, enum asset_e modelIndex){
    this->modelId = modelIndex;
}

void func_803303B8(Cube *cube) {
    s32 position[3];
    NodeProp *last_node_prop_ptr;
    NodeProp *current_node_ptr;

    if ((cube != NULL) && (cube->prop1Cnt != 0)){
        current_node_ptr = cube->prop1Ptr;
        last_node_prop_ptr = cube->prop1Ptr + cube->prop1Cnt;
        while (current_node_ptr < last_node_prop_ptr) {
            if (current_node_ptr->category == PROP_1_CATEGORY_7_ENEMY_BOUNDARY) {
                position[0] = (s32) current_node_ptr->position_x;
                position[1] = (s32) current_node_ptr->position_y;
                position[2] = (s32) current_node_ptr->position_z;
                func_803065E4(
                    current_node_ptr->actorId,
                    position,
                    current_node_ptr->selector_or_radius,
                    current_node_ptr->unk10_31,
                    current_node_ptr->pad10_7);
            } else if (current_node_ptr->category == PROP_1_CATEGORY_9_CAMERA_TRIGGER) {
                position[0] = (s32) current_node_ptr->position_x;
                position[1] = (s32) current_node_ptr->position_y;
                position[2] = (s32) current_node_ptr->position_z;
                func_8030688C(
                    current_node_ptr->actorId,
                    position,
                    current_node_ptr->selector_or_radius,
                    current_node_ptr->unk10_0);
            } else if (current_node_ptr->category == PROP_1_CATEGORY_A_FLAG) {
                position[0] = (s32) current_node_ptr->position_x;
                position[1] = (s32) current_node_ptr->position_y;
                position[2] = (s32) current_node_ptr->position_z;
                func_80306AA8(
                    current_node_ptr->actorId,
                    position,
                    current_node_ptr->selector_or_radius);
            }
            current_node_ptr++;
        }
    }
}

// --- src/core2/code_AD110.c

bool func_803340A0(f32 arg0[3], f32 arg1[3], f32 arg2) {
    f32 sp4C[3];
    f32 sp40[3];
    Struct_core2_AD110_0 *begin_ptr;
    Struct_core2_AD110_0 *i_ptr;
    Struct_core2_AD110_0 *end_ptr;
    s32 i;

    for(i = 0; i < 3; i++){
        if (arg0[i] <= arg1[i]) {
            sp4C[i] = arg0[i] - arg2;
            sp40[i] = arg1[i] + arg2;
        } else {
            sp4C[i] = arg1[i] - arg2;
            sp40[i] = arg0[i] + arg2;
        }
    }

    end_ptr = (Struct_core2_AD110_0 *)vector_getEnd(D_803835C0);
    begin_ptr = (Struct_core2_AD110_0 *)vector_getBegin(D_803835C0);
    for(i_ptr = begin_ptr; i_ptr < end_ptr; i_ptr++) {
        if( (i_ptr->unk1C == 1) 
            && ((!((i_ptr->unk0[0] + i_ptr->unk18) <= sp4C[0])) || !((i_ptr->unkC[0] + i_ptr->unk18) <= sp4C[0]))
            && ((!((i_ptr->unk0[1] + i_ptr->unk18) <= sp4C[1])) || !((i_ptr->unkC[1] + i_ptr->unk18) <= sp4C[1]))
            && ((!((i_ptr->unk0[2] + i_ptr->unk18) <= sp4C[2])) || !((i_ptr->unkC[2] + i_ptr->unk18) <= sp4C[2])) 
            && (!(sp40[0] <= (i_ptr->unk0[0] - i_ptr->unk18)) || !(sp40[0] <= (i_ptr->unkC[0] - i_ptr->unk18))) 
            && (!(sp40[1] <= (i_ptr->unk0[1] - i_ptr->unk18)) || !(sp40[1] <= (i_ptr->unkC[1] - i_ptr->unk18))) 
            && (!(sp40[2] <= (i_ptr->unk0[2] - i_ptr->unk18)) || !(sp40[2] <= (i_ptr->unkC[2] - i_ptr->unk18)))) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 func_803342AC(f32 arg0[3], f32 arg1[3], f32 arg2){
    Struct_core2_AD110_0 * iPtr;
    Struct_core2_AD110_0 * end_ptr;

    if(!func_803340A0(arg0, arg1, arg2))
        return 0;

    end_ptr = (Struct_core2_AD110_0 *)vector_getEnd(D_803835C0);
    for(iPtr = (Struct_core2_AD110_0 *)vector_getBegin(D_803835C0); iPtr < end_ptr; iPtr++){
        if(iPtr->unk1C == 0)
            break;
    }
    if(iPtr == end_ptr){
        iPtr = (Struct_core2_AD110_0 *)vector_pushBackNew(&D_803835C0);
    }
    iPtr->unk1C = 1;

    iPtr->unk0[0] = arg0[0];
    iPtr->unk0[1] = arg0[1];
    iPtr->unk0[2] = arg0[2];

    iPtr->unkC[0] = arg1[0];
    iPtr->unkC[1] = arg1[1];
    iPtr->unkC[2] = arg1[2];

    iPtr->unk18 = arg2;
    return (iPtr - (Struct_core2_AD110_0 *)vector_getBegin(D_803835C0)) + 1;
}

void func_803343F8(s32 indx){
    Struct_core2_AD110_0 *elem;
    elem = (Struct_core2_AD110_0 *)vector_at(D_803835C0, indx - 1);
    elem->unk1C = 0;
}

// --- src/core2/dustemitter.c

s32 dustEmitter_returnGiven(s32 value) {
    return value;
}

void dustEmitter_empty(ParticleEmitter *this) {
    return;
}

void dustEmitter_emit(f32 position[3], f32 velocity[3], s32 color[4], bool useDefaultDrawMode, f32 lifetime,
    f32 additionalYVelocity, s32 startingScale, s32 finalScale, enum dust_emitter_type_e type) {

    s32 _1;
    s32 _2;
    s32 _3;
    f32 velocity_range[3];
    s32 draw_mode;
    ParticleEmitter *emitter;

    draw_mode = 0x28;
    emitter = pem_getEmitterByIndex(emitterIndexes[type]);
    particleEmitter_setSprite(emitter, emitterAssets[type]);
    particleEmitter_setFade(emitter, 0.075f, 0.4f);
    particleEmitter_setPosition(emitter, position);
    particleEmitter_setSpawnIntervalRange(emitter, 0.0f, 0.0f);
    particleEmitter_func_802EFA78(emitter, 1);

    if (velocity != NULL) {
        ml_vec3f_scale_copy(velocity_range, velocity, 30.0f);
    } else {
        velocity_range[0] = velocity_range[1] = velocity_range[2] = 0.0f;
    }

    if (additionalYVelocity != 0.0) {
        velocity_range[1] += additionalYVelocity / lifetime;
    }

    particleEmitter_setParticleVelocityRange(emitter,
        velocity_range[0], velocity_range[1], velocity_range[2],  // x, y, z min
        velocity_range[0], velocity_range[1], velocity_range[2]); // x, y, z max

    if (color != NULL) {
        particleEmitter_setRGB(emitter, color);
        particleEmitter_setAlpha(emitter, color[3]);
    }

    if (useDefaultDrawMode == FALSE) {
        draw_mode = PART_EMIT_NO_OPA | PART_EMIT_NO_DEPTH | PART_EMIT_NO_LOOP;
    }

    particleEmitter_setDrawMode(emitter, draw_mode);
    particleEmitter_setParticleLifeTimeRange(emitter, lifetime, lifetime);
    particleEmitter_setStartingScaleRange(emitter, startingScale / 175.0, startingScale / 175.0);
    particleEmitter_setFinalScaleRange(emitter, (startingScale + finalScale) / 175.0, (startingScale + finalScale) / 175.0);

    if (type == DUST_EMITTER_TYPE_DUST) {
        particleEmitter_setParticleFramerateRange(emitter, (15.0 / lifetime), (15.0 / lifetime));
    } else {
        particleEmitter_setStartingFrameRange(emitter, 0, 0xC);
    }

    particleEmitter_emitN(emitter, 1);
}

// --- src/core2/gccube.c

void nodeprop_getPosition(NodeProp *nodeProp, f32 dst[3]) {
    TUPLE_ASSIGN(dst, nodeProp->position_x, nodeProp->position_y, nodeProp->position_z)
}

void __code7AF80_concatElementsAndRemoveEmpty(s32 *count, Struct_core2_7AF80_1 **arg1) {
    bool continue_loop;
    Struct_core2_7AF80_2 *b_elem;
    Struct_core2_7AF80_1 *b_list;
    Struct_core2_7AF80_2 *a_elem;
    Struct_core2_7AF80_1 *a_list;

    if ((D_8036A9BC != NULL) && (D_8036A9B8 != 0)) {
        for(a_list = *arg1; a_list < *arg1 + *count; a_list++){
            for(b_list = a_list + 1; b_list < *arg1 + *count; b_list++) {
                //same types and neither A or B are empty
                if ((a_list->unk4 == b_list->unk4) &&  (a_list->count != 0) &&  (b_list->count != 0)) {
                    continue_loop = TRUE;
                    for(a_elem = a_list->unk8; (a_elem < a_list->unk8 + a_list->count) && continue_loop; a_elem++){
                        for(b_elem = b_list->unk8; (b_elem < b_list->unk8 + b_list->count) && continue_loop; b_elem++) {
                            if ((
                                ((a_elem->position[0] - b_elem->position[0]) * (a_elem->position[0] - b_elem->position[0])) +
                                ((a_elem->position[2] - b_elem->position[2]) * (a_elem->position[2] - b_elem->position[2]))
                            ) < (
                                (a_elem->radius + b_elem->radius) * (a_elem->radius + b_elem->radius)
                            )) {
                                //concat b_list to end of a_list
                                a_list->unk8 = (Struct_core2_7AF80_2 *) bk_realloc(a_list->unk8, (a_list->count + b_list->count)*sizeof(Struct_core2_7AF80_2));
                                bk_memcpy(a_list->unk8 + a_list->count, b_list->unk8, b_list->count * sizeof(Struct_core2_7AF80_2));
                                a_list->count = (s32) (a_list->count + b_list->count);
                                
                                b_list->count = 0;
                                bk_free(b_list->unk8);
                                b_list->unk8 = NULL;
                                
                                b_list = a_list;
                                continue_loop = FALSE;
                            }
                        }
                    }
                }
            }
        }

        //remove empty lists
        for(a_list =  *arg1; a_list < *arg1 + *count; a_list++){
            if (a_list->count == 0) { //A is empty
                continue_loop = TRUE;
                for(b_list = a_list + 1; (b_list < *arg1 + *count) && continue_loop; b_list++){
                    if (b_list->count != 0) { //B is not empty
                        //swap A an B
                        bk_memcpy(a_list, b_list, sizeof(Struct_core2_7AF80_1));
                        b_list->count = 0;
                        b_list->unk8 = NULL;

                        continue_loop = FALSE;
                    }
                }
            }
        }

        //find first empty list (end)
        for(a_list = *arg1; (a_list < *arg1 + *count) && (a_list->count != 0); a_list++) { }

        *count = (a_list - *arg1); //count
        *arg1 = (Struct_core2_7AF80_1 *)bk_realloc((void *) *arg1, *count * sizeof(Struct_core2_7AF80_1)); //ptr
    }
}

void __code7AF90_assignDecrementedD_8036A9BCToD_8036A9C0(void){
    D_8036A9C0 = D_8036A9BC - 1;
}

void func_803063A8(void){
    D_8036A9CC = D_8036A9C8 - 1;
}

void func_803063C0(void){
    D_8036A9D8 = D_8036A9D4 - 1;
}

Struct_core2_7AF80_1 *func_803063D8(s32 arg0) {
    Struct_core2_7AF80_1 *phi_v1;

    D_8036A9C0++;
    phi_v1 = D_8036A9C0;
    while (D_8036A9C0 < &D_8036A9BC[D_8036A9B8]) {
        if (arg0 == D_8036A9C0->unk4) {
            return D_8036A9C0;
        }
        D_8036A9C0++;
    }
    return NULL;
}

Struct_core2_7AF80_1 *func_8030644C(s32 arg0) {
    Struct_core2_7AF80_1 *phi_v1;

    D_8036A9CC++;
    phi_v1 = D_8036A9CC;
    while (D_8036A9CC < &D_8036A9C8[D_8036A9C4]) {
        if (arg0 == D_8036A9CC->unk4) {
            return D_8036A9CC;
        }
        D_8036A9CC++;
    }
    return NULL;
}

Struct_core2_7AF80_1 *func_803064C0(s32 arg0) {
    Struct_core2_7AF80_1 *phi_v1;

    D_8036A9D8++;
    phi_v1 = D_8036A9D8;
    while (D_8036A9D8 < &D_8036A9D4[D_8036A9D0]) {
        if (arg0 == D_8036A9D8->unk4) {
            return D_8036A9D8;
        }
        D_8036A9D8++;
    }
    return NULL;
}

bool func_80306534(Struct_core2_7AF80_1 *arg0, s32 arg1, s32 position[3], s32 radius) {
    Struct_core2_7AF80_2 *iPtr;

    for(iPtr = arg0->unk8; iPtr < &arg0->unk8[arg0->count]; iPtr++){
        if((
            (position[0] - iPtr->position[0]) * (position[0] - iPtr->position[0]) +
            (position[2] - iPtr->position[2]) * (position[2] - iPtr->position[2])
        ) < (
            (radius + iPtr->radius) * (radius + iPtr->radius)
        )) {
            return TRUE;
        }
    }
    return FALSE;
}

void func_803065E4(s32 arg0, s32 position[3], s32 radius, s32 arg3, s32 arg4) {
    Struct_core2_7AF80_2 *temp_v1;

    __code7AF90_assignDecrementedD_8036A9BCToD_8036A9C0();
    while(func_803063D8(arg0) != NULL){
        if (func_80306534(D_8036A9C0, arg0, position, radius)) {
            D_8036A9C0->count++;
            D_8036A9C0->unk8 = bk_realloc(D_8036A9C0->unk8, D_8036A9C0->count * sizeof(Struct_core2_7AF80_2));
            temp_v1 = &D_8036A9C0->unk8[D_8036A9C0->count - 1];
            temp_v1->position[0] = position[0];
            temp_v1->position[1] = position[1];
            temp_v1->position[2] = position[2];
            temp_v1->radius = radius;
            temp_v1->unk10_31 = arg3;
            temp_v1->unk10_0 = arg4;
            temp_v1->unk10_3 = 0;
            return;
        }
    }
    D_8036A9B8++;
    D_8036A9BC = bk_realloc(D_8036A9BC, D_8036A9B8*sizeof(Struct_core2_7AF80_1));
    D_8036A9BC[D_8036A9B8-1].count = 1;
    D_8036A9BC[D_8036A9B8-1].unk4 = arg0;
    D_8036A9BC[D_8036A9B8-1].unk8 = bk_malloc(sizeof(Struct_core2_7AF80_2));
    temp_v1 = (D_8036A9BC + D_8036A9B8-1)->unk8;
    temp_v1->position[0] = position[0];
    temp_v1->position[1] = position[1];
    temp_v1->position[2] = position[2];
    temp_v1->radius = radius;
    temp_v1->unk10_31 = arg3;
    temp_v1->unk10_0 = arg4;
    temp_v1->unk10_3 = 0;
}

s32 func_80306840(s32 arg0){
    switch(arg0){
        case 0: break;
        case 1: return 1;
        case 2: return 2;
        case 3: return 4;
    }
    return 7;
}

void func_8030688C(s32 arg0, s32 position[3], s32 radius, s32 arg3){
    Struct_core2_7AF80_2 *temp_v1;

    func_803063A8();
    while(func_8030644C(arg0) != NULL){
        if (func_80306534(D_8036A9CC, arg0, position, radius)) {
            D_8036A9CC->count++;
            D_8036A9CC->unk8 = bk_realloc(D_8036A9CC->unk8, D_8036A9CC->count * sizeof(Struct_core2_7AF80_2));
            temp_v1 = &D_8036A9CC->unk8[D_8036A9CC->count - 1];
            temp_v1->position[0] = position[0];
            temp_v1->position[1] = position[1];
            temp_v1->position[2] = position[2];
            temp_v1->radius = radius;
            temp_v1->unk10_3 = func_80306840(arg3);
            return;
        }
    }
    D_8036A9C4++;
    D_8036A9C8 = bk_realloc(D_8036A9C8, D_8036A9C4*sizeof(Struct_core2_7AF80_1));
    D_8036A9C8[D_8036A9C4-1].count = 1;
    D_8036A9C8[D_8036A9C4-1].unk4 = arg0;
    D_8036A9C8[D_8036A9C4-1].unk8 = bk_malloc(sizeof(Struct_core2_7AF80_2));
    temp_v1 = (D_8036A9C8 + D_8036A9C4-1)->unk8;
    temp_v1->position[0] = position[0];
    temp_v1->position[1] = position[1];
    temp_v1->position[2] = position[2];
    temp_v1->radius = radius;
    temp_v1->unk10_3 = func_80306840(arg3);
}

void func_80306AA8(s32 arg0, s32 position[3], s32 radius){
    Struct_core2_7AF80_2 *temp_v1;

    func_803063C0();
    while(func_803064C0(arg0) != NULL){
        if (func_80306534(D_8036A9D8, arg0, position, radius)) {
            D_8036A9D8->count++;
            D_8036A9D8->unk8 = bk_realloc(D_8036A9D8->unk8, D_8036A9D8->count * sizeof(Struct_core2_7AF80_2));
            temp_v1 = &D_8036A9D8->unk8[D_8036A9D8->count - 1];
            temp_v1->position[0] = position[0];
            temp_v1->position[1] = position[1];
            temp_v1->position[2] = position[2];
            temp_v1->radius = radius;
            temp_v1->unk10_3 = 0;
            return;
        }
    }
    D_8036A9D0++;
    D_8036A9D4 = bk_realloc(D_8036A9D4, D_8036A9D0*sizeof(Struct_core2_7AF80_1));
    D_8036A9D4[D_8036A9D0-1].count = 1;
    D_8036A9D4[D_8036A9D0-1].unk4 = arg0;
    D_8036A9D4[D_8036A9D0-1].unk8 = bk_malloc(sizeof(Struct_core2_7AF80_2));
    temp_v1 = (D_8036A9D4 + D_8036A9D0-1)->unk8;
    temp_v1->position[0] = position[0];
    temp_v1->position[1] = position[1];
    temp_v1->position[2] = position[2];
    temp_v1->radius = radius;
    temp_v1->unk10_3 = 0;
}

s32 func_80306DBC(s32 arg0){
    Struct_core2_7AF80_1 *phi_v1 = D_8036A9D4 + arg0;
    return phi_v1->unk4;
}

s32 func_80306DDC(s32 *position) {
    Struct_core2_7AF80_1 *phi_v1;
    Struct_core2_7AF80_2 *phi_a0;

    phi_v1 = D_8036A9BC;
    while(phi_v1 < &D_8036A9BC[D_8036A9B8]){
        phi_a0 = phi_v1->unk8;
        while(phi_a0 < &phi_v1->unk8[phi_v1->count]){
            if (((phi_a0->position[1] - 150) < position[1]) && (position[1] < (phi_a0->position[1] + 150))) {
                if ((SQ(position[0] - phi_a0->position[0]) + SQ(position[2] - phi_a0->position[2])) < SQ(phi_a0->radius)) {
                    return phi_v1 - D_8036A9BC;
                }
            }
            phi_a0++;
        }
        phi_v1++;
    }
    return -1;
}

s32 func_80307164(s32 position[3]) {
    Struct_core2_7AF80_1 *phi_v1;
    Struct_core2_7AF80_2 *phi_a0;

    for (phi_v1 = D_8036A9D4; phi_v1 < &D_8036A9D4[D_8036A9D0]; phi_v1++) {
        for (phi_a0 = phi_v1->unk8; phi_a0 < &phi_v1->unk8[phi_v1->count]; phi_a0++) {
            if ((SQ(position[0] - phi_a0->position[0]) + SQ(position[2] - phi_a0->position[2])) < SQ(phi_a0->radius)) {
                return phi_v1 - D_8036A9D4;
            }
        }
    }

    return -1;
}

s32 func_80307258(f32 arg0[3], s32 arg1, s32 arg2) {
    f32 temp_f14;
    f32 temp_f2;
    Struct_core2_7AF80_2 * temp_a0;
    Struct_core2_7AF80_2 *temp_a3;
    Struct_core2_7AF80_2 *var_v1;
    Struct_core2_7AF80_1 *temp_v0;

    if (arg1 < 0) return -1; // port: in no area, where the original reads what is before the list
    temp_v0 = &D_8036A9BC[arg1];
    var_v1 = temp_v0->unk8 + arg2;
    if (((arg0[0] - var_v1->position[0]) * (arg0[0] - var_v1->position[0])) + (((arg0[2] - var_v1->position[2]) * (arg0[2] - var_v1->position[2]))) < (var_v1->radius * var_v1->radius)) {
        return arg2;
    }
    temp_a0 = temp_v0->unk8 + temp_v0->count;
    for (var_v1 = temp_v0->unk8; var_v1 < temp_a0; var_v1++) {
        temp_f2 = arg0[2] - var_v1->position[2];
        temp_f14 = arg0[0] - var_v1->position[0];
        if (((temp_f2 * temp_f2) + (temp_f14 * temp_f14)) < (var_v1->radius * var_v1->radius)) {
            return var_v1 - temp_v0->unk8;
        }
    }
    return -1;
}

bool func_80307390(s32 arg0, s32 arg1) {
    return (D_8036A9BC + arg0)->unk8[arg1].unk10_0;
}

// --- src/core2/mapModel.c

f32 mapModel_getFloorYWithFilter(f32 arg0[3], u32 arg1) {
    s32 phi_s2;
    f32 sp70[3];
    f32 sp64[3];
    f32 sp58[3];
    s32 temp_s1;
    s32 phi_s1;

    sp64[0] = arg0[0];
    sp64[1] = arg0[1];
    sp64[2] = arg0[2];
    sp64[1] += 200.0f;

    sp58[0] = arg0[0];
    sp58[1] = arg0[1];
    sp58[2] = arg0[2];
    sp58[1] -= 2000.0f;
    if (mapModel_intersectLine(sp64, sp58, sp70, arg1)) {
        return sp58[1];
    }
    phi_s2 = 150;
    phi_s1 = 1000;
    do{
        sp64[0] = arg0[0];
        sp64[1] = arg0[1];
        sp64[2] = arg0[2];
        sp64[0] += randf2(-1.0f, 1.0f);
        sp64[1] += (f32) phi_s2;
        sp64[2] += randf2(-1.0f, 1.0f);
        sp58[0] = arg0[0];
        sp58[1] = arg0[1];
        sp58[2] = arg0[2];
        sp58[0] += randf2(-1.0f, 1.0f);
        sp58[1] -= (f32) phi_s1;
        sp58[2] += randf2(-1.0f, 1.0f);
        if (mapModel_intersectLine(&sp64, &sp58, &sp70, arg1)) {
            return sp58[1];
        }
        phi_s1 += 2000;
        phi_s2 += 300;
    }while(phi_s1!= 51000);
    return 0.0f;
}

f32 mapModel_getFloorY(f32 arg0[3]){
    return mapModel_getFloorYWithFilter(arg0, 0x1e0000);
}

// --- src/core2/particle.c

void particleEmitter_setVelocityAndAccelerationRanges(ParticleEmitter *this, ParticleSettingsVelocityAcceleration *settings) {
    particleEmitter_setParticleVelocityRange(this, 
        settings->velocity.min[0], settings->velocity.min[1], settings->velocity.min[2],
        settings->velocity.max[0], settings->velocity.max[1], settings->velocity.max[2]
    );

    particleEmitter_setAccelerationRange(this, 
        settings->acceleration.min[0], settings->acceleration.min[1], settings->acceleration.min[2], 
        settings->acceleration.max[0], settings->acceleration.max[1], settings->acceleration.max[2]
    );
}

void particleEmitter_setVelocityAccelerationAndPositionRanges(ParticleEmitter *this, ParticleSettingsVelocityAccelerationPosition *settings) {
    particleEmitter_setParticleVelocityRange(this, 
        settings->velocity.min[0], settings->velocity.min[1], settings->velocity.min[2],
        settings->velocity.max[0], settings->velocity.max[1], settings->velocity.max[2]
    );

    particleEmitter_setAccelerationRange(this, 
        settings->acceleration.min[0], settings->acceleration.min[1], settings->acceleration.min[2], 
        settings->acceleration.max[0], settings->acceleration.max[1], settings->acceleration.max[2]
    );

    particleEmitter_setSpawnPositionRange( this, 
        settings->spawn_position.min[0], settings->spawn_position.min[1], settings->spawn_position.min[2], 
        settings->spawn_position.max[0], settings->spawn_position.max[1], settings->spawn_position.max[2]
    );
}

// --- src/core2/spawnqueue.c

void spawnQueue_flush(void) {
    int i;

    spawnQueue_lock();

    for (i = 0; i < spawnQueueLength; i++) {
        switch (spawnQueue[i].arg_count) {
            case 0:
                spawnQueue[i].func0();
                break;

            case 1:
                spawnQueue[i].func1(spawnQueue[i].args[0]);
                break;

            case 2:
                spawnQueue[i].func2(spawnQueue[i].args[0], spawnQueue[i].args[1]);
                break;

            case 3:
                spawnQueue[i].func3(spawnQueue[i].args[0], spawnQueue[i].args[1], spawnQueue[i].args[2]);
                break;

            case 4:
                spawnQueue[i].func4(spawnQueue[i].args[0], spawnQueue[i].args[1], spawnQueue[i].args[2], spawnQueue[i].args[3]);
                break;

            case 5:
                spawnQueue[i].func5(spawnQueue[i].args[0], spawnQueue[i].args[1], spawnQueue[i].args[2], spawnQueue[i].args[3], spawnQueue[i].args[4]);
                break;

            default:
                break;
        }
    }

    spawnQueueLength = 0;
}

void spawnQueue_unlock(void) {
    spawnQueueLock = FALSE;
}

void spawnQueue_lock(void) {
    spawnQueueLock = TRUE;
}

void spawnQueue_add_0(spawnqueue_add_0_callback_f func) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;

    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func0 = func;
        spawnQueue[spawnQueueLength].arg_count = 0;
        spawnQueueLength++;
    }
}

void spawnQueue_add_1(spawnqueue_add_1_callback_f func, s32 arg1) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;
    
    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func1 = func;
        spawnQueue[spawnQueueLength].args[0] = arg1;
        spawnQueue[spawnQueueLength].arg_count = 1;
        spawnQueueLength++;
    }
}

void spawnQueue_add_2(spawnqueue_add_2_callback_f func, s32 arg1, s32 arg2) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;
    
    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func2 = func;
        spawnQueue[spawnQueueLength].args[0] = arg1;
        spawnQueue[spawnQueueLength].args[1] = arg2;
        spawnQueue[spawnQueueLength].arg_count = 2;
        spawnQueueLength++;
    }
}

void spawnQueue_add_3(spawnqueue_add_3_callback_f func, s32 arg1, s32 arg2, s32 arg3) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;
    
    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func3 = func;
        spawnQueue[spawnQueueLength].args[0] = arg1;
        spawnQueue[spawnQueueLength].args[1] = arg2;
        spawnQueue[spawnQueueLength].args[2] = arg3;
        spawnQueue[spawnQueueLength].arg_count = 3;
        spawnQueueLength++;
    }
}

void spawnQueue_add_4(spawnqueue_add_4_callback_f func, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;
    
    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func4 = func;
        spawnQueue[spawnQueueLength].args[0] = arg1;
        spawnQueue[spawnQueueLength].args[1] = arg2;
        spawnQueue[spawnQueueLength].args[2] = arg3;
        spawnQueue[spawnQueueLength].args[3] = arg4;
        spawnQueue[spawnQueueLength].arg_count = 4;
        spawnQueueLength++;
    }
}

void spawnQueue_add_5(spawnqueue_add_5_callback_f func, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    u32 max_length = (gsworld_getMap() == MAP_90_GL_BATTLEMENTS)? 50 : 15;
    
    if (max_length != spawnQueueLength) {
        spawnQueue[spawnQueueLength].func5 = func;
        spawnQueue[spawnQueueLength].args[0] = arg1;
        spawnQueue[spawnQueueLength].args[1] = arg2;
        spawnQueue[spawnQueueLength].args[2] = arg3;
        spawnQueue[spawnQueueLength].args[3] = arg4;
        spawnQueue[spawnQueueLength].args[4] = arg5;
        spawnQueue[spawnQueueLength].arg_count = 5;
        spawnQueueLength++;
    }
}

Actor *spawnQueue_actor_f32(s32 actor_id, s32 x, s32 y, s32 z) {
    f32 position[3];
    position[0] = reinterpret_cast(f32, x);
    position[1] = reinterpret_cast(f32, y);
    position[2] = reinterpret_cast(f32, z);
    return actor_spawnWithYaw_f32(reinterpret_cast(enum actor_e, actor_id), position, 0);
}

Actor *spawnQueue_bundle_f32(s32 bundle_id, s32 x, s32 y, s32 z) {
    f32 position[3];
    position[0] = reinterpret_cast(f32, x);
    position[1] = reinterpret_cast(f32, y);
    position[2] = reinterpret_cast(f32, z);
    return bundle_spawn_f32(reinterpret_cast(enum bundle_e, bundle_id), position);
}

Actor *spawnQueue_bundleWithYaw_f32(s32 bundle_id, s32 x, s32 y, s32 z, s32 yaw) {
    f32 position[3];
    position[0] = reinterpret_cast(f32, x);
    position[1] = reinterpret_cast(f32, y);
    position[2] = reinterpret_cast(f32, z);
    bundle_setYaw(reinterpret_cast(f32, yaw));
    return bundle_spawn_f32(reinterpret_cast(enum bundle_e, bundle_id), position);
}
