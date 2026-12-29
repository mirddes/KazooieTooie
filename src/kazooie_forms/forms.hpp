#ifndef __TOOIE_KAZOOIE_FORMS_HPP__
#define __TOOIE_KAZOOIE_FORMS_HPP__

#include <cstdint>

#include "recomp.h"

// Kazooie's transformations as forms of Tooie's player.
//
// Tooie kept Kazooie's bee and washing machine under their old numbers, so
// those two are its own. The rest are added here. Their old numbers cannot be
// used again: Tooie's 2 is the snowball and its 4 means "not playing".
namespace tooie::kazooie {

class Game; // kazooie_objects/game_call.hpp

// Kazooie's numbers (enum transformation_e).
enum class Form : uint32_t {
    Banjo = 1,
    Termite = 2,
    Pumpkin = 3,
    Walrus = 4,
    Crocodile = 5,
    Bee = 6,
    WashingMachine = 7,
};

// Tooie's number for one of Kazooie's forms. Its own numbers stop at 0x13.
constexpr uint32_t tooie_form(Form form) {
    const auto number = static_cast<uint32_t>(form);
    return form >= Form::Termite && form <= Form::Crocodile ? 0x12 + number
                                                            : number;
}

// Where the converted models, animations and sounds are. Each gives Tooie's
// number for one of Kazooie's, or 0 for one that is not there.
struct FormResources {
    uint32_t (*asset)(uint32_t kazooie_asset) = nullptr;
    uint32_t (*sound)(uint32_t kazooie_sound) = nullptr;
    uint32_t (*music)(uint32_t kazooie_music) = nullptr;
};
void start_forms(const FormResources& resources);
const FormResources& form_resources();

// Whether everything the form needs to be drawn has been converted.
bool form_ready(Form form);

// The form a player is in, as Kazooie's number, or 0 for one of Tooie's that
// Kazooie does not have.
uint32_t player_form(uint8_t* rdram, uint32_t player);

// Plays Tooie's transformation scene and changes the player. False, and
// nothing happens, if the form is not ready. With Kazooie's washing machine
// cheat on, turning into Banjo gives the washing machine.
bool transform_player(uint8_t* rdram, recomp_context* ctx, uint32_t player,
                      Form form);
bool transform_player(Game& game, uint8_t* rdram, uint32_t player, Form form);

// What the player rides in Freezeezy Peak (sled.cpp).
enum class Ride : uint32_t {
    None,
    Walrus, // on the race sled
    Banjo,  // on the scarf sled, wherever that goes
    Lost,   // not riding: the race is lost, on foot or on the sled
};
Ride player_ride(uint8_t* rdram, gpr player);
// From one to the other, at once. None gets off, or falls off the scarf sled.
void start_ride(Game& game, uint8_t* rdram, gpr player, Ride ride);

// Whether the player is the crocodile in the middle of a bite. It bites on while it
// chews on something.
bool crocodile_is_biting(uint8_t* rdram, uint32_t player);
bool crocodile_is_chewing(uint8_t* rdram, uint32_t player);
// The biting crocodile has caught something. If it is `wrong` it coughs it up after.
// Call it again with `wrong` to say so later.
void crocodile_eats(Game& game, uint8_t* rdram, uint32_t player, bool wrong);

} // namespace tooie::kazooie

#endif
