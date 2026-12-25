#ifndef __TOOIE_KAZOOIE_SPRITE_HPP__
#define __TOOIE_KAZOOIE_SPRITE_HPP__

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// Kazooie's flat pictures (its notes and Mumbo tokens), for Tooie to draw.
namespace tooie::kazooie {

// Converts one Kazooie sprite to Tooie's format, not packed. Returns an empty
// vector and fills `error` if anything in it is not understood. Handles only
// 16-colour sprites, which is what the notes and tokens are.
std::vector<uint8_t> convert_sprite(std::span<const uint8_t> sprite,
                                    std::string& error);

// How a sprite plays its frames, read from a converted sprite's header.
struct SpriteAnimation {
    uint32_t frames = 1;
    uint32_t ticks = 0; // game frames for each picture, at 30 a second
    uint32_t mode = 0;
    uint32_t backwards = 0;
};
SpriteAnimation sprite_animation(std::span<const uint8_t> kazooie_sprite);

struct SpriteFrame {
    uint32_t frame = 0;
    bool mirrored = false;
};
// The picture to show at `tick`. `seed` (0 to 31) sets where a sprite starts, so
// a row of notes does not turn in step.
SpriteFrame sprite_frame(const SpriteAnimation& animation, uint32_t tick,
                         uint32_t seed);

} // namespace tooie::kazooie

#endif
