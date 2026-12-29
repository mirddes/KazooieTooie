#ifndef KAZOOIE_ENEMIES_EYRIE_STATE_H
#define KAZOOIE_ENEMIES_EYRIE_STATE_H
// Click Clock Wood's eagle and caterpillars: what their two halves share, the eagle
// (eyrie_shim.c) and the caterpillars (../../kazooie_objects/caterpillars.cpp).
//
// Level flags: unsaved, and forgotten when the player leaves the world, as Kazooie
// forgets the same things then. Numbers have their lowest bit first.
#define KZ_CATERPILLAR 0x2A2 // Kazooie's object
#define KZ_CATERPILLARS_HELD 0xA0
#define KZ_CATERPILLARS_HELD_BITS 5
#define KZ_EATEN_IN_SUMMER 0xA5
#define KZ_EATEN_IN_SUMMER_BITS 3
#define KZ_EATEN_IN_AUTUMN 0xA8
#define KZ_EATEN_IN_AUTUMN_BITS 4
#define KZ_CATERPILLARS_TAKEN 0xAC // whether the list of those is this visit's
#define KZ_EYRIE_JIGGY_DROPPED 0xAD

#ifdef __cplusplus
extern "C" {
#endif
// Where a caterpillar that is thrown to the eagle should go: into his beak.
void kz_eyrie_beak(float at[3]);
// Whether `at` is in the same marked part of the map as `home`, if that is in one.
int kz_eyrie_same_area(const float home[3], const float at[3]);
// Whether the camera shows the eagle now, from one of the layout's places.
int kz_eyrie_on_camera(void);
#ifdef __cplusplus
}
#endif
#endif
