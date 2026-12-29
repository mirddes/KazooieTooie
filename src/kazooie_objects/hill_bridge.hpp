#ifndef __TOOIE_KAZOOIE_HILL_BRIDGE_HPP__
#define __TOOIE_KAZOOIE_HILL_BRIDGE_HPP__

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "../kazooie_layout.hpp"

// The bridge from the top of Tooie's Spiral Mountain to the lair, which Bottles mends
// if the player asks him to.
namespace tooie::kazooie {

// The new bridge as an object's model in Tooie's format, with the planks and the railing
// of what is left of the old one. `mountain` is Tooie's level model, unpacked. Empty,
// with `error` filled in, if that is not as expected.
std::vector<uint8_t> make_bridge(std::span<const uint8_t> mountain, std::string& error);

// Once the model is in `slot`, and before the layouts are made.
void register_bridge(uint16_t slot);
// Puts it in the mountain's layout, if it is registered.
void add_bridge(std::vector<Record>& records);

} // namespace tooie::kazooie

#endif
