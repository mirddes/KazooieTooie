#ifndef __TOOIE_KAZOOIE_TEXT_HPP__
#define __TOOIE_KAZOOIE_TEXT_HPP__

#include <cstdint>
#include <span>
#include <vector>

// Kazooie's conversations and the portraits beside them, as Tooie stores them.
// None of the words or pictures are kept here: they are read from the player's
// own Kazooie ROM.
namespace tooie::kazooie {

// A Kazooie portrait k is Tooie's portrait kPortraitBase + k, past Tooie's own.
constexpr uint32_t kPortraitBase = 0x100;
constexpr uint32_t kPortraitCount = 0x6B;
constexpr uint32_t kNoPortrait = 0x44; // Tooie's own

struct Portrait {
    uint16_t sprite; // Kazooie's asset
    int8_t x;
    int8_t y;
    uint8_t tooie_voice; // the Tooie portrait whose voice stands in
};
// Kazooie's portrait `index`, below kPortraitCount.
const Portrait& portrait(uint32_t index);

// Rewrites one of Kazooie's conversations for Tooie's text boxes: the same two
// lists of commands and words, without the header Tooie skips. `has_picture`
// says whether a portrait can be shown. Empty if it is not a conversation.
std::vector<uint8_t> convert_text(std::span<const uint8_t> asset,
                                  bool (*has_picture)(uint32_t portrait));

} // namespace tooie::kazooie

#endif
