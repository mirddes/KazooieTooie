#ifndef __TOOIE_KAZOOIE_LAIR_CHARACTERS_HPP__
#define __TOOIE_KAZOOIE_LAIR_CHARACTERS_HPP__

#include <cstdint>
#include <vector>

#include "../kazooie_layout.hpp"

// The lair's talkers: Brentilda, Kazooie's own Cheato, and Grunty's voice.
// Tooie's Cheato is another character, and is not touched.
namespace tooie::kazooie {

// Registers all three. Call where the ROM is loaded, after start_dialog.
void start_lair_characters();

// The record to add to a map's layout for Grunty to taunt the player there.
// Empty outside the lair, and in the two rooms where she doesn't.
std::vector<Record> taunt_records(uint32_t kazooie_map);

// Settles which of three answers is right for each of Grunty's quiz questions,
// if that has not been done yet. It stays the same for a save. Brentilda's hints
// and the quiz both read the answers, two bits each, from volatile flag
// 0x26 + 2 * question. Call before the quiz reads them.
void settle_quiz_answers();

// One of these for each file. Used only by start_lair_characters.
void register_brentilda();
void register_lair_cheato();
void register_grunty_taunts();

} // namespace tooie::kazooie

#endif
