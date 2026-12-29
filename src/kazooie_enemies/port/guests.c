// Kazooie's enemies as guests in Tooie's Spiral Mountain. They are out from the
// start, as they are in Kazooie once Bottles has taught every attack: nobody gets
// there without having learned them.
#include "shim.h"
#include "functions.h"
#include "bridge.h"

#define EDGE 45.0f // far more than the ground falls in one step of theirs
#define OUT_AND_ABOUT 2 // state of a vegetable, vegetables.c

static bool s_here;
static bool s_lessons;

void kz_guests_new_map(void) { s_here = FALSE; }
bool kz_guests_here(void) { return s_here; }

// --- the molehills of both games ---------------------------------------------------------
// Tooie has a molehill at all of Bottles' lessons but the first, and both games' are one
// here: Tooie's is the one to see, and Kazooie's Bottles is in it. The first talk is his
// lesson and the second what he says to those who know it. From then on Tooie answers.

#define LESSONS 9
#define KAZOOIES_TALKS 2
#define HILL_FLAGS 0x13F0 // kHillFlags of kazooie_save.hpp
#define STILL_THERE 60    // steps without him before Tooie's hill stops waiting for him
#define QUIET 15          // steps after he is done

static s16 s_seen[LESSONS];
static s16 s_busy[LESSONS];

bool kz_hill_shared(s32 lesson) { return s_here && lesson >= 2 && lesson < LESSONS; }
s32 kz_hill_talks(s32 lesson) {
    const u32 flag = HILL_FLAGS + (lesson - 2) * 2;
    return kz_hill_shared(lesson) ? kt_flag(flag) + kt_flag(flag + 1) * 2 : 0;
}
void kz_hill_talked(s32 lesson) {
    const u32 flag = HILL_FLAGS + (lesson - 2) * 2;
    s32 talks;

    if (!kz_hill_shared(lesson)) return;
    talks = kz_hill_talks(lesson) + 1;
    if (talks > KAZOOIES_TALKS) return;
    kt_set_flag(flag, talks & 1);
    kt_set_flag(flag + 1, talks >> 1);
}
// Each step of his, and whether he is talking.
void kz_hill_seen(s32 lesson, bool busy) {
    if (!kz_hill_shared(lesson)) return;
    s_seen[lesson] = STILL_THERE;
    if (busy) s_busy[lesson] = QUIET;
}
void kz_guests_step(void) {
    s32 i;
    for (i = 0; i < LESSONS; i++) {
        if (s_seen[i] > 0) s_seen[i]--;
        if (s_busy[i] > 0) s_busy[i]--;
    }
}
int kz_hill_waits(int lesson) {
    return kz_hill_shared(lesson) && s_seen[lesson] > 0 &&
           (s_busy[lesson] > 0 || kz_hill_talks(lesson) < KAZOOIES_TALKS);
}

void kz_guests_arrive(int lessons) {
    s_here = TRUE;
    s_lessons = lessons != 0;
    mapSpecificFlags_set(SM_SPECIFIC_FLAG_C, TRUE);
}

void kz_guest_made(Actor *actor) {
    if (!s_here || actor->actor_info->actorId != ACTOR_36D_COLLYWOBBLE_B) return;
    // The attack lesson makes the Colliwobble that hides Kazooie's honeycomb. Without
    // the lesson this one has it.
    if (s_lessons) return;
    if (!kt_flag(KT_FLAG_HONEYCOMB + HONEYCOMB_17_SM_COLLIWOBBLE)) actor->unk38_31 = 1;
}

// The areas they may walk in are Kazooie's, and Tooie has dug craters in some.
void kz_guest_stays_up(Actor *actor, const f32 before[3]) {
    const u32 id = actor->actor_info->actorId;
    f32 was[3];

    if (!s_here || actor->despawn_flag || actor->state != OUT_AND_ABOUT) return;
    if (id != ACTOR_36E_BAWL_THE_ONION_B && id != ACTOR_36F_TOPPER_THE_CARROT_B) return;
    if (actor->position[0] == before[0] && actor->position[2] == before[2]) return;
    was[0] = before[0];
    was[1] = before[1];
    was[2] = before[2];
    if (mapModel_getFloorY(actor->position) > mapModel_getFloorY(was) - EDGE) return;
    actor->position[0] = before[0];
    actor->position[1] = before[1];
    actor->position[2] = before[2];
    subaddie_set_ideal_yaw(actor, (s32)actor->yaw + 180);
    actor->unk38_0 = 1; // turns round before it goes on
}
