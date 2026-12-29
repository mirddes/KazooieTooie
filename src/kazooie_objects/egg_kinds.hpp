#ifndef __TOOIE_KAZOOIE_EGG_KINDS_HPP__
#define __TOOIE_KAZOOIE_EGG_KINDS_HPP__

#include <cstdint>
#include <functional>
#include <vector>

#include "collectables.hpp"
#include "game_call.hpp"

// Unlike in Kazooie, its loose blue eggs take turns being each kind of egg that
// the player has learned in Tooie, as Tooie's own nests do.
namespace tooie::kazooie {

constexpr uint32_t kBlueEggSprite = 0x6D7; // Kazooie's

// Adds Tooie's own sprites of the five kinds, blue included, set up to lie about
// as Kazooie's do. `tooie_asset` returns an asset of Tooie's unpacked, or nothing.
using TooieAsset = std::function<std::vector<uint8_t>(uint16_t)>;
void add_egg_pictures(const TooieAsset& tooie_asset, std::vector<Asset>& assets);

void restart_egg_kinds(); // for a new map
void update_egg_kinds(Game& game);

// What all loose eggs are now: Tooie's item, and the asset that shows it, or 0
// for Kazooie's own picture.
uint32_t egg_item();
uint16_t egg_picture();

} // namespace tooie::kazooie

#endif
