#include "kazooie_mm.hpp"

#include <cstdlib>

#include "kazooie_actors.hpp"
#include "kazooie_objects/caterpillars.hpp"
#include "kazooie_objects/cove_buildings.hpp"
#include "kazooie_objects/cove_water.hpp"
#include "kazooie_objects/flames.hpp"
#include "kazooie_objects/drips.hpp"
#include "kazooie_objects/mumbos_mountain.hpp"
#include "kazooie_objects/peak_buildings.hpp"
#include "kazooie_objects/switches.hpp"
#include "kazooie_objects/treasure_cove.hpp"
#include "kazooie_save.hpp"

namespace tooie::kazooie {
namespace mm {

bool level_flag(uint32_t flag) { return save().flag(kLevelFlags + flag); }

void set_level_flag(uint32_t flag, bool value) {
    save().set_flag(kLevelFlags + flag, value);
}

bool has_jiggy(uint32_t number) { return save().flag(kJiggyFlags + number); }

} // namespace mm

void start_mumbos_mountain() {
    register_chimpy();
    register_conga();
    // Tooie's walking enemies need a marked area in the map to walk in, and
    // Kazooie's maps have none yet: without one the game stops.
    if (std::getenv("KT_GRUBLINS") != nullptr) register_grublin();
    register_huts();
    register_juju();
    register_orange_pads();
    register_witch_switch(0x204, 0x18);
    register_witch_switch(0x208, 0x1A); // Treasure Trove Cove
    register_witch_switch(0x25B, 0x9A); // Clanker's Cavern
    register_witch_switch(0x257, 0x9F); // Bubblegloop Swamp
    register_witch_switch(0x239, 0x47); // Freezeezy Peak
    register_witch_switch(0x256, 0xA0); // Gobi's Valley
    register_witch_switch(0x206, 0x19); // Mad Monster Mansion
    register_witch_switch(0x20B, 0x1C); // Rusty Bucket Bay
    register_witch_switch(0x237, 0x46); // Click Clock Wood
    register_cove_buildings();
    register_peak_buildings();
    register_leaky();
    register_blubber();
    register_treasure_hunt();
    register_flames();
    register_drips();
    register_caterpillars();

    // Tooie has these. The climbable poles take their size from the radius of
    // the layout record, so it has to be copied with them.
    alias_actor(0x12, 0x211); // beehive
    alias_actor(mm::kBlueEgg, 0x1C8); // Tooie has no loose eggs, only a nest of them
    alias_actor(0x26, 0x1F9); // bottom of a pole, then its two kinds of top
    alias_actor(0x27, 0x1FA);
    alias_actor(0x28, 0x1FB);
}

} // namespace tooie::kazooie
