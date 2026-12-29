#ifndef __TOOIE_KAZOOIE_IMPORT_HPP__
#define __TOOIE_KAZOOIE_IMPORT_HPP__

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

// Loads Banjo-Kazooie's levels into Tooie from the player's own Kazooie ROM.
//
// Nothing from either ROM is stored in this repository. At startup the models
// are read from the player's ROM, converted in memory, and appended to the
// in-memory Tooie ROM image under asset ids the retail game leaves empty. The
// ROM files themselves are only ever read.
#include "recomp.h"

namespace tooie::kazooie {

// Converts one Kazooie model (header magic 0x0000000B) to Tooie's layout.
// Returns an empty vector and fills `error` if anything is not understood.
std::vector<uint8_t> convert_model(std::span<const uint8_t> model,
                                   std::string& error);

// Reads one asset, inflating it if needed. Empty if the slot is empty or bad.
std::vector<uint8_t> read_asset(std::span<const uint8_t> kazooie_rom,
                                uint32_t asset_id);

// Accepts .z64, .v64 and .n64 byte orders. Empty unless it is the US 1.0 game.
std::vector<uint8_t> load_rom(const std::filesystem::path& path);

// The Tooie asset id a Kazooie level model is placed at, or 0.
uint16_t tooie_asset_id(uint16_t kazooie_asset_id);

struct ImportResult {
    uint32_t models = 0;
    uint32_t layouts = 0;
    uint32_t failed = 0;
    size_t bytes = 0;
    bool lobby = false; // both of the lair lobby's models are in place
    bool title = false; // the scene of Kazooie's title can be shown
};

// Adds every Kazooie level model to the Tooie ROM image the game reads.
ImportResult import_levels(std::vector<uint8_t>& tooie_rom,
                           std::span<const uint8_t> kazooie_rom);

// Looks for the Kazooie ROM (KT_KAZOOIE_ROM, else `kazooie.z64` in `folder`)
// and adds its levels to the running game's ROM. Without one, Tooie is left
// exactly as it was. Call after the Tooie ROM is loaded and before it runs.
void import_if_present(const std::filesystem::path& folder);

// A Kazooie map keeps its number, moved up to a range that Tooie never uses: a
// map's layout is asset 0x955 + its number, and only here are those all empty.
constexpr uint32_t kKazooieMapBase = 0x2900;

// The number Tooie knows a Kazooie map by, or 0 if it has no such map. The
// lobby is Tooie's own lair (0xAD), and Spiral Mountain is Tooie's (0xAF).
uint32_t tooie_map(uint8_t kazooie_map);

// The Kazooie map that a Tooie map number stands for, or 0 if it is Tooie's.
uint8_t kazooie_map(uint32_t tooie_map);

// The map whose layout Tooie should load for `map`. The lobby's and Spiral Mountain's
// are not their own.
uint32_t layout_number(uint32_t map);

// Puts the wanted Kazooie map in Tooie's own map lists. Call before every
// overlay function, with its first two arguments.
void before_overlay_call(uint8_t* rdram, uint32_t overlay_index,
                         uint32_t code_base, uint32_t a0, uint32_t a1);

// Points Tooie's own Grunty's Lair at Kazooie's when the overlay holding the
// map table loads. Call for every overlay, once it is in RDRAM.
void on_overlay_loaded(uint8_t* rdram, uint32_t overlay_index,
                       uint32_t code_base);

// Gives the pause menu a picture of a Mumbo token (kazooie_pause.cpp). For when
// the overlay that draws the counters has loaded.
void show_token_icon(uint8_t* rdram, uint32_t code_base);
void show_caterpillar_icon(uint8_t* rdram, uint32_t code_base);
void set_lives_icon(uint8_t* rdram, bool lives); // or the caterpillar's again

// Ends Mumbo's magic where Kazooie does. Call once a frame.
void update_forms(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
