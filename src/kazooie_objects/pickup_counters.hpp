#ifndef __TOOIE_KAZOOIE_PICKUP_COUNTERS_HPP__
#define __TOOIE_KAZOOIE_PICKUP_COUNTERS_HPP__

#include "game_call.hpp"

// Tooie's counters that slide in when something is collected, for Kazooie's things.
namespace tooie::kazooie {

enum class Found { Note, Jiggy, Jinjo, Token, Honeycomb };

// Shows Kazooie's number: how many of the level's, or for tokens and honeycombs how
// many are held. Call it last: the save must have the new one, and objects may move in memory.
void show_found(Game& game, uint8_t* rdram, Found kind);

// How many caterpillars are held, counting on from `before`.
void show_caterpillars(Game& game, uint8_t* rdram, uint32_t held, uint32_t before);

// How many extra lives are held, in both games' worlds, counting on from `before`.
void show_lives_counter(Game& game, uint8_t* rdram, uint32_t held, uint32_t before);
// Their picture takes the caterpillars' place for as long as it is needed.
void keep_lives_picture(uint8_t* rdram, float seconds);
void step_lives_picture(uint8_t* rdram, float seconds); // once a frame

// The pause screen's two counters, in one of Kazooie's maps.
uint32_t pause_notes(uint8_t* rdram);
uint32_t pause_jiggies(uint8_t* rdram);

// Kazooie's numbers go in the same counters as Tooie's. Before the first one the
// counters are kept as they were, and outside Kazooie's maps they are put back.
void borrow_counters(uint8_t* rdram);
void return_counters(uint8_t* rdram);

} // namespace tooie::kazooie

#endif
