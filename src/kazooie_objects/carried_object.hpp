#ifndef __TOOIE_KAZOOIE_CARRIED_OBJECT_HPP__
#define __TOOIE_KAZOOIE_CARRIED_OBJECT_HPP__

#include <cstdint>

namespace tooie::kazooie {

class Thing;

// Something that Banjo carries to a character: Chimpy's orange, Captain
// Blubber's gold, the presents for Boggy's children.
//
// As in Kazooie, it goes into the pack when it is picked up. Banjo holds it over
// his head near the character, and throws it when he is close enough.
struct CarriedKind {
    uint16_t kazooie_id = 0;
    uint16_t model = 0;            // Kazooie's
    uint32_t level_flag_given = 0; // set when it has been given
    uint32_t level_flag_held = 0;  // set while it is in the pack
    // Kazooie's progress flag for its first-time message, 0 for none.
    uint32_t first_time_flag = 0;
    uint32_t pick_up_sound = 0; // Kazooie's
};
void register_carried(const CarriedKind& kind);

// For the character, in every update: has the player hold it within `shows`, and
// throw it from within `gives`. True in the frame of the throw. The flag for
// having given it is set when it lands.
bool take_carried(Thing& character, uint16_t kazooie_id, float shows, float gives);

// Whether it is in the pack.
bool has_carried(uint16_t kazooie_id);

} // namespace tooie::kazooie

#endif
