#ifndef __TOOIE_KAZOOIE_HONEYCOMB_TREE_HPP__
#define __TOOIE_KAZOOIE_HONEYCOMB_TREE_HPP__

#include <cstdint>
#include <span>
#include <vector>

#include "../kazooie_layout.hpp"

// Spiral Mountain's tree with an empty honeycomb over it. Tooie has a crater where it
// stood, so it stands further west, at the same place in both games' mountains.
namespace tooie::kazooie {

// Finds the ground at the new place. `model` is Kazooie's opaque level model, unpacked.
void measure_honeycomb_tree(std::span<const uint8_t> model);

// Moves the tree in a layout of Kazooie's mountain: its model, its poles, its
// honeycomb and the zone that says which honeycomb that is.
void move_honeycomb_tree(std::vector<Record>& records, std::vector<Prop>* props = nullptr);

// If this is part of the moved tree, sets its height for Tooie's ground.
bool honeycomb_tree_in_tooie(int16_t position[3]);

} // namespace tooie::kazooie

#endif
