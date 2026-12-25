// Floors and waters that hurt Banjo: the piranhas in the swamp's water, the eels in
// the desert's sand, hot, icy and thorny places. From core2/hazards.c and, for the
// splash, core2/ch/piranhaWaterParticles.c.
#include "shim.h"
#include "functions.h"
#include "bridge.h"

#define HURTING_FLOOR 0xE000 // of a floor's flags
#define EEL_FLOOR 0x4000
#define EVERY 4.0f
#define EEL_EVERY 0.5f // ours: Kazooie counts on the hop that being hurt gives
#define STEP (1.0f / 30.0f)
#define GROUP_LONG_LEGS 8 // Tooie's group of states in the Wading Boots

static f32 s_wait;     // before it can hurt again
static f32 s_eel_wait;
static f32 s_bite_wait;
static s32 s_bites;
static f32 s_splash;      // how long the piranhas still splash
static f32 s_splash_wait; // before the next drops

void kz_hazards_new_map(void) {
    s_wait = s_eel_wait = s_bite_wait = 0.0f;
    s_bites = 0;
    s_splash = s_splash_wait = 0.0f;
}

static bool on_floor(u32 flags) {
    return (kt_player_floor() & flags) != 0 && kt_player_stands();
}

static bool in_hazard(void) {
    f32 at[3], yaw;
    switch (kt_map()) {
        case MAP_D_BGS_BUBBLEGLOOP_SWAMP:
        case MAP_12_GV_GOBIS_VALLEY:
        case MAP_1B_MMM_MAD_MONSTER_MANSION:
        case MAP_3C_RBB_KITCHEN:
        case MAP_43_CCW_SPRING:
        case MAP_44_CCW_SUMMER:
        case MAP_45_CCW_AUTUMN:
        case MAP_46_CCW_WINTER:
        case MAP_6E_GL_GV_LOBBY:
        case MAP_72_GL_BGS_LOBBY:
        case MAP_8E_GL_FURNACE_FUN:
            return on_floor(HURTING_FLOOR);
        case MAP_31_RBB_RUSTY_BUCKET_BAY:
            kt_player(at, &yaw);
            return kt_player_in_water() && at[0] > -9000.0f && at[0] < -6820.0f &&
                   at[1] > -3000.0f && at[1] < -700.0f && at[2] > -3850.0f &&
                   at[2] < -1620.0f;
        case MAP_27_FP_FREEZEEZY_PEAK:
        case MAP_7F_FP_WOZZAS_CAVE:
            return kt_player_in_water();
        default:
            return FALSE;
    }
}

static bool can_be_hurt(void) {
    u32 form = kt_player_form();
    if (form != 0 && form != TRANSFORM_1_BANJO) return FALSE;
    return player_movementGroup() != BSGROUP_3_WONDERWING &&
           kt_player_state_group() != GROUP_LONG_LEGS && !player_isDead();
}

static void effects(void) {
    switch (kt_map()) {
        case MAP_12_GV_GOBIS_VALLEY:
        case MAP_31_RBB_RUSTY_BUCKET_BAY:
        case MAP_3C_RBB_KITCHEN:
        case MAP_6E_GL_GV_LOBBY:
        case MAP_8E_GL_FURNACE_FUN:
            FUNC_8030E624(SFX_B0_SIZZLING_NOISE, 0.75f, 32000);
            break;
        case MAP_27_FP_FREEZEEZY_PEAK:
        case MAP_7F_FP_WOZZAS_CAVE:
            FUNC_8030E624(SFX_14D_BANJO_FREEZING, 1.2f, 30000);
            break;
        case MAP_D_BGS_BUBBLEGLOOP_SWAMP:
        case MAP_72_GL_BGS_LOBBY:
            FUNC_8030E624(SFX_A_BANJO_LANDING_05, 1.0f, 28000);
            s_bites = 4;
            s_bite_wait = 0.0f;
            s_splash = 1.0f;
            s_splash_wait = 0.0f;
            break;
    }
}

static s32 first_time_flag(void) {
    switch (kt_map()) {
        case MAP_43_CCW_SPRING:
        case MAP_44_CCW_SUMMER:
        case MAP_45_CCW_AUTUMN:
        case MAP_46_CCW_WINTER: return FILEPROG_AA_HAS_TOUCHED_CCW_BRAMBLE_FIELD;
        case MAP_D_BGS_BUBBLEGLOOP_SWAMP:
        case MAP_72_GL_BGS_LOBBY: return FILEPROG_F_HAS_TOUCHED_PIRANHA_WATER;
        case MAP_3C_RBB_KITCHEN: return FILEPROG_A9_HAS_TOUCHED_RBB_OVEN;
        case MAP_12_GV_GOBIS_VALLEY:
        case MAP_6E_GL_GV_LOBBY:
        case MAP_8E_GL_FURNACE_FUN: return FILEPROG_10_HAS_TOUCHED_SAND_EEL_SAND;
        case MAP_27_FP_FREEZEEZY_PEAK:
        case MAP_7F_FP_WOZZAS_CAVE: return FILEPROG_14_HAS_TOUCHED_FP_ICY_WATER;
        case MAP_1B_MMM_MAD_MONSTER_MANSION: return FILEPROG_86_HAS_TOUCHED_MMM_THORN_HEDGE;
        default: return 0;
    }
}

static f32 less(f32 wait) { return wait > STEP ? wait - STEP : 0.0f; }

// Red drops around Banjo for a second, wherever he goes meanwhile. Where the
// harmful floor has water above it they come from the water, and only while he is in it.
static void splash(void) {
    static s32 red[3] = {255, 100, 100};
    f32 at[3], above[3], below[3], normal[3], camera[3], yaw, x, z, far;
    ParticleEmitter *drops;
    if (s_splash == 0.0f) return;
    s_splash = less(s_splash);
    s_splash_wait = less(s_splash_wait);
    kt_player(at, &yaw);
    above[0] = below[0] = at[0];
    above[2] = below[2] = at[2];
    above[1] = at[1] + 70.0f;
    below[1] = at[1] - 70.0f;
    if (mapModel_intersectLine(above, below, normal, 0xF800FF0F)) {
        if (below[1] < at[1]) return;
        at[1] = below[1];
    }
    if (s_splash_wait > 0.0f) return;
    s_splash_wait = 0.07f;
    // A little nearer to the camera than Banjo, so that he doesn't hide them.
    viewport_getPosition_vec3f(camera);
    x = camera[0] - at[0];
    z = camera[2] - at[2];
    far = sqrtf(x * x + z * z);
    if (far > 1.0f) {
        at[0] += x / far * 40.0f;
        at[2] += z / far * 40.0f;
    }
    drops = func_802F4094(at, 40.0f);
    particleEmitter_setStartingScaleRange(drops, 0.05f, 0.06f);
    particleEmitter_setAccelerationRange(drops, 0.0f, -3400.0f, 0.0f, 0.0f, -3400.0f, 0.0f);
    particleEmitter_setRGB(drops, red);
    particleEmitter_setParticleVelocityRange(drops, -180.0f, 200.0f, -180.0f, 180.0f,
                                             400.0f, 180.0f);
    // Kazooie ends each drop where it lands, which is within this time.
    particleEmitter_setParticleLifeTimeRange(drops, 0.24f, 0.24f);
    particleEmitter_emitN(drops, 9);
}

void kz_hazards_step(void) {
    s_wait = less(s_wait);
    s_eel_wait = less(s_eel_wait);
    s_bite_wait = less(s_bite_wait);
    if (s_bites > 0 && s_bite_wait == 0.0f) {
        s_bites--;
        s_bite_wait = randf2(0.12f, 0.22f);
        FUNC_8030E624(SFX_6D_CROC_BITE, 1.0f, 22000);
    }
    splash();
    if (!in_hazard() || !can_be_hurt()) return;
    // In the desert itself the sand hurts at every landing.
    if (kt_map() == MAP_12_GV_GOBIS_VALLEY && s_eel_wait == 0.0f && on_floor(EEL_FLOOR)) {
        s_wait = 0.0f;
    }
    if (s_wait == 0.0f && s_eel_wait == 0.0f) {
        s_wait = EVERY;
        s_eel_wait = EEL_EVERY;
        kt_hurt_player();
        effects();
    }
    kt_say_once(first_time_flag());
}
