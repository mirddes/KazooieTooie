#include "tooie_kazooie.h"

#include <array>

#include "kazooie_actors.hpp"
#include "kazooie_import.hpp"
#include "kazooie_layout.hpp"
#include "kazooie_objects/egg_kinds.hpp"
#include "kazooie_objects/lair_progress.hpp"
#include "kazooie_save.hpp"

using namespace tooie::kazooie;

namespace {

uint32_t argument(gpr value) { return static_cast<uint32_t>(value); }

std::array<uint8_t, kSaveBlockSize> read_block(uint8_t* rdram, gpr block) {
    std::array<uint8_t, kSaveBlockSize> bytes;
    for (size_t i = 0; i < bytes.size(); i++) bytes[i] = MEM_BU(i, block);
    return bytes;
}

} // namespace

extern "C" int tooie_kz_flag_get(uint8_t*, recomp_context* ctx) {
    const uint32_t flag = argument(ctx->r4);
    if (!save().owns_flag(flag)) return 0;
    ctx->r2 = save().flag(flag);
    return 1;
}

extern "C" int tooie_kz_flag_set(uint8_t*, recomp_context* ctx) {
    const uint32_t flag = argument(ctx->r4);
    if (!save().owns_flag(flag)) return 0;
    save().set_flag(flag, argument(ctx->r5) != 0);
    return 1;
}

extern "C" int tooie_kz_flag_get_bits(uint8_t*, recomp_context* ctx) {
    const uint32_t first = argument(ctx->r4);
    if (!save().owns_flag(first)) return 0;
    ctx->r2 = static_cast<int32_t>(save().flag_bits(first, argument(ctx->r5)));
    return 1;
}

extern "C" int tooie_kz_flag_set_bits(uint8_t*, recomp_context* ctx) {
    const uint32_t first = argument(ctx->r4);
    if (!save().owns_flag(first)) return 0;
    save().set_flag_bits(first, argument(ctx->r5), argument(ctx->r6));
    return 1;
}

extern "C" void tooie_kz_save(uint8_t* rdram, gpr block) {
    if (!save().enabled()) return;
    const auto before = read_block(rdram, block);
    auto after = before;
    save().on_save(after);
    for (size_t i = 0; i < after.size(); i++) {
        if (after[i] != before[i]) MEM_B(i, block) = static_cast<int8_t>(after[i]);
    }
}

extern "C" void tooie_kz_load(uint8_t* rdram, gpr block) {
    if (!save().enabled()) return;
    save().on_load(read_block(rdram, block));
    give_test_supply(save());
}

extern "C" void tooie_kz_new_game(void) {
    save().on_new_game();
    give_test_supply(save());
}

extern "C" int tooie_kz_actor(uint8_t*, recomp_context* ctx) {
    const uint32_t function = actor_info_function(argument(ctx->r4));
    if (function == 0) return 0;
    ctx->r2 = static_cast<int32_t>(function);
    return 1;
}

extern "C" void tooie_kz_layout(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r4 = tooie::kazooie::layout_number(static_cast<uint32_t>(ctx->r4));
}

extern "C" void tooie_kz_begin(recomp_context* ctx) {
    ctx->r4 = static_cast<int32_t>(map_to_begin_in(argument(ctx->r4)));
}

extern "C" int tooie_kz_prop(uint8_t* rdram, recomp_context* ctx, int is_model) {
    const uint32_t number = MEM_HU(0, ctx->r4) >> 4;
    if (number < kKazooieProps) return 0;
    const uint32_t kazooie = number - kKazooieProps;
    const bool egg = is_model == 0 && kazooie == kBlueEggSprite - kFirstPropSprite;
    ctx->r2 = egg && egg_picture() != 0 ? egg_picture() : prop_asset(kazooie, is_model != 0);
    return 1;
}
