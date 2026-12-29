// Runs Mr. Vile's game in this port: see vile_game.h. Written for it. The counters
// follow code_73640.c, code_74290.c, code_75930.c, code_75E90.c, code_BEF20.c,
// fx/common2score.c and fx/common3score.c of core2 in the Banjo-Kazooie
// decompilation (CC0, https://github.com/n64decomp/banjo-kazooie).
#include "shim.h"

#include <math.h>
#include <string.h>

#include "vile_game.h"
// In here this is the port's own, by its name in names.h.
#undef gcdialog_showDialog
#define gcdialog_showDialog kazooie_gcdialog_showDialog

extern ActorInfo gChVileGame;
extern ActorInfo gChYumblie;
extern ActorInfo gChVile;

// Kazooie draws these with a model of another object. Here each is one of Tooie's
// objects, with numbers that Kazooie doesn't use (its own stop at 0x3CB).
#define ACTOR_GRUMBLIE_PART 0x3E8
#define ACTOR_YUMBLIE_PART 0x3E9

static void part_update(Actor *this);
static Actor *part_draw(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx);
static ActorInfo s_grumblie_part = {
    MARKER_C7_YUMBLIE, ACTOR_GRUMBLIE_PART, ASSET_3F7_MODEL_GRUMBLIE,
    0, NULL,
    part_update, NULL, part_draw,
    0, 0, 0.0f, 0
};
static ActorInfo s_yumblie_part = {
    MARKER_C7_YUMBLIE, ACTOR_YUMBLIE_PART, ASSET_3F6_MODEL_YUMBLIE,
    0, NULL,
    part_update, NULL, part_draw,
    0, 0, 0.0f, 0
};

// As the list in BGS/bgsspawnqueue.c has them.
const KzRow kz_vile_rows[KZ_VILE_ROWS] = {
    {&gChVileGame, actor_new, "mrvile", ACTOR_FLAG_NONE},
    {&gChYumblie, actor_new, "mrvile", ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_11},
    {&gChVile, actor_new, "mrvile",
     ACTOR_FLAG_UNKNOWN_1 | ACTOR_FLAG_UNKNOWN_5 | ACTOR_FLAG_UNKNOWN_7 |
         ACTOR_FLAG_UNKNOWN_8 | ACTOR_FLAG_UNKNOWN_11},
    {&s_grumblie_part, actor_new, "mrvile", ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_11},
    {&s_yumblie_part, actor_new, "mrvile", ACTOR_FLAG_UNKNOWN_10 | ACTOR_FLAG_UNKNOWN_11},
};

#define STEP (1.0f / 30.0f)

// --- the counters ---------------------------------------------------------------------

enum { HIDDEN, SLIDING_IN, SHOWN, SLIDING_OUT };
#define WAIT 3.0f

typedef struct {
    const f32 *steps; // the last is 0
    f32 y;            // on the screen, before it slides
    s32 way;          // 1 down, -1 up
    s32 count;
    f32 value;        // on its way to the count
    s32 state;
    s32 at;
    f32 offset;
    f32 wait;
} Counter;

static const f32 s_edge_steps[] = {21.0f, 17.0f, 13.0f, 10.0f, 7.0f, 5.0f,
                                   3.0f, 2.0f, -1.0f, -1.0f, 0.0f};
static const f32 s_corner_steps[] = {14.0f, 10.5f, 7.5f, 5.0f, 3.0f,
                                     2.0f, -1.0f, -1.0f, 0.0f};
enum { TIME, PLAYER, VILE, GRUMBLIE, YUMBLIE, COUNTERS };
static const Counter s_new_counters[COUNTERS] = {
    {s_corner_steps, 224.0f, -1},
    {s_corner_steps, -16.0f, 1},
    {s_edge_steps, -52.0f, 1},
    {s_edge_steps, -20.0f, 1},
    {s_edge_steps, -25.0f, 1},
};
static Counter s_counters[COUNTERS];
static s32 s_time_runs; // Kazooie's item 6

// A face nods for as long as it is told to, there and back once.
typedef struct {
    f32 frame;
    f32 way;
    s32 still;
} Face;
#define FACE_FRAMES 6.0f
#define FACE_STEP 1.0f // of a thirtieth of a second
static Face s_faces[2]; // the player's and Mr. Vile's

#define SAND_FRAMES 22
static f32 s_sand;
static s32 s_sand_still;

static Counter *counter_of(enum item_e item) {
    switch (item) {
    case ITEM_0_HOURGLASS_TIMER: return &s_counters[TIME];
    case ITEM_1A_PLAYER_VILE_SCORE: return &s_counters[PLAYER];
    case ITEM_1B_VILE_VILE_SCORE: return &s_counters[VILE];
    case ITEM_1D_GRUMBLIE: return &s_counters[GRUMBLIE];
    case ITEM_1E_YUMBLIE: return &s_counters[YUMBLIE];
    default: return NULL;
    }
}

static void show(Counter *counter) { // code_73640_printItemCount
    if (counter->state == SHOWN || counter == &s_counters[TIME]) {
        counter->value += (counter->count - counter->value) * 0.7f;
    }
    counter->state = SLIDING_IN;
}

s32 vile_itemCount(enum item_e item) {
    Counter *counter = counter_of(item);
    if (item == ITEM_6_HOURGLASS) return s_time_runs;
    return counter != NULL ? counter->count : 0;
}

void vile_showItem(enum item_e item, s32 change) {
    Counter *counter = counter_of(item);
    if (counter == NULL) return;
    counter->count = MAX(0, counter->count + change);
    show(counter);
    if (counter == &s_counters[TIME] && counter->count == 0) s_time_runs = FALSE;
}

void vile_setItem(enum item_e item, s32 count) {
    if (item == ITEM_6_HOURGLASS) s_time_runs = count != 0;
    // Mr. Vile's bite is the only thing here that sets the health, to 0. The
    // interrupt that he sends after it does it all.
    vile_showItem(item, count - vile_itemCount(item));
}

void vile_resetItems(void) {
    s32 i;
    for (i = 0; i < COUNTERS; i++) s_counters[i].value = s_counters[i].count;
}

void vile_flashItem(enum item_e item) {
    if (item == ITEM_1A_PLAYER_VILE_SCORE) s_faces[0].still = FALSE;
    if (item == ITEM_1B_VILE_VILE_SCORE) s_faces[1].still = FALSE;
}

static void slide(Counter *counter) {
    switch (counter->state) {
    case SLIDING_IN:
        counter->offset += counter->steps[counter->at];
        if (counter->steps[counter->at] == 0.0f) {
            counter->wait = WAIT;
            counter->state = SHOWN;
        } else {
            counter->at++;
        }
        break;
    case SHOWN:
        counter->wait -= STEP;
        if (counter->wait < 0.0f) counter->state = SLIDING_OUT;
        break;
    case SLIDING_OUT:
        if (counter->at == 0) {
            counter->state = HIDDEN;
            counter->offset = 0.0f;
        } else {
            counter->at--;
            counter->offset -= counter->steps[counter->at];
        }
        break;
    }
}

static void count_up(Counter *counter) { // itemPrint_update
    f32 missing = counter->count - counter->value;
    f32 step;
    if (counter->state != SHOWN || counter->count == (s32)(counter->value + 0.01f)) return;
    step = MIN(STEP * MAX(missing, 8.0f), 1.0f);
    counter->value += missing >= 0.0f ? step : -step;
    counter->state = SLIDING_IN;
}

static void nod(Face *face) {
    if (face->still) return;
    face->frame += face->way * FACE_STEP;
    if (face->frame >= FACE_FRAMES) {
        face->way = -1.0f;
        face->frame -= 2.0f * FACE_STEP;
    } else if (face->frame < 0.0f) {
        face->way = 1.0f;
        face->frame = 0.0f;
        face->still = TRUE;
    }
}

static void run_sand(void) {
    const bool nearly_over = s_counters[TIME].count < SECONDS_TO_FRAMES(0.5);
    if (!nearly_over) s_sand_still = FALSE;
    if (s_sand_still || s_counters[TIME].state == HIDDEN) return;
    s_sand += 0.6f * (s_sand < 1.0f || s_sand >= 12.0f ? 0.333f : 1.0f);
    if (s_sand < SAND_FRAMES) return;
    s_sand -= SAND_FRAMES;
    if (nearly_over) {
        s_sand_still = TRUE;
        s_sand = 0.0f;
    }
}

static f32 height_of(const Counter *counter) {
    return counter->y + counter->offset * counter->way;
}

static void step_counters(void) {
    s32 i;

    if (s_time_runs) {
        // It only runs once the hourglass is in its place.
        Counter *time = &s_counters[TIME];
        const bool in_place = time->state == SHOWN ||
                              (time->state == SLIDING_IN && time->steps[time->at] == 0.0f);
        vile_showItem(ITEM_0_HOURGLASS_TIMER, in_place ? (s32)(-STEP * FRAMERATE * 1.1) : 0);
    }
    for (i = 0; i < COUNTERS; i++) {
        slide(&s_counters[i]);
        count_up(&s_counters[i]);
    }
    if (s_counters[PLAYER].state != HIDDEN) nod(&s_faces[0]);
    if (s_counters[VILE].state != HIDDEN) nod(&s_faces[1]);
    run_sand();
}

static void see_counter(KzVileCounter *out, s32 which) {
    const Counter *counter = &s_counters[which];
    out->shown = counter->state != HIDDEN;
    out->value = (s32)(counter->value + 0.01f);
    out->y = height_of(counter);
}

void kz_vile_counters(KzVileCounter counters[KZ_VILE_COUNTERS]) {
    KzVileCounter *time = &counters[KZ_VILE_TIME];

    see_counter(time, TIME);
    time->value = (time->value != 0) + time->value / FRAMERATE;
    time->frame = ((s32)s_sand + 12) % SAND_FRAMES;
    see_counter(&counters[KZ_VILE_PLAYER], PLAYER);
    counters[KZ_VILE_PLAYER].frame = (s32)s_faces[0].frame;
    see_counter(&counters[KZ_VILE_VILE], VILE);
    counters[KZ_VILE_VILE].frame = (s32)s_faces[1].frame;
}

// --- models that go with another ----------------------------------------------------------

enum {
    PART_GRUMBLIE, // of a Yumblie: owner
    PART_VILE,     // in Mr. Vile's mouth: owner
    PART_PLAYER,   // in the crocodile's
    PART_COUNTER,  // at the top of the screen
};
typedef struct {
    s32 kind;
    ActorMarker *owner;
    f32 turn;
} ActorLocal_Part;

static s32 s_eaten;      // the model of what the crocodile has in its mouth
static f32 s_eaten_size; // from 1 down

static Actor *new_part(s32 id, s32 kind, Actor *owner) {
    Actor *part = actor_spawnWithYaw_f32(id, owner->position, 0);
    ActorLocal_Part *local = (ActorLocal_Part *)&part->local;

    if (part->despawn_flag || part->unk148 == NULL) return NULL; // no room for it
    local->kind = kind;
    local->owner = owner->marker;
    local->turn = 0.0f;
    part->marker->collidable = FALSE;
    return part;
}

Actor *vile_newGrumblie(Actor *yumblie) {
    return new_part(ACTOR_GRUMBLIE_PART, PART_GRUMBLIE, yumblie);
}

void vile_newMouthful(Actor *vile) {
    Actor *part;

    new_part(ACTOR_YUMBLIE_PART, PART_VILE, vile);
    new_part(ACTOR_GRUMBLIE_PART, PART_PLAYER, vile);
    new_part(ACTOR_YUMBLIE_PART, PART_PLAYER, vile);
    part = new_part(ACTOR_GRUMBLIE_PART, PART_COUNTER, vile);
    if (part != NULL) skeletalAnim_set(part->unk148, ASSET_12A_ANIM_GRUMBLIE_IDLE, 0.0f, 0.85f);
    part = new_part(ACTOR_YUMBLIE_PART, PART_COUNTER, vile);
    if (part != NULL) skeletalAnim_set(part->unk148, ASSET_127_ANIM_YUMBLIE_IDLE, 0.0f, 0.85f);
}

// The turns of modelRender_draw, about y, then x, then z, that come to the camera's and
// then one of the model's own about y.
static void turn_with_camera(const f32 camera[3], f32 turn, f32 rotation[3]) {
    const f32 to_radians = (f32)M_PI / 180.0f;
    const f32 sx = sinf(camera[0] * to_radians), cx = cosf(camera[0] * to_radians);
    const f32 st = sinf(turn * to_radians), ct = cosf(turn * to_radians);
    const f32 sine = MIN(MAX(sx * ct, -1.0f), 1.0f);

    rotation[0] = asinf(sine) / to_radians;
    rotation[1] = camera[1] + atan2f(st, cx * ct) / to_radians;
    rotation[2] = atan2f(sx * st, cx) / to_radians;
}

static void turn_up(f32 at[3], f32 pitch) { // ml_vec3f_pitch_rotate_copy
    const f32 sine = sinf(pitch * (f32)M_PI / 180.0f);
    const f32 cosine = cosf(pitch * (f32)M_PI / 180.0f);
    const f32 up = at[1] * cosine - at[2] * sine;

    at[2] = at[1] * sine + at[2] * cosine;
    at[1] = up;
}

// Kazooie draws this one 500 units behind the front of what the camera sees, and clears
// the depth there first. Here it is so near the camera that nothing comes between, and
// as much smaller.
#define COUNTER_X 150.0f
#define BEHIND_FRONT 60.0f
static bool counter_place(Actor *this, f32 position[3], f32 rotation[3], f32 *scale) {
    const bool grumblie = this->marker->modelId == ASSET_3F7_MODEL_GRUMBLIE;
    const Counter *counter = &s_counters[grumblie ? GRUMBLIE : YUMBLIE];
    f32 camera[3], angles[3], away[3];
    f32 half_height, front, unit;

    if (counter->state == HIDDEN) return FALSE;
    kt_camera(camera);
    kt_camera_angles(angles);
    if (!kt_camera_lens(&half_height, &front)) return FALSE;
    unit = (front + BEHIND_FRONT) * half_height / (216.0f / 2);
    away[0] = (COUNTER_X - 292.0f / 2) * unit;
    away[1] = (216.0f / 2 - height_of(counter)) * unit;
    away[2] = -(front + BEHIND_FRONT);
    turn_up(away, angles[0]);
    ml_vec3f_yaw_rotate_copy(away, away, angles[1]);
    position[0] = camera[0] + away[0];
    position[1] = camera[1] + away[1];
    position[2] = camera[2] + away[2];
    turn_with_camera(angles, ((ActorLocal_Part *)&this->local)->turn, rotation);
    *scale = (grumblie ? 0.4275f : 0.3825f) * unit;
    return TRUE;
}

static bool part_place(Actor *this, f32 position[3], f32 rotation[3], f32 *scale) {
    ActorLocal_Part *local = (ActorLocal_Part *)&this->local;

    rotation[0] = rotation[1] = rotation[2] = 0.0f;
    *scale = 1.0f;
    switch (local->kind) {
    case PART_GRUMBLIE: return chYumblie_grumbliePlace(local->owner, position, rotation);
    case PART_VILE:
        *scale = chMrVile_mouthful(local->owner);
        // Asked for every time, because only then it is known the next time.
        vec3fArray_get_vec3f(&kz_points[local->owner->actrArrayIdx], 5, position);
        if (position[0] == 0.0f && position[1] == 0.0f && position[2] == 0.0f) return FALSE;
        position[1] -= 30.0f;
        return *scale > 0.0f;
    case PART_PLAYER:
        *scale = s_eaten_size;
        rotation[1] = player_getYaw();
        return s_eaten == this->marker->modelId && kt_player_mouth(position);
    case PART_COUNTER: return counter_place(this, position, rotation, scale);
    }
    return FALSE;
}

static void part_update(Actor *this) {
    ActorLocal_Part *local = (ActorLocal_Part *)&this->local;
    f32 position[3], rotation[3];
    f32 scale;
    s32 i;

    if (local->kind == PART_COUNTER) {
        local->turn += this->marker->modelId == ASSET_3F7_MODEL_GRUMBLIE ? -100.0f * STEP
                                                                         : 100.0f * STEP;
        local->turn = mlNormalizeAngle(local->turn);
    }
    // Tooie only draws what stands in sight, so it stands where it is drawn.
    if (!part_place(this, position, rotation, &scale)) return;
    for (i = 0; i < 3; i++) this->position[i] = position[i];
}

static Actor *part_draw(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) {
    Actor *this = marker_getActor(marker);
    f32 position[3], rotation[3];
    f32 scale;

    if (part_place(this, position, rotation, &scale)) {
        modelRender_draw(gfx, mtx, position, rotation, scale, NULL, marker_loadModelBin(marker));
    }
    return this;
}

// --- the player ----------------------------------------------------------------------------

s32 vile_playerGroup(void) { return kt_croc_bites() ? BSGROUP_7_CROC_ATTACK : BSGROUP_0_NONE; }

void vile_playerMouth(s32 which, f32 at[3]) {
    if (!kt_player_mouth(at)) player_getPosition(at);
}

// BS_INTR_17: the crocodile chews on it. BS_INTR_18 says that it was the wrong one.
void vile_eat(s32 interrupt, s32 model) {
    kt_croc_eat(FALSE);
    s_eaten = model;
    s_eaten_size = 1.0f;
}

void vile_interrupt(s32 interrupt) {
    if (interrupt == BS_INTR_18_CROC_ATE_WRONG) kt_croc_eat(TRUE);
    if (interrupt == BS_INTR_F) kt_beat_player();
}

void vile_bitten(s32 kind, ActorMarker *by) { kt_hurt_player(); }

static void chew(void) {
    if (s_eaten == 0) return;
    s_eaten_size = MAX(0.1f, s_eaten_size - 0.05f);
    if (!kt_croc_chews()) s_eaten = 0;
}

static s32 s_held;

static void hold_now(s32 how) {
    const s32 held = how != 0;
    if (held == s_held) return;
    s_held = held;
    kt_hold_player(held);
}
void vile_holdPlayer(f32 seconds, s32 how) {
    timedFunc_set_1(seconds, (GenFunction_1)hold_now, how);
}

// --- the camera ----------------------------------------------------------------------------------

static bool s_camera_placed;
static f32 s_camera_at[3];
static f32 s_camera_angles[3];

void vile_placeCamera(f32 at[3], f32 rotation[3]) {
    s_camera_placed = TRUE;
    memcpy(s_camera_at, at, sizeof(s_camera_at));
    memcpy(s_camera_angles, rotation, sizeof(s_camera_angles));
}
static void leave_now(void) { s_camera_placed = FALSE; }
void vile_leaveCamera(f32 seconds) { timedFunc_set_0(seconds, (GenFunction_0)leave_now); }

int kz_placed_camera(float position[3], float angles[3]) {
    if (!s_camera_placed) return FALSE;
    memcpy(position, s_camera_at, sizeof(s_camera_at));
    memcpy(angles, s_camera_angles, sizeof(s_camera_angles));
    return TRUE;
}

// --- his words -------------------------------------------------------------------------------------

// The game stops for good if one of them is lost, because somebody else was talking.
#define TRY_FOR (20 * 30) // steps
static struct {
    s32 steps; // left to try, 0 for none
    s32 text;
    s32 mask;
    f32 at[3];
    ActorMarker *marker;
    void (*after)(ActorMarker *, enum asset_e, s32);
    void (*during)(ActorMarker *, enum asset_e, s32);
} s_words;

bool vile_say(s32 text, s32 mask, f32 *at, ActorMarker *marker,
              void (*after)(ActorMarker *, enum asset_e, s32),
              void (*during)(ActorMarker *, enum asset_e, s32)) {
    if (gcdialog_showDialog(text, mask, at, marker, after, during)) return TRUE;
    s_words.steps = TRY_FOR;
    s_words.text = text;
    s_words.mask = mask;
    memcpy(s_words.at, at, sizeof(s_words.at));
    s_words.marker = marker;
    s_words.after = after;
    s_words.during = during;
    return FALSE;
}

static void say_again(void) {
    if (s_words.steps == 0) return;
    s_words.steps--;
    if (gcdialog_showDialog(s_words.text, s_words.mask, s_words.at, s_words.marker,
                            s_words.after, s_words.during)) {
        s_words.steps = 0;
    } else if (s_words.steps == 0 && s_words.after != NULL) {
        s_words.after(s_words.marker, s_words.text, 0);
    }
}

// --- music and what is remembered --------------------------------------------------------------------

// Only the room's own: the round's tune and the ones for its end go on.
void vile_roomMusic(s32 volume, s32 step) {
    // 20000 is how loud the room's music is, and Kazooie moves it by `step` a frame.
    kt_music_channels(volume == 0 ? 0 : 0xFFFF, 20000.0f / step * STEP);
}

// Level flags, which are cleared when the player leaves the world. Kazooie keeps
// the whole room for as long.
#define FLAG_JIGGY_OUT 0xBC // he has dropped it, and nobody has taken it
#define FLAG_ROUNDS 0xBD    // and the one after it: a number
static f32 s_jiggy_at[3];

s32 vile_rounds(void) {
    return levelSpecificFlags_get(FLAG_ROUNDS) + 2 * levelSpecificFlags_get(FLAG_ROUNDS + 1);
}
void vile_setRounds(s32 rounds) {
    rounds = MIN(rounds, 3); // after that only the Jiggy counts
    levelSpecificFlags_set(FLAG_ROUNDS, rounds & 1);
    levelSpecificFlags_set(FLAG_ROUNDS + 1, rounds >> 1);
}

void vile_giveJiggy(enum jiggy_e id, f32 at[3]) {
    kt_give_jiggy(id, at);
    memcpy(s_jiggy_at, at, sizeof(s_jiggy_at));
    levelSpecificFlags_set(FLAG_JIGGY_OUT, TRUE);
}

// Once, when the room is set up.
bool vile_jiggySpawned(enum jiggy_e id) {
    if (jiggyscore_isCollected(id)) return TRUE;
    if (!levelSpecificFlags_get(FLAG_JIGGY_OUT)) return FALSE;
    if (!kt_jiggy_there(id)) kt_give_jiggy(id, s_jiggy_at);
    return TRUE;
}

// --- each map and each step -----------------------------------------------------------------------------

void kz_vile_new_map(void) {
    s32 i;

    memcpy(s_counters, s_new_counters, sizeof(s_counters));
    for (i = 0; i < 2; i++) {
        s_faces[i].frame = 0.0f;
        s_faces[i].way = 1.0f;
        s_faces[i].still = TRUE;
    }
    s_time_runs = FALSE;
    s_sand = 0.0f;
    s_sand_still = FALSE;
    s_eaten = 0;
    s_held = FALSE; // the player's hold ends with the map
    s_camera_placed = FALSE;
    s_words.steps = 0;
}

void kz_vile_step(void) {
    if (kt_map() != MAP_10_BGS_MR_VILE) return;
    say_again();
    step_counters();
    chew();
}
