#include "tooie_kazooie_forms.h"

#include "../kazooie_objects/game_call.hpp"
#include "form_moves.hpp"
#include "forms.hpp"

// The sleds of Freezeezy Peak, from outside: sled_moves.hpp has what the player does
// on them, and kazooie_enemies/port/race.c decides when.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kSetState = 0x8009E5C8; // (player, state)
constexpr uint32_t kFall = 0x2F;           // Tooie's own, for Banjo
constexpr uint32_t kShowPart = 0x800DF744; // (part, whether) of the next model drawn
constexpr uint32_t kSledPart = 3;          // of the walrus's model
constexpr uint32_t kWalrus = 2;            // its place in the table of forms

constexpr uint32_t kFormRecord = 0xA0;
constexpr uint32_t kCurrentForm = 0x29;
constexpr uint32_t kStateRecord = 0x120;
constexpr uint32_t kCurrentState = 4;

// The pointers go through a gpr: it keeps the sign of the address, which adding an
// unsigned offset to MEM_W's int32_t loses. A player still being made has neither.
uint32_t current_state(uint8_t* rdram, gpr player) {
    const gpr states = MEM_W(kStateRecord, player);
    return states == 0 ? 0 : static_cast<uint32_t>(MEM_W(kCurrentState, states));
}

bool is_walrus(uint8_t* rdram, gpr player) {
    const gpr record = MEM_W(kFormRecord, player);
    return record != 0 && MEM_BU(kCurrentForm, record) == tooie_form(Form::Walrus);
}

} // namespace

Ride player_ride(uint8_t* rdram, gpr player) {
    const uint32_t state = current_state(rdram, player);
    if (state == kBanjoSledState) return Ride::Banjo;
    if (state == kBanjoLosesState || state == form_state(kWalrus, Move::SledLose)) {
        return Ride::Lost;
    }
    return is_sled_state(state) ? Ride::Walrus : Ride::None;
}

void start_ride(Game& game, uint8_t* rdram, gpr player, Ride ride) {
    const bool walrus = is_walrus(rdram, player);
    uint32_t state = 0;
    switch (ride) {
    case Ride::None: state = walrus ? form_state(kWalrus, Move::Idle) : kFall; break;
    case Ride::Walrus: state = walrus ? form_state(kWalrus, Move::Sled) : 0; break;
    case Ride::Banjo: state = kBanjoSledState; break;
    case Ride::Lost:
        state = walrus ? form_state(kWalrus, Move::SledLose) : kBanjoLosesState;
        break;
    }
    if (state != 0) game.call(kSetState, player, state);
}

} // namespace tooie::kazooie

extern "C" void tooie_kz_form_parts(uint8_t* rdram, recomp_context* ctx) {
    using namespace tooie::kazooie;
    const gpr player = ctx->r16;
    if (!is_walrus(rdram, player) || !is_sled_state(current_state(rdram, player))) return;
    Game game(rdram, ctx);
    game.call(kShowPart, kSledPart, 1);
}
