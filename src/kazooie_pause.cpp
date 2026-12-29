#include "tooie_kazooie.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string_view>

#include "kazooie_import.hpp"
#include "kazooie_models.hpp"
#include "kazooie_notes.hpp"
#include "kazooie_objects/collectable_places.hpp"
#include "kazooie_objects/collectables.hpp"
#include "kazooie_objects/extra_lives.hpp"
#include "kazooie_objects/game_call.hpp"
#include "kazooie_objects/level_stats.hpp"
#include "kazooie_objects/pickup_counters.hpp"
#include "kazooie_save.hpp"

// Kazooie's levels in Tooie's pause menu. Tooie's "view totals" has page 2 for
// the whole game and 3 to 13 for its worlds. Kazooie's come after those: one for
// the whole game, then one for each level the player has been to. The rows, the
// arrows and the way they slide in are Tooie's own (overlay gcnewpause).
namespace tooie::kazooie {
namespace {

constexpr uint32_t kFirstTotalsPage = 2; // Tooie's; there is always this one
constexpr uint32_t kTotalsPage = 14;     // the first past Tooie's
constexpr uint32_t kFirstLevelPage = kTotalsPage + 1;
constexpr uint32_t kPagesEnd = kFirstLevelPage + kLevelsInOrder.size();

constexpr uint32_t kSeconds = 0x800D9004;
constexpr uint32_t kShowValue = 0x800FA708; // (value, slot, icon, style)
constexpr uint32_t kUpdateSlot = 0x800FA818; // these four: (slot, icon)
constexpr uint32_t kIsShown = 0x800FA8E8;
constexpr uint32_t kIsHidden = 0x800FA934;
constexpr uint32_t kHideSlot = 0x800FAAB4;
constexpr uint32_t kSetTotal = 0x800FA9B4; // (slot, total)
constexpr uint32_t kStaySlot = 0x800FA240; // (slot, 0 to slide away)
constexpr uint32_t kFirstSlot = 0x1B;      // the slots of these pages
constexpr uint32_t kLastSlot = 0x22;

// Where a row goes and its picture, as on Tooie's pages (table at 0x80802130).
struct Row {
    uint32_t slot;
    uint32_t icon;
};
constexpr Row kJiggyRow{0x1B, 0x08};
constexpr Row kHoneycombRow{0x1C, 0x0C};
constexpr Row kTokenRow{0x1D, 0x51}; // in the place of Cheato's pages
constexpr Row kNoteRow{0x1F, 0x02};
constexpr Row kJinjoRow{0x20, 0x16};
constexpr Row kTimeRow{0x22, 0x1B};
constexpr Row kLivesRow{0x1E, 0x34};     // found; see set_lives_icon
constexpr Row kLivesHeldRow{0x21, 0x34}; // left to use
constexpr uint32_t kOutOf = 6; // styles: found / total, and a time
constexpr uint32_t kTime = 4;
constexpr uint32_t kPlain = 0;

// Icon 0x51 is a second glowbo that nothing shows. It becomes the Mumbo token.
constexpr uint32_t kIconTable = 0x8B0; // in the overlay scinfobar
constexpr uint32_t kIconSize = 12;
constexpr int16_t kSpareIconPicture = 0x0C06;
constexpr int8_t kTokenLower = 8; // its middle is not where Tooie's icons have it
// Icon 0x34 is a second 0xF, and nothing shows it either. It becomes a caterpillar.
constexpr uint32_t kCaterpillarIcon = 0x34;
constexpr int16_t kSpareCaterpillarPicture = 0x0BAE;
constexpr uint16_t kCaterpillarPortrait = 0x809; // Kazooie's, from its text box
constexpr uint16_t kLifePortrait = 0x80E;        // the same, of the extra life
uint32_t g_icons_at = 0; // the overlay, once it has been loaded

// Tooie's menu object: the page shown, and which way it is going.
constexpr uint32_t kPage = 0x1;

constexpr uint32_t kTitleRoom = 0x40; // added to the end of the menu object
constexpr uint32_t kObjectSize = 0x30; // what Tooie adds to the size in r2
uint32_t g_title_at = 0;
int32_t g_direction = 0;
uint32_t g_last_page = 0; // the last one drawn

std::string_view title(uint32_t page) {
    if (page == kTotalsPage) return "KAZOOIE TOTALS";
    switch (kLevelsInOrder[page - kFirstLevelPage]) {
        case 0x1: return "MUMBO'S MOUNTAIN";
        case 0x2: return "TREASURE TROVE COVE";
        case 0x3: return "CLANKER'S CAVERN";
        case 0x4: return "BUBBLEGLOOP SWAMP";
        case 0x5: return "FREEZEEZY PEAK";
        case 0x6: return "GRUNTY'S LAIR";
        case 0x7: return "GOBI'S VALLEY";
        case 0x8: return "CLICK CLOCK WOOD";
        case 0x9: return "RUSTY BUCKET BAY";
        case 0xA: return "MAD MONSTER MANSION";
        default: return "OLD SPIRAL MOUNTAIN";
    }
}

LevelStats page_stats(uint32_t page) {
    return page == kTotalsPage
               ? total_stats(save(), collectable_places())
               : level_stats(save(), collectable_places(),
                             kLevelsInOrder[page - kFirstLevelPage]);
}

uint32_t current_level(uint8_t* rdram) {
    return level_of_map(current_kazooie_map(rdram));
}

uint32_t page_of_level(uint32_t level) {
    for (uint32_t i = 0; i < kLevelsInOrder.size(); i++) {
        if (kLevelsInOrder[i] == level) return kFirstLevelPage + i;
    }
    return 0;
}

bool has_page(uint8_t* rdram, uint32_t page) {
    if (page != kTotalsPage) {
        return kLevelsInOrder[page - kFirstLevelPage] == current_level(rdram) ||
               level_visited(page_stats(page));
    }
    for (uint32_t level = kFirstLevelPage; level < kPagesEnd; level++) {
        if (has_page(rdram, level)) return true;
    }
    return false;
}

bool is_ours(uint32_t page) { return page >= kTotalsPage && page < kPagesEnd; }

// As Tooie's 0x80801844. False once the row has finished moving.
bool move_row(Game& game, Row row, uint32_t value, uint32_t style,
              int32_t direction) {
    if (direction == 1) {
        game.call(kShowValue, value, row.slot, row.icon, style);
        return true;
    }
    if (direction == -1) {
        game.call(kHideSlot, row.slot, row.icon);
        game.call(kIsHidden, row.slot, row.icon);
        return game.result() == 0;
    }
    game.call(kUpdateSlot, row.slot, row.icon);
    game.call(kIsShown, row.slot, row.icon);
    return game.result() == 1;
}

bool move_tally(Game& game, Row row, const Tally& tally, int32_t direction) {
    if (tally.total == 0) return false;
    if (direction == 1) game.call(kSetTotal, row.slot, tally.total);
    return move_row(game, row, tally.found, kOutOf, direction);
}

// A page's pictures wait for the next one to use them. Kazooie's pages and
// Tooie's have different rows, so what is not used again has to leave.
void clear_page(Game& game) {
    for (uint32_t slot = kFirstSlot; slot <= kLastSlot; slot++) {
        game.call(kStaySlot, slot, 0);
    }
}

bool move_page(Game& game, uint32_t page, int32_t direction) {
    const LevelStats stats = page_stats(page);
    bool moving = false;
    moving |= move_tally(game, kJiggyRow, stats.jiggies, direction);
    moving |= move_tally(game, kHoneycombRow, stats.honeycombs, direction);
    moving |= move_tally(game, kTokenRow, stats.tokens, direction);
    moving |= move_tally(game, kNoteRow, stats.notes, direction);
    moving |= move_tally(game, kJinjoRow, stats.jinjos, direction);
    moving |= move_tally(game, kLivesRow, stats.lives, direction);
    moving |= move_row(game, kLivesHeldRow, save().lives_held(), kPlain, direction);
    moving |= move_row(game, kTimeRow, stats.seconds, kTime, direction);
    return moving;
}

} // namespace

void show_caterpillar_icon(uint8_t* rdram, uint32_t code_base) {
    const gpr icon =
        static_cast<int32_t>(code_base + kIconTable + kCaterpillarIcon * kIconSize);
    const uint16_t picture = tooie_asset(kCaterpillarPortrait);
    if (MEM_H(0, icon) != kSpareCaterpillarPicture || picture == 0) return;
    MEM_H(0, icon) = static_cast<int16_t>(picture);
    g_icons_at = code_base;
}

// The game looks the picture up each time it draws, so the caterpillar's icon can be
// the extra life's while that is on the screen.
void set_lives_icon(uint8_t* rdram, bool lives) {
    if (g_icons_at == 0) return;
    const gpr icon =
        static_cast<int32_t>(g_icons_at + kIconTable + kCaterpillarIcon * kIconSize);
    const uint16_t caterpillar = tooie_asset(kCaterpillarPortrait);
    const uint16_t life = tooie_asset(kLifePortrait);
    const auto now = static_cast<uint16_t>(MEM_HU(0, icon));
    if (life == 0 || (now != caterpillar && now != life)) return; // not loaded any more
    MEM_H(0, icon) = static_cast<int16_t>(lives ? life : caterpillar);
}

void show_token_icon(uint8_t* rdram, uint32_t code_base) {
    const gpr icon =
        static_cast<int32_t>(code_base + kIconTable + kTokenRow.icon * kIconSize);
    if (MEM_H(0, icon) != kSpareIconPicture) return;
    MEM_H(0, icon) = static_cast<int16_t>(kTokenSprite);
    MEM_B(3, icon) = kTokenLower;
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

// Before the menu object is made; its size, but for kObjectSize, is in r2.
extern "C" void tooie_kz_pause_room(uint8_t*, recomp_context* ctx) {
    if (!save().enabled()) return;
    g_title_at = static_cast<uint32_t>(ctx->r2) + kObjectSize;
    ctx->r2 = static_cast<int32_t>(static_cast<uint32_t>(ctx->r2) + kTitleRoom);
}

// (page, direction): the next page that way, or the same one if there is none.
extern "C" int tooie_kz_pause_next(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return 0;
    const auto page = static_cast<uint32_t>(ctx->r4) & 0xFF;
    g_direction = static_cast<int32_t>(ctx->r5);
    if (!is_ours(page) || g_direction == 0) return 0;
    uint32_t next = page;
    do {
        next += g_direction > 0 ? 1U : ~0U;
    } while (is_ours(next) && !has_page(rdram, next));
    if (next < kTotalsPage) {
        // Tooie finds the last of its own pages from here.
        ctx->r4 = kTotalsPage;
        ctx->r5 = -1;
        return 0;
    }
    ctx->r2 = is_ours(next) ? next : page;
    return 1;
}

// Tooie has chosen the next page (in r2), and was told the page at 0x20(sp).
extern "C" void tooie_kz_pause_last(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled() || g_direction <= 0) return;
    const auto page = static_cast<uint32_t>(MEM_W(0x20, ctx->r29)) & 0xFF;
    if (page < kFirstTotalsPage || static_cast<uint32_t>(ctx->r2) != page) return;
    if (has_page(rdram, kTotalsPage)) ctx->r2 = kTotalsPage;
}

// The page that "view totals" opens on.
extern "C" int tooie_kz_pause_first(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return 0;
    const uint32_t page = page_of_level(current_level(rdram));
    if (page == 0) return 0;
    ctx->r2 = page;
    return 1;
}

// (menu, page, direction): moves the page's rows. r2 is 0 when they are done.
extern "C" int tooie_kz_pause_page(uint8_t* rdram, recomp_context* ctx) {
    const auto page = static_cast<uint32_t>(ctx->r5) & 0xFF;
    if (!save().enabled()) return 0;
    const auto direction = static_cast<int32_t>(ctx->r6);
    if (page != g_last_page && direction == 1) {
        if (is_ours(page) || is_ours(g_last_page)) {
            Game game(rdram, ctx);
            clear_page(game);
        }
        g_last_page = page;
    }
    if (!is_ours(page)) return 0;
    keep_lives_picture(rdram, 0.5F); // it is set back once the game goes on
    bool moving = false;
    {
        Game game(rdram, ctx);
        moving = move_page(game, page, direction);
    }
    ctx->r2 = moving ? 1 : 0;
    return 1;
}

// Tooie has looked up the page's title (in r2). The menu is at 0x18(sp).
extern "C" void tooie_kz_pause_title(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = MEM_W(0x18, ctx->r29);
    const uint32_t page = MEM_BU(kPage, menu);
    if (!save().enabled() || !is_ours(page) || g_title_at == 0) return;
    const std::string_view text = title(page);
    const gpr at = menu + g_title_at;
    for (uint32_t i = 0; i < kTitleRoom; i++) {
        MEM_B(i, at) = i < text.size() ? static_cast<int8_t>(text[i]) : 0;
    }
    ctx->r2 = at;
}

// Tooie has counted its own Jiggies (kind 1) or notes (6), in r2, for the counters
// at the edge of the pause screen.
extern "C" void tooie_kz_pause_count(uint8_t* rdram, recomp_context* ctx, int kind) {
    if (!save().enabled() || current_level(rdram) == 0) return;
    borrow_counters(rdram);
    ctx->r2 = kind == 1 ? pause_jiggies(rdram) : pause_notes(rdram);
}

// Where Tooie counts the time spent in its own world, once a frame.
extern "C" void tooie_kz_play_time(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return;
    update_lives(rdram, ctx);
    const uint32_t level = current_level(rdram);
    if (level == 0) {
        return_counters(rdram);
        return;
    }
    static float part = 0.0F; // of a second
    {
        Game game(rdram, ctx);
        game.call(kSeconds);
        part += std::clamp(game.float_result(), 0.0F, 1.0F);
    }
    if (part < 1.0F) return;
    part -= 1.0F;
    save().add_level_seconds(level, 1);
}
