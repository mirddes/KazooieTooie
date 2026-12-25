#ifndef __TOOIE_KAZOOIE_ENEMIES_HPP__
#define __TOOIE_KAZOOIE_ENEMIES_HPP__

#include <cstdint>
#include <vector>

#include "../kazooie_layout.hpp"
#include "recomp.h"

// Kazooie's enemies, running their own code from the Banjo-Kazooie decompilation.
namespace tooie::kazooie {

// Registers every kind that is switched on. Call it with the other pieces, before
// the layouts are converted. KT_OFF=enemies leaves them all out, and
// KT_ENEMIES_OFF=snowman,crab leaves out some: README.md has the names.
void register_enemies();

// The records of a Kazooie map as read_layout gives them, before they are
// converted: where its enemies may walk, and what is set for each of them.
void enemy_records(uint32_t kazooie_map, const std::vector<Record>& records,
                   std::vector<RawRecord> places);

// Tooie has room for 200 objects at once. Leaves out the last enemies of a
// converted layout if it comes too close to that. Returns how many.
int fit_enemies(std::vector<Record>& converted);

// Once a frame, on the game's thread, outside of its own functions.
void update_enemies(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
