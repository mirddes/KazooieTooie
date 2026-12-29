#ifndef KAZOOIE_ENEMIES_SHIM_H
#define KAZOOIE_ENEMIES_SHIM_H
// The parts of Kazooie's engine that its enemies use and that shim.c does in
// another way. The names and types are Kazooie's.
#include <ultra64.h>
#include "functions.h"
#include "variables.h"
#include "core2/anctrl.h"
#include "core2/particle.h"
#include "core2/spawnqueue.h"
#include "animation.h"
#include "bridge.h"
#include "types.h"

#define KZ_ACTORS 256

typedef Actor *(*KzSpawn)(s32 position[3], s32 yaw, ActorInfo *info, u32 flags);
typedef struct {
    ActorInfo *info;
    KzSpawn spawn;
    const char *name;
    u32 flags;
} KzRow;
typedef struct {
    const KzRow *rows;
    s32 count;
} KzTable;
extern const KzTable kz_tables[]; // ends with a count of 0

extern ActorArray *suBaddieActorArray;
extern Actor *suLastBaddie;
extern u8 spawnQueueLength;
extern Vec3fArray *D_8036E568; // of what was drawn last
bool func_8033D410(ActorMarker *arg0, ActorMarker *arg1);
void bzero(void *at, size_t size);

s32 kz_free_slot(void);
ActorMarker *kz_new_marker(s32 slot, s32 position[3], ActorInfo *info);
void kz_made(s32 slot, s32 position[3], s32 yaw);
bool kz_has_points(ActorMarker *marker); // of its model, for itself
extern Vec3fArray kz_points[KZ_ACTORS];
extern Vec3fArray kz_shared_points;
void kz_snacker_new_map(void);
void kz_snacker_update(void);
bool kz_try(void (*work)(void *), void *with); // guard.c; false if it failed
bool kz_bundle_is_still(Actor *actor);
// sawblades.c
#define KZ_SAWBLADES 12
extern const KzRow kz_sawblade_rows[KZ_SAWBLADES];
bool kz_always_hurts(ActorMarker *marker); // to touch, also in the middle of an attack
// eyrie_shim.c
#define KZ_EYRIES 5
extern const KzRow kz_eyrie_rows[KZ_EYRIES];
void kz_eyrie_new_map(void);
void kz_eyrie_frame(void); // in every frame of Tooie's
u32 kz_tooie_marker(ActorMarker *marker);
// race.c
#define KZ_RACE_KINDS 13
extern const KzRow kz_race_rows[KZ_RACE_KINDS];
bool kz_race_map(void); // Freezeezy Peak itself
typedef void (*KzTalkFunction)(ActorMarker *, enum asset_e, s32);
// Someone else was talking. What the race waits for is said after that.
void kz_race_refused(s32 text, s32 mask, f32 *at, ActorMarker *marker, KzTalkFunction after,
                     KzTalkFunction during);
// vile_shim.c
#define KZ_VILE_ROWS 5
extern const KzRow kz_vile_rows[KZ_VILE_ROWS];
void kz_vile_step(void);
void kz_vile_new_map(void);
// cutscene_shim.c
void kz_follow_path(Actor *actor, s32 at[3], u32 number);
bool kz_view_position(f32 at[3]); // FALSE if no cutscene has the camera
void kz_cutscene_step(void);
void kz_cutscene_new_map(void);
// teacher_shim.c
void kz_teacher_step(void);
void kz_teacher_new_map(void);
// guests.c
void kz_guests_new_map(void);
void kz_guests_step(void);
void kz_guest_made(Actor *actor);
void kz_guest_stays_up(Actor *actor, const f32 before[3]);
#endif
