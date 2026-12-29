#include "pickup_counters.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>

#include "../kazooie_import.hpp"
#include "../kazooie_notes.hpp"
#include "collectable_places.hpp"
#include "collectables.hpp"
#include "counter_pictures.hpp"
#include "level_stats.hpp"

// Kazooie shows the notes, Jiggies and Jinjos of the level one is in
// (src/core2/code_BEF20.c in the Banjo-Kazooie decompilation,
// github.com/n64decomp/banjo-kazooie, CC0), and what one holds of Mumbo tokens and
// empty honeycombs. The Jinjos and honeycombs are pictures; see counter_pictures.cpp.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kShowCounter = 0x800D24E8;  // (counter, value, total)
constexpr uint32_t kSetCounter = 0x800D2770;   // (counter, value), unseen

// Tooie's table of counters, from number 0xC0: slot group, icon, style, and the
// value shown.
constexpr uint32_t kRows = 0x8011AFB0;
constexpr uint32_t kFirstRow = 0xC0;
constexpr uint32_t kRowSize = 12;

constexpr uint32_t kNotes = 0xD0;
constexpr uint32_t kJiggies = 0xD6;
constexpr uint32_t kTokens = 0x104;    // nothing in Tooie uses this one
constexpr uint32_t kCaterpillars = 0x103; // one of Tooie's bosses has this

constexpr uint8_t kPopUps = 9; // the slot group most of Tooie's counters use
constexpr uint8_t kPlainNumber = 0; // the style
constexpr uint8_t kTokenIcon = 0x51; // see kazooie_pause.cpp
constexpr uint8_t kCaterpillarIcon = 0x34; // the same

constexpr std::array kBorrowed = {kNotes, kJiggies, kTokens, kCaterpillars};
std::array<std::array<uint32_t, kRowSize / 4>, kBorrowed.size()> g_kept;
bool g_borrowed = false;

gpr row(uint32_t counter) {
    return static_cast<int32_t>(kRows + (counter - kFirstRow) * kRowSize);
}

void use_row(uint8_t* rdram, uint32_t counter, uint8_t icon) {
    MEM_B(0, row(counter)) = static_cast<int8_t>(kPopUps);
    MEM_B(1, row(counter)) = static_cast<int8_t>(icon);
    MEM_B(2, row(counter)) = static_cast<int8_t>(kPlainNumber);
}

constexpr float kLivesTime = 5.0F; // longer than a counter stays
float g_lives_picture = 0.0F;

void stop_lives_picture(uint8_t* rdram) {
    if (g_lives_picture <= 0.0F) return;
    g_lives_picture = 0.0F;
    set_lives_icon(rdram, false);
}

LevelStats here(uint8_t* rdram) {
    return level_stats(save(), collectable_places(),
                       level_of_map(current_kazooie_map(rdram)));
}

} // namespace

void borrow_counters(uint8_t* rdram) {
    if (g_borrowed) return;
    g_borrowed = true;
    for (size_t i = 0; i < kBorrowed.size(); i++) {
        for (uint32_t word = 0; word < kRowSize / 4; word++) {
            g_kept[i][word] =
                static_cast<uint32_t>(MEM_W(word * 4, row(kBorrowed[i])));
        }
    }
    use_row(rdram, kTokens, kTokenIcon);
    use_row(rdram, kCaterpillars, kCaterpillarIcon);
}

void return_counters(uint8_t* rdram) {
    if (!g_borrowed) return;
    g_borrowed = false;
    for (size_t i = 0; i < kBorrowed.size(); i++) {
        for (uint32_t word = 0; word < kRowSize / 4; word++) {
            MEM_W(word * 4, row(kBorrowed[i])) =
                static_cast<int32_t>(g_kept[i][word]);
        }
    }
}

void show_found(Game& game, uint8_t* rdram, Found kind) {
    // Some of these are in Tooie's Spiral Mountain (moved_honeycombs.cpp).
    if (kind == Found::Honeycomb) return show_honeycomb_ring();
    if (current_kazooie_map(rdram) == 0) return;
    const LevelStats stats = here(rdram);
    uint32_t counter = 0;
    Tally tally;
    switch (kind) {
        case Found::Note: counter = kNotes; tally = stats.notes; break;
        case Found::Jiggy: counter = kJiggies; tally = stats.jiggies; break;
        case Found::Jinjo: return show_jinjo_faces();
        case Found::Token: counter = kTokens; tally = stats.tokens; break;
        case Found::Honeycomb: return;
    }
    if (kind == Found::Token) tally.found = save().tokens_held();
    if (kind == Found::Jiggy) jiggies_shown();
    borrow_counters(rdram);
    if (kind == Found::Token) use_row(rdram, kTokens, kTokenIcon); // lives go there too
    // Tooie counts up from the last value it showed, which may be another level's.
    game.call(kSetCounter, counter, tally.found != 0 ? tally.found - 1 : 0);
    game.call(kShowCounter, counter, tally.found, tally.total);
    static const bool log = std::getenv("KT_COUNTER_TEST") != nullptr;
    if (log) {
        std::fprintf(stderr, "[counter] map 0x%02X: 0x%X shows %u\n",
                     current_kazooie_map(rdram), counter, tally.found);
    }
}

void show_caterpillars(Game& game, uint8_t* rdram, uint32_t held, uint32_t before) {
    if (current_kazooie_map(rdram) == 0) return;
    borrow_counters(rdram);
    stop_lives_picture(rdram);
    game.call(kSetCounter, kCaterpillars, before);
    game.call(kShowCounter, kCaterpillars, held, 0);
}

void show_lives_counter(Game& game, uint8_t* rdram, uint32_t held, uint32_t before) {
    keep_lives_picture(rdram, kLivesTime);
    // The tokens' counter, which nothing in Tooie's own worlds uses.
    if (current_kazooie_map(rdram) != 0) borrow_counters(rdram);
    use_row(rdram, kTokens, kCaterpillarIcon);
    game.call(kSetCounter, kTokens, before);
    game.call(kShowCounter, kTokens, held, 0);
}

void keep_lives_picture(uint8_t* rdram, float seconds) {
    g_lives_picture = std::max(g_lives_picture, seconds);
    set_lives_icon(rdram, true);
}

void step_lives_picture(uint8_t* rdram, float seconds) {
    if (g_lives_picture <= 0.0F) return;
    g_lives_picture -= seconds;
    if (g_lives_picture <= 0.0F) set_lives_icon(rdram, false);
}

uint32_t pause_notes(uint8_t* rdram) {
    // The lair has no notes. Its doors count all of them.
    const LevelStats stats = here(rdram);
    return stats.notes.total != 0 ? stats.notes.found : save().note_score();
}

uint32_t pause_jiggies(uint8_t* rdram) { return here(rdram).jiggies.found; }

} // namespace tooie::kazooie
