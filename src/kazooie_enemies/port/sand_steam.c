// The steam off the hot sand in Gobi's Valley. From GV/code_3BB0.c of the
// Banjo-Kazooie decompilation (CC0). Kazooie has an object (0x37C) at each place, with
// nothing to see or touch. Here the places do without: Tooie only has room for 200
// objects, and there are 22 of these.
#include "shim.h"
#include "functions.h"
#include "bridge.h"

#define STEAM_PLACE 0x37C
#define OBJECT_CATEGORY 6
#define STEAMS 6       // the radius of the record; the memory game's two have 4
#define OVER_WATER 1   // the yaw of those in the moat that the pyramid's Jiggy fills
#define NEAR 2000      // to the player, as in Kazooie's ActorInfo
#define CHANCE 0.2f    // of a puff, 30 times a second
#define MOST_PLACES 32 // Kazooie has 22

typedef struct {
    f32 at[3];
    bool over_water;
} Place;
static Place s_places[MOST_PLACES];
static s32 s_count;

void kz_sand_steam_forget(void) { s_count = 0; }

// The five words of a layout's record, as NodeProp of prop.h.
void kz_sand_steam_place(const uint32_t words[5]) {
    Place *place;
    if (words[2] >> 16 != STEAM_PLACE || (words[1] >> 1 & 0x3F) != OBJECT_CATEGORY ||
        (words[1] >> 7 & 0x1FF) != STEAMS || s_count == MOST_PLACES) {
        return;
    }
    place = &s_places[s_count++];
    place->at[0] = (s16)(words[0] >> 16);
    place->at[1] = (s16)(words[0] & 0xFFFF);
    place->at[2] = (s16)(words[1] >> 16);
    place->over_water = words[3] >> 23 == OVER_WATER;
}

static void puff(f32 at[3]) {
    static ParticleSettingsScaleAndLifetimeDrawModeEmitCount settings = {
        {{2.5f, 2.8f}, {4.0f, 5.0f}, {0.0f, 0.01f}, {2.0f, 2.5f}, 0.1f, 0.4f}, 4.0f, 1.0f};
    static s32 colour[3] = {0xFF, 0xFF, 0x9B};
    ParticleEmitter *steam = partEmitMgr_newEmitter(1);

    particleEmitter_setSprite(steam, ASSET_70D_SPRITE_SMOKE_1);
    particleEmitter_setStartingFrameRange(steam, 1, 6);
    particleEmitter_setRGB(steam, colour);
    particleEmitter_setAlpha(steam, 100);
    particleEmitter_setPosition(steam, at);
    particleEmitter_setSpawnPositionRange(steam, -700.0f, 0.0f, -700.0f, 700.0f, 0.0f, 700.0f);
    particleEmitter_setParticleVelocityRange(steam, 0.0f, 40.0f, 0.0f, 0.0f, 90.0f, 0.0f);
    func_802EFC28(steam, &settings);
}

void kz_sand_steam_step(void) {
    f32 player[3];
    s32 i;

    if (s_count == 0 || !func_8028F098() || volatileFlag_get(VOLATILE_FLAG_BF)) return;
    player_getPosition(player);
    for (i = 0; i < s_count; i++) {
        Place *place = &s_places[i];
        if (ml_distanceSquared_vec3f(place->at, player) >= NEAR * NEAR) continue;
        if (place->over_water && jiggyscore_isCollected(JIGGY_42_GV_WATER_PYRAMID)) continue;
        if (viewport_func_8024DB50(place->at, 50.0f) && randf() < CHANCE) puff(place->at);
    }
}
