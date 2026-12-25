#ifndef __TOOIE_KAZOOIE_SWITCHES_HPP__
#define __TOOIE_KAZOOIE_SWITCHES_HPP__

#include <cstdint>

#include "recomp.h"

namespace tooie::kazooie {

// Where a beak buster presses one of Kazooie's switches: this near its middle, and
// this far above the floor it stands on.
constexpr float kSwitchReach = 160.0F;
constexpr float kSwitchTop = 15.0F;

// The switch with the witch's face in each world, which makes a Jiggy appear in
// the lair. `progress_flag` is Kazooie's file progress flag for having pressed
// it: the lair looks at that flag.
void register_witch_switch(uint16_t kazooie_id, uint16_t progress_flag);

// The Jiggies stand where an object without a model is in the lair's layouts.
// Give this every record of each map before the game starts.
struct Record;
void read_switch_jiggy(uint32_t kazooie_map, const Record& record);
// Puts this map's Jiggy there once its switch has been pressed. Once a frame.
void update_switch_jiggies(uint8_t* rdram, recomp_context* ctx);

} // namespace tooie::kazooie

#endif
