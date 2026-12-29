#ifndef __TOOIE_KAZOOIE_DOOR_SCENE_HPP__
#define __TOOIE_KAZOOIE_DOOR_SCENE_HPP__

#include <cstdint>
#include <span>

#include "game_call.hpp"

// When a picture is finished, Kazooie cuts away to show the door of that world
// opening, and then goes back to the picture.
namespace tooie::kazooie {

// Finds the cameras that stand still in a map's layout from the player's ROM. Call
// for each map, before the game starts.
void read_door_views(uint32_t kazooie_map, std::span<const uint8_t> layout);

// One of those, by its number: three floats each. False if there is none.
bool still_view(uint32_t kazooie_map, uint32_t number, float position[3],
                float angles[3]);

// A picture has just been finished, and its scene comes in a moment. Until then
// its door stays shut.
void expect_door_scene(uint8_t* rdram, uint32_t picture);

// Shows the door of a picture that has just been finished. False if there is
// nothing to show, or it has been shown before. The caller must not be holding
// the player if `leaves_room` comes back true.
bool start_door_scene(uint8_t* rdram, uint32_t picture, bool& leaves_room);

// The witch switches in the worlds: shows the Jiggy that the switch with this file
// progress flag makes appear in the lair, or what it opens there, and comes back.
// With 0x9D it is the second of the eyes in Clanker's room, and the Jiggy is there.
void start_switch_scene(uint8_t* rdram, uint32_t progress_flag);
// The Jiggy isn't to be seen until the scene has begun to show its place.
bool switch_scene_waits();
// The scene shows its room now.
bool switch_scene_shows();
// The scene leaves a world only for a moment: it isn't a new visit.
bool scene_keeps_level();

// Whether one of these scenes has the view, or is on its way there or back.
bool door_scene_running();

// Whether the scene of this picture's door is on or about to be, and has come to
// its opening.
bool door_scene_on(uint32_t picture);
bool door_scene_opens(uint32_t picture);

// Whether the door of this picture has been shown opening.
bool door_shown(uint32_t picture);

// Moves the scene on, and puts its view in place of the camera's: `position`
// and `angles` are three floats each. Once a frame, for the game's camera.
void update_door_scene(uint8_t* rdram, recomp_context* ctx, gpr position,
                       gpr angles);

} // namespace tooie::kazooie

#endif
