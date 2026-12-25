#ifndef __TOOIE_KAZOOIE_PICKUP_COUNTERS_HPP__
#define __TOOIE_KAZOOIE_PICKUP_COUNTERS_HPP__

#include "game_call.hpp"

// Tooie's counters that slide in when something is collected, for Kazooie's things.
namespace tooie::kazooie {

enum class Found { Note, Jiggy, Jinjo, Token, Honeycomb };

// Shows Kazooie's number: how many of the level's, or for tokens and honeycombs how
// many are held. Call it last: the save must have the new one, and objects may move in memory.
void show_found(Game& game, uint8_t* rdram, Found kind);

// The pause screen's two counters, in one of Kazooie's maps.
uint32_t pause_notes(uint8_t* rdram);
uint32_t pause_jiggies(uint8_t* rdram);

// Kazooie's numbers go in the same counters as Tooie's. Before the first one the
// counters are kept as they were, and outside Kazooie's maps they are put back.
void borrow_counters(uint8_t* rdram);
void return_counters(uint8_t* rdram);

} // namespace tooie::kazooie

#endif
