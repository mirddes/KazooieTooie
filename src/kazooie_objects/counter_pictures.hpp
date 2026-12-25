#ifndef __TOOIE_KAZOOIE_COUNTER_PICTURES_HPP__
#define __TOOIE_KAZOOIE_COUNTER_PICTURES_HPP__

#include <cstdint>
#include <span>

// The two counters that Kazooie draws as pictures: a face for each of a world's
// five Jinjos, and a ring that six empty honeycombs fill.
namespace tooie::kazooie {

// Reads the pictures from Kazooie's ROM.
void start_counter_pictures(std::span<const uint8_t> rom);

// Call these once the save has the new one.
void show_jinjo_faces();
void show_honeycomb_ring();
// The Jinjos' row makes room for the Jiggies' counter, as in Kazooie.
void jiggies_shown();

} // namespace tooie::kazooie

#endif
