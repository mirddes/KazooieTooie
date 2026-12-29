#include "tooie_kazooie_forms.h"

#include <array>
#include <bit>
#include <cstdio>

#include "../kazooie_objects/game_call.hpp"
#include "../kazooie_save.hpp"
#include "form_moves.hpp"
#include "forms.hpp"

// Where Tooie looks something up by the player's form or state, these answer
// for Kazooie's. The tables themselves are full, so they stay as they are.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kPlayers = 0x80135490; // a pointer to each player
constexpr uint32_t kPlayerCount = 4;
constexpr uint32_t kTransform = 0x800F8730; // (player number, form)
constexpr uint32_t kFirstForm = tooie_form(Form::Termite);

// VOLATILE_FLAG_9D_SANDCASTLE_WISHY_WASHY
constexpr uint32_t kWashingMachineCheat = 0x1800 + 0x9D;

// Offsets in the player's record.
constexpr uint32_t kFormRecord = 0xA0;
constexpr uint32_t kCurrentForm = 0x29;
constexpr uint32_t kStateRecord = 0x120;
constexpr uint32_t kCurrentState = 4;

FormResources g_resources;

gpr guest(uint32_t address) { return static_cast<int32_t>(address); }

// Which of our forms this is, or kFormCount for one of Tooie's.
uint32_t form_index(uint32_t tooie_form_number) {
    const uint32_t index = tooie_form_number - kFirstForm;
    return index < kFormCount ? index : kFormCount;
}

uint32_t current_form(uint8_t* rdram, gpr player) {
    const gpr record = MEM_W(kFormRecord, player);
    return MEM_BU(kCurrentForm, record);
}

gpr player_record(uint8_t* rdram, uint32_t player) {
    if (player >= kPlayerCount) return 0;
    return MEM_W(player * 4, guest(kPlayers));
}

// A model that is always there, should a save ever hold a form without the
// Kazooie ROM to draw it: the bee.
constexpr uint32_t kSpareModel = 0x613;

uint32_t model(uint32_t index) {
    const uint32_t converted = form_asset(form_moves(index).model);
    return converted != 0 ? converted : kSpareModel;
}

void put(uint8_t* rdram, gpr at, int32_t value) { MEM_W(0, at) = value; }
void put(uint8_t* rdram, gpr at, float value) {
    MEM_W(0, at) = std::bit_cast<int32_t>(value);
}

} // namespace

uint32_t form_asset(uint32_t kazooie_asset) {
    return g_resources.asset == nullptr ? 0 : g_resources.asset(kazooie_asset);
}

uint32_t form_sound(uint32_t kazooie_sound) {
    return g_resources.sound == nullptr ? 0 : g_resources.sound(kazooie_sound);
}

void start_forms(const FormResources& resources) {
    g_resources = resources;
    for (uint32_t index = 0; index < kFormCount; index++) {
        const Form form = form_moves(index).form;
        if (form_ready(form)) continue;
        std::fprintf(stderr, "[kazooie] form %u is missing a model or animation\n",
                     static_cast<unsigned>(form));
    }
}

const FormResources& form_resources() { return g_resources; }

bool form_ready(Form form) {
    const uint32_t index = form_index(tooie_form(form));
    if (index == kFormCount) return true; // Tooie's own
    const FormMoves& moves = form_moves(index);
    for (const uint32_t asset : {moves.model, moves.idle, moves.walk, moves.jump,
                                 moves.hurt, moves.die}) {
        if (form_asset(asset) == 0) return false;
    }
    return form != Form::Crocodile ||
           (form_asset(kBiteAnimation) != 0 && form_asset(kCoughAnimation) != 0);
}

uint32_t player_form(uint8_t* rdram, uint32_t player) {
    const gpr record = player_record(rdram, player);
    if (record == 0) return 0;
    const uint32_t form = current_form(rdram, record);
    for (const Form own : {Form::Banjo, Form::Bee, Form::WashingMachine}) {
        if (form == tooie_form(own)) return static_cast<uint32_t>(own);
    }
    const uint32_t index = form_index(form);
    return index == kFormCount ? 0
                               : static_cast<uint32_t>(form_moves(index).form);
}

bool transform_player(uint8_t* rdram, recomp_context* ctx, uint32_t player,
                      Form form) {
    Game game(rdram, ctx);
    return transform_player(game, rdram, player, form);
}

bool transform_player(Game& game, uint8_t* rdram, uint32_t player, Form form) {
    if (form == Form::Banjo && save().flag(kWashingMachineCheat)) {
        form = Form::WashingMachine;
    }
    if (!form_ready(form) || player_record(rdram, player) == 0) return false;
    game.call(kTransform, player, tooie_form(form));
    return true;
}

static bool crocodile_does(uint8_t* rdram, uint32_t player, Move move) {
    const gpr record = player_record(rdram, player);
    if (record == 0) return false;
    const gpr states = MEM_W(kStateRecord, record);
    if (states == 0) return false;
    const uint32_t index = form_index(tooie_form(Form::Crocodile));
    return static_cast<uint32_t>(MEM_W(kCurrentState, states)) == form_state(index, move);
}

bool crocodile_is_biting(uint8_t* rdram, uint32_t player) {
    return crocodile_does(rdram, player, Move::Bite) ||
           crocodile_does(rdram, player, Move::Chew);
}

bool crocodile_is_chewing(uint8_t* rdram, uint32_t player) {
    return crocodile_does(rdram, player, Move::Chew);
}

void crocodile_eats(Game& game, uint8_t* rdram, uint32_t player, bool wrong) {
    constexpr uint32_t kSetState = 0x8009E5C8; // (player's record, state)
    if (wrong) {
        if (crocodile_is_chewing(rdram, player)) chews_on_wrong_thing();
        return;
    }
    if (!crocodile_is_biting(rdram, player)) return;
    const uint32_t index = form_index(tooie_form(Form::Crocodile));
    game.call(kSetState, player_record(rdram, player), form_state(index, Move::Chew));
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" int tooie_kz_form_state(uint8_t*, recomp_context* ctx, int query) {
    const auto state = static_cast<uint32_t>(ctx->r5);
    const FormState* const info = form_state_info(state);
    if (info == nullptr) return 0;
    if (query < 4) {
        ctx->r2 = guest(info->functions[query].address());
    } else if (query == 4) {
        ctx->r2 = (info->flags & static_cast<uint32_t>(ctx->r6)) != 0;
    } else if (state >= kBanjoSledState) {
        ctx->r2 = 0;
    } else {
        ctx->r2 = kFirstGroup + (state - kFirstState) / kStatesPerForm;
    }
    return 1;
}

extern "C" int tooie_kz_form_data(uint8_t* rdram, recomp_context* ctx,
                                  int entry) {
    const uint32_t index = form_index(current_form(rdram, ctx->r4));
    if (index == kFormCount) return 0;
    const FormMoves& moves = form_moves(index);
    const gpr first = ctx->r5, second = ctx->r6, third = ctx->r7;
    const auto state = [&](Move move) { ctx->r2 = form_state(index, move); };
    // On the sled it stays on the sled, whatever happens there.
    const gpr states = MEM_W(kStateRecord, ctx->r4);
    const bool sled = states != 0 &&
        is_sled_state(static_cast<uint32_t>(MEM_W(kCurrentState, states)));
    const uint16_t idle = sled ? kSledAnimation : moves.idle;
    const float idle_seconds = sled ? kSledSeconds : moves.idle_seconds;
    const auto pose = [&](uint32_t animation, float seconds) {
        put(rdram, first, static_cast<int32_t>(form_asset(animation)));
        put(rdram, second, seconds);
    };
    switch (entry) {
    case -1:
        // Whatever is not answered below is as for the washing machine, whose
        // voice is as high as Kazooie's forms' are.
        ctx->r2 = 0;
        return 1;
    case 0: case 2: case 3: case 4: case 5: case 7:
    case 9: case 10: case 11: // scenes, then rests
    case 12: case 13:
        pose(idle, idle_seconds);
        return 1;
    case 1: // walking in a scene
        pose(moves.walk, moves.walk_slowest);
        return 1;
    case 6: // one more scene, with where to start and stop
        pose(idle, idle_seconds);
        put(rdram, third, 0.0F);
        put(rdram, MEM_W(0x10, ctx->r29), 1.0F);
        return 1;
    case 8:
        put(rdram, first, static_cast<int32_t>(form_asset(idle)));
        put(rdram, second, 0.0F);
        put(rdram, third, 1.0F);
        return 1;
    case 20: state(Move::Die); return 1;
    case 21: case 22: case 23: state(sled ? Move::SledDrone : Move::Drone); return 1;
    case 24: state(sled ? Move::SledFall : Move::Fall); return 1;
    case 25: state(sled ? Move::SledJump : Move::Jump); return 1;
    case 26: state(Move::Hurt); return 1;
    case 27: state(Move::Bounce); return 1;
    case 29: case 31: case 32: state(sled ? Move::SledRest : Move::Rest); return 1;
    case 34: case 35: state(sled ? Move::Sled : Move::Idle); return 1;
    default: return 0;
    }
}

extern "C" int tooie_kz_form_model(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t index = form_index(static_cast<uint32_t>(ctx->r5));
    if (index == kFormCount) return 0;
    MEM_H(0, ctx->r6) = static_cast<int16_t>(model(index));
    MEM_H(0, ctx->r7) = 0;
    return 1;
}

extern "C" int tooie_kz_form_shadow_model(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t index = form_index(static_cast<uint32_t>(ctx->r4));
    if (index == kFormCount) return 0;
    put(rdram, ctx->r5, 0);
    ctx->r2 = model(index);
    return 1;
}

extern "C" int tooie_kz_form_size(uint8_t* rdram, recomp_context* ctx,
                                  int count) {
    if (form_index(current_form(rdram, ctx->r4)) == kFormCount) return 0;
    // Tooie's tables still say 50 for Kazooie's old numbers.
    const std::array<gpr, 3> places{ctx->r5, ctx->r6, ctx->r7};
    for (int i = 0; i < count; i++) put(rdram, places[i], 50.0F);
    if (count == 0) ctx->f0.fl = 1.0F;
    return 1;
}

extern "C" void tooie_kz_form_health(recomp_context* ctx) {
    if (form_index(static_cast<uint32_t>(ctx->r4)) != kFormCount) {
        ctx->r4 = tooie_form(Form::Banjo);
    }
}

extern "C" int tooie_kz_form_health_moves(recomp_context* ctx) {
    const bool from = form_index(static_cast<uint32_t>(ctx->r4)) != kFormCount;
    const bool to = form_index(static_cast<uint32_t>(ctx->r5)) != kFormCount;
    if (from) ctx->r4 = tooie_form(Form::Banjo);
    if (to) ctx->r5 = tooie_form(Form::Banjo);
    // Between Banjo and one of these there is nothing to move.
    return (from || to) && ctx->r4 == ctx->r5;
}
