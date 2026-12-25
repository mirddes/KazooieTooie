#ifndef __TOOIE_KAZOOIE_PROGRESS_HPP__
#define __TOOIE_KAZOOIE_PROGRESS_HPP__

#include <cstdint>
#include <span>

#include "kazooie_notes.hpp"
#include "kazooie_save.hpp"

// Turns Kazooie's progress on once the player's Kazooie ROM is loaded.
namespace tooie::kazooie {

// Call once, after load_rom succeeds and before the game runs. Without this
// call nothing here has any effect and Tooie's saves are its own.
void start_progress(std::span<const uint8_t> kazooie_rom);

// Call when a map starts, with Kazooie's map number, or 0 for a Tooie map.
void on_enter_map(uint32_t kazooie_map);

// The permanent numbers of the notes. Empty until start_progress.
const NoteTable& notes();

} // namespace tooie::kazooie

#endif
