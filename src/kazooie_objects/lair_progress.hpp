#ifndef __TOOIE_KAZOOIE_LAIR_PROGRESS_HPP__
#define __TOOIE_KAZOOIE_LAIR_PROGRESS_HPP__

#include <cstdint>

#include "../kazooie_save.hpp"

// What the note doors cost, what the Jiggy puzzles hold and which worlds are
// open. Only numbers: nothing here touches the game's memory.
//
// From src/lair/lairspawnqueue.c and src/lair/jigsawpicture.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {

constexpr uint32_t kNoteDoors = 12; // numbered from 1
constexpr uint32_t kPictures = 11;  // numbered from 1
constexpr uint32_t kFinalDoorPicture = 10;
constexpr uint32_t kDoubleHealthPicture = 11;

uint32_t note_door_cost(uint32_t door); // 0 if there is no such door
bool note_door_open(const Save& save, uint32_t door);
void open_note_door(Save& save, uint32_t door);

uint32_t picture_cost(uint32_t picture); // 0 if there is no such picture
uint32_t jiggies_placed(const Save& save, uint32_t picture);
bool picture_complete(const Save& save, uint32_t picture);

// Kazooie keeps only how many Jiggies are in each picture. The ones the player
// carries are all those found, and any supplied, less all those placed.
uint32_t jiggies_held(const Save& save);

// For testing. With KT_ALL_JIGGIES or KT_ALL_TOKENS set, a file that never had
// one gets a supply on top of what is found. It is spent and saved, and counts
// as found nowhere. Call when a file starts or has been loaded.
constexpr uint32_t kSuppliedJiggies = 50; // twice the dearest picture
constexpr uint32_t kSuppliedTokens = 25;
void give_test_supply(Save& save);

// Move up to `count` Jiggies in or out, and return how many moved.
uint32_t place_jiggies(Save& save, uint32_t picture, uint32_t count);
uint32_t remove_jiggies(Save& save, uint32_t picture, uint32_t count);

// The squares filled when `placed` Jiggies are in the picture, one bit each.
// Kazooie fills them in an order that looks random but is always the same.
uint32_t picture_squares(uint32_t picture, uint32_t placed);

// The number of a square's mesh in the model of the map the picture is in.
uint32_t square_mesh(uint32_t picture, uint32_t square);

// The flag for a picture's door standing open: 1 to 9 the worlds, 10 the final
// door. 0 for others.
uint32_t door_open_flag(uint32_t picture);
bool world_open(const Save& save, uint32_t picture);

// Set when a picture has just been completed. Cleared on leaving the lair.
uint32_t just_completed_flag(uint32_t picture);

} // namespace tooie::kazooie

#endif
