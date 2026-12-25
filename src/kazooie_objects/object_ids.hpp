#ifndef __TOOIE_KAZOOIE_OBJECT_IDS_HPP__
#define __TOOIE_KAZOOIE_OBJECT_IDS_HPP__

#include <cstdint>

namespace tooie::kazooie {

// Kazooie's object numbers.
constexpr uint16_t kTurboTrainersId = 0x2C;
constexpr uint16_t kTokenId = 0x2D;
constexpr uint16_t kJiggyId = 0x46;
constexpr uint16_t kHoneycombId = 0x47;
constexpr uint16_t kExtraLifeId = 0x49;
constexpr uint16_t kNoteId = 0x51;
constexpr uint16_t kJinjoYellowId = 0x5E;
constexpr uint16_t kJinjoOrangeId = 0x5F;
constexpr uint16_t kJinjoBlueId = 0x60;
constexpr uint16_t kJinjoPinkId = 0x61;
constexpr uint16_t kJinjoGreenId = 0x62;
constexpr uint16_t kWadingBootsId = 0x65;

// Ours. Kazooie's own stop at 0x3CB.
constexpr uint16_t kNoteKeeperId = 0x3F0;
constexpr uint16_t kLooseItemKeeperId = 0x3F2; // 0x3F1 is Grunty's voice

} // namespace tooie::kazooie

#endif
