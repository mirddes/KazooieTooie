#ifndef __TOOIE_KAZOOIE_FORM_MOVES_HPP__
#define __TOOIE_KAZOOIE_FORM_MOVES_HPP__

#include <array>
#include <cstdint>

#include "../kazooie_actors.hpp"
#include "forms.hpp"

// The movement of Kazooie's forms: one table of numbers for each, and the
// moves they share. Tooie sees each move as a "state" of its player.
namespace tooie::kazooie {

enum class Move : uint32_t {
    Idle, Walk, Jump, Fall, Hurt, Bounce, Die, Rest, Drone, Bite,
    // The walrus's, in Freezeezy Peak's race: sled_moves.hpp.
    Sled, SledJump, SledFall, SledRest, SledDrone, SledLose,
    // The crocodile's, with something in its mouth.
    Chew, Cough, Count
};

// Tooie's states stop at 0x18F, its groups at 0x15.
constexpr uint32_t kFirstState = 0x220;
constexpr uint32_t kStatesPerForm = 0x18;
static_assert(static_cast<uint32_t>(Move::Count) <= kStatesPerForm);
constexpr uint32_t kFirstGroup = 0x40;
constexpr uint32_t kFormCount = 4;

constexpr uint16_t kBiteAnimation = 0x122; // the crocodile's
constexpr uint16_t kSledAnimation = 0x19E; // the walrus's
constexpr float kSledSeconds = 0.8F;
constexpr uint16_t kCoughAnimation = 0x123;

constexpr uint32_t form_state(uint32_t index, Move move) {
    return kFirstState + index * kStatesPerForm + static_cast<uint32_t>(move);
}

// Play on to `end` of the animation, at a speed of `seconds` for all of it. An
// end of 0 leaves the animation as it is.
struct Stretch {
    float end = 0.0F;
    float seconds = 0.0F;
};

struct DieStep {
    enum class When : uint8_t { NearGround, Landed, Stopped } when;
    Stretch play;
    float hop = 0.0F; // upward speed
    bool thud = false;
};

struct FormMoves {
    Form form;
    uint16_t model;
    bool blinks; // the pumpkin's face does not move

    uint16_t idle;
    float idle_seconds;

    uint16_t walk;
    float walk_seconds;
    float walk_start;
    float top_speed;
    float walk_slowest, walk_fastest; // seconds a step at each end of the speeds
    std::array<float, 2> steps;       // when a foot lands; 0 for none

    uint16_t jump;
    float jump_start;
    Stretch jump_up;
    bool jump_smooth;
    bool jump_turns; // moves on when it starts to fall, not when it has played
    Stretch jump_low; // already near the ground
    Stretch jump_hang;
    Stretch jump_near;
    Stretch jump_land;

    float fall_start;
    float fall_seconds;
    bool fall_steers;
    bool fall_waits; // for the landing to play
    uint16_t fall_height;
    Stretch fall_near;
    Stretch fall_land;

    uint16_t hurt;
    float hurt_seconds;
    float hurt_split;
    float hurt_land_seconds; // 0 to get up as soon as it lands

    uint16_t die;
    Stretch die_up;
    float die_speed;
    uint8_t die_step_count;
    std::array<DieStep, 5> die_steps;
    uint8_t die_slows; // slides to a stop from this step on
};

const FormMoves& form_moves(uint32_t index);

struct FormState {
    uint32_t flags = 0;
    // As Tooie asks for them: end, start, every frame, interrupted.
    std::array<GameFunction, 4> functions;
};

// Banjo's two in the same race. They are no form's, so they come after those.
constexpr uint32_t kBanjoSledState = kFirstState + kFormCount * kStatesPerForm;
constexpr uint32_t kBanjoLosesState = kBanjoSledState + 1;

// The walrus while it sits on the sled.
constexpr bool is_sled_state(uint32_t state) {
    return state >= form_state(2, Move::Sled) && state <= form_state(2, Move::SledLose);
}

// The move for a state number, or null if it is not one of ours.
const FormState* form_state_info(uint32_t state);

// What the crocodile chews on now was the wrong thing.
void chews_on_wrong_thing();

// From the resources given to start_forms: Tooie's numbers for Kazooie's.
uint32_t form_asset(uint32_t kazooie_asset);
uint32_t form_sound(uint32_t kazooie_sound);

} // namespace tooie::kazooie

#endif
