#ifndef __TOOIE_KAZOOIE_EGG_KINDS_HPP__
#define __TOOIE_KAZOOIE_EGG_KINDS_HPP__

#include <cstdint>
#include <span>
#include <vector>

#include "collectables.hpp"
#include "game_call.hpp"

// Unlike in Kazooie, its loose blue eggs take turns being each kind of egg that
// the player has learned in Tooie, as Tooie's own nests do.
namespace tooie::kazooie {

constexpr uint32_t kBlueEggSprite = 0x6D7; // Kazooie's

// Pictures of the other kinds: Kazooie's egg in their colours.
void add_egg_pictures(std::span<const uint8_t> kazooie_rom, std::vector<Asset>& assets);

void restart_egg_kinds(); // for a new map
void update_egg_kinds(Game& game);

// What all loose eggs are now: Tooie's item, and the asset that shows it, or 0
// for Kazooie's own picture.
uint32_t egg_item();
uint16_t egg_picture();

} // namespace tooie::kazooie

#endif
