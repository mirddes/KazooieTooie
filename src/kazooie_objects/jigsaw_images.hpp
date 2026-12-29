#ifndef __TOOIE_KAZOOIE_JIGSAW_IMAGES_HPP__
#define __TOOIE_KAZOOIE_JIGSAW_IMAGES_HPP__

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

// The pictures of Kazooie's lair as flat images, for Tooie's jigsaw. In Kazooie
// a picture is part of the map's model, so each is drawn once, straight on, from the
// player's ROM. Nothing here touches the game's memory.
namespace tooie::kazooie {

constexpr uint32_t kJigsawWidth = 160; // the size of Tooie's jigsaw
constexpr uint32_t kJigsawHeight = 128;

// Draws every picture, and returns how many could be. `asset` reads one of Kazooie's
// assets by its number. Call before the game starts.
uint32_t read_jigsaw_images(
    const std::function<std::vector<uint8_t>(uint32_t)>& asset);

// A picture as 5551 colours from its top left corner. Empty if there is none.
std::span<const uint16_t> jigsaw_image(uint32_t picture);

// For read_jigsaw_images and the test: draws one from the model it is in.
std::vector<uint16_t> draw_picture(std::span<const uint8_t> model, uint32_t picture);

} // namespace tooie::kazooie

#endif
