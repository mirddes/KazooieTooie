#ifndef __TOOIE_KAZOOIE_LAIR_SILO_HPP__
#define __TOOIE_KAZOOIE_LAIR_SILO_HPP__

#include <cstdint>
#include <vector>

#include "../kazooie_layout.hpp"

// Stops of Jamjars' silos in Kazooie's lair, which neither game has. The user asked
// for them. They are all in one table in lair_silo.cpp.
namespace tooie::kazooie {

// Adds the silos of a Kazooie map, and the entrances for those who come out of them.
void add_lair_silos(uint32_t kazooie_map, std::vector<Record>& converted);

} // namespace tooie::kazooie

#endif
