#ifndef __TOOIE_KAZOOIE_JIGSAW_GAME_HPP__
#define __TOOIE_KAZOOIE_JIGSAW_GAME_HPP__

#include <cstdint>
#include <functional>
#include <vector>

#include "game_call.hpp"

// Puts the pictures of Kazooie's lair together in Tooie's own jigsaw, the one that
// Jiggywiggy sets, with its cursor and its clock.
//
// It is played in another map. Tooie keeps the whole game in memory meanwhile, as it
// does for its own, so nothing is saved, spent or lost until it is won.
namespace tooie::kazooie {

// Draws the pictures. `asset` reads one of Kazooie's assets by its number. Off with
// KT_OFF=jigsaw, and then Jiggies are placed one by one as in Kazooie.
void start_jigsaw(const std::function<std::vector<uint8_t>(uint32_t)>& asset);
bool jigsaw_ready(uint32_t picture);

// Leaves for the jigsaw of this picture. The caller must not be holding the player.
void begin_jigsaw(Game& game, uint8_t* rdram, uint32_t picture);

// Whether the player is about to leave for it.
bool jigsaw_running(uint8_t* rdram);

// Once back in the map the jigsaw was begun from: how it ended. Says so only once.
enum class JigsawResult { None, Won, Lost };
JigsawResult jigsaw_result(Game& game, uint8_t* rdram, uint32_t picture);

} // namespace tooie::kazooie

#endif
