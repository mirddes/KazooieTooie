#include <vector>

#include "../kazooie_dialog.hpp"
#include "../kazooie_forms/forms.hpp"
#include "../kazooie_layout.hpp"
#include "../kazooie_objects/game_call.hpp"
#include "../kazooie_save.hpp"
#include "mumbo.hpp"

// From chMumbo_detransformWarn and chMumbo_detransformTrigger in ch/mumbo.c,
// and the box they are tried against in gccube.c, in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint8_t kTrigger = 4; // category of a layout's record
constexpr uint16_t kMagicWeakens = 0x4C;
constexpr uint16_t kMagicEnds = 0x4D;

constexpr uint32_t kWarnedBefore = 0x1000 + 0x83;
constexpr uint32_t kEndedBefore = 0x1000 + 0x84;
// The long text the first time, the short one after that.
constexpr uint32_t kWeakText = 0xF5B;
constexpr uint32_t kEndText = 0xF5D;
constexpr uint32_t kMask = 0xE;

constexpr uint32_t kPlayerPosition = 0x800F5A00;

std::vector<std::vector<Record>> g_places;

struct {
    uint32_t map = 0;
    bool was_weak = false;
    bool ended = false;
} g_now;

void say(Game& game, uint8_t* rdram, uint32_t text, uint32_t before) {
    Conversation talk;
    talk.text = save().flag(before) ? text + 1 : text;
    talk.mask = kMask;
    save().set_flag(before, true);
    start_conversation(game, rdram, talk);
}

} // namespace

bool add_magic_places(uint32_t kazooie_map, std::span<const uint8_t> layout) {
    std::vector<Record> records;
    if (!read_layout(layout, records)) return false;
    std::erase_if(records, [](const Record& record) {
        return record.category != kTrigger ||
               (record.id != kMagicWeakens && record.id != kMagicEnds);
    });
    if (g_places.size() <= kazooie_map) g_places.resize(kazooie_map + 1);
    g_places[kazooie_map] = std::move(records);
    return true;
}

void update_magic(uint8_t* rdram, recomp_context* ctx, uint32_t player) {
    const uint32_t map = current_kazooie_map(rdram);
    if (map != g_now.map) g_now = {map};
    if (map >= g_places.size() || g_places[map].empty()) return;
    const auto form = static_cast<Form>(player_form(rdram, player));
    const bool changed = form >= Form::Termite && form <= Form::Bee;

    Game game(rdram, ctx);
    const gpr position = game.vector();
    game.call(kPlayerPosition, player, position);
    const auto inside = [&](const Record& place) {
        for (int axis = 0; axis < 3; axis++) {
            const auto at =
                static_cast<int32_t>(read_float(rdram, position + axis * 4));
            const int32_t radius = place.radius;
            if (at <= place.position[axis] - radius ||
                at >= place.position[axis] + radius) {
                return false;
            }
        }
        return true;
    };

    bool weak = false;
    bool ends = false;
    for (const Record& place : g_places[map]) {
        if (!changed || !inside(place)) continue;
        (place.id == kMagicEnds ? ends : weak) = true;
    }
    if (weak && !g_now.was_weak) say(game, rdram, kWeakText, kWarnedBefore);
    g_now.was_weak = weak;
    if (ends && !g_now.ended) {
        g_now.ended = true;
        say(game, rdram, kEndText, kEndedBefore);
        transform_player(game, rdram, player, Form::Banjo);
    }
}

} // namespace tooie::kazooie
