// Freezeezy Peak's race against Boggy, and the sled that starts it all. The race
// itself, Boggy, the flags and the sleds are Kazooie's own code (../decomp/race).
// Here is what they need from the rest of its engine: the list of kinds, the places
// in the layout, what happens to the player, and the cameras that only count while
// the race is on. Written for this port, apart from what is marked as copied from the
// Banjo-Kazooie decompilation (CC0, https://github.com/n64decomp/banjo-kazooie).
#include "shim.h"

#include <string.h>

#define FLAGS_HIDE_SCENERY 0xC // mapSpecificFlags
#define SCARF_SLED_ARRIVED 0x1

bool kz_race_map(void) { return kt_map() == MAP_27_FP_FREEZEEZY_PEAK; }

// --- the kinds, copied from FP/fpspawnqueue.c ---------------------------------------

extern ActorInfo chScarfSled;
extern ActorInfo chRaceSled;
extern ActorInfo D_80391BB0; // Boggy, ill
extern ActorInfo D_80391C18; // the flags on the left
extern ActorInfo D_80391C58; // and on the right
extern ActorInfo gChBoggySled;

void actor_update_func_80326224(Actor *this);

void func_802D3D74(Actor *this){
    this->marker->propPtr->unk8_3 = TRUE;
    actor_collisionOff(this);
}

static void FP_func_80391254(Actor *this){
      func_802D3D74(this);
      if(!this->volatile_initialized){
            this->volatile_initialized = TRUE;
            if(this->marker->id ==  0x221 || this->marker->id == 0x223){
                  this->pitch = 3.0f;
            }
            if(this->marker->id == 0x222){
                  this->pitch = 2.0f;
            }
      }
}

static void func_803912EC(Actor *this){
      func_802D3D74(this);
      if(mapSpecificFlags_get(FLAGS_HIDE_SCENERY)){
            marker_despawn(this->marker);
      }
}

// The bridges of the course.
static ActorInfo D_803929B8 = { 0x221, 0x22D, 0x4C6, 0x1, NULL, FP_func_80391254, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
static ActorInfo D_803929DC = { 0x222, 0x22E, 0x4C6, 0x1, NULL, FP_func_80391254, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
static ActorInfo D_80392A00 = { 0x223, 0x22F, 0x4C6, 0x1, NULL, FP_func_80391254, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
// What stands at its start and its end.
static ActorInfo D_80392A24 = { 0x24B, 0x35D, 0x4E9, 0x1, NULL, func_803912EC, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
static ActorInfo D_80392A48 = { 0x24C, 0x35E, 0x4EC, 0x1, NULL, func_803912EC, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
static ActorInfo D_80392A6C = { 0x24D, 0x35F, 0x4EA, 0x1, NULL, func_803912EC, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};
static ActorInfo D_80392A90 = { 0x24E, 0x360, 0x4EB, 0x1, NULL, func_803912EC, actor_update_func_80326224, actor_drawFullDepth, 0, 0, 0.0f, 0};

const KzRow kz_race_rows[KZ_RACE_KINDS] = {
    {&D_80391BB0, actor_new, "boggy",
     ACTOR_FLAG_UNKNOWN_1 | ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_5},
    {&D_80391C18, actor_new, "race flag",
     ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_19 | ACTOR_FLAG_UNKNOWN_20},
    {&D_80391C58, actor_new, "race flag",
     ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_7 | ACTOR_FLAG_UNKNOWN_19 | ACTOR_FLAG_UNKNOWN_20},
    {&gChBoggySled, actor_new, "boggy racing",
     ACTOR_FLAG_UNKNOWN_1 | ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_3 | ACTOR_FLAG_UNKNOWN_5 |
         ACTOR_FLAG_UNKNOWN_17},
    {&chScarfSled, actor_new, "scarf sled", ACTOR_FLAG_NONE},
    {&chRaceSled, actor_new, "race sled", ACTOR_FLAG_UNKNOWN_5},
    {&D_803929B8, actor_new, "race bridge", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_10},
    {&D_803929DC, actor_new, "race bridge", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_10},
    {&D_80392A00, actor_new, "race bridge", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_10},
    {&D_80392A24, actor_new, "race scenery", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_17},
    {&D_80392A48, actor_new, "race scenery", ACTOR_FLAG_UNKNOWN_2},
    {&D_80392A6C, actor_new, "race scenery", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_17},
    {&D_80392A90, actor_new, "race scenery", ACTOR_FLAG_UNKNOWN_2 | ACTOR_FLAG_UNKNOWN_17},
};

// --- the places in the layout --------------------------------------------------------

#define OBJECT_CATEGORY 6
#define TRIGGER_CATEGORY 3 // something happens to whoever comes near
#define FLAG_LEFT 0x161
#define FLAG_RIGHT 0x162
#define BOGGY_HURRIES 0x49 // of the triggers, places in Kazooie's table of them
#define BOGGY_SLOWS 0x4A
#define FOR_BOGGY 0xB4 // sMarkerToBitfield[MARKER_97_BOGGY_2]
#define MOST_PLACES 128

typedef struct {
    f32 at[3];
    u16 id;
    u8 category;
    u16 radius; // a flag's number
    u16 yaw;
    u32 scale;
    s32 seen; // the step in which Boggy was last near
} Place;
static Place s_places[MOST_PLACES];
static s32 s_place_count;

void kz_race_forget(void) { s_place_count = 0; }

static bool is_wanted(u32 category, u32 id, u32 marker) {
    if (category == TRIGGER_CATEGORY) {
        return marker == FOR_BOGGY && (id == BOGGY_HURRIES || id == BOGGY_SLOWS);
    }
    if (category != OBJECT_CATEGORY) return FALSE;
    return id == FLAG_LEFT || id == FLAG_RIGHT || (id >= 0x361 && id <= 0x366) || id == 0x37B;
}

// The five words of a layout's record, as NodeProp of prop.h.
void kz_race_place(const uint32_t words[5]) {
    const u32 category = words[1] >> 1 & 0x3F;
    const u32 id = words[2] >> 16;
    Place *place;

    if (s_place_count == MOST_PLACES || !kz_race_map() ||
        !is_wanted(category, id, words[2] >> 8 & 0xFF)) {
        return;
    }
    place = &s_places[s_place_count++];
    place->at[0] = (s16)(words[0] >> 16);
    place->at[1] = (s16)(words[0] & 0xFFFF);
    place->at[2] = (s16)(words[1] >> 16);
    place->id = id;
    place->category = category;
    place->radius = words[1] >> 7 & 0x1FF;
    place->yaw = words[3] >> 23;
    place->scale = words[3] & 0x7FFFFF;
    place->seen = -2;
}

NodeProp *cubeList_findNodePropByActorIdAndPosition_s32(enum actor_e id, s32 at[3]) {
    static NodeProp found;
    const Place *best = NULL;
    f32 nearest = 0.0f;
    s32 i, j;

    for (i = 0; i < s_place_count; i++) {
        f32 distance = 0.0f;
        if (s_places[i].category != OBJECT_CATEGORY || s_places[i].id != id) continue;
        for (j = 0; j < 3; j++) {
            const f32 away = s_places[i].at[j] - at[j];
            distance += away * away;
        }
        if (best == NULL || distance < nearest) {
            best = &s_places[i];
            nearest = distance;
        }
    }
    memset(&found, 0, sizeof(found)); // a scale of 0 shows nothing
    if (best == NULL) return &found;
    for (j = 0; j < 3; j++) found.position[j] = best->at[j];
    found.yaw = best->yaw;
    found.scale = best->scale;
    return &found;
}
u32 nodeProp_getYaw(NodeProp *node) { return node->yaw; }
s32 nodeprop_getScale(NodeProp *node) { return node->scale; }

static void place_flags(void) {
    s32 i;
    for (i = 0; i < s_place_count; i++) {
        Place *place = &s_places[i];
        if (place->category != OBJECT_CATEGORY) continue;
        if (place->id != FLAG_LEFT && place->id != FLAG_RIGHT) continue;
        maSlalom_placeFlag(place->id == FLAG_RIGHT, place->radius, place->at);
    }
}

// As func_80307CA0 of core2/gccube.c and func_80334448 of core2/code_AD110.c: once
// each time that Boggy comes near one.
static s32 s_step;
static void boggy_passes(Actor *boggy) {
    s32 i, j;
    for (i = 0; i < s_place_count; i++) {
        Place *place = &s_places[i];
        bool first;
        if (place->category != TRIGGER_CATEGORY) continue;
        for (j = 0; j < 3; j++) {
            if (mlAbsF(boggy->position[j] - place->at[j]) >= place->radius) break;
        }
        if (j < 3) continue;
        first = place->seen != s_step - 1;
        place->seen = s_step;
        if (!first) continue;
        if (place->id == BOGGY_HURRIES) func_8038A0E4(0, boggy->marker);
        if (place->id == BOGGY_SLOWS) func_8038A150(0, boggy->marker);
    }
}

Actor *func_80328230(enum actor_e id, f32 at[3], f32 rotation[3]) {
    s32 where[3];
    Actor *actor;
    s32 i;

    for (i = 0; i < 3; i++) where[i] = (s32)at[i];
    actor = actor_spawnWithYaw_s32(id, where, (s32)rotation[1]);
    kz_follow_path(actor, where, 0);
    actor->pitch = rotation[0];
    return actor;
}

// --- the cameras of the map ------------------------------------------------------------

// Tooie's table of them is the same as Kazooie's. It is put back as it was.
#define MOST_AREAS 64
static u8 s_area_before[MOST_AREAS]; // plus 1; 0 for one that is untouched
static bool s_begun;

void func_8028F8F8(s32 area, bool on) {
    if (!s_begun || area < 0 || area >= MOST_AREAS) return;
    if (s_area_before[area] == 0) s_area_before[area] = kt_camera_area(area) + 1;
    kt_set_camera_area(area, on);
}

static void put_areas_back(void) {
    s32 i;
    for (i = 0; i < MOST_AREAS; i++) {
        if (s_area_before[i] != 0) kt_set_camera_area(i, s_area_before[i] - 1);
        s_area_before[i] = 0;
    }
}

// --- words ------------------------------------------------------------------------------

// Boggy's taunts may still be on the screen when the race ends. Without what is said
// then, it would never be over.
static struct {
    s32 text, mask; // no text for none
    bool has_place;
    f32 at[3];
    ActorMarker *marker;
    KzTalkFunction after, during;
} s_later;

static bool must_be_said(s32 text) {
    static const u16 texts[] = {
        ASSET_C03_DIALOG_BOGGY_SLED_WALRUS_START, ASSET_C06_DIALOG_BOGGY_SLED_WALRUS_SECOND_START,
        ASSET_C28_DIALOG_BOGGY_SLED_BEAR_START, ASSET_C29_DIALOG_BOGGY_SLED_BEAR_SECOND_START,
        ASSET_C04_DIALOG_BOGGY_SLED_WALRUS_MISS, ASSET_C0B_DIALOG_BOGGY_SLED_BEAR_MISS,
        ASSET_C07_DIALOG_BOGGY_SLED_WALRUS_COMPLETE, ASSET_C0D_DIALOG_BOGGY_SLED_BEAR_COMPLETE,
        ASSET_C10_DIALOG_BOGGY_SLED_EITHER_GIVE_UP, ASSET_C00_DIALOG_BOGGY_SAVED,
        ASSET_C2B_DIALOG_BOGGY_SAVED_2};
    s32 i;
    for (i = 0; i < ARRLEN(texts); i++) {
        if (texts[i] == text) return TRUE;
    }
    return FALSE;
}

void kz_race_refused(s32 text, s32 mask, f32 *at, ActorMarker *marker, KzTalkFunction after,
                     KzTalkFunction during) {
    if (!kz_race_map() || !must_be_said(text)) return;
    s_later.text = text;
    s_later.mask = mask;
    s_later.has_place = at != NULL;
    if (at != NULL) ml_vec3f_copy(s_later.at, at);
    s_later.marker = marker;
    s_later.after = after;
    s_later.during = during;
}

static void say_later(void) {
    s32 text = s_later.text;
    if (text == 0 || gcdialog_hasCurrentTextId()) return;
    s_later.text = 0; // refused again, it comes back
    gcdialog_showDialog(text, s_later.mask, s_later.has_place ? s_later.at : NULL,
                        s_later.marker, s_later.after, s_later.during);
}

// --- the player ------------------------------------------------------------------------

#define LOSING_WAITS (5 * 30) // steps at most, to land before it
#define WALRUS_LOSES (29 * 3) // steps from there to the next map: 2.9 seconds
#define BANJO_LOSES 81        // 0.84 of an animation of 3.2 seconds
static ActorMarker *s_scarf_sled;
static bool s_lost;
static s32 s_losing; // steps left until the map begins again
static s32 s_waited;
static s32 s_void_map, s_void_exit;

bool func_8028F68C(s32 interrupt, ActorMarker *marker) { // to get on a sled
    const bool walrus = player_getTransformation() == TRANSFORM_4_WALRUS;

    if (player_isDead() || kt_ride() != KT_RIDE_NONE) return FALSE;
    if (interrupt == BS_INTR_27_WALRUS_SLED) {
        if (!walrus) return FALSE;
        kt_start_ride(KT_RIDE_WALRUS);
        return TRUE;
    }
    if (interrupt != BS_INTR_27_BANJO_SLED) return FALSE;
    kt_start_ride(KT_RIDE_BANJO);
    s_scarf_sled = marker;
    marker_getActor(marker)->unk138_20 = TRUE; // from here on it carries the player
    return TRUE;
}

bool func_8028F66C(s32 interrupt) {
    if (interrupt == BS_INTR_2A) { // lost
        s_lost = TRUE;
        s_waited = 0;
        return TRUE;
    }
    if (interrupt == BS_INTR_2B && kt_ride() == KT_RIDE_WALRUS) { // won
        kt_start_ride(KT_RIDE_NONE);
        return TRUE;
    }
    return FALSE;
}

void code_7060_setVoidOutLocation(s32 map, s32 exit) {
    s_void_map = map;
    s_void_exit = exit;
}
void player_setIdealRotation(f32 angles[3]) { kt_turn_player(angles); }
void func_8028FC8C(f32 at[3]) { kt_face_player(at); }
void func_8025AEA0(enum comusic_e track, s32 beat) { kt_tune_tempo(track, beat); }

// The map begins again, with the player where the race does.
static void lose(void) {
    if (s_lost) {
        if (!kt_player_stands() && s_waited++ < LOSING_WAITS) return;
        s_lost = FALSE;
        s_losing = player_getTransformation() == TRANSFORM_4_WALRUS ? WALRUS_LOSES : BANJO_LOSES;
        kt_start_ride(KT_RIDE_LOST);
        kt_tune(COMUSIC_3C_MINIGAME_LOSS, -1);
        kt_room_volume(0, 4000);
    } else if (s_losing != 0 && --s_losing == 0) {
        kt_go_to_map(s_void_map, s_void_exit);
    }
}

static void leave_scarf_sled(void) {
    if (s_scarf_sled == NULL) return;
    // The sled is gone by now, and has said so.
    if (!mapSpecificFlags_get(SCARF_SLED_ARRIVED) && kt_ride() == KT_RIDE_BANJO) return;
    if (kt_ride() == KT_RIDE_BANJO) kt_start_ride(KT_RIDE_NONE);
    s_scarf_sled = NULL;
}

// Snow behind the walrus's sled. The picture is that of func_802F1EC8 in
// core2/code_6AEF0.c.
#define SLED_HALF_WIDTH 30.0f
#define SNOW_FROM_SPEED 50.0f
static f32 s_player_before[3];
static void sled_snow(void) {
    static s32 colour[3] = {0xC8, 0xC8, 0xE6};
    f32 at[3], across, turn;
    const f32 *before = s_player_before;
    ParticleEmitter *snow;
    f32 speed;

    player_getPosition(at);
    speed = 30.0f * sqrtf((at[0] - before[0]) * (at[0] - before[0]) +
                          (at[2] - before[2]) * (at[2] - before[2]));
    ml_vec3f_copy(s_player_before, at);
    if (kt_ride() != KT_RIDE_WALRUS || speed <= SNOW_FROM_SPEED || !kt_player_stands()) return;
    across = s_step & 1 ? SLED_HALF_WIDTH : -SLED_HALF_WIDTH;
    turn = player_getYaw() * (f32)M_PI / 180.0f;
    at[0] += cosf(turn) * across;
    at[2] -= sinf(turn) * across;
    snow = partEmitMgr_newEmitter(1);
    particleEmitter_setPosition(snow, at);
    particleEmitter_setSprite(snow, ASSET_700_SPRITE_DUST);
    particleEmitter_setParticleVelocityRange(snow, -10.0f, 10.0f, -10.0f, 10.0f, 240.0f, 10.0f);
    particleEmitter_setRGB(snow, colour);
    particleEmitter_setFade(snow, 0.2f, 0.3f);
    particleEmitter_setStartingScaleRange(snow, 0.2f, 0.4f);
    particleEmitter_setFinalScaleRange(snow, 0.85f, 0.9f);
    particleEmitter_setParticleLifeTimeRange(snow, 0.3f, 0.35f);
    particleEmitter_emitN(snow, 1);
}

// --- the scarf sled -----------------------------------------------------------------------

// Kazooie's matrices, of which the sled needs one. The last three are copied from
// core1/mlmtx.c.
static MtxF s_mtx;
void mlMtxIdent(void) {
    s32 i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) s_mtx.m[i][j] = i == j ? 1.0f : 0.0f;
    }
}
void mlMtxGet(MtxF *dst) { *dst = s_mtx; }
void mlMtxRotPitch(f32 arg0) {
    f32 cos;
    f32 sin;
    f32 var_f10;
    f32 var_f18;

    if (arg0 != 0.0f) {
        arg0 *= BAD_DTOR;
        sin = sinf(arg0);
        cos = cosf(arg0);
        var_f18 = s_mtx.m[1][0];
        var_f10 = s_mtx.m[2][0];
        s_mtx.m[1][0] = var_f18*cos + var_f10*sin;
        s_mtx.m[2][0] = var_f18*-sin + var_f10*cos;

        var_f18 = s_mtx.m[1][1];
        var_f10 = s_mtx.m[2][1];
        s_mtx.m[1][1] = var_f18*cos + var_f10*sin;
        s_mtx.m[2][1] = var_f18*-sin + var_f10*cos;

        var_f18 = s_mtx.m[1][2];
        var_f10 = s_mtx.m[2][2];
        s_mtx.m[1][2] = var_f18*cos + var_f10*sin;
        s_mtx.m[2][2] = var_f18*-sin + var_f10*cos;
    }
}

void mlMtxRotYaw(f32 arg0) {
    f32 cos;
    f32 sin;
    f32 var_f10;
    f32 var_f18;
    s32 i;

    if (arg0 != 0.0f) {
        arg0 *= BAD_DTOR;
        sin = sinf(arg0);
        cos = cosf(arg0);
        for(i = 0; i < 3; i++){
            var_f18 = s_mtx.m[0][i];
            var_f10 = s_mtx.m[2][i];
            s_mtx.m[0][i] = var_f18*cos - var_f10*sin;
            s_mtx.m[2][i] = var_f18*sin + var_f10*cos;
        }
    }
}

void mlMtx_apply_vec3f(f32 dst[3], f32 src[3]) {
    s32 i;
    f32 sp0[3];

    sp0[0] = src[0];
    sp0[1] = src[1];
    sp0[2] = src[2];
    
    for(i = 0; i < 3; i++){
        dst[i] = sp0[0]*s_mtx.m[0][i] 
                + sp0[1]*s_mtx.m[1][i] 
                + sp0[2]*s_mtx.m[2][i] 
                + s_mtx.m[3][i];
    }
}

// How loud a sound is so far from the player. Copied from core2/code_85800.c.
void func_8030DB04(u8 indx, s32 arg1, f32 arg2[3], f32 min_dist, f32 max_dist){
    f32 sp24[3];
    f32 dist;
    f32 temp_f2;
    player_getPosition(sp24);
    dist = ml_vec3f_length(arg2, sp24);
    if(max_dist <= dist)
        temp_f2 = 0.0f;
    else{
        if(min_dist <= dist){
            temp_f2 = 1.0f - (dist - min_dist)/(max_dist - min_dist);
        }
        else{
            temp_f2 = 1.0f;
        }
    }
    sfxsource_setSampleRate(indx, (s32)(arg1*temp_f2));
}

// A pitch that wanders between two, which Tooie does itself.
void func_8030E0FC(u8 source, f32 lowest, f32 highest, f32 step) {
    union { f32 number; u32 bits; } low, high, by;
    low.number = lowest;
    high.number = highest;
    by.number = step;
    kt_call(0x800C37E0, 4, (u32[]){source, low.bits, high.bits, by.bits});
}

// --- each map and each step -------------------------------------------------------------

void kz_race_new_map(void) {
    put_areas_back();
    s_begun = FALSE;
    s_scarf_sled = NULL;
    s_lost = FALSE;
    s_losing = 0;
    s_later.text = 0;
    maSlalom_init(); // no race is on any more
}

static void run_race(void *none) { maSlalom_update(); }

void kz_race_step(void) {
    s32 i;

    if (!kz_race_map()) return;
    s_step++;
    if (!s_begun) {
        s_begun = TRUE;
        maSlalom_init();
        place_flags();
    }
    for (i = 0; i < suBaddieActorArray->cnt; i++) {
        Actor *actor = &suBaddieActorArray->data[i];
        if (actor->despawn_flag || actor->marker == NULL) continue;
        if (actor->marker->id == MARKER_97_BOGGY_2) boggy_passes(actor);
    }
    leave_scarf_sled();
    kz_try(run_race, NULL);
    say_later();
    lose();
    sled_snow();
}
