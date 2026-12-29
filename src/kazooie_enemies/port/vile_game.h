#ifndef KAZOOIE_ENEMIES_VILE_GAME_H
#define KAZOOIE_ENEMIES_VILE_GAME_H
// What Mr. Vile's game (../decomp/enemies/mrvileminigame.c, mrvile.c and yumblie.c)
// has instead of the parts of Kazooie's engine that the rest of the port does
// without: its counters, a camera put anywhere, and a crocodile that eats. All of it
// is in vile_shim.c, and only those files see these names.
#include "bridge.h"

// --- of the game's own files, for each other

f32 *chMrVile_getPostion(ActorMarker *marker);
bool chMrVile_playerWithinRange(ActorMarker *marker);
bool chMrVile_isInitialIdle(ActorMarker *marker);
f32 chMrVile_mouthful(ActorMarker *marker);
void chMrVile_setStateAttackPlayer(ActorMarker *marker);
void chMrVile_setStateTalkToPlayer(ActorMarker *marker);
void chMrVile_setStatePlayMinigame(ActorMarker *marker);
void chMrVile_setStateIdleWalking(ActorMarker *marker);
void chMrVile_setStateRunFromPlayer(ActorMarker *marker);
void chMrVile_setInitialIdleStill(ActorMarker *marker);

bool chYumblie_beEaten(ActorMarker *marker);
bool chYumblie_isEdible(ActorMarker *marker);
bool chYumblie_grumbliePlace(ActorMarker *marker, f32 position[3], f32 rotation[3]);

bool chMrVileMinigame_mrVileConsumePiece(ActorMarker *marker, f32 position[3]);
bool chMrVileMinigame_findClosestPiece(ActorMarker *marker, f32 position[3], f32 yaw, f32 dst[3]);
s32 chMrVileMinigame_getPieceCount(ActorMarker *marker);
s32 chMrVileMinigame_getDialogIndex(ActorMarker *marker);
s32 chMrVileMinigame_getScoreDifference(ActorMarker *marker);
void chMrVileMinigame_newPiece(ActorMarker *game, ActorMarker *piece, f32 position[3], s32 type);
void chMrVileMinigame_removePiece(ActorMarker *game, ActorMarker *piece);

// --- vile_shim.c

Actor *vile_newGrumblie(Actor *yumblie);
void vile_newMouthful(Actor *vile);
s32 vile_rounds(void); // how far the player got in this visit to the world
void vile_setRounds(s32 rounds);

bool vile_say(s32 text, s32 mask, f32 *at, ActorMarker *marker,
              void (*after)(ActorMarker *, enum asset_e, s32),
              void (*during)(ActorMarker *, enum asset_e, s32));
#define gcdialog_showDialog vile_say

s32 vile_itemCount(enum item_e item);
void vile_setItem(enum item_e item, s32 count);
void vile_showItem(enum item_e item, s32 change);
void vile_resetItems(void);
void vile_flashItem(enum item_e item);
#define item_getCount vile_itemCount
#define item_set vile_setItem
#define item_adjustByDiffWithHud vile_showItem
#define item_empty(item) (vile_itemCount(item) == 0)
#define item_dec(item) ((void)0) // func_8028F590 takes it
#define item_inc(item) kt_vile_life() // only ever a life
#define itemPrint_reset vile_resetItems
#define func_802FDCB8 vile_flashItem

s32 vile_playerGroup(void);
void vile_playerMouth(s32 which, f32 at[3]);
void vile_eat(s32 interrupt, s32 model);
void vile_interrupt(s32 interrupt);
void vile_bitten(s32 kind, ActorMarker *by);
#define player_movementGroup vile_playerGroup
#define func_8028E9C4 vile_playerMouth
#define func_8028F6B8 vile_eat
#define func_8028F66C vile_interrupt
#define func_8028F590 vile_bitten

void vile_placeCamera(f32 at[3], f32 rotation[3]);
void vile_leaveCamera(f32 seconds);
void vile_holdPlayer(f32 seconds, s32 how);
#define ncStaticCamera_setPositionAndRotation vile_placeCamera
#define timed_exitStaticCamera vile_leaveCamera
#define func_80324E38 vile_holdPlayer

void vile_roomMusic(s32 volume, s32 step);
#define func_8025A58C vile_roomMusic

void vile_giveJiggy(enum jiggy_e id, f32 at[3]);
bool vile_jiggySpawned(enum jiggy_e id);
#define jiggy_spawn vile_giveJiggy
#define jiggyscore_isSpawned vile_jiggySpawned

#endif
