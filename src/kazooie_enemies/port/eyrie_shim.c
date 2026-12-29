// What Click Clock Wood's eagle needs from Kazooie's engine (../decomp/enemies/eyrie*.c
// and snorez.c): the caterpillars that he is given, the player who has to watch him, and
// his Jiggy. Written for this port. The caterpillars themselves are Tooie's objects, in
// ../../kazooie_objects/caterpillars.cpp, because Tooie's Banjo has to carry them.
#include "shim.h"
#include "eyrie_state.h"

void ncStaticCamera_exit(void); // teacher_shim.c

extern ActorInfo chEyrieEgg;
extern ActorInfo chEyrieBaby;
extern ActorInfo chEyrieAdult;
extern ActorInfo chCutsceneAdultEyrie;
extern ActorInfo chSnoreZ;

// As the list in CCW/ccwspawnqueue.c has them.
const KzRow kz_eyrie_rows[KZ_EYRIES] = {
    {&chEyrieEgg, actor_new, "eyrie",
     ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_11},
    {&chEyrieBaby, actor_new, "eyrie",
     ACTOR_FLAG_UNKNOWN_1 | ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_11 | ACTOR_FLAG_UNKNOWN_14 |
         ACTOR_FLAG_UNKNOWN_19},
    {&chEyrieAdult, actor_new, "eyrie",
     ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_10 |
         ACTOR_FLAG_UNKNOWN_11 | ACTOR_FLAG_UNKNOWN_19},
    {&chCutsceneAdultEyrie, actor_new, "eyrie",
     ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_10 |
         ACTOR_FLAG_UNKNOWN_11},
    {&chSnoreZ, actor_new, "eyrie", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_11},
};

// --- small numbers in level flags ------------------------------------------------------

static s32 number_in(u32 first, s32 bits) {
    s32 number = 0;
    s32 i;
    for (i = 0; i < bits; i++) number |= (kt_flag(KT_FLAG_LEVEL + first + i) != 0) << i;
    return number;
}
static void set_number_in(u32 first, s32 bits, s32 number) {
    s32 i;
    for (i = 0; i < bits; i++) kt_set_flag(KT_FLAG_LEVEL + first + i, number >> i & 1);
}

s32 kz_eyrie_caterpillars(void) {
    return number_in(KZ_CATERPILLARS_HELD, KZ_CATERPILLARS_HELD_BITS);
}
s32 kz_eyrie_eaten(void) {
    switch (gsworld_getMap()) {
        case MAP_44_CCW_SUMMER: return number_in(KZ_EATEN_IN_SUMMER, KZ_EATEN_IN_SUMMER_BITS);
        case MAP_45_CCW_AUTUMN: return number_in(KZ_EATEN_IN_AUTUMN, KZ_EATEN_IN_AUTUMN_BITS);
        default: return 0;
    }
}
void kz_eyrie_set_eaten(s32 count) {
    switch (gsworld_getMap()) {
        case MAP_44_CCW_SUMMER:
            set_number_in(KZ_EATEN_IN_SUMMER, KZ_EATEN_IN_SUMMER_BITS, count);
            break;
        case MAP_45_CCW_AUTUMN:
            set_number_in(KZ_EATEN_IN_AUTUMN, KZ_EATEN_IN_AUTUMN_BITS, count);
            break;
        default: break;
    }
}

// --- the caterpillar in the player's hands ------------------------------------------------

// Tooie's functions, as in ../../kazooie_objects/carried_object.cpp.
#define TOOIE_PLAYERS 0x80135490 // a pointer for each
#define TOOIE_CURRENT_PLAYER 0x800F54E4
#define TOOIE_WANT_ITEM 0x8008E9A0 // (player record, object number)
#define TOOIE_TELL_PLAYER 0x800904C8
#define TOOIE_HOLD_WANTED 0x12
#define TOOIE_HELD_MARKER 0x8008FDEC
#define TOOIE_THROW_HELD 0x80090818 // whether it can
#define TOOIE_THROW_TO 0x80090768   // (position)
#define TOOIE_ACTOR_OF 0x80106790   // (marker)
#define TOOIE_ACTOR_ID 0x6C         // of an object, the 12 bits below the top 9
#define CATERPILLAR_IN_TOOIE (0x800 + KZ_CATERPILLAR) // kActorBase

static u32 tooie(u32 address, u32 a, u32 b) {
    const u32 arguments[2] = {a, b};
    return kt_call(address, 2, arguments);
}

#define TOOIE_HOLD_WORD 0x64       // of an object; its second byte
#define TOOIE_LET_GO 0x400000

static s32 s_shown_at = -1000; // the step when the eagle last wanted to see one
static u32 s_thrown;           // marker, from the throw until it leaves his hands
static s32 s_thrown_at;
#define THROW_STEPS 30 // at most

bool player_setCarryObjectPoseInCylinder(f32 middle[3], f32 radius, f32 height,
                                         enum actor_e item, Actor **unused) {
    f32 at[3];

    if (kz_eyrie_caterpillars() == 0) return FALSE;
    player_getPosition(at);
    if (fabsf(at[1] - middle[1]) >= height) return FALSE;
    at[0] -= middle[0];
    at[2] -= middle[2];
    if (at[0] * at[0] + at[2] * at[2] >= radius * radius) return FALSE;
    s_shown_at = globalTimer_getTime();
    return TRUE;
}

// Tooie has to be told in every one of its frames, or Banjo puts it away.
static void keep_showing(void) {
    const s32 now = globalTimer_getTime();
    u32 player;

    if (s_thrown != 0) {
        const u32 actor = tooie(TOOIE_ACTOR_OF, s_thrown, 0);
        if (tooie(TOOIE_HELD_MARKER, 0, 0) != s_thrown || actor == 0 ||
            (kt_word(actor + TOOIE_HOLD_WORD) & TOOIE_LET_GO) != 0 ||
            now - s_thrown_at > THROW_STEPS) {
            s_thrown = 0;
        }
    }
    if (s_thrown == 0 && (now - s_shown_at > 1 || kz_eyrie_caterpillars() == 0)) return;
    player = kt_word(TOOIE_PLAYERS + tooie(TOOIE_CURRENT_PLAYER, 0, 0) * 4);
    if (player == 0) return;
    tooie(TOOIE_WANT_ITEM, player, CATERPILLAR_IN_TOOIE);
    tooie(TOOIE_TELL_PLAYER, TOOIE_HOLD_WANTED, 0);
}

enum actor_e carriedObj_getActorId(void) {
    const u32 marker = tooie(TOOIE_HELD_MARKER, 0, 0);
    const u32 actor = marker == 0 ? 0 : tooie(TOOIE_ACTOR_OF, marker, 0);
    if (actor == 0) return 0;
    return (kt_word(actor + TOOIE_ACTOR_ID) << 11 >> 20) == CATERPILLAR_IN_TOOIE
               ? KZ_CATERPILLAR
               : 0;
}

// Kazooie takes it off the count when it leaves his hands. Here that is at once, so that
// the eagle never counts one that isn't there any more.
bool player_throwCarriedObject(void) {
    const s32 count = kz_eyrie_caterpillars();
    const u32 marker = tooie(TOOIE_HELD_MARKER, 0, 0);
    if (count == 0 || tooie(TOOIE_THROW_HELD, 0, 0) == 0) return FALSE;
    s_thrown = marker;
    s_thrown_at = globalTimer_getTime();
    set_number_in(KZ_CATERPILLARS_HELD, KZ_CATERPILLARS_HELD_BITS, count - 1);
    return TRUE;
}

// --- his beak -----------------------------------------------------------------------------

#define BEAK_POINT 5 // of his model
static f32 s_beak[3];

// Only while he is drawn. Otherwise it stays as it was.
void kz_eyrie_find_beak(f32 at[3]) {
    f32 now[3];
    vec3fArray_get_vec3f(func_80329934(), BEAK_POINT, now);
    if (now[0] != 0.0f || now[1] != 0.0f || now[2] != 0.0f) ml_vec3f_copy(at, now);
    ml_vec3f_copy(s_beak, at);
}
void kz_eyrie_beak(float at[3]) { ml_vec3f_copy(at, s_beak); }
void player_setThrowTargetPosition(f32 at[3]) {
    ml_vec3f_copy(s_beak, at);
    tooie(TOOIE_THROW_TO, kt_put(5, at), 0);
}

// As func_80329210 of core2/code_9E370.c, for something that isn't one of our objects.
int kz_eyrie_same_area(const float home[3], const float at[3]) {
    s32 from[3];
    f32 to[3];
    s32 area, i;
    for (i = 0; i < 3; i++) {
        from[i] = home[i];
        to[i] = at[i];
    }
    area = func_80306DDC(from);
    return area < 0 || func_80307258(to, area, 0) != -1;
}

// --- the player, who watches or waits -------------------------------------------------------

// If something that should let go of the player never does. In steps: his longest scene,
// the flight in winter, is far shorter.
#define GIVE_UP_WATCHING (60 * 30)
#define GIVE_UP_WAITING (8 * 30) // he eats for 2 seconds
static bool s_watches; // Kazooie's func_8028F918
static bool s_waits;   // Kazooie's func_8028F784, between one caterpillar and the next
static bool s_held;
static s32 s_since;

static void hold_or_release(void) {
    const bool held = s_watches || s_waits;
    s_since = globalTimer_getTime();
    if (held != s_held) kt_hold_player(held);
    s_held = held;
}
static void watch(s32 how) {
    s_watches = how != 0;
    hold_or_release();
}
void kz_eyrie_hold_player(f32 time, s32 how) {
    timedFunc_set_1(time, (GenFunction_1)watch, how);
}
void kz_eyrie_lock_keys(bool locked) {
    if (!locked && !s_waits) return; // he says so in every step
    s_waits = locked;
    hold_or_release();
}
int kz_eyrie_on_camera(void) { return s_watches; }

static void never_for_ever(void) {
    const s32 now = globalTimer_getTime();
    if (!s_held) return;
    if (kt_text_shown() >= 0) s_since = now;
    if (s_watches && now - s_since > GIVE_UP_WATCHING) {
        s_watches = FALSE;
        ncStaticCamera_exit();
        hold_or_release();
    }
    if (s_waits && !s_watches && now - s_since > GIVE_UP_WAITING) {
        s_waits = FALSE;
        hold_or_release();
    }
}

// Whoever says something moves on while it is on the screen, as in Kazooie. But when he
// has his first caterpillar it is still in the air, and that waits for the words to end.
bool kz_eyrie_say(s32 text, s32 mask, f32 *at, ActorMarker *marker,
                  void (*callback)(ActorMarker *, enum asset_e, s32),
                  void (*other)(ActorMarker *, enum asset_e, s32), ActorMarker *speaker) {
    if (marker == NULL && text != ASSET_CD8_DIALOG_BABY_EYRIE_CHECK_SUMMER) marker = speaker;
    return gcdialog_showDialog(text, mask, at, marker, callback, other);
}

bool kz_eyrie_is_busted(Actor *egg) {
    const f32 reach = func_8033229C(egg->marker);
    f32 at[3];

    if (kt_player_hitbox(kz_tooie_marker(egg->marker)) != HITBOX_1_BEAK_BUSTER) return FALSE;
    player_getPosition(at);
    ml_vec3f_diff(at, egg->position);
    return at[0] * at[0] + at[2] * at[2] < reach * reach && at[1] > 0.0f &&
           at[1] < 2.0f * reach;
}

// --- his Jiggy ------------------------------------------------------------------------------

static f32 s_dropped_at[3];

bool kz_eyrie_jiggy_there(void) {
    return jiggyscore_isCollected(JIGGY_49_CCW_EYRIE) ||
           kt_flag(KT_FLAG_LEVEL + KZ_EYRIE_JIGGY_DROPPED);
}

// As func_80333270 in Kazooie: it falls and bounces.
void kz_eyrie_drop_jiggy(f32 at[3]) {
    u32 jiggy;

    if (jiggyscore_isCollected(JIGGY_49_CCW_EYRIE)) return;
    jiggy = kz_tooie_marker(bundle_spawn_f32(BUNDLE_10__JIGGY, at)->marker);
    if (jiggy == 0) return; // no room: he comes again the next time
    kt_number(jiggy, JIGGY_49_CCW_EYRIE);
    ml_vec3f_copy(s_dropped_at, at);
    kt_set_flag(KT_FLAG_LEVEL + KZ_EYRIE_JIGGY_DROPPED, TRUE);
}
void kz_eyrie_jiggy_again(void) {
    if (!kt_flag(KT_FLAG_LEVEL + KZ_EYRIE_JIGGY_DROPPED)) return;
    kz_eyrie_drop_jiggy(s_dropped_at);
}

// --- each map and each frame ------------------------------------------------------------------

void kz_eyrie_new_map(void) {
    s_watches = s_waits = s_held = FALSE; // the hold ends with the map
    s_shown_at = -1000;
    s_thrown = 0;
}
void kz_eyrie_frame(void) {
    keep_showing();
    never_for_ever();
}
