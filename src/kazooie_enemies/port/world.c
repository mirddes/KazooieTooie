// What the enemies ask of the rest of Kazooie's worlds: minigames and puzzles that
// are not running, and a few small functions copied from the Banjo-Kazooie
// decompilation (CC0, https://github.com/n64decomp/banjo-kazooie), as marked.
#include "shim.h"
#include "core2/ch/snacker.h"
#include "core2/snackerctl.h"

s32 D_8037DCBC; // whether a bee swarm buzzes
struct {
    s32 eggCount;
    s32 unk4;
    s32 unk8;
} rubeeEggPot;

s32 kt_level(void);
enum level_e level_get(void) { return kt_level(); }
s32 time_getDeltaReal_frames(void) { return 2; } // of the 60 a second

// Bubblegloop Swamp's frogs, Gobi's Valley and Mad Monster Mansion.
void func_8038CE88(void) {}
void func_8038CEA0(void) {}
void func_8038CEB8(void) {}
void BGS_func_8038CED0(void) {}
void func_803865F8(void) {}
void func_80386608(void) {}
s32 func_8038E178(void) { return rubeeEggPot.eggCount; }
void func_8038C748(void) {}
s32 func_80389510() { return 0; }
u8 func_80389524() { return 0; }
u8 MMM_func_80389530() { return 0; }
void func_803895B0(s32 arg0) {}
void func_80389D9C(s32 key_id) {}
// Freezeezy Peak, Rusty Bucket Bay and Treasure Trove Cove.
bool func_8038DD14(void) { return mapSpecificFlags_get(FP_SPECIFIC_FLAG_D_UNKNOWN); }
void maSnowy_decRemaining(void) {}
void maSnowy_incTotal(void) {}
void chBoomBoxMinigameCtrl_countDec(void) {}
void chBoomBoxMinigameCtrl_countInc(void) {}
void code3040_checkTTCChecksums(void) {}

// Tooie draws the models and their shadows, and has its own music.
void modelRender_setPreDrawCallback(model_render_pre_draw_callback_f f, void *arg) {}
void modelRender_setPostDrawCallback(model_render_post_draw_callback_f f, void *arg) {}
void modelRender_func_8033A470(s32 arg0, s32 arg1) {}
// It returns NULL in Kazooie, but has already told the drawing which model to use.
BKModelBin *func_803257B4(ActorMarker *marker) { return marker_loadModelBin(marker); }
void func_802D729C(Actor *actor, f32 arg1) {}
void func_8025A4C4(s32 arg0, s32 arg1, s32 *arg2) {}
enum jiggy_e chjiggy_getJiggyId(Actor *this) { return 0; }

// The character parade at the end, which the port leaves out.
NodeProp *nodeprop_findByActorIdAndPosition_f32(enum actor_e id, f32 *at) {
    static NodeProp nowhere;
    return &nowhere;
}

// No map keeps its height for a floor of its own.
bool func_80245524(f32 at[3], void *floor, s32 *arg2, f32 *height) {
    *arg2 = 0;
    *height = at[1];
    return FALSE;
}
BKCollisionTriangle *func_8024549C(f32 at[3], f32 reach) {
    f32 from[3], to[3], normal[3];
    from[0] = to[0] = at[0];
    from[2] = to[2] = at[2];
    from[1] = at[1] - reach;
    to[1] = at[1] + reach;
    return mapModel_intersectLine(from, to, normal, 0xF800FF0F);
}
void func_8028E964(f32 at[3]) { func_8028E924(at, 0); }

void particleEmitter_setPositionAndVelocityRanges(ParticleEmitter *this,
                                                  ParticleSettingsVelocityPosition *it) {
    particleEmitter_setParticleVelocityRange(
        this, it->velocity.min[0], it->velocity.min[1], it->velocity.min[2],
        it->velocity.max[0], it->velocity.max[1], it->velocity.max[2]);
    particleEmitter_setSpawnPositionRange(
        this, it->spawn_position.min[0], it->spawn_position.min[1],
        it->spawn_position.min[2], it->spawn_position.max[0],
        it->spawn_position.max[1], it->spawn_position.max[2]);
}

// From core1/ml.c.
f32 ml_vec3f_length(f32 vec1[3], f32 vec2[3])
{
    f32 val = vec1[0] - vec2[0];
    f32 dY  = vec1[1] - vec2[1];
    f32 dZ  = vec1[2] - vec2[2];

    val = _SQ3(val, dY, dZ);

    if (val != 0)
        return sqrtf(val);

    return 0;
}

// From FP/ch/twinklybox.c.
bool preventSnowmanAttack(ActorMarker *marker){
    if (marker == NULL) return FALSE; // port: the minigame's object is not there
    Actor *this = marker_getActor(marker);
    if(subaddie_playerIsWithinSphereAndActive(this, 800))
        return TRUE;
    return FALSE;
}

// From MMM/ch/portrait.c.
void chPortrait_break(ActorMarker *marker, f32 anim_duration) {
    Actor *this = marker_getActor(marker);

    if (this->anctrl == NULL) return; // port: the portrait is not there
    subaddie_set_state_with_direction(this, 2, 0.001f, 1);
    actor_playAnimationOnce(this);
    anctrl_setDuration(this->anctrl, anim_duration);
    this->unk38_31 = 1;
    sfx_playFadeShorthandDefault(SFX_129_SWOOSH, 1.0f, 32000, this->position, 1000, 2000);
}

// From MMM/code_3420.c.
typedef struct {
    s16 unk0;
    s16 unk1;
} Struct_MMM_3420_1;
Struct_MMM_3420_1 D_8038C198[] = {
    {01, 00},
    {02, 00},
    {03, 00},
    {04, 00},
    {05, 00},
    {06, 00},
    {04, 00},
    {07, 00},
    {04, 00},
    {07, 00},
    {04, 00},
    {05, 00},
    {06, 00},
    {04, 00},
    {07, 00},
    {04, 00},
    {05, 00},
    {06, 00},
    {04, 00},
    {07, 00},
    {04, 00},
    {07, 00},
    {04, 00},
    {05, 00},
    {00, 00},
    {00, 00},
};
void organMinigame_getKeyPosition(s32 key_indx, f32 position[3]) {
    Struct_MMM_3420_1 *iPtr;
    s32 is_black_key;

    if (key_indx < 0 || key_indx >= ARRLEN(D_8038C198)) key_indx = 0;

    position[0] = -145.0f;
    position[1] = 0.0f;
    position[2] = 0.0f;

    for (iPtr = &D_8038C198[0]; iPtr <= &D_8038C198[key_indx]; iPtr++) {
        is_black_key = (iPtr->unk0 == 2 || iPtr->unk0 == 4);

        if (is_black_key != 0) {
            position[0] += 67.0f;
            position[1] += 12.5;
            position[2] += -230.0f;
        }
        else {
            position[0] += 170.0f;
        }

        if (iPtr == &D_8038C198[key_indx]) {
            break;
        }

        if (is_black_key != 0) {
            position[0] -= 67.0f;
            position[1] -= 12.5;
            position[2] -= -230.0f;
        }
    }
}

// From core2/snackerctl.c: when Snacker comes.
static SnackerCtlState s_snacker;
SnackerCtlState snackerctl_get_state(void) { return s_snacker; }

static bool near_place(f32 x, f32 z, f32 radius) {
    f32 at[3];
    playerPosition_get(at);
    return ml_vec3f_point_within_horizontal_distance(at, x, z, radius);
}

void kz_snacker_new_map(void) {
    s_snacker = SNACKER_CTL_STATE_0_INACTIVE;
    chSnacker_initialize();
}

void kz_snacker_update(void) {
    f32 at[3];
    s32 map = kt_map();

    if (map != MAP_7_TTC_TREASURE_TROVE_COVE && map != MAP_31_RBB_RUSTY_BUCKET_BAY) {
        return;
    }
    s_snacker = SNACKER_CTL_STATE_0_INACTIVE;
    if (player_isSwimming()) {
        playerPosition_get(at);
        if (map == MAP_31_RBB_RUSTY_BUCKET_BAY) {
            s_snacker = SNACKER_CTL_STATE_1_RBB;
        } else if (at[1] < 600.0f && !near_place(2478.0f, 4586.0f, 1750.0f) &&
                   !near_place(-400.0f, 2315.0f, 2000.0f)) {
            s_snacker = SNACKER_CTL_STATE_2_TTC;
        }
    }
    chsnacker_setControlState(s_snacker);
}
