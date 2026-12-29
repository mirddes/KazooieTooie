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
#define KT_FLAG_HONEYCOMB 0x1280
#define KT_FLAG_VOLATILE 0x1800
#define KT_FLAG_LEVEL 0x1900
uint32_t kt_map(void); // Kazooie's number, or 0
int kt_level(void);
// This kind failed, and only stands there from now on.
void kt_broken(uint32_t kazooie_id);
uint32_t kt_player_form(void);
void kt_player(float position[3], float* yaw);
void kt_camera(float position[3]);
void kt_camera_angles(float angles[3]); // pitch, yaw, roll
// Half the height of what it sees, at a distance of 1, and how near that begins.
int kt_camera_lens(float* half_height, float* front);
int kt_entrance(void); // the one the player came in by
int kt_player_hitbox(uint32_t marker);
int kt_player_in_water(void);
int kt_player_stands(void);
uint32_t kt_player_floor(void); // the flags of what is under the player, as Kazooie's
int kt_player_state(void);
int kt_player_state_group(void);
int kt_player_health(void);
void kt_hurt_player(void); // one honeycomb, and knocked back
void kt_beat_player(void); // the last one
int kt_player_mouth(float position[3]); // the crocodile's, as last drawn
int kt_croc_bites(void); // or chews, which bites as well
int kt_croc_chews(void);
void kt_croc_eat(int wrong); // chews from now on, and spits it out if it was wrong
void kt_say_once(int progress_flag); // Kazooie's first-time message for it
// Says something. `token` comes back in kz_talk_ended. 0 if someone else talks.
int kt_say(int text, int mask, const float* position, uint32_t marker, int token);
int kt_text_shown(void); // Kazooie's number, or -1
// How the text on screen goes on by itself: as func_80310A5C of core2/gc/dialog.c.
void kt_text_speed(int letters, int pause, int end_pause);
int kt_sound_goes_on(int kazooie_sound);
int kt_music_marker(int marker); // whether the room's music has passed it
void kt_log_wait(uint32_t kazooie_id, int marker, int begins, float seconds);
void kt_music_channels(int mask, float seconds);
void kt_quiet_music(int quiet, int step);
// For the lessons (teacher_shim.c). Hold and release go in pairs.
void kt_hold_player(int held);
void kt_face_player(const float at[3]);
void kt_move_player(const float at[3]);
int kt_button_held(int button); // A, B, C left, down, up, right from 0
void kt_give_item(uint32_t kazooie_item, int count);
void kt_fill_health(void);
int kt_most_health(void);
uint32_t kt_used_moves(void);
// In a randomized file a lesson gives something else than its move: the number to ask
// Tooie about to know whether the lesson for `move` has been used, and using it. The
// second returns 0 if the move is to be taught as usual.
uint32_t kt_lesson(uint32_t move);
int kt_lesson_used(uint32_t move);
void kt_set_used_moves(uint32_t moves);
void kt_vile_life(void); // an extra life for the score in Mr. Vile's game, once in a file
int kt_begun_in_kazooie(void); // the file
int kt_bottles_dead(void);
int kt_give_jiggy(int number, const float position[3]); // 0 if it's collected
int kt_jiggy_there(int number);
// For Freezeezy Peak's race (race.c).
enum { KT_RIDE_NONE, KT_RIDE_WALRUS, KT_RIDE_BANJO, KT_RIDE_LOST };
int kt_ride(void);
void kt_start_ride(int ride); // KT_RIDE_NONE to get off
void kt_turn_player(const float angles[3]); // pitch, yaw, roll
int kt_player_shoes(void); // 3 for the turbo trainers
void kt_player_timer(int timer, float seconds);
int kt_camera_area(int number); // whether that part of the map has its own camera
void kt_set_camera_area(int number, int on);
void kt_tune_tempo(int track, int microseconds_per_beat);
void kt_room_volume(int volume, int step); // -1 for the usual volume
void kt_go_to_map(int map, int entrance);

// Moves a mesh of the map's own model up from where the model has it.
void kt_raise_map_mesh(uint32_t mesh, float height);
// Which empty honeycomb is the next to be made where the level places none.
void kt_next_honeycomb(int number);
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
enum { KT_TOUCH_NONE, KT_TOUCH_PLAIN, KT_TOUCH_HURTS, KT_TOUCH_ALWAYS_HURTS };
void kt_show(uint32_t marker, const KtObject* object);
// The same for an object that this side only moves. 0 if it is gone.
int kt_move(uint32_t marker, uint32_t kazooie_id, const float position[3], float yaw);
int kt_is_drawn(uint32_t marker);
int kt_set_solid(uint32_t marker, int solid); // returns what it was
// From the middle of a model to its furthest point, unscaled, or 0.
int kt_model_size(uint32_t kazooie_asset, float middle[3]);
int kt_reference_point(uint32_t marker, int index, float at[3]);
// While kz_draw runs.
// `alpha` is what the drawing code asked for, or -1. It counts only while the
// object isn't fading itself.
void kt_draw_self(const float position[3], const float rotation[3], float scale,
                  int alpha);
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
// Every place in the layout, for the paths that objects and cameras follow: the
// five words of its record. Before any object of that map.
void kz_forget_nodes(void);
void kz_node(const uint32_t words[5]);
void kz_nodes_done(void);
// Kazooie's numbered points in the middle of a conversation.
void kz_talk_trigger(int token, int text, int number);
// The layout's camera that a script has turned on, or -1.
int kz_question_waits(void); // Bottles has asked, and waits for A or B
int kz_still_camera(void);
// A camera that stands anywhere (vile_shim.c). 0 if there is none.
int kz_placed_camera(float position[3], float angles[3]);
// The counters of Mr. Vile's game, on Kazooie's screen of 292 by 216.
enum { KZ_VILE_TIME, KZ_VILE_PLAYER, KZ_VILE_VILE, KZ_VILE_COUNTERS };
typedef struct {
    int shown;
    int value;
    int frame; // of its picture
    float y;   // of its middle, from the top
} KzVileCounter;
void kz_vile_counters(KzVileCounter counters[KZ_VILE_COUNTERS]);
// The view of a cutscene. 0 if none has the camera.
int kz_camera(float position[3], float angles[3]);
void kz_tint(float colour[3]); // of the room, 255 for none
int kz_map_flag(int flag); // Kazooie's mapSpecificFlags

// An object of Tooie's that the layout made. Returns our number for it, 0 if none.
int kz_attach(uint32_t kazooie_id, uint32_t marker, const float position[3],
              int yaw, int radius, float scale, int path_number);
void kz_detach(int number); // Tooie's object is gone
int kz_next(int number);    // our numbers one after the other, from 0, back to 0
void kz_new_map(void);      // the last map's objects are all gone
// After it, when the map is Tooie's Spiral Mountain. Whether Bottles' lessons are there.
void kz_guests_arrive(int lessons);
// Whether Tooie's molehill at that lesson of Bottles' leaves the talking to him.
int kz_hill_waits(int lesson);
void kz_hazards_step(void);
void kz_hazards_new_map(void);
void kz_sand_steam_forget(void);
void kz_sand_steam_place(const uint32_t words[5]); // the five words of a record
void kz_sand_steam_step(void);
void kz_race_forget(void);
void kz_race_place(const uint32_t words[5]);
void kz_race_new_map(void);
void kz_race_step(void);
void kz_step(void);         // a thirtieth of a second
void kz_show_all(void);     // tells Tooie where everything is now
void kz_draw(int number);
enum { KZ_TOUCHED, KZ_HIT };
void kz_contact(int number, int kind, int hitbox); // hitbox: 0 none, -1 an egg
int kz_takes_eggs(uint32_t marker); // whether an egg does anything to it now
void kz_talk_ended(int token, int text, int answer);

#ifdef __cplusplus
}
#endif
#endif
