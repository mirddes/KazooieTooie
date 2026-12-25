#ifndef KAZOOIE_ENEMIES_BRIDGE_H
#define KAZOOIE_ENEMIES_BRIDGE_H
// What Kazooie's enemy code (C, on this side: shim.c) and Tooie's game (C++, on
// the other: bridge.cpp) need from each other. Addresses are Tooie's.
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// --- Tooie, for Kazooie's code. Only while one of the kz_ functions below runs.

// Calls one of Tooie's functions. Floats go in as their bits.
uint32_t kt_call(uint32_t address, int count, const uint32_t* arguments);
float kt_callf(uint32_t address, int count, const uint32_t* arguments);
uint32_t kt_word(uint32_t address);
// Three words of Tooie's memory, for functions that take a vector. slot is 0 to 5.
uint32_t kt_put(int slot, const void* three_words);
void kt_take(int slot, void* three_words);

// Room for Kazooie's own objects, below 2 GB: its code keeps pointers in 32 bits.
void* kt_low_memory(uint32_t size);

uint32_t kt_asset(uint32_t kazooie_asset); // Tooie's number for it, or 0
int kt_sound(int kazooie_sound);
void kt_tune(int track, int volume); // volume -1 as written, -2 stops it
void kt_fade_tune(int track, int volume, int step);
int kt_tune_playing(int track);
int kt_flag(uint32_t flag); // kinds of flag: KT_FLAG_ + number
void kt_set_flag(uint32_t flag, int value);
#define KT_FLAG_PROGRESS 0x1000
#define KT_FLAG_JIGGY 0x1200
#define KT_FLAG_VOLATILE 0x1800
#define KT_FLAG_LEVEL 0x1900
uint32_t kt_map(void); // Kazooie's number, or 0
int kt_level(void);
// This kind failed, and only stands there from now on.
void kt_broken(uint32_t kazooie_id);
uint32_t kt_player_form(void);
void kt_player(float position[3], float* yaw);
void kt_camera(float position[3]);
int kt_player_hitbox(uint32_t marker);
int kt_player_in_water(void);
int kt_player_stands(void);
uint32_t kt_player_floor(void); // the flags of what is under the player, as Kazooie's
int kt_player_state(void);
int kt_player_state_group(void);
int kt_player_health(void);
void kt_hurt_player(void); // one honeycomb, and knocked back
void kt_say_once(int progress_flag); // Kazooie's first-time message for it
// Says something. `token` comes back in kz_talk_ended. 0 if someone else talks.
int kt_say(int text, int mask, const float* position, uint32_t marker, int token);
int kt_text_shown(void); // Kazooie's number, or -1
int kt_give_jiggy(int number, const float position[3]); // 0 if it's collected
int kt_jiggy_there(int number);

// Makes one of Tooie's objects for Kazooie's object `kazooie_id`. Returns its
// marker, which stays where it is as long as the object lives, or 0.
uint32_t kt_spawn(uint32_t kazooie_id, const float position[3], int yaw);
void kt_number(uint32_t marker, int number); // ours for that object
void kt_remove(uint32_t marker);
typedef struct {
    float position[3];
    float pitch, yaw, roll;
    float scale;
    uint8_t alpha;
    uint8_t depth_mode;
    uint8_t solid;
    uint8_t touches; // KT_TOUCH_
    uint32_t animation; // Kazooie's asset, 0 for none
    uint8_t new_animation; // it starts from a pose half way to the last one
    float blend_seconds;
    float progress; // 0 to 1
} KtObject;
enum { KT_TOUCH_NONE, KT_TOUCH_PLAIN, KT_TOUCH_HURTS };
void kt_show(uint32_t marker, const KtObject* object);
// The same for an object that this side only moves. 0 if it is gone.
int kt_move(uint32_t marker, uint32_t kazooie_id, const float position[3], float yaw);
int kt_is_drawn(uint32_t marker);
int kt_set_solid(uint32_t marker, int solid); // returns what it was
// From the middle of a model to its furthest point, unscaled, or 0.
int kt_model_size(uint32_t kazooie_asset, float middle[3]);
int kt_reference_point(uint32_t marker, int index, float at[3]);
// While kz_draw runs.
void kt_draw_self(const float position[3], const float rotation[3], float scale);
int kt_draw_model(uint32_t kazooie_asset, const float position[3],
                  const float rotation[3], float scale);

// --- Kazooie's enemies, for the game.

typedef struct {
    uint16_t id, marker, model;
    uint16_t draw_distance;
    uint16_t first_animation; // an animation the model can do, 0 for none
    float shadow;
    uint32_t flags; // Kazooie's ACTOR_FLAG_s
    uint8_t hurts;  // to touch
    const char* name; // the file its code is in
} KzKind;
int kz_kind_count(void);
void kz_kind(int index, KzKind* kind);
int kz_start(void); // 0 if there's no memory for it

// A place marked in the layout.
void kz_forget_areas(void);
void kz_area(int category, int id, const int position[3], int radius, int next,
             int flag);
void kz_areas_done(void);

// An object of Tooie's that the layout made. Returns our number for it, 0 if none.
int kz_attach(uint32_t kazooie_id, uint32_t marker, const float position[3],
              int yaw, int radius, float scale);
void kz_detach(int number); // Tooie's object is gone
int kz_next(int number);    // our numbers one after the other, from 0, back to 0
void kz_new_map(void);      // the last map's objects are all gone
void kz_hazards_step(void);
void kz_hazards_new_map(void);
void kz_step(void);         // a thirtieth of a second
void kz_show_all(void);     // tells Tooie where everything is now
void kz_draw(int number);
enum { KZ_TOUCHED, KZ_HIT };
void kz_contact(int number, int kind, int hitbox); // hitbox: 0 none, -1 an egg
void kz_talk_ended(int token, int text, int answer);

#ifdef __cplusplus
}
#endif
#endif
