#ifndef __TOOIE_KAZOOIE_CHARACTER_HPP__
#define __TOOIE_KAZOOIE_CHARACTER_HPP__

#include <cstdint>

#include "game_call.hpp"

// What a talking character needs of Tooie besides its conversations. Each is
// Tooie's own function for the same job in Kazooie, found by reading its code.
namespace tooie::kazooie {

// Tooie keeps these in an object's record for the object's own use.
namespace actor {
constexpr uint32_t kOwn = 0x1C; // four bytes each, up to 0x34
constexpr uint32_t kState = 0x72;    // top six bits
constexpr uint32_t kRadius = 0x76;   // top nine bits: from the map's layout
constexpr uint32_t kFadeMode = 0x79; // bottom two bits
constexpr uint32_t kOpacity = 0x9B;
} // namespace actor

// The number the map's layout gives an object, such as which Brentilda it is.
uint32_t layout_number(uint8_t* rdram, gpr actor);

uint32_t actor_state(uint8_t* rdram, gpr actor);
void set_actor_state(Game& game, gpr actor, uint32_t state);

// Whether the animation has just passed this point, from 0 to 1.
bool animation_at(Game& game, gpr actor, float point);

// Turns towards the player, at most this many degrees each frame.
void turn_to_player(Game& game, uint8_t* rdram, recomp_context* ctx, gpr actor,
                    float degrees);

struct Place {
    float x, y, z;
};
Place player_place(Game& game, uint8_t* rdram);
Place actor_place(uint8_t* rdram, gpr actor);

// The player is standing still enough to talk, and is not busy.
bool player_can_talk(Game& game);
// B was pressed in this frame, and the player is free to talk.
bool talk_pressed(Game& game);

// Keeps the player out of a cylinder around the object.
void keep_player_out(Game& game, gpr actor, float top, float bottom,
                     float radius);

int32_t health(Game& game);
int32_t most_health(Game& game);
void heal_fully(Game& game);

int32_t opacity(uint8_t* rdram, gpr actor);
void set_opacity(uint8_t* rdram, gpr actor, int32_t opacity);

// A character's own tune, heard while the player is near. Kazooie's track
// numbers; one that Tooie has nothing like is not played.
void start_character_tune(Game& game, uint32_t kazooie_track);
void stop_character_tune(Game& game, uint32_t kazooie_track);
void play_jingle(Game& game, uint32_t kazooie_track);

} // namespace tooie::kazooie

#endif
