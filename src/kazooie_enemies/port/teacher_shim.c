// What Bottles needs from Kazooie's engine to teach (mole.c, smbottles.c and the
// two tutorials in ../decomp/enemies): the moves, the player who listens, what he
// gives and the cameras that show it. Written for this port, apart from the
// function marked as copied from the Banjo-Kazooie decompilation (CC0,
// https://github.com/n64decomp/banjo-kazooie).
#include "shim.h"
#include "core2/abilityprogress.h"

#include <string.h>

#define TOOIE_MOVE_KNOWN 0x800C6E38 // (move); both games number these alike
#define TOOIE_TEACH_MOVE 0x800C7074 // (move, whether)

static u32 ask(u32 address, u32 a, u32 b) {
    const u32 arguments[2] = {a, b};
    return kt_call(address, 2, arguments);
}

// --- the moves ----------------------------------------------------------------------

bool player_isAbilityUnlocked(enum ability_e move) {
    return (s32)move >= 0 && ask(TOOIE_MOVE_KNOWN, kt_lesson(move), 0) != 0;
}
void player_unlockAbility(enum ability_e move) {
    if ((s32)move >= 0 && !kt_lesson_used(move)) ask(TOOIE_TEACH_MOVE, move, TRUE);
}
bool ability_hasUsed(enum ability_used_e move) {
    if (!kt_begun_in_kazooie()) return TRUE; // Tooie's player has done it all before
    return (kt_used_moves() >> move & 1) != 0;
}
void ability_setUsed(enum ability_used_e move) {
    kt_set_used_moves(kt_used_moves() | 1u << move);
}

void comusic_playTrack(enum comusic_e track) { kt_tune(track, -1); }

// Copied: src/core2/abilityprogress.c, without the moves that say nothing here.
static void used_for_the_first_time(enum ability_used_e move) {
    s32 text = 0;
    bool ding = TRUE;
    const bool mountain = gsworld_getMap() == MAP_1_SM_SPIRAL_MOUNTAIN || kz_guests_here();

    if (ability_hasUsed(move)) return;
    switch (move) {
        case ABILITY_USED_0_JUMP:
            mapSpecificFlags_set(SM_SPECIFIC_FLAG_8_ABILITY_HOLD_A_JUMP_HIGHER_UNLOCKED, TRUE);
            break;
        case ABILITY_USED_1_FLAP:
            mapSpecificFlags_set(SM_SPECIFIC_FLAG_9_ABILITY_FEATHERY_UNLOCKED, TRUE);
            break;
        case ABILITY_USED_2_FLIP:
            mapSpecificFlags_set(SM_SPECIFIC_FLAG_A_ABILITY_FLIP_UNLOCKED, TRUE);
            break;
        case ABILITY_USED_3_SWIM:
            if (mountain) text = ASSET_DFC_BOTTLES_UNDERWATER_TUTORIAL;
            break;
        case ABILITY_USED_4_CLIMB:
            if (mountain) text = ASSET_E02_DIALOG_BOTTLES_CLIMB_OTHER;
            break;
        case ABILITY_USED_5_BEAK_BARGE:
            if (mountain) text = ASSET_E05_DIALOG_BOTTLES_KAZOOIE_BARGE;
            break;
        case ABILITY_USED_6_SLIDE:
            if (player_isAbilityUnlocked(ABILITY_10_TALON_TROT)) {
                ding = FALSE;
                break;
            }
            if (gsworld_getMap() != MAP_2_MM_MUMBOS_MOUNTAIN) return;
            ding = FALSE;
            text = ASSET_B4D_DIALOG_BOTTLES_MM_SLIP_ON_HILL;
            break;
        case ABILITY_USED_8_FLY:
            text = ASSET_A26_DIALOG_NEED_RED_FEATHERS_TO_FLY;
            break;
        default:
            break;
    }
    if (ding) comusic_playTrack(COMUSIC_2B_DING_B);
    if (text != 0) gcdialog_showDialog(text, 4, NULL, NULL, NULL, NULL);
    ability_setUsed(move);
}

// Kazooie's code for each move says when it is used. The player here is Tooie's,
// whose states have Kazooie's numbers for everything Kazooie had.
// In Tooie's mountain the lesson in jumping is given again to someone who knows how.
static void see_jumps(void) {
    static s32 before = -1;
    const s32 state = kt_player_state();

    if (state == before) return;
    before = state;
    if (state == BS_5_JUMP) {
        mapSpecificFlags_set(SM_SPECIFIC_FLAG_8_ABILITY_HOLD_A_JUMP_HIGHER_UNLOCKED, TRUE);
    } else if (state == BS_10_BFLAP) {
        mapSpecificFlags_set(SM_SPECIFIC_FLAG_9_ABILITY_FEATHERY_UNLOCKED, TRUE);
    } else if (state == BS_12_BFLIP) {
        mapSpecificFlags_set(SM_SPECIFIC_FLAG_A_ABILITY_FLIP_UNLOCKED, TRUE);
    }
}

static void see_moves(void) {
    static const struct {
        u8 state;
        u8 move;
        s8 needs; // the lesson, without which it isn't that move; -1 for none
    } moves[] = {
        {BS_5_JUMP, ABILITY_USED_0_JUMP, ABILITY_A_HOLD_A_JUMP_HIGHER},
        {BS_10_BFLAP, ABILITY_USED_1_FLAP, ABILITY_7_FEATHERY_FLAP},
        {BS_12_BFLIP, ABILITY_USED_2_FLIP, ABILITY_8_FLAP_FLIP},
        {BS_4F_CLIMB_IDLE, ABILITY_USED_4_CLIMB, ABILITY_5_CLIMB},
        {BS_50_CLIMB_MOVE, ABILITY_USED_4_CLIMB, ABILITY_5_CLIMB},
        {BS_13_BBARGE, ABILITY_USED_5_BEAK_BARGE, ABILITY_0_BARGE},
        {BS_32_SLIDE, ABILITY_USED_6_SLIDE, -1},
        {BS_9_EGG_HEAD, ABILITY_USED_7_EGG, ABILITY_6_EGGS},
        {BS_A_EGG_ASS, ABILITY_USED_7_EGG, ABILITY_6_EGGS},
        {BS_24_FLY, ABILITY_USED_8_FLY, ABILITY_9_FLIGHT},
        {BS_22_BSHOCK_JUMP, ABILITY_USED_9_SHOCK, ABILITY_D_SHOCK_JUMP},
        {BS_11_BPECK, ABILITY_USED_A_PECK, ABILITY_B_RATATAT_RAP},
        {BS_6_CLAW, ABILITY_USED_B_CLAW, ABILITY_4_CLAW_SWIPE},
        {BS_31_ROLL, ABILITY_USED_C_TWIRL, ABILITY_C_ROLL},
    };
    static s32 before = -1;
    s32 state;
    u32 i;

    if (!kt_begun_in_kazooie()) return;
    state = kt_player_state();
    if (state == before) return;
    before = state;
    for (i = 0; i < sizeof(moves) / sizeof(moves[0]); i++) {
        if (moves[i].state != state) continue;
        // Tooie's Spiral Mountain only has the lessons of Kazooie's.
        if (kz_guests_here() && moves[i].move >= ABILITY_USED_6_SLIDE &&
            moves[i].move <= ABILITY_USED_9_SHOCK) continue;
        if (moves[i].needs >= 0 && !player_isAbilityUnlocked(moves[i].needs)) continue;
        used_for_the_first_time(moves[i].move);
    }
}

// --- the player ---------------------------------------------------------------------

#define GIVE_UP_AFTER (8 * 30) // steps, if whoever holds the player says nothing
static s32 s_held;
static s32 s_silent;
static u32 s_buttons[6];

void func_8028F94C(s32 arg0, f32 at[3]) { // listens to someone
    if (!s_held) kt_hold_player(TRUE);
    s_held = TRUE;
    s_silent = 0;
    kt_face_player(at);
}
void func_8028F918(s32 arg0) {
    // Only the race relies on being held by this. Elsewhere it has always let go.
    if (arg0 != 0 && kz_race_map()) {
        if (!s_held) kt_hold_player(TRUE);
        s_held = TRUE;
        s_silent = 0;
        return;
    }
    if (s_held) kt_hold_player(FALSE);
    s_held = FALSE;
}
bool func_8028EFC8(void) { return !s_held && kt_text_shown() < 0; }
bool player_isStableWithExtraSteps(void) { return kt_player_stands(); }
bool player_isBanjoOrWishywashy(void) {
    const u32 form = kt_player_form();
    return form == TRANSFORM_1_BANJO || form == TRANSFORM_7_WISHWASHY;
}
void func_8028FAB0(f32 at[3]) { kt_move_player(at); }

// Keeps the player out of an upright cylinder.
void func_8028E668(f32 middle[3], f32 radius, f32 below, f32 above) {
    f32 at[3], away[3];
    f32 distance;

    player_getPosition(at);
    if (at[1] < middle[1] + below || at[1] > middle[1] + above) return;
    away[0] = at[0] - middle[0];
    away[1] = 0.0f;
    away[2] = at[2] - middle[2];
    distance = sqrtf(away[0] * away[0] + away[2] * away[2]);
    if (distance >= radius) return;
    if (distance < 1.0f) {
        away[0] = distance = 1.0f;
        away[2] = 0.0f;
    }
    at[0] = middle[0] + away[0] * radius / distance;
    at[2] = middle[2] + away[2] * radius / distance;
    kt_move_player(at);
}

// Kazooie makes the player hop back from the molehill, away from its middle or to
// a marked place. Here they are there at once.
#define HOP_TO 180.0f
bool func_8028F45C(s32 arg0, f32 from[3]) {
    func_8028E668(from, HOP_TO, -200.0f, 200.0f);
    return TRUE;
}
bool func_8028F490(f32 to[3]) {
    kt_move_player(to);
    return TRUE;
}

// How many steps each has been held, so 1 is a new press.
void controller_copyFaceButtons(s32 controller, s32 counts[6]) {
    s32 i;
    for (i = 0; i < 6; i++) counts[i] = s_buttons[i];
}

// Whoever hurries through the words by pressing buttons would answer the question at
// their end without having seen it. So an answer only counts once both buttons have
// been left alone for a moment. The question's own clock doesn't wait for that: it is
// put again after 5 seconds, as in Kazooie.
#define LEFT_ALONE_FOR 24 // steps, 0.8 of a second
static s32 s_left_alone;
static bool s_may_answer; // they had been, up to this step
#define WAITS_FOR 15 // steps
static s32 s_since_asked = WAITS_FOR; // since he last looked for an answer

static void see_answer(void) { // after s_buttons
    if (s_since_asked < WAITS_FOR) s_since_asked++;
    s_may_answer = s_left_alone >= LEFT_ALONE_FOR;
    if (s_buttons[FACE_BUTTON(BUTTON_A)] != 0 || s_buttons[FACE_BUTTON(BUTTON_B)] != 0) {
        s_left_alone = 0;
    } else {
        s_left_alone++;
    }
}
int kz_question_waits(void) { return s_since_asked < WAITS_FOR; }
void kz_question_put(void) {
    s_since_asked = 0;
    s_left_alone = 0;
    s_may_answer = FALSE;
}
s32 kz_answer(void) { // 1 for A, 0 for B, -1 for none
    s_since_asked = WAITS_FOR;
    if (s_may_answer && s_buttons[FACE_BUTTON(BUTTON_A)] == 1) return 1;
    if (s_may_answer && s_buttons[FACE_BUTTON(BUTTON_B)] == 1) return 0;
    s_since_asked = 0;
    return -1;
}

// --- what he gives --------------------------------------------------------------------

s32 item_getCount(enum item_e item) {
    if (item == ITEM_14_HEALTH) return kt_player_health();
    if (item == ITEM_15_HEALTH_TOTAL) return kt_most_health();
    return 0;
}
void item_adjustByDiffWithHud(enum item_e item, s32 count) { kt_give_item(item, count); }
void item_set(enum item_e item, s32 count) {
    if (item == ITEM_14_HEALTH) kt_fill_health();
}
s32 honeycombscore_get(enum honeycomb_e id) { return kt_flag(KT_FLAG_HONEYCOMB + id); }
void func_80347A14(s32 arg0) {}            // the counters
void func_802FAD64(enum item_e item) {}    // the same
void codeF0_breakAbilitiesIfChecksumsFail(void) {}

// --- the camera -------------------------------------------------------------------------

static s32 s_still = -1;

void ncStaticCamera_setToNode(s32 node) { s_still = node; }
void ncStaticCamera_exit(void) { s_still = -1; }
int kz_still_camera(void) { return s_still; }

// --- the sign by the bridge: two of the map's meshes, of which one is out of sight ---------

Struct70s *func_8034C528(s32 mesh) { return (Struct70s *)(uintptr_t)mesh; }
void func_8034DEB4(Struct6Ds *mesh, f32 height) {
    kt_raise_map_mesh((u32)(uintptr_t)mesh, height);
}

// --- each map and each step ---------------------------------------------------------------

static bool s_bottles_dead;
bool kz_bottles_dead(void) { return s_bottles_dead; }

void kz_teacher_new_map(void) {
    s_held = FALSE; // the player's hold ends with the map
    s_still = -1;
    memset(s_buttons, 0, sizeof(s_buttons));
    s_since_asked = WAITS_FOR;
}

void kz_teacher_step(void) {
    s32 i;
    for (i = 0; i < 6; i++) s_buttons[i] = kt_button_held(i) ? s_buttons[i] + 1 : 0;
    see_answer();
    see_moves();
    if (kz_guests_here()) see_jumps();
    kz_guests_step();
    s_bottles_dead = kt_bottles_dead() != 0;
    if (!s_held) return;
    s_silent = kt_text_shown() >= 0 ? 0 : s_silent + 1;
    if (s_silent < GIVE_UP_AFTER) return;
    func_8028F918(0);
    s_still = -1;
}
