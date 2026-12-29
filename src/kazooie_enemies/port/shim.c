// Runs Kazooie's own enemy code (../decomp) inside Tooie. This file is the part
// of Kazooie's engine that has to work another way here: its objects are kept on
// this side and shown through objects of Tooie's, and whatever they do to the
// world, the player or the sound goes through bridge.h. Written for this port.
#include "shim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- memory ---------------------------------------------------------------

// Kazooie's code keeps pointers in s32s, so everything it allocates is below
// 2 GB. Blocks are powers of two with free lists.
#define KZ_ROOM (4u << 20)
#define KZ_SMALLEST 5
#define KZ_SIZES 16
static u8 *s_room;
static u32 s_used;
static u8 *s_free[KZ_SIZES];

void *bk_malloc(s32 size) {
    s32 i = 0;
    u8 *block;

    while ((u32)size + 16 > (1u << (i + KZ_SMALLEST))) i++;
    if (i >= KZ_SIZES) return NULL;
    block = s_free[i];
    if (block != NULL) {
        memcpy(&s_free[i], block + 16, sizeof(u8 *));
    } else {
        if (s_used + (1u << (i + KZ_SMALLEST)) > KZ_ROOM) return NULL;
        block = s_room + s_used;
        s_used += 1u << (i + KZ_SMALLEST);
    }
    memset(block, 0, 1u << (i + KZ_SMALLEST));
    *(s32 *)block = i;
    return block + 16;
}

void bk_free(void *at) {
    u8 *block = (u8 *)at - 16;
    s32 i;

    if (at == NULL) return;
    i = *(s32 *)block;
    memcpy(block + 16, &s_free[i], sizeof(u8 *));
    s_free[i] = block;
}

void *bk_realloc(void *at, s32 size) {
    void *to;
    u32 room;

    if (at == NULL) return bk_malloc(size);
    room = (1u << (*(s32 *)((u8 *)at - 16) + KZ_SMALLEST)) - 16;
    if ((u32)size <= room) return at;
    to = bk_malloc(size);
    if (to != NULL) memcpy(to, at, room);
    bk_free(at);
    return to;
}

void *defrag(void *at) { return at; }
void bk_memcpy(void *to, void *from, s32 size) { memmove(to, from, size); }

// --- calling Tooie ----------------------------------------------------------

static u32 bits(f32 value) {
    u32 out;
    memcpy(&out, &value, 4);
    return out;
}
#define F(value) bits(value)
#define I(value) ((u32)(s32)(value))
#define CALL(address, ...)                                                     \
    kt_call(address, sizeof((u32[]){__VA_ARGS__}) / 4, (u32[]){__VA_ARGS__})
#define CALLF(address, ...)                                                    \
    kt_callf(address, sizeof((u32[]){__VA_ARGS__}) / 4, (u32[]){__VA_ARGS__})

// --- objects ----------------------------------------------------------------

typedef struct {
    bool used;
    bool ours; // false: Kazooie's code only moves it
    bool dropped; // Tooie's object is gone already
    u32 tooie; // marker
    u32 last_animation;
    bool still; // its code failed: it only stands there
    bool restarted;
} Slot;
static Slot s_slots[KZ_ACTORS + 1];
static ActorMarker *s_markers; // KZ_ACTORS, then the player's and an egg's
static ActorProp *s_props;
static s32 s_hitbox;
static bool s_drawing;
static int s_alpha = -1; // what the drawing code asked for, for the next model
static u32 s_attach;    // Tooie's marker for the next object, if it has one
static bool s_foreign;  // the next object is one that isn't ported here
static Actor *s_now;    // whose code runs
static s32 s_time;
static bool s_started;
#define PLAYER_MARKER (&s_markers[KZ_ACTORS])
#define EGG_MARKER (&s_markers[KZ_ACTORS + 1])
#define KZ_NOBODY (KZ_ACTORS + 2) // for an object that there was no room for

Vec3fArray kz_points[KZ_ACTORS];
Vec3fArray kz_shared_points;
Vec3fArray *D_8036E568 = &kz_shared_points;

static s32 slot_of(Actor *actor) { return actor - suBaddieActorArray->data; }
static u32 tooie_marker(ActorMarker *marker) {
    return s_slots[marker->actrArrayIdx].tooie;
}
u32 kz_tooie_marker(ActorMarker *marker) { return tooie_marker(marker); }

s32 kz_free_slot(void) {
    s32 i;
    for (i = 0; i < KZ_ACTORS; i++) {
        if (!s_slots[i].used) {
            memset(&s_slots[i], 0, sizeof(Slot));
            s_slots[i].used = TRUE;
            if (i >= suBaddieActorArray->cnt) suBaddieActorArray->cnt = i + 1;
            return i;
        }
    }
    return -1;
}

static ActorMarker *set_up_marker(s32 slot, s32 position[3], s32 id) {
    ActorMarker *marker = &s_markers[slot];
    ActorProp *prop = &s_props[slot];

    memset(marker, 0, sizeof(*marker));
    memset(prop, 0, sizeof(*prop));
    marker->propPtr = prop;
    marker->id = id;
    marker->collidable = TRUE;
    prop->marker = marker;
    prop->position[0] = position[0];
    prop->position[1] = position[1];
    prop->position[2] = position[2];
    prop->isNotFeatherEggOrNote = TRUE;
    prop->isActorProp = TRUE;
    prop->unk8_3 = TRUE;
    return marker;
}

ActorMarker *kz_new_marker(s32 slot, s32 position[3], ActorInfo *info) {
    ActorMarker *marker = set_up_marker(slot, position, info->markerId);
    marker->actrArrayIdx = slot;
    marker->drawFunc = info->draw_func;
    return marker;
}

void kz_made(s32 slot, s32 position[3], s32 yaw) {
    f32 at[3];
    Slot *place = &s_slots[slot];

    place->ours = !s_foreign;
    if (s_attach != 0) {
        place->tooie = s_attach;
        s_attach = 0;
        return;
    }
    at[0] = position[0];
    at[1] = position[1];
    at[2] = position[2];
    // While this runs kz_attach is told not to make another one.
    s_attach = (u32)-1;
    place->tooie =
        kt_spawn(suBaddieActorArray->data[slot].actor_info->actorId, at, yaw);
    s_attach = 0;
    place->dropped = place->tooie == 0;
    if (place->tooie != 0 && place->ours) kt_number(place->tooie, slot + 1);
}

static ActorInfo s_foreign_info = {0, 0, 0, 0, NULL, NULL, NULL, NULL, 0, 0, 0.0f, 0};

Actor *__actor_spawnWithYaw_s32(enum actor_e id, s32 pos[3], s32 rot) {
    const KzTable *table;
    s32 i;
    Actor *actor;

    for (table = kz_tables; table->count != 0; table++) {
        for (i = 0; i < table->count; i++) {
            if (id == table->rows[i].info->actorId) {
                actor = table->rows[i].spawn(pos, rot, table->rows[i].info,
                                             table->rows[i].flags);
                break;
            }
        }
        if (i < table->count) break;
    }
    if (table->count == 0) {
        // Something that another part of the port makes, or nobody yet.
        ActorInfo *info = bk_malloc(sizeof(ActorInfo));
        *info = s_foreign_info;
        info->actorId = id;
        s_foreign = TRUE;
        actor = actor_new(pos, rot, info, ACTOR_FLAG_NONE);
        s_foreign = FALSE;
        if (actor == NULL) {
            bk_free(info);
        } else {
            actor->marker->collidable = FALSE;
        }
    }
    if (actor == NULL) {
        // Kazooie's code never expects this: give it one that nobody sees.
        s32 nowhere[3] = {0, 0, 0};
        ActorMarker *marker;
        Actor *nobody = &suBaddieActorArray->data[KZ_ACTORS];
        memset(nobody, 0, sizeof(*nobody));
        marker = set_up_marker(KZ_NOBODY, nowhere, 0);
        marker->actrArrayIdx = KZ_ACTORS;
        nobody->marker = marker;
        nobody->despawn_flag = TRUE;
        nobody->actor_info = &s_foreign_info;
        return nobody;
    }
    return actor;
}

void marker_despawn(ActorMarker *marker) {
    Actor *actor = marker_getActor(marker);
    actor->despawn_flag = TRUE;
    if (actor->unk104 != NULL && actor->modelCacheIndex != 0x108) {
        marker_getActor(actor->unk104)->despawn_flag = TRUE;
        marker_getActor(actor->unk104)->unk104 = NULL;
        actor->unk104 = NULL;
    }
}

// From func_80325FE8 of core2/code_9E370.c.
static void free_actor(s32 slot) {
    Actor *actor = &suBaddieActorArray->data[slot];
    ActorMarker *marker = actor->marker;
    Slot *place = &s_slots[slot];
    s32 i;

    marker->id = 0;
    if (actor->anctrl != NULL) anctrl_free(actor->anctrl);
    actor->anctrl = NULL;
    if (actor->unk44_31 != 0) {
        sfxsource_freeSfxsourceByIndex(actor->unk44_31);
        actor->unk44_31 = 0;
    }
    if (actor->unk138_7 != 0) {
        func_8032BB88(actor, -1, 8000);
        actor->unk138_7 = 0;
    }
    if (marker->actorFreeFunc != NULL) {
        marker->actorFreeFunc(actor);
        marker->actorFreeFunc = NULL;
    }
    if (actor->unk148 != NULL) {
        skeletalAnim_free(actor->unk148);
        actor->unk148 = NULL;
    }
    marker->unk44 = NULL;
    marker->collidable = FALSE;
    if (!place->ours) {
        bk_free(actor->actor_info);
        actor->actor_info = &s_foreign_info;
    }
    if (!place->dropped && place->ours) kt_remove(place->tooie);
    actor->despawn_flag = TRUE;
    place->used = FALSE;
    for (i = suBaddieActorArray->cnt; i > 0 && !s_slots[i - 1].used; i--) {}
    suBaddieActorArray->cnt = i;
}

bool kz_has_points(ActorMarker *marker) {
    return marker->unk44 != NULL && marker->unk44 != &kz_shared_points;
}

void vec3fArray_get_vec3f(Vec3fArray *points, s32 index, f32 at[3]) {
    s32 slot = -1;
    if (points >= kz_points && points < kz_points + KZ_ACTORS) {
        slot = points - kz_points;
    } else if (s_now != NULL) {
        slot = slot_of(s_now);
    }
    at[0] = at[1] = at[2] = 0.0f;
    if (slot >= 0 && s_slots[slot].used && !s_slots[slot].dropped) {
        kt_reference_point(s_slots[slot].tooie, index, at);
    }
}
Vec3fArray *func_80329934(void) { return D_8036E568; }

// From func_8033229C and func_80331F54 of core2/code_A5BC0.c: how far its model
// reaches from the middle, which is also kept. Walking into things depends on it.
f32 func_8033229C(ActorMarker *marker) {
    Actor *actor = marker_getActor(marker);
    f32 middle[3];
    s32 i;

    if (marker->modelId == 0 || marker->modelId == ASSET_363_MODEL_HONEYCOMB) return 30.0f;
    if (marker->unk14_10 == 0) {
        // Sprites have no such size: the shadow's serves.
        s32 size = kt_model_size(marker->modelId, middle);
        if (size > 0) {
            for (i = 0; i < 3; i++) marker->unk38[i] = middle[i] * actor->scale;
        }
        marker->unk14_10 = size > 0 ? size : 60;
    }
    return marker->unk14_10 * actor->scale;
}

Prop *func_8032F528(void) { return NULL; }
ActorProp *func_80320EB0(ActorMarker *marker, f32 arg1, s32 arg2) { return NULL; }
int func_80320ED8(ActorMarker *marker, f32 arg1, s32 arg2) { return 0; }

// --- the table of kinds -------------------------------------------------------

static const KzRow *row(int index) {
    const KzTable *table;
    for (table = kz_tables; table->count != 0; table++) {
        if (index < table->count) return &table->rows[index];
        index -= table->count;
    }
    return NULL;
}

int kz_kind_count(void) {
    const KzTable *table;
    int count = 0;
    for (table = kz_tables; table->count != 0; table++) count += table->count;
    return count;
}

typedef struct {
    u16 markerId;
    u16 collisionUnion;
    u16 collisionTypes[11];
} CollisionRow;
extern CollisionRow collision_table[];
extern s16 D_80383F10[];
void func_8033D2F4(void);

static bool marker_hurts(s32 id) {
    s32 index = D_80383F10[id];
    if (index < 0) return FALSE;
    return collision_getDamageToPlayer(
               (CollisionParams *)&collision_table[index].collisionTypes[10]) != 0;
}

// Some start theirs themselves, later. Tooie's object needs one from the
// beginning, or it can never have any.
static const u16 s_first_animations[][2] = {
    {ACTOR_2A4_BOOM_BOX_SLOW, ASSET_147_ANIM_BOOMBOX_MOVE},
    {ACTOR_30D_BOOM_BOX_FAST, ASSET_147_ANIM_BOOMBOX_MOVE},
    {ACTOR_28A_CLANKER_WHIPCRACK, ASSET_15C_ANIM_CLANKER_WHIPCRACK_IDLE},
    {ACTOR_29F_CLUCKER, ASSET_184_ANIM_CLUCKER_ATTACK_SHORT},
    {ACTOR_134_BUZZBOMB, 0xF9},
    {ACTOR_133_FLIBBIT_RED, ASSET_FA_ANIM_FLIBBIT_IDLE},
    {ACTOR_137_FLIBBIT_YELLOW, ASSET_FA_ANIM_FLIBBIT_IDLE},
    {ACTOR_13B_FLOTSAM, ASSET_132_ANIM_FLOTSAM_MOVE},
    {ACTOR_1CC_GRILLE_CHOMPA, ASSET_15A_ANIM_GRILL_CHOMPA_ATTACK},
    {ACTOR_1C6_GRIMLET, ASSET_137_ANIM_GRIMLET_ATTACK},
    {ACTOR_3A_MOTZHAND, ASSET_A7_ANIM_MOTZHAND_IDLE},
    {ACTOR_39_NAPPER, ASSET_A3_ANIM_NAPPER_ASLEEP},
    {ACTOR_381_PORTRAIT_CHOMPA, 0x23E},
    {ACTOR_380_SCARAB_BEETLE, 0x23A},
    {ACTOR_30F_WHIPCRACK, ASSET_22A_ANIM_WHIPCRACK_IDLE},
    {ACTOR_2A0_EAGLE_EGG, 0x187},
    {ACTOR_2A1_EEYRIE_BABY, 0x191},
    {ACTOR_2A3_EEYRIE_ADULT, ASSET_199_ANIM_EEYRIE_ADULT_UNK},
    {ACTOR_30E_CUTSCENE_ADULT_EYRIE, ASSET_21D_ANIM_ADULT_EYRIE_UNK},
    {ACTOR_30C_SNORE_Z, ASSET_21C_ANIM_SNORE_Z},
    {ACTOR_139_YUMBLIE, ASSET_127_ANIM_YUMBLIE_IDLE},
    {ACTOR_13A_MR_VILE, ASSET_E1_ANIM_BSCROC_IDLE},
    {0x3E8, ASSET_12A_ANIM_GRUMBLIE_IDLE}, // the two of vile_shim.c
    {0x3E9, ASSET_127_ANIM_YUMBLIE_IDLE},
    // The cutscenes' actors: what their path starts first.
    {0x8E, 0x15F}, {0x8F, 0x7F}, {0x92, 0x93}, {0x93, 0x8F},
    {0x94, 0x15E}, {0x9B, 0x10}, {0x9C, 0x91}, {0x9D, 0x10},
    {0x9E, 0x207}, {0xA5, 0x110}, {0xA6, 0x81}, {0xA7, 0x2AE},
    {0xA8, 0x292}, {0xA9, 0x1BC}, {0xAA, 0x206}, {0xAB, 0x1B9},
    {0xAC, 0x1B9}, {0xAE, 0x206}, {0xAF, 0x1B7}, {0xB0, 0x2B2},
    {0xB1, 0x13D}, {0xB2, 0x1B8}, {0xB4, 0x2B8}, {0xB5, 0x1C4},
    {0xB6, 0x1C5}, {0xB8, 0x1C7}, {0xB9, 0x1C9}, {0xBB, 0x1CD},
    {0xC0, 0x1F7}, {0x2ED, 0x200}, {0x2EE, 0x201}, {0x2EF, 0x1D5},
    {0x2F0, 0x20E}, {0x2F1, 0x202}, {0x2F2, 0x200}, {0x2FA, 0x202},
    {0x2FB, 0x29A}, {0x2FC, 0x298}, {0x2FE, 0x295}, {0x300, 0x29D},
    {0x301, 0x29E}, {0x302, 0x2B9}, {0x2F4, 0x208}, {0x2F5, 0x209},
    {0xBC, 0x1CE},
};

static u32 first_animation(ActorInfo *info) {
    s32 i;
    if (info->animations != NULL) return info->animations[info->startAnimation].index;
    for (i = 0; i < ARRLEN(s_first_animations); i++) {
        if (s_first_animations[i][0] == info->actorId) return s_first_animations[i][1];
    }
    return 0;
}

void kz_kind(int index, KzKind *kind) {
    const KzRow *it = row(index);
    ActorInfo *info = it->info;

    memset(kind, 0, sizeof(*kind));
    kind->id = info->actorId;
    kind->name = it->name;
    kind->marker = info->markerId;
    kind->model = info->modelId;
    kind->draw_distance = info->unk18;
    kind->shadow = info->shadow_scale;
    kind->flags = it->flags;
    kind->hurts = marker_hurts(info->markerId);
    kind->first_animation = first_animation(info);
}

void timedFuncQueue_free(void);
extern VLA *D_803835C0; // the lines that boom boxes have reserved to jump along
static void reserve_paths(void) {
    if (D_803835C0 != NULL) vector_free(D_803835C0);
    D_803835C0 = vector_new(0x20, 2);
}

int kz_start(void) {
    if (s_started) return 1;
    s_room = kt_low_memory(KZ_ROOM);
    if (s_room == NULL) return 0;
    s_used = 0;
    suBaddieActorArray =
        (ActorArray *)kt_low_memory(sizeof(ActorArray) + (KZ_ACTORS + 1) * sizeof(Actor));
    s_markers = kt_low_memory((KZ_ACTORS + 3) * sizeof(ActorMarker));
    s_props = kt_low_memory((KZ_ACTORS + 3) * sizeof(ActorProp));
    if (suBaddieActorArray == NULL || s_markers == NULL || s_props == NULL) return 0;
    suBaddieActorArray->cnt = 0;
    suBaddieActorArray->max_cnt = KZ_ACTORS;
    func_8033D2F4();
    timedFuncQueue_init();
    reserve_paths();
    rand_reset();
    bundle_reset();
    kz_forget_areas();
    s_started = TRUE;
    return 1;
}

// --- marked areas -------------------------------------------------------------

extern s32 D_8036A9B8, D_8036A9C4, D_8036A9D0;
extern Struct_core2_7AF80_1 *D_8036A9BC, *D_8036A9C8, *D_8036A9D4;

static void forget(s32 *count, Struct_core2_7AF80_1 **list) {
    s32 i;
    for (i = 0; i < *count; i++) bk_free((*list)[i].unk8);
    bk_free(*list);
    *list = bk_malloc(0);
    *count = 0;
}

void kz_forget_areas(void) {
    forget(&D_8036A9B8, &D_8036A9BC);
    forget(&D_8036A9C4, &D_8036A9C8);
    forget(&D_8036A9D0, &D_8036A9D4);
}

// As func_803303B8 of core2/code_A5BC0.c does for each marked place.
void kz_area(int category, int id, const int position[3], int radius, int next,
             int flag) {
    s32 at[3];
    at[0] = position[0];
    at[1] = position[1];
    at[2] = position[2];
    if (category == 7) func_803065E4(id, at, radius, next, flag);
    if (category == 9) func_8030688C(id, at, radius, flag);
    if (category == 10) func_80306AA8(id, at, radius);
}

void kz_areas_done(void) {
    __code7AF80_concatElementsAndRemoveEmpty(&D_8036A9B8, &D_8036A9BC);
    __code7AF80_concatElementsAndRemoveEmpty(&D_8036A9C4, &D_8036A9C8);
    __code7AF80_concatElementsAndRemoveEmpty(&D_8036A9D0, &D_8036A9D4);
}

// --- objects, from Tooie's side -------------------------------------------------

static ActorInfo *s_failed[64];
static s32 s_failed_count;

static bool has_failed(ActorInfo *info) {
    s32 i;
    for (i = 0; i < s_failed_count; i++) {
        if (s_failed[i] == info) return TRUE;
    }
    return FALSE;
}

static void make_still(s32 slot) {
    ActorMarker *marker = suBaddieActorArray->data[slot].marker;
    s_slots[slot].still = TRUE;
    s_slots[slot].last_animation = 0;
    marker->actorFreeFunc = NULL;
    marker->collidable = FALSE;
}

int kz_attach(uint32_t id, uint32_t marker, const float position[3], int yaw,
              int radius, float scale, int path_number) {
    s32 at[3];
    Actor *actor;
    s32 i;

    if (!s_started) return 0;
    if (s_attach == (u32)-1) {
        // Made for one that is being set up: it is the last one without a marker.
        i = suLastBaddie - suBaddieActorArray->data;
        s_slots[i].tooie = marker;
        return i + 1;
    }
    for (i = 0; i < KZ_ACTORS; i++) {
        if (s_slots[i].used && s_slots[i].ours && !s_slots[i].dropped &&
            s_slots[i].tooie == marker) {
            return i + 1; // made from this side, and only now set up by Tooie
        }
    }
    for (i = 0; i < 3; i++) at[i] = position[i];
    s_attach = marker;
    actor = __actor_spawnWithYaw_s32(id, at, yaw);
    s_attach = 0;
    if (slot_of(actor) >= KZ_ACTORS || !s_slots[slot_of(actor)].used) return 0;
    // As cube_spawnActors of core2/code_A5BC0.c.
    actor->actorTypeSpecificField = radius;
    actor->scale = scale;
    if (path_number > 0) kz_follow_path(actor, at, path_number);
    kz_guest_made(actor);
    if (has_failed(actor->actor_info)) make_still(slot_of(actor));
    return slot_of(actor) + 1;
}

void kz_detach(int number) {
    if (number > 0 && number <= KZ_ACTORS && s_slots[number - 1].used) {
        s_slots[number - 1].dropped = TRUE;
        suBaddieActorArray->data[number - 1].despawn_flag = TRUE;
    }
}

int kz_next(int number) {
    for (; number < KZ_ACTORS; number++) {
        if (s_slots[number].used && s_slots[number].ours &&
            !s_slots[number].dropped) {
            return number + 1;
        }
    }
    return 0;
}

static void free_removed(void) {
    s32 i;
    for (i = 0; i < KZ_ACTORS; i++) {
        if (s_slots[i].used && suBaddieActorArray->data[i].despawn_flag) {
            free_actor(i);
        }
    }
}

void kz_new_map(void) {
    s32 i;
    for (i = 0; i < KZ_ACTORS; i++) {
        s_slots[i].dropped = TRUE;
        if (s_slots[i].used) free_actor(i);
    }
    timedFuncQueue_free();
    timedFuncQueue_init();
    reserve_paths();
    spawnQueueLength = 0;
    mapSpecificFlags_clearAll();
    bundle_reset();
    kz_snacker_new_map();
    kz_hazards_new_map();
    kz_cutscene_new_map();
    kz_teacher_new_map();
    kz_eyrie_new_map();
    kz_race_new_map();
    kz_vile_new_map();
    kz_guests_new_map();
}

// --- a frame --------------------------------------------------------------------

static void see_player(void) {
    f32 at[3];
    f32 yaw;
    s32 where[3];
    s32 i;

    kt_player(at, &yaw);
    for (i = 0; i < 3; i++) where[i] = at[i];
    if (PLAYER_MARKER->propPtr == NULL) {
        set_up_marker(KZ_ACTORS, where, 0);
        set_up_marker(KZ_ACTORS + 1, where, 1);
    }
    for (i = 0; i < 3; i++) {
        PLAYER_MARKER->propPtr->position[i] = where[i];
        EGG_MARKER->propPtr->position[i] = where[i];
    }
    PLAYER_MARKER->yaw = yaw;
}

// From func_803268B4 of core2/code_9E370.c.
static void update_actor(Actor *actor) {
    ActorInfo *info = actor->actor_info;
    ActorMarker *marker = actor->marker;
    AnimCtrl *anim_ctrl = actor->anctrl;
    bool near = info->unk18 == 0 || func_803296D8(actor, info->unk18);

    if (marker->unk2C_2) {
        if (marker->actorUpdate2Func != NULL) marker->actorUpdate2Func(actor);
        if (anim_ctrl != NULL) actor->sound_timer = anctrl_getAnimTimer(anim_ctrl);
    } else if (near && marker->actorUpdateFunc != NULL) {
        marker->actorUpdateFunc(actor);
        if (anim_ctrl != NULL) actor->sound_timer = anctrl_getAnimTimer(anim_ctrl);
    }
    actor->unk124_7 = TRUE;
    actor->unk138_28 = FALSE;
    // The one it has now: the update may have given it its first.
    if (actor->anctrl != NULL) anctrl_update(actor->anctrl);
    marker->propPtr->position[0] = actor->position[0];
    marker->propPtr->position[1] = actor->position[1];
    marker->propPtr->position[2] = actor->position[2];
    marker->pitch = (s32)actor->pitch;
    marker->yaw = (s32)actor->yaw;
    marker->roll = (s32)actor->roll;
    if (actor->unk124_11) func_80326324(actor);
    if (actor->unk148 != NULL) {
        if (!actor->despawn_flag) {
            skeletalAnim_update(actor->unk148, time_getDelta(), marker->unk14_21);
        } else {
            skeletalAnim_set(actor->unk148, 0, 0.0f, 0.0f);
        }
    }
    if (actor->is_bundle) bundle_update(actor);
}

// Kazooie's code trips over what this port doesn't have in ways that would close
// the game. Then that kind of enemy only stands there, and the log says which.
static void blame(Actor *actor) {
    s32 i;
    ActorInfo *info = actor->actor_info;

    s_now = NULL;
    s_drawing = FALSE;
    s_attach = 0;
    s_foreign = FALSE;
    s_hitbox = 0;
    if (s_slots[slot_of(actor)].still) { // it can't even be drawn
        actor->despawn_flag = TRUE;
        return;
    }
    kt_broken(info->actorId);
    if (!has_failed(info) && s_failed_count < ARRLEN(s_failed)) {
        s_failed[s_failed_count++] = info;
    }
    for (i = 0; i < suBaddieActorArray->cnt; i++) {
        if (s_slots[i].used && suBaddieActorArray->data[i].actor_info == info) {
            make_still(i);
        }
    }
}

static void guarded(void (*work)(void *), Actor *actor) {
    if (!kz_try(work, actor)) blame(actor);
}

static void run_queue(void *none) { timedFuncQueue_update(); }
static void run_spawns(void *none) { spawnQueue_flush(); }
static void update_one(void *actor) { update_actor(actor); }

void kz_step(void) {
    s32 i;
    Actor *actor;

    if (!s_started) return;
    s_time++;
    see_player();
    for (i = 0; i < suBaddieActorArray->cnt; i++) {
        if (s_slots[i].used && !s_slots[i].dropped && s_slots[i].ours) {
            suBaddieActorArray->data[i].marker->unk14_21 =
                kt_is_drawn(s_slots[i].tooie) != 0;
        }
    }
    kz_snacker_update();
    kz_hazards_step();
    kz_sand_steam_step();
    kz_cutscene_step();
    kz_teacher_step();
    kz_race_step();
    kz_vile_step();
    if (!kz_try(run_queue, NULL)) timedFuncQueue_init();
    for (i = suBaddieActorArray->cnt - 1; i >= 0; i--) {
        actor = &suBaddieActorArray->data[i];
        if (!s_slots[i].used || actor->despawn_flag) continue;
        if (s_slots[i].still) continue;
        s_now = actor;
        if (s_slots[i].ours) {
            const f32 before[3] = {actor->position[0], actor->position[1], actor->position[2]};
            guarded(update_one, actor);
            kz_guest_stays_up(actor, before);
        } else if (!actor->is_bundle || kz_bundle_is_still(actor)) {
            actor->despawn_flag = TRUE; // from here on it is only Tooie's
        } else {
            bundle_update(actor);
        }
        s_now = NULL;
    }
    if (!kz_try(run_spawns, NULL)) {
        spawnQueueLength = 0;
        s_attach = 0;
        s_foreign = FALSE;
    }
    spawnQueue_unlock();
    free_removed();
}

static void show(s32 slot) {
    Actor *actor = &suBaddieActorArray->data[slot];
    ActorMarker *marker = actor->marker;
    KtObject object;
    s32 i;

    static s32 walk_test = -1;
    if (walk_test < 0) walk_test = getenv("KT_WALK_TEST") != NULL;
    if (walk_test && s_time % 10 == 0 &&
        (marker->id == MARKER_14_SNACKER || marker->id == MARKER_5_GRUBLIN)) {
        fprintf(stderr, "[walk] %d 0x%X stands at %.0f %.0f %.0f state %d, health %d\n", slot,
                (int)actor->actor_info->actorId, actor->position[0], actor->position[1],
                actor->position[2], (int)actor->state, (int)kt_player_health());
    }
    memset(&object, 0, sizeof(object));
    for (i = 0; i < 3; i++) object.position[i] = actor->position[i];
    object.pitch = actor->pitch;
    object.yaw = actor->yaw;
    object.roll = actor->roll;
    object.scale = actor->scale;
    object.alpha = actor->alpha_124_19;
    object.depth_mode = actor->depth_mode;
    object.solid = marker->propPtr->unk8_3 && marker->collidable;
    object.touches = !marker->collidable || D_80383F10[marker->id] < 0
                         ? KT_TOUCH_NONE
                     : marker_hurts(marker->id) ? KT_TOUCH_HURTS
                                                : KT_TOUCH_PLAIN;
    if (marker->collidable && object.touches == KT_TOUCH_NONE) {
        object.touches = KT_TOUCH_PLAIN;
    }
    if (object.touches == KT_TOUCH_HURTS && kz_always_hurts(marker)) {
        object.touches = KT_TOUCH_ALWAYS_HURTS;
    }
    if (s_slots[slot].still) {
        ActorInfo *info = actor->actor_info;
        object.pitch = object.roll = 0.0f;
        object.alpha = 0xFF;
        object.touches = KT_TOUCH_NONE;
        object.animation = first_animation(info);
        object.progress = (s_time % 60) / 60.0f;
        object.new_animation = s_slots[slot].last_animation != object.animation;
    } else if (actor->unk148 != NULL && actor->unk148->animation_id != 0) {
        object.animation = actor->unk148->animation_id;
        object.progress = actor->unk148->progress;
        object.blend_seconds = actor->unk148->transition_duration;
        object.new_animation = s_slots[slot].last_animation != object.animation;
    } else if (actor->anctrl != NULL) {
        Animation *animation = anctrl_getAnimPtr(actor->anctrl);
        object.animation = anim_getIndex(animation);
        object.progress = anim_getTimer(animation);
        object.blend_seconds = anctrl_isSmoothTransistion(actor->anctrl)
                                   ? anctrl_getTransistionDuration(actor->anctrl)
                                   : 0.0f;
        object.new_animation = s_slots[slot].last_animation != object.animation ||
                               animation->reset;
        animation->reset = FALSE;
    } else {
        // Its script hasn't started one yet, and Kazooie shows it standing still.
        // Tooie would play its first one over and over: the lair's door in the opening
        // opened and shut every second until its time came.
        object.animation = first_animation(actor->actor_info);
        object.new_animation = s_slots[slot].last_animation != object.animation;
    }
    s_slots[slot].last_animation = object.animation;
    kt_show(s_slots[slot].tooie, &object);
}

void kz_show_all(void) {
    s32 i;
    if (!s_started) return;
    kz_eyrie_frame();
    for (i = 0; i < suBaddieActorArray->cnt; i++) {
        if (!s_slots[i].used || s_slots[i].dropped) continue;
        if (s_slots[i].ours) {
            show(i);
        } else {
            s_slots[i].dropped = !kt_move(
                s_slots[i].tooie, suBaddieActorArray->data[i].actor_info->actorId,
                suBaddieActorArray->data[i].position,
                suBaddieActorArray->data[i].yaw);
            if (s_slots[i].dropped) suBaddieActorArray->data[i].despawn_flag = TRUE;
        }
    }
}

// --- contact ----------------------------------------------------------------------

enum hitbox_e player_getActiveHitbox(ActorMarker *marker) { return s_hitbox; }
bool func_8033D410(ActorMarker *arg0, ActorMarker *arg1);
bool func_802C9C14(Actor *actor);

// From __baMarker_resolveCollision of core2/ba/marker.c and func_80326894 of
// core2/code_9E370.c.
static ActorMarker *s_other;
static void touch_one(void *it) {
    ActorMarker *marker = ((Actor *)it)->marker;
    if (func_8033D410(s_other, marker) || s_other != PLAYER_MARKER) return;
    // The sleds are not in that table. Kazooie then takes it for a plain touch.
    if (marker->id == MARKER_3B_SCARF_SLED || marker->id == MARKER_3C_RACE_SLED) {
        marker_callCollisionFunc(marker, s_other, MARKER_COLLISION_FUNC_0);
    }
}

int kz_takes_eggs(uint32_t marker) {
    enum { EGG_FIRING = 7 }; // its place in the table's rows
    s32 i, row;
    if (!s_started || marker == 0) return FALSE;
    for (i = 0; i < KZ_ACTORS; i++) {
        if (s_slots[i].used && s_slots[i].ours && !s_slots[i].dropped &&
            s_slots[i].tooie == marker) {
            Actor *actor = &suBaddieActorArray->data[i];
            if (actor->despawn_flag || !actor->marker->collidable) return FALSE;
            row = D_80383F10[actor->marker->id];
            return row >= 0 && collision_table[row].collisionTypes[EGG_FIRING] != 0;
        }
    }
    return FALSE;
}

void kz_contact(int number, int kind, int hitbox) {
    Actor *actor;
    ActorMarker *other;
    s32 i;

    if (number <= 0 || number > KZ_ACTORS || !s_slots[number - 1].used) return;
    actor = &suBaddieActorArray->data[number - 1];
    if (actor->despawn_flag || !actor->marker->collidable) return;
    if (actor->is_bundle && func_802C9C14(actor)) return;
    see_player();
    s_hitbox = hitbox > 0 ? hitbox : 0;
    if (kind == KZ_TOUCHED && hitbox != 0 && marker_hurts(actor->marker->id) &&
        !kz_always_hurts(actor->marker)) {
        return; // Tooie says separately that the attack hit
    }
    other = hitbox < 0 ? EGG_MARKER : PLAYER_MARKER;
    if (actor->marker->unk58 != NULL && !actor->marker->unk58(actor->marker, other)) {
        s_hitbox = 0;
        return;
    }
    s_now = actor;
    s_other = other;
    guarded(touch_one, actor);
    if (actor->unk138_27 != 0 && !actor->marker->collidable && !s_slots[number - 1].still) {
        // Beaten just now: from func_8032B258 of core2/code_9E370.c.
        f32 at[3], yaw;
        kt_player(at, &yaw);
        for (i = 0; i < 3; i++) at[i] = actor->position[i];
        at[1] += 50.0f;
        SPAWNQUEUE_ADD_BUNDLE_WITH_YAW_F32(
            actor->unk138_27 + BUNDLE_15__JIGGY, at[0], at[1], at[2], yaw);
        actor->unk138_27 = 0;
    }
    s_now = NULL;
    s_hitbox = 0;
}

// --- animations -------------------------------------------------------------------

// Tooie poses the model: only the numbers are kept here.
size_t anim_getSize(void) { return sizeof(Animation); }
enum asset_e anim_getIndex(Animation *this) { return this->index; }
f32 anim_getTimer(Animation *this) { return this->timer; }
f32 anim_getDuration(Animation *this) { return this->duration; }
void anim_setIndex(Animation *this, enum asset_e index) { this->index = index; }
void anim_setTimer(Animation *this, f32 timer) { this->timer = timer; }
void anim_setDuration(Animation *this, f32 duration) { this->duration = duration; }
void anim_resetNow(Animation *this) { this->reset = TRUE; }
void anim_resetSmooth(Animation *this) { this->reset = TRUE; }
void anim_80289790(Animation *this, void (*fn)(s32, s32)) { this->matrices = fn; }
void anim_80289798(Animation *this, s32 arg) { this->unk4 = arg; }
void anim_release(Animation *this) {}
void anim_update(Animation *this) {}
void anim_drawSetup(Animation *this) {}
s32 func_8030C77C(void) { return 0; }
void anim_new(Animation *this, bool arg1) {
    memset(this, 0, sizeof(*this));
    this->duration = 1.0f;
}

BoneTransformList *boneTransformList_new(void) { return bk_malloc(64); }
void boneTransformList_free(BoneTransformList *this) { bk_free(this); }
void boneTransformList_reset(BoneTransformList *this) {}
void boneTransformList_interpolate(BoneTransformList *a, BoneTransformList *b,
                                   BoneTransformList *c, f32 t) {}
void boneTransformList_setBoneScale(BoneTransformList *this, s32 bone, f32 s[3]) {}
void animationfilebin_getBoneTransformList(BKAnimationFileBin *a, f32 t,
                                           BoneTransformList *b) {}
void func_8033A8F0(BoneTransformList *this, s32 bone, f32 turn[4]) {}
void func_8033A968(BoneTransformList *this, s32 bone, f32 move[3]) {}
void func_80345C78(f32 out[4], f32 rotation[3]) {}

// --- drawing ----------------------------------------------------------------------

static void (*s_before)(s32);

// Models are only ever passed on, so their number serves as the address.
void *assetcache_get(enum asset_e id) { return (void *)(uintptr_t)(u32)id; }
s32 assetcache_release(void *model) { return 0; }
BKModelBin *marker_loadModelBin(ActorMarker *marker) {
    return assetcache_get(marker->modelId);
}

// For another model than its own the call is enough. For its own, Tooie sets the
// object's alpha again, so that one has to change.
void modelRender_setAlpha(s32 alpha) {
    if (s_drawing) s_alpha = MIN(MAX(alpha, 0), 0xFF);
    CALL(0x800DF410, I(alpha));
}
void modelRender_setAppendageVisibility(s32 part, s32 shown) {
    if (s_drawing) CALL(0x800DF744, I(part), I(shown));
}
void modelRender_setBoneTransformList(BoneTransformList *list) {}
void modelRender_setRefPoints(Vec3fArray *points) {}
void modelRender_setDepthMode(enum model_render_depth_mode_e mode) {
    CALL(0x800DF830, I(mode));
}
void modelRender_setPrimAndEnvColors(s32 env[4], s32 prim[4]) {
    CALL(0x800DF5D8, I(env[0]), I(env[1]), I(env[2]), I(env[3]));
}
bool modelRender_func_8033A170(void) {
    return s_now != NULL && s_now->marker->unk14_21;
}

BKModelBin *modelRender_draw(Gfx **gfx, Mtx **mtx, f32 position[3], f32 rotation[3],
                             f32 scale, f32 *offset, BKModelBin *model) {
    static f32 no_turn[3];
    u32 id = (u32)(uintptr_t)model;

    if (!s_drawing || id == 0) return NULL;
    if (rotation == NULL) rotation = no_turn;
    if (s_now != NULL && s_now->marker->modelId == id) {
        kt_draw_self(position, rotation, scale, s_alpha);
    } else {
        kt_draw_model(id, position, rotation, scale);
    }
    s_alpha = -1;
    return model;
}

Actor *actor_draw(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) {
    Actor *actor = marker_getActor(marker);
    f32 rotation[3];

    rotation[0] = actor->pitch;
    rotation[1] = actor->yaw;
    rotation[2] = actor->roll;
    if (actor->unk130 != NULL) actor->unk130(actor);
    if (s_drawing) kt_draw_self(actor->position, rotation, actor->scale, s_alpha);
    s_alpha = -1;
    return actor;
}
// Tooie sets up the depth itself.
Actor *actor_drawFullDepth(ActorMarker *marker, Gfx **gfx, Mtx **mtx, Vtx **vtx) {
    return actor_draw(marker, gfx, mtx, vtx);
}
void actor_predrawMethod(Actor *actor) {
    if (actor->unk130 != NULL) actor->unk130(actor);
}
void actor_postdrawMethod(ActorMarker *marker) {}

static void draw_one(void *it) {
    Gfx list[4];
    Mtx matrix[4];
    Vtx vertex[4];
    Gfx *gfx = list;
    Mtx *mtx = matrix;
    Vtx *vtx = vertex;
    ActorMarker *marker = ((Actor *)it)->marker;
    f32 rotation[3];

    if (s_slots[marker->actrArrayIdx].still) {
        rotation[0] = 0.0f;
        rotation[1] = ((Actor *)it)->yaw;
        rotation[2] = 0.0f;
        kt_draw_self(((Actor *)it)->position, rotation, ((Actor *)it)->scale, -1);
        return;
    }
    if (marker->drawFunc != NULL) marker->drawFunc(marker, &gfx, &mtx, &vtx);
}

void kz_draw(int number) {
    Actor *actor;

    if (number <= 0 || number > KZ_ACTORS || !s_slots[number - 1].used) return;
    actor = &suBaddieActorArray->data[number - 1];
    if (actor->despawn_flag) return;
    s_now = actor;
    s_drawing = TRUE;
    s_alpha = -1;
    guarded(draw_one, actor);
    s_drawing = FALSE;
    s_now = NULL;
}

// --- the map ----------------------------------------------------------------------

// Copies of the last few triangles, in low memory. Kazooie compares pointers to
// them to see whether it met the same one again.
#define TRIANGLES 8
static BKCollisionTriangle *s_triangles;
static u32 s_triangle_at[TRIANGLES];
static s32 s_next_triangle;
static BKCollisionTriangle *triangle(u32 at) {
    s32 i;

    if (at == 0) return NULL;
    if (s_triangles == NULL) s_triangles = bk_malloc(TRIANGLES * sizeof(*s_triangles));
    for (i = 0; i < TRIANGLES && s_triangle_at[i] != at; i++) {}
    if (i == TRIANGLES) {
        i = s_next_triangle;
        s_next_triangle = (i + 1) % TRIANGLES;
        s_triangle_at[i] = at;
    }
    s_triangles[i].flags = kt_word(at + 8);
    return &s_triangles[i];
}

BKCollisionTriangle *mapModel_intersectLine(f32 from[3], f32 to[3], f32 normal[3],
                                            s32 filter) {
    u32 hit = CALL(0x800BEF00, kt_put(0, from), kt_put(1, to), kt_put(2, normal),
                   I(filter));
    if (hit != 0) {
        kt_take(1, to);
        kt_take(2, normal);
    }
    return triangle(hit);
}
BKCollisionTriangle *mapModel_intersectMovingSphere(f32 from[3], f32 to[3],
                                                    f32 radius, f32 normal[3],
                                                    s32 arg4, s32 filter) {
    u32 hit = CALL(0x800BF0E0, kt_put(0, from), kt_put(1, to), F(radius),
                   kt_put(2, normal), I(arg4), I(filter));
    if (hit != 0) {
        kt_take(1, to);
        kt_take(2, normal);
    }
    return triangle(hit);
}
BKCollisionTriangle *mapModel_intersectSphere(f32 at[3], f32 radius, f32 normal[3],
                                              s32 filter) {
    u32 hit = CALL(0x800BF228, kt_put(0, at), F(radius), kt_put(2, normal), I(filter));
    if (hit != 0) {
        kt_take(0, at);
        kt_take(2, normal);
    }
    return triangle(hit);
}
// These try the map, the scenery and every solid object: Tooie keeps Kazooie's list
// of tests (core2/code_999A0.c). An enemy never meets itself.
static u32 hide_self(void) {
    u32 self = s_now == NULL ? 0 : tooie_marker(s_now->marker);
    return self != 0 && kt_set_solid(self, FALSE) ? self : 0;
}
static void show_self(u32 self) {
    if (self != 0) kt_set_solid(self, TRUE);
}
// With KT_WALK_TEST set, says what each enemy walks into, twice a second.
static void log_meeting(u32 hit, f32 from[3], f32 radius) {
    static s32 on = -1;
    static s32 last[KZ_ACTORS];
    s32 slot;

    if (on < 0) on = getenv("KT_WALK_TEST") != NULL;
    if (!on || hit == 0 || s_now == NULL) return;
    slot = slot_of(s_now);
    if (s_time - last[slot] >= 0 && s_time - last[slot] < 15) return;
    last[slot] = s_time;
    fprintf(stderr, "[walk] %d kind 0x%X at %.0f %.0f %.0f reach %.0f meets %s\n", slot,
            s_now->actor_info->actorId, from[0], from[1], from[2], radius,
            kt_word(0x8012AAC4) != 0 ? "the map" : "an object");
}

BKCollisionTriangle *func_80320B98(f32 from[3], f32 to[3], f32 normal[3], u32 filter) {
    u32 self = hide_self();
    u32 hit = CALL(0x800C6A7C, kt_put(0, from), kt_put(1, to), kt_put(2, normal),
                   I(filter));
    show_self(self);
    if (hit != 0) {
        kt_take(1, to);
        kt_take(2, normal);
    }
    return triangle(hit);
}
BKCollisionTriangle *func_80320C94(f32 from[3], f32 to[3], f32 radius, f32 normal[3],
                                   s32 arg4, u32 filter) {
    u32 self = hide_self();
    u32 hit = CALL(0x800C6B78, kt_put(0, from), kt_put(1, to), F(radius),
                   kt_put(2, normal), I(arg4), I(filter));
    show_self(self);
    log_meeting(hit, from, radius);
    if (hit != 0) {
        kt_take(1, to);
        kt_take(2, normal);
    }
    return triangle(hit);
}
BKCollisionTriangle *func_80320DB0(f32 at[3], f32 radius, f32 normal[3], u32 filter) {
    u32 self = hide_self();
    u32 hit = CALL(0x800C6C94, kt_put(0, at), F(radius), kt_put(2, normal), I(filter));
    show_self(self);
    if (hit != 0) {
        kt_take(0, at);
        kt_take(2, normal);
    }
    return triangle(hit);
}
f32 mapModel_getWaterSurfaceY(f32 at[3]) {
    return mapModel_getFloorYWithFilter(at, 0xF800FF0F);
}
BKModel *mapModel_getModel(s32 arg0) { return NULL; }
s32 model_func_8033F3E8(BKModel *model, f32 at[3], s32 a, s32 b) { return -1; }
// Whether a spot is inside a numbered box of the map's model. Those boxes are not
// kept when a map is converted.
bool func_80309D58(f32 at[3], s32 box) { return TRUE; }
Struct70s *func_8034C630(s32 triangle) { return NULL; }
s32 func_8034E698(Struct73s *arg0) { return 0; }

// --- the player -------------------------------------------------------------------

ActorMarker *baMarker_get(void) { return PLAYER_MARKER; }
void playerPosition_get(f32 at[3]) {
    f32 yaw;
    kt_player(at, &yaw);
}
void player_getPosition(f32 at[3]) { playerPosition_get(at); }
f32 player_getYaw(void) {
    f32 at[3];
    f32 yaw;
    kt_player(at, &yaw);
    return yaw;
}
// The middle of the player's body.
void baModel_getPosition(f32 at[3]) {
    playerPosition_get(at);
    at[1] += 50.0f;
}
void baModel_802924E8(f32 at[3]) { baModel_getPosition(at); }
void baModel_8029223C(f32 at[3]) { baModel_getPosition(at); }
void baModel_80292260(f32 at[3]) { baModel_getPosition(at); }
f32 func_8028E924(f32 at[3], s32 arg1) {
    baModel_getPosition(at);
    return 0.0f;
}
u32 player_getTransformation(void) {
    u32 form = kt_player_form();
    return form == 0 ? TRANSFORM_1_BANJO : form;
}
enum transformation_e bsStoredState_getTransformation(void) { return player_getTransformation(); }
enum bswatergroup_e player_getWaterState(void) {
    return kt_player_in_water() ? BSWATERGROUP_1_SURFACE : BSWATERGROUP_0_NONE;
}
bool player_isSwimming(void) { return kt_player_in_water(); }
bool player_isDead(void) { return kt_player_health() <= 0; }
bool player_isInFirstPersonView(void) { return FALSE; }
// Tooie's numbers for the talon trot, with or without shoes.
static bool kz_trots(s32 state) {
    static const u8 trots[] = {0x08, 0x14, 0x15, 0x16, 0x17, 0x45, 0x71,
                               0x79, 0x7B, 0x95, 0x9A, 0x9C};
    s32 i;
    if (player_getTransformation() != TRANSFORM_1_BANJO) return FALSE;
    for (i = 0; i < ARRLEN(trots); i++) {
        if (trots[i] == state) return TRUE;
    }
    return FALSE;
}
enum bsgroup_e player_movementGroup(void) {
    s32 state = kt_player_state();
    if (kz_race_map() && kt_ride() == KT_RIDE_WALRUS) return BSGROUP_C_WALRUS_SLED;
    if (kz_race_map() && kz_trots(state)) {
        return kt_player_shoes() == 3 ? BSGROUP_6_TURBO_TALON_TRAINERS : BSGROUP_8_TROT;
    }
    return state >= BS_1A_WONDERWING_ENTER && state <= BS_1E_WONDERWING_EXIT
               ? BSGROUP_3_WONDERWING
               : BSGROUP_0_NONE;
}
bool func_8028F098(void) { return TRUE; }
bool func_8028F1E0(void) { return TRUE; }
s32 baiFrame_getState(void) { return 0; }
int func_8028EC04(void) { return 0; }
bool func_8028F25C(void) { return FALSE; }
bool func_8028FB48(u32 mask) { return kt_player_stands(); }
// These take the player's control away for a moment, for being thrown, squashed
// or stung. Tooie hurts the player by itself on contact with most of them; the
// rest hurt from here, and so does an explosion, which reaches further.
#define HURT_BY_EXPLOSION 5
bool func_8028F55C(s32 arg0, ActorMarker *marker) {
    if (arg0 != HURT_BY_EXPLOSION && marker_hurts(marker->id)) return TRUE;
    if (!player_isDead() && player_movementGroup() != BSGROUP_3_WONDERWING) {
        kt_hurt_player();
    }
    return TRUE;
}
bool func_8028F428(s32 arg0, ActorMarker *marker) { return func_8028F55C(arg0, marker); }
bool player_checkHazardInterrupt(s32 arg0) { return TRUE; }
void player_setClimbParams(f32 bottom[3], f32 top[3], f32 radius, u32 arg3) {}
void player_stateTimer_set(enum state_timer_e timer, f32 value) {
    if (kz_race_map()) kt_player_timer(timer, value);
}
void item_dec(enum item_e item) {}
bool maCastle_hasBanjoKazooieCodeBeenEntered(void) { return FALSE; }

// --- flags and places ----------------------------------------------------------------

bool volatileFlag_get(enum volatile_flags_e i) { return kt_flag(KT_FLAG_VOLATILE + i); }
void volatileFlag_set(enum volatile_flags_e i, bool value) {
    kt_set_flag(KT_FLAG_VOLATILE + i, value);
}
bool fileProgressFlag_get(enum file_progress_e i) {
    return kt_flag(KT_FLAG_PROGRESS + i);
}
void fileProgressFlag_set(enum file_progress_e i, bool value) {
    kt_set_flag(KT_FLAG_PROGRESS + i, value);
}
s32 levelSpecificFlags_get(s32 i) { return kt_flag(KT_FLAG_LEVEL + i); }
void levelSpecificFlags_set(s32 i, s32 value) { kt_set_flag(KT_FLAG_LEVEL + i, value); }
u32 jiggyscore_isCollected(enum jiggy_e id) { return kt_flag(KT_FLAG_JIGGY + id); }
int jiggyscore_isSpawned(enum jiggy_e id) { return kt_jiggy_there(id); }
void jiggy_spawn(enum jiggy_e id, f32 at[3]) { kt_give_jiggy(id, at); }
void func_80333270(enum jiggy_e id, f32 at[3], void (*method)(Actor *, ActorMarker *),
                   ActorMarker *other) {
    kt_give_jiggy(id, at);
}
ActorMarker *func_8032B16C(enum jiggy_e id) { return NULL; }
void func_802CA1CC(enum honeycomb_e id) { kt_next_honeycomb(id); }
enum map_e gsworld_getMap(void) { return kt_map(); }
s32 getGameMode(void) { return GAME_MODE_3_NORMAL; }
f32 time_getDelta(void) { return 1.0f / 30.0f; }
s32 globalTimer_getTime(void) { return s_time; }

// --- camera ----------------------------------------------------------------------------

void viewport_getPosition_vec3f(f32 at[3]) {
    if (!kz_view_position(at)) kt_camera(at);
}
void viewport_getLookVector(f32 at[3]) {
    f32 camera[3], player[3];
    viewport_getPosition_vec3f(camera);
    playerPosition_get(player);
    ml_vec3f_diff_copy(at, player, camera);
    ml_vec3f_normalize(at);
}
void func_802BE720(void) {}
void func_802D6114(void) {}
void ncStaticCamera_setPositionAndRotation(f32 at[3], f32 rotation[3]) {}
void gcStaticCamera_activate(s32 node) {}

// --- dialogue ----------------------------------------------------------------------------

typedef struct {
    ActorMarker *caller;
    void (*after)(ActorMarker *, enum asset_e, s32);
    void (*during)(ActorMarker *, enum asset_e, s32);
} Talk;
#define KZ_TALKS 16
static Talk s_talks[KZ_TALKS];
static s32 s_talk;

bool gcdialog_showDialog(s32 text, s32 mask, f32 *at, ActorMarker *marker,
                         void (*callback)(ActorMarker *, enum asset_e, s32),
                         void (*other)(ActorMarker *, enum asset_e, s32)) {
    s_talk = (s_talk + 1) % KZ_TALKS;
    s_talks[s_talk].caller = marker;
    s_talks[s_talk].after = callback;
    s_talks[s_talk].during = other;
    if (kt_say(text, mask, at, marker != NULL ? tooie_marker(marker) : 0, s_talk)) return TRUE;
    kz_race_refused(text, mask, at, marker, callback, other);
    return FALSE;
}
int gcdialog_hasCurrentTextId(void) { return kt_text_shown() >= 0; }
enum asset_e gcdialog_getCurrentTextId(void) { return kt_text_shown(); }
bool func_803115C4(s32 text) { return FALSE; }

void kz_talk_ended(int token, int text, int answer) {
    Talk talk;
    if (token < 0 || token >= KZ_TALKS) return;
    talk = s_talks[token];
    memset(&s_talks[token], 0, sizeof(Talk));
    if (talk.after != NULL) talk.after(talk.caller, text, answer);
}

void kz_talk_trigger(int token, int text, int number) {
    Talk talk;
    if (token < 0 || token >= KZ_TALKS) return;
    talk = s_talks[token];
    if (talk.during != NULL) talk.during(talk.caller, text, number);
}

// --- sound ---------------------------------------------------------------------------------

u8 sfxsource_createSfxsourceAndReturnIndex(void) { return CALL(0x800C2E04, 0); }
void sfxsource_freeSfxsourceByIndex(u8 i) { CALL(0x800C2FDC, i); }
void sfxsource_setSfxId(u8 i, enum sfx_e id) { CALL(0x800C301C, i, I(kt_sound(id))); }
void sfxsource_setSampleRate(u8 i, s32 rate) { CALL(0x800C3058, i, I(rate)); }
void sfxsource_playSfxAtVolume(u8 i, f32 volume) { CALL(0x800C31DC, i, F(volume)); }
void func_8030DBFC(u8 i, f32 a, f32 b, f32 c) { CALL(0x800C3224, i, F(a), F(b), F(c)); }
void sfxSource_setunk43_7ByIndex(u8 i, int value) { CALL(0x800C330C, i, I(value)); }
void func_8030DD90(u8 i, s32 value) { CALL(0x800C3418, i, I(value)); }
void sfxsource_set_fade_distances(u8 i, f32 near, f32 far) {
    CALL(0x800C3584, i, F(near), F(far));
}
void sfxsource_set_position(u8 i, f32 at[3]) { CALL(0x800C35E8, i, kt_put(0, at)); }
f32 func_8030E200(u8 i) { return CALLF(0x800C395C, i); }
void sfxSource_func_8030E2C4(u8 i) { CALL(0x800C3BDC, i); }
void sfxSource_triggerCallbackByIndex(u8 i) { CALL(0x800C3CE8, i); }
int func_8030E3FC(u8 i) { return CALL(0x800C3D78, i); }
void sfxsource_playHighPriority(enum sfx_e id) { CALL(0x800C3E88, I(kt_sound(id))); }
void func_8030E6D4(enum sfx_e id) { CALL(0x800C3EB8, I(kt_sound(id))); }
void gcsfx_playAtSampleRate(enum sfx_e id, s32 rate) {
    CALL(0x800C3EE4, I(kt_sound(id)), I(rate));
}
void func_8030E58C(enum sfx_e id, f32 pitch) {
    CALL(0x800C3F14, I(kt_sound(id)), F(pitch));
}
void gcsfx_playWithPitch(enum sfx_e id, f32 pitch, s32 rate) {
    CALL(0x800C3FC0, I(kt_sound(id)), F(pitch), I(rate));
}
void func_8030E760(enum sfx_e id, f32 pitch, s32 rate) {
    CALL(0x800C3FF0, I(kt_sound(id)), F(pitch), I(rate));
}
void func_8030E878(enum sfx_e id, f32 pitch, u32 rate, f32 at[3], f32 near, f32 far) {
    CALL(0x800C4244, I(kt_sound(id)), F(pitch), rate, kt_put(0, at), F(near), F(far));
}
void func_8030E9C4(enum sfx_e id, f32 pitch, u32 rate, f32 at[3], f32 near, f32 far) {
    CALL(0x800C4208, I(kt_sound(id)), F(pitch), rate, kt_put(0, at), F(near), F(far));
}
u8 func_8030ED2C(enum sfx_e id, s32 arg1) {
    return CALL(0x800C429C, I(kt_sound(id)), I(arg1));
}
// These two keep several values in one number: see the macros of the same names.
void func_8030E624(u32 packed) {
    gcsfx_playWithPitch(packed & 0x7FF, ((packed >> 21) & 0x7FF) / 1023.0f,
                        (packed >> 6) & 0x7FE0);
}
void sfx_playFadeShorthand(u32 packed, f32 at[3], u32 distances) {
    func_8030E878(packed & 0x7FF, ((packed >> 21) & 0x7FF) / 1023.0f,
                  (packed >> 6) & 0x7FE0, at, distances & 0xFFFF, distances >> 16);
}

void coMusicPlayer_playMusic(enum comusic_e track, s32 volume) { kt_tune(track, volume); }
void func_8025A7DC(enum comusic_e track) { kt_tune(track, -2); }
void func_8025AABC(enum comusic_e track) { kt_tune(track, -2); }
bool comusic_isTrackQueued(enum comusic_e track) { return kt_tune_playing(track); }
void comusic_8025AB44(enum comusic_e track, s32 volume, s32 step) {
    kt_fade_tune(track, volume, step);
}
void func_8025A58C(s32 volume, s32 step) { // the room's music, quieter
    if (kz_race_map()) kt_room_volume(volume, step);
}
void func_8025AE50(s32 arg0, f32 time) {}
void midichannel_incOrDecCounter(bool more) {}

// --- particles --------------------------------------------------------------------------------

// Tooie's emitters are Kazooie's, one function for each, with whole numbers
// where Kazooie has floats for speeds and distances.
#define EMITTER(this) ((u32)(uintptr_t)(this))
static ParticleEmitter *emitter(u32 at) { return (ParticleEmitter *)(uintptr_t)at; }

ParticleEmitter *partEmitMgr_newEmitter(u32 count) {
    return emitter(CALL(0x800B53A4, count));
}
// Kazooie keeps a few emitters for good and uses them again and again.
ParticleEmitter *pem_getEmitterByIndex(u8 index) { return partEmitMgr_newEmitter(16); }
ParticleEmitter *particleEmitter_new(u32 count) {
    ParticleEmitter *this = partEmitMgr_newEmitter(count);
    CALL(0x800B5534, EMITTER(this));
    return this;
}
void particleEmitter_free(ParticleEmitter *this) { CALL(0x800B553C, EMITTER(this)); }
void particleEmitter_update(ParticleEmitter *this) {} // Tooie does
void particleEmitter_draw(ParticleEmitter *this, Gfx **g, Mtx **m, Vtx **v) {}
bool dustEmitter_isActive(s32 index) { return FALSE; }
void fxRipple_802F3554(s32 arg0, f32 at[3]) {}

void particleEmitter_emitN(ParticleEmitter *this, int n) {
    // Its picture or model is in the second half word. Without one the game would
    // read address 0 when it draws them.
    if ((kt_word(EMITTER(this)) & 0xFFFF) == 0) return;
    CALL(0x800BA22C, EMITTER(this), I(n));
}
bool particleEmitter_isDone(ParticleEmitter *this) {
    return CALL(0x800BA28C, EMITTER(this));
}
// Kazooie asks for up to the sixth picture of a sprite with only one (the snores),
// and puts it right at the particle's first step. Tooie draws it before that, and
// what it finds past the last picture is no drawing at all.
static void particle_frames_fit(ParticleEmitter *this) {
    const s32 pictures = (s32)(kt_word(EMITTER(this) + 0x8) & 0xFF); // 0 for models
    const u32 range = kt_word(EMITTER(this) + 0x84);
    const s32 first = (s16)(range >> 16);
    const s32 last = (s16)(range & 0xFFFF);
    if (pictures == 0 || (first < pictures && last <= pictures)) return;
    CALL(0x800BA5B0, EMITTER(this), I(MIN(first, pictures - 1)), I(MIN(last, pictures - 1)));
}
void particleEmitter_setSprite(ParticleEmitter *this, enum asset_e id) {
    CALL(0x800BA3FC, EMITTER(this), kt_asset(id));
    particle_frames_fit(this);
}
void particleEmitter_setModel(ParticleEmitter *this, enum asset_e id) {
    CALL(0x800BA670, EMITTER(this), kt_asset(id));
}
#define SIX(name, address)                                                     \
    void name(ParticleEmitter *this, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f) \
    {                                                                          \
        CALL(address, EMITTER(this), I(a), I(b), I(c), I(d), I(e), I(f));      \
    }
#define TWO(name, address)                                                     \
    void name(ParticleEmitter *this, f32 a, f32 b) {                           \
        CALL(address, EMITTER(this), F(a), F(b));                              \
    }
SIX(particleEmitter_setAccelerationRange, 0x800BA450)
SIX(particleEmitter_setSpawnPositionRange, 0x800BA6B0)
SIX(particleEmitter_setAngularVelocityRange, 0x800BA834)
SIX(particleEmitter_setParticleVelocityRange, 0x800BA930)
TWO(particleEmitter_func_802EFA20, 0x800BA554)
TWO(particleEmitter_setFade, 0x800BA594)
TWO(particleEmitter_setParticleFramerateRange, 0x800BA5BC)
TWO(particleEmitter_setStartingScaleRange, 0x800BA7C4)
TWO(particleEmitter_setFinalScaleRange, 0x800BA7FC)
TWO(particleEmitter_setSpawnIntervalRange, 0x800BA894)
TWO(particleEmitter_setParticleLifeTimeRange, 0x800BA8F8)
void particleEmitter_setAlpha(ParticleEmitter *this, s32 alpha) {
    CALL(0x800BA4B0, EMITTER(this), I(alpha));
}
void particleEmitter_setSfx(ParticleEmitter *this, enum sfx_e id, s32 volume) {
    CALL(0x800BA4B8, EMITTER(this), I(kt_sound(id)), I(volume));
}
void particleEmitter_func_802EF9F8(ParticleEmitter *this, f32 value) {
    CALL(0x800BA4C4, EMITTER(this), F(value));
}
void particleEmitter_func_802EFA18(ParticleEmitter *this, s32 value) {
    CALL(0x800BA54C, EMITTER(this), I(value));
}
void func_802EFA34(ParticleEmitter *this, f32 value) {
    CALL(0x800BA568, EMITTER(this), F(value));
}
void particleEmitter_setDrawMode(ParticleEmitter *this, s32 mode) {
    CALL(0x800BA5A8, EMITTER(this), I(mode));
}
void particleEmitter_setStartingFrameRange(ParticleEmitter *this, s32 a, s32 b) {
    CALL(0x800BA5B0, EMITTER(this), I(a), I(b));
    particle_frames_fit(this);
}
void particleEmitter_setPosition(ParticleEmitter *this, f32 at[3]) {
    CALL(0x800BA75C, EMITTER(this), kt_put(0, at));
}
void particleEmitter_setRGB(ParticleEmitter *this, s32 colour[3]) {
    // Tooie takes a byte for each, where Kazooie has a word.
    const u32 bytes[3] = {(u32)(colour[0] & 0xFF) << 24 | (u32)(colour[1] & 0xFF) << 16 |
                          (u32)(colour[2] & 0xFF) << 8};
    CALL(0x800BAB60, EMITTER(this), kt_put(0, bytes));
}
void particleEmitter_setSpawnInterval(ParticleEmitter *this, f32 seconds) {
    CALL(0x800BABA0, EMITTER(this), F(seconds));
}
void particleEmitter_setScaleAndLifetimeRanges(ParticleEmitter *this,
                                               ParticleScaleAndLifetimeRanges *s) {
    particleEmitter_setStartingScaleRange(this, s->unk0[0], s->unk0[1]);
    if (-1.0f != s->unk8[0]) {
        particleEmitter_setFinalScaleRange(this, s->unk8[0], s->unk8[1]);
    }
    particleEmitter_setSpawnIntervalRange(this, s->unk10[0], s->unk10[1]);
    particleEmitter_setParticleLifeTimeRange(this, s->unk18[0], s->unk18[1]);
    particleEmitter_setFade(this, s->unk20, s->unk24);
}
// Callbacks are functions of ours, which Tooie can't call.
void particleEmitter_setParticleCallback(ParticleEmitter *this,
                                         void (*fn)(ParticleEmitter *, f32[3])) {}
void particleEmitter_func_802EFA78(ParticleEmitter *this, s32 value) {}
void func_802EFA04(ParticleEmitter *this, f32 value) {}
void func_802EFAB0(ParticleEmitter *this, s32 a, f32 b) {}
void func_802EFF50(ParticleEmitter *this, f32 value) {}
void func_802EFF5C(ParticleEmitter *this, f32 a, f32 b, f32 c) {
    CALL(0x800BAAE4, EMITTER(this), F(a), F(b), F(c));
}
void func_802EFF7C(ParticleEmitter *this, f32 a, f32 b, f32 c) {
    CALL(0x800BAB1C, EMITTER(this), F(a), F(b), F(c));
}
void func_802EFF9C(ParticleEmitter *this, f32 value) {
    CALL(0x800BAB54, EMITTER(this), F(value));
}
void commonParticle_add(s32 marker, s32 arg1, FuncUnk40 arg2) {}
int commonParticle_new(enum common_particle_e id, int arg1) { return -1; }

// --- small things ---------------------------------------------------------------------------------

// Kazooie looks this up in a table of 10,000 steps.
f32 ml_acosf(f32 x) {
    f32 size = x >= 0 ? x : -x;
    return asinf(size > 1.0f ? 1.0f : size) * 180.0f / (f32)M_PI;
}
