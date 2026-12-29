#ifndef __TOOIE_KAZOOIE_LAIR_GAME_HPP__
#define __TOOIE_KAZOOIE_LAIR_GAME_HPP__

#include <array>
#include <cstdint>

#include "../kazooie_actors.hpp"
#include "game_call.hpp"
#include "object_tools.hpp"

// The parts of Tooie that the lair's doors and puzzles use, beyond those in
// game_call.hpp. All of it was read from Tooie's code.
namespace tooie::kazooie {

namespace actor {
constexpr uint32_t kPitch = 0x44;
constexpr uint32_t kLayoutRadius = 0x76; // << 7
constexpr uint32_t kMeshEffects = 0x90;
constexpr uint32_t kOpacity = 0x9B;
} // namespace actor

constexpr uint32_t kHasMeshEffects = 0x1000; // flags_24
// As for Tooie's own plain doors, but without 0x800: Tooie never calls the update
// function of an object that has it.
constexpr uint32_t kDoorFlags3c = 0x80000000; // not 0x2000: see kUsualFlags
constexpr uint16_t kDoorMarker = 0xAC;        // the one most of them use
constexpr uint32_t kDrawSolid = 0x80101870;
constexpr uint32_t kDrawSeeThrough = 0x801018A4; // after everything solid

// Kazooie counts most movements in frames, of which it draws 30 a second.
constexpr float kFrames = 30.0F;

constexpr float kDegrees = 3.14159265F / 180.0F;

struct Vector {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};
float distance(const Vector& a, const Vector& b);
Vector turn(const Vector& point, float yaw); // about the vertical, in degrees

// The number in an object's layout record that says which of its kind it is.
uint32_t lair_layout_number(uint8_t* rdram, gpr actor);

Vector position(uint8_t* rdram, gpr actor);
void set_position(uint8_t* rdram, gpr actor, const Vector& to);
float yaw(uint8_t* rdram, gpr actor);
void set_yaw(uint8_t* rdram, gpr actor, float degrees);
float scale(uint8_t* rdram, gpr actor);
void set_opacity(uint8_t* rdram, gpr actor, float opacity); // 0 to 255
bool is_drawn(uint8_t* rdram, gpr actor); // in this frame

// Whether no wall stands between the camera and the point.
bool camera_sees(Game& game, uint8_t* rdram, StackRoom& room, const Vector& point);

Vector player_position(Game& game, uint8_t* rdram);
// Puts the player there at once. They fall from it as from anywhere else.
void move_player(uint8_t* rdram, const Vector& to);
void go_to_map(Game& game, uint8_t kazooie_map, uint32_t entrance);
bool player_stands(Game& game);

// While held, the player's stick and buttons do nothing. Release as often as
// held.
void hold_player(Game& game);
void release_player(Game& game);
void show_player(Game& game, uint8_t* rdram, bool shown);

enum class Button : uint32_t { Z = 1, A = 8, B = 9, CDown = 11 };
bool pressed(Game& game, uint8_t* rdram, Button button); // also while held
float stick(Game& game, uint8_t* rdram); // how far it is pushed, 0 to 1; the same

// Shows one of a model's numbered parts and hides the others, from 1 to
// `count`. Call it when drawing, before Tooie's draw function.
void show_only_part(Game& game, uint32_t part, uint32_t count);

// The effect on a mesh of an object's model, or of the map's. 0 if there is
// none.
gpr mesh_effect(Game& game, uint8_t* rdram, gpr actor, uint32_t mesh);
gpr map_mesh_effect(Game& game, uint8_t* rdram, uint32_t mesh);
// The same for water with waves (Tooie's idwater), which has a height of its own.
gpr map_water(Game& game, uint8_t* rdram, uint32_t mesh);
// Puts such water this far up from where the model has it, from its next frame on.
void set_water_height(uint8_t* rdram, gpr water, int32_t height);
void fade_mesh(Game& game, gpr effect, uint32_t from, uint32_t to,
               float seconds);

// Colours are red, green and blue from 0 to 1. `room` is for the call's own use.
void tint_mesh(Game& game, uint8_t* rdram, StackRoom& room, gpr effect,
               const Vector& from, const Vector& to, float seconds);
// Moves the mesh up from where the model has it. Used for water.
void raise_mesh(Game& game, gpr effect, float height);

// Kazooie's sounds, by its own numbers. Nothing is heard until
// use_kazooie_sounds is called, for when its sounds could not be read.
void use_kazooie_sounds();
void lair_sound(Game& game, uint32_t sound, float pitch, const Vector& at);
void lair_sound_everywhere(Game& game, uint8_t* rdram, uint32_t sound,
                           float pitch);

void twinkle(Game& game, const Vector& at);

// Counters that slide in at the edge of the screen.
constexpr uint32_t kHudNotes = 0xD0;
constexpr uint32_t kHudJiggies = 0xD6;
void show_counter(Game& game, uint8_t* rdram, uint32_t counter, uint32_t value);

// Tooie's own tunes for its Jiggy puzzles.
constexpr uint32_t kMusicJiggyPlaced = 0x2F;
constexpr uint32_t kMusicPuzzleDone = 0x30;

} // namespace tooie::kazooie

#endif
