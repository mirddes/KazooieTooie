#ifndef __TOOIE_KAZOOIE_LAIR_HPP__
#define __TOOIE_KAZOOIE_LAIR_HPP__

#include <cstdint>
#include <functional>
#include <vector>

#include "../kazooie_layout.hpp"
#include "recomp.h"

// The note doors, Jiggy puzzles, world doors, world signs, warp cauldrons, witch
// switches, water and breakable walls of Kazooie's lair.
//
// The environment variable KT_LAIR_DOORS=0 is for tests: every way stands open and
// nothing but the cauldrons is drawn.
namespace tooie::kazooie {

// Call after start_progress. `asset_for` gives the Tooie asset number that a
// Kazooie model or animation was converted to, or 0: pass tooie_asset, from
// kazooie_models.hpp. An object with something missing is left out, so its door
// stands open. Returns how many kinds of object were added.
uint32_t start_lair(const std::function<uint16_t(uint16_t)>& asset_for);

// False with KT_LAIR_DOORS=0.
bool lair_doors_on();

// The records of these objects in a map, to add to the layout made for Tooie.
std::vector<Record> lair_records(uint32_t kazooie_map,
                                 const std::vector<Record>& kazooie);

// One of these for each file. Used only by start_lair.
void register_note_door(uint16_t model);
void register_jigsaw_picture(uint16_t kazooie_id, uint16_t model);
// `animation` is 0 for a door that simply moves.
void register_world_door(uint16_t kazooie_id, uint16_t model,
                         uint16_t animation);
void register_level_sign(uint16_t model);

using AssetFor = std::function<uint16_t(uint16_t)>;
// Always on. Pass tooie_asset. False if the model is missing.
bool register_cauldron(const AssetFor& asset_for);
// These return how many kinds of object they added.
void register_circling_pad(); // with or without KT_LAIR_DOORS
uint32_t register_lair_switches(const AssetFor& asset_for);
uint32_t register_lair_movers(const AssetFor& asset_for);
uint32_t register_lair_breakables(const AssetFor& asset_for);
uint32_t register_lair_witch_doors(const AssetFor& asset_for);

// Where the player lands when a cauldron throws them out.
constexpr uint16_t kFirstCauldronLanding = 0x240;
constexpr uint16_t kSecondCauldronLanding = 0x241;
void set_cauldron_landing(uint32_t kazooie_map, const Record& marker);

// The water in three of the rooms, which the switches raise. Once a frame.
void update_lair_water(uint8_t* rdram, recomp_context* ctx);

// Freezeezy Peak's two doors slide apart from a point marked in the map.
void set_sliding_door_centre(const Record& marker);

} // namespace tooie::kazooie

#endif
