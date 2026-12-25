#ifndef __TOOIE_KAZOOIE_TREASURE_COVE_HPP__
#define __TOOIE_KAZOOIE_TREASURE_COVE_HPP__

#include <vector>

#include "../kazooie_layout.hpp"

namespace tooie::kazooie {

// Blubber and his gold need the places that are marked for them in the Cove.
void remember_cove(const std::vector<Record>& records);
void register_blubber();

// The red X, what it leads to and the buried treasure.
void register_treasure_hunt();

} // namespace tooie::kazooie

#endif
