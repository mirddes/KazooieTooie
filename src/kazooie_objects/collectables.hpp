#ifndef __TOOIE_KAZOOIE_COLLECTABLES_HPP__
#define __TOOIE_KAZOOIE_COLLECTABLES_HPP__

#include <cstdint>
#include <span>
#include <vector>

#include "../kazooie_layout.hpp"
#include "game_call.hpp"
#include "kazooie_sprite.hpp"

// Kazooie's notes, Jiggies, Mumbo tokens and empty honeycombs.
//
// Collecting any of them only touches Kazooie's own progress (kazooie_save.hpp).
// Tooie's totals are never changed.
namespace tooie::kazooie {

// Where the note's and token's pictures go among Tooie's assets.
constexpr uint16_t kNoteSprite = 0x1B40;
constexpr uint16_t kTokenSprite = 0x1B41;

struct Asset {
    uint16_t id;
    std::vector<uint8_t> data; // whole 16s of bytes, not packed
};
constexpr uint32_t kSpriteAssetFlags = 0x17; // packed, and a sprite

// Call once the Kazooie ROM is loaded, after start_progress. Registers the
// objects and returns the assets to add to Tooie's.
std::vector<Asset> start_collectables(std::span<const uint8_t> kazooie_rom);

// The records for a map's collectables, to add to the layout made for Tooie.
// Kazooie's own objects among `kazooie` that aren't collectables are left out.
std::vector<Record> collectable_records(uint32_t kazooie_map,
                                        const std::vector<Record>& kazooie);

// Loose blue eggs, red feathers and gold feathers are part of the scenery, as in
// Kazooie. Takes a map's from `props`, and adds the object that lets the player
// collect them to `records` if there are any. With no such object they would
// only be a picture, so they are then left out of `props`.
void add_loose_items(uint32_t kazooie_map, std::vector<Prop>& props,
                     std::vector<Record>& records);

// The number of the next empty honeycomb made where the level places none.
void set_next_honeycomb(uint32_t number);
// Spiral Mountain's, in Tooie's version of it. The first is given the objects of
// Kazooie's when the ROM is read; the second is for once a frame.
void remember_mountain(const std::vector<Record>& records);
void update_moved_honeycombs(uint8_t* rdram, recomp_context* ctx);

// For Kazooie's puzzles, which make their prize appear: puts one at the three
// floats at `position`. Returns the new object, or 0 when it has already been
// collected or there is no room for it.
gpr spawn_jiggy(Game& game, uint8_t* rdram, uint32_t number, gpr position);
gpr spawn_note(Game& game, uint8_t* rdram, uint32_t number, gpr position);

// One of these for each file. Used only by start_collectables.
void register_notes(const SpriteAnimation& animation);
void register_jiggy();
void register_token(const SpriteAnimation& animation);
void register_honeycomb();
void register_extra_life();
void register_jinjos();
void register_loose_items();

} // namespace tooie::kazooie

#endif
