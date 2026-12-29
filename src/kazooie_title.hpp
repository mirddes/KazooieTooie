#ifndef __TOOIE_KAZOOIE_TITLE_HPP__
#define __TOOIE_KAZOOIE_TITLE_HPP__

#include <cstdint>

#include "kazooie_objects/lair_game.hpp"
#include "recomp.h"

// Kazooie's title, among what Tooie goes through while nobody has begun a game: it
// comes first, and Tooie's own title right after it. Its two scenes are run by kazooie_scenes.cpp like
// Kazooie's other cutscenes.
namespace tooie::kazooie {

// Kazooie's numbers of its two scenes: the makers' logos in the sky, then the concert.
constexpr uint8_t kLogosMap = 0x1F;
constexpr uint8_t kConcertMap = 0x1E;

// Makes the game's sign and the copyright line. Call where the ROM is loaded. `logo` is
// Tooie's number for the logo of both games, or 0 for Kazooie's own.
void register_title(uint16_t logo);

// Puts the title in Tooie's list. Call for every overlay, once it is in RDRAM.
void put_title_in_loop(uint8_t* rdram, uint32_t overlay_index, uint32_t code_base);

// The map to begin the game in, for the one that Tooie would: Kazooie's title for its own.
uint32_t first_map(uint32_t map);

// Whether either scene is on.
bool title_on(uint8_t* rdram);

// Shows the sign and the copyright line in front of this view. Once a frame.
void show_title_sign(Game& game, const Vector& position, const Vector& angles);
void hide_title_sign();
void forget_title_sign(); // when the room changes, which removes both

// The two ways out of the title, both Tooie's own.
void go_on_from_title(uint8_t* rdram, recomp_context* ctx); // to the next in the list
void open_files_from_title(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
