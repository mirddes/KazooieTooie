#include "extra_health.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <utility>

#include "../kazooie_audio.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_save.hpp"
#include "tooie_kazooie.h"

namespace tooie::kazooie {
namespace {

// Three bytes for each form: an icon, the health and the most there can be.
constexpr uint32_t kTable = 0x8011B640;
constexpr uint32_t kForms = 20;
constexpr uint32_t kBanjoForm = 1;
// Honey B's upgrades leave this form alone (func_800D4F9C), so Kazooie's do too.
constexpr uint32_t kNeverUpgraded = 2;
constexpr uint32_t kCurrentForm = 0x8008FD48;
constexpr uint32_t kLoadSprite = 0x800D674C; // (asset)
constexpr uint32_t kPlaySound = 0x800C3E88;
constexpr int kGuhHuh = 0x3EA; // enum sfx_e

constexpr uint32_t kMostUpgrades = 3;
constexpr uint32_t kDoubleHealth = kProgressFlags + 0xB9;

struct Upgrades {
    uint32_t honeycombs = 0;
    bool doubled = false;
    bool operator==(const Upgrades&) const = default;
};

std::array<uint32_t, kForms> g_tooie_most{}; // before Kazooie's; 0 is no health
Upgrades g_counted;
Upgrades g_applied;
bool g_new_game = false; // Tooie has just filled everyone's health
bool g_fill = false;
bool g_red_sprite = false;
uint32_t g_red = 0; // how many of the honeycombs being drawn are red

gpr entry(uint32_t form) { return static_cast<int32_t>(kTable + form * 3); }

uint32_t most_health(uint32_t form, const Upgrades& upgrades) {
    const uint32_t most = g_tooie_most[form];
    if (most == 0 || form == kNeverUpgraded) return most;
    return upgrades.doubled ? (most + kMostUpgrades) * 2 : most + upgrades.honeycombs;
}

// Whether a counter of `total` is the player's doubled health, and not that of a
// form that is never upgraded or of something else.
bool shows_doubled(uint8_t* rdram, recomp_context* ctx, uint32_t total) {
    if (!g_applied.doubled) return false;
    Game game(rdram, ctx);
    game.call(kCurrentForm);
    uint32_t form = static_cast<uint32_t>(game.result());
    if (form == 9) form = 1; // as func_800D4E7C does
    return form < kForms && form != kNeverUpgraded &&
           g_tooie_most[form] != 0 && total == most_health(form, g_applied);
}

} // namespace

std::vector<uint8_t> red_health_sprite(std::span<const uint8_t> tooie_honeycomb,
                                       std::span<const uint8_t> kazooie_rom) {
    constexpr uint32_t kGold = 0x7DD;
    constexpr uint32_t kRed = 0x7EA;
    constexpr size_t kTooiePalette = 0x28;
    constexpr size_t kPalette = 48; // of Kazooie's two, 256 colours, one picture
    constexpr size_t kTexels = 568;
    constexpr size_t kTexelCount = 32 * 27;
    constexpr size_t kAlike = 4;
    const std::vector<uint8_t> gold = read_asset(kazooie_rom, kGold);
    const std::vector<uint8_t> red = read_asset(kazooie_rom, kRed);
    if (tooie_honeycomb.size() < kTooiePalette + 32 ||
        gold.size() < kTexels + kTexelCount || red.size() < kTexels + kTexelCount) {
        return {};
    }
    const auto be16 = [](std::span<const uint8_t> b, size_t at) {
        return uint32_t{b[at]} << 8 | b[at + 1];
    };
    if (be16(tooie_honeycomb, 0) != 1 || be16(tooie_honeycomb, 2) != 1 ||
        be16(tooie_honeycomb, 0x12) != kTooiePalette) {
        return {};
    }
    const auto pixel = [&](std::span<const uint8_t> picture, size_t texel) {
        return be16(picture, kPalette + picture[kTexels + texel] * size_t{2});
    };
    const auto part = [](uint32_t colour, int shift) {
        return static_cast<int32_t>(colour >> shift & 0x1F);
    };
    std::vector<uint8_t> out(tooie_honeycomb.begin(), tooie_honeycomb.end());
    // Each colour becomes that of the red pixels where the gold one is most like it.
    for (size_t i = 0; i < 16; i++) {
        const size_t at = kTooiePalette + i * 2;
        const uint32_t colour = be16(out, at);
        if ((colour & 1) == 0) continue;
        std::vector<std::pair<int32_t, size_t>> alike;
        for (size_t texel = 0; texel < kTexelCount; texel++) {
            const uint32_t other = pixel(gold, texel);
            if ((other & pixel(red, texel) & 1) == 0) continue;
            int32_t away = 0;
            for (const int shift : {11, 6, 1}) {
                const int32_t d = part(colour, shift) - part(other, shift);
                away += d * d;
            }
            alike.emplace_back(away, texel);
        }
        if (alike.size() < kAlike) return {};
        std::ranges::sort(alike);
        uint32_t made = 1;
        for (const int shift : {11, 6, 1}) {
            int32_t sum = 0;
            for (size_t n = 0; n < kAlike; n++) sum += part(pixel(red, alike[n].second), shift);
            made |= static_cast<uint32_t>(sum / static_cast<int32_t>(kAlike)) << shift;
        }
        out[at] = static_cast<uint8_t>(made >> 8);
        out[at + 1] = static_cast<uint8_t>(made);
    }
    while (out.size() % 16 != 0) out.push_back(0);
    g_red_sprite = true;
    return out;
}

void count_honeycombs() {
    g_counted.honeycombs = std::min(save().honeycombs() / 6, kMostUpgrades);
}

void gain_health(Game& game) {
    count_honeycombs();
    g_fill = true;
    game.call(kPlaySound, kazooie_sound(kGuhHuh));
}

int most_health(uint8_t* rdram) { return MEM_BU(2, entry(kBanjoForm)); }

void fill_health(uint8_t* rdram) {
    if (MEM_BU(1, entry(kBanjoForm)) == 0) return;
    MEM_B(1, entry(kBanjoForm)) = MEM_B(2, entry(kBanjoForm));
}

void update_health(uint8_t* rdram) {
    g_counted.doubled = save().flag(kDoubleHealth);
    if (g_counted != g_applied || g_fill) {
        for (uint32_t form = 0; form < kForms; form++) {
            if (g_tooie_most[form] == 0) continue;
            const uint32_t most = most_health(form, g_counted);
            const uint32_t health = MEM_BU(1, entry(form));
            const bool fill = (g_fill || g_new_game) && health != 0;
            MEM_B(2, entry(form)) = static_cast<int8_t>(most);
            MEM_B(1, entry(form)) = static_cast<int8_t>(fill ? most : std::min(health, most));
        }
        g_applied = g_counted;
        std::fprintf(stderr, "[kazooie] most health %u: %u in Tooie, %u for honeycombs%s\n",
                     most_health(1, g_applied), g_tooie_most[1], g_applied.honeycombs,
                     g_applied.doubled ? ", doubled" : "");
    }
    g_fill = g_new_game = false;
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

// func_800D517C fills everyone's health: at the start of a game, and when Honey B
// gives an upgrade. The most for the form before r17 is in r16.
extern "C" void tooie_kz_most_health(uint8_t*, recomp_context* ctx) {
    const uint32_t form = static_cast<uint32_t>(ctx->r17) - 1;
    if (form >= kForms) return;
    if (form == 0) {
        count_honeycombs();
        g_counted.doubled = save().flag(kDoubleHealth);
        g_applied = g_counted;
        g_new_game = true;
    }
    g_tooie_most[form] = static_cast<uint32_t>(ctx->r16);
    ctx->r16 = static_cast<int32_t>(most_health(form, g_applied));
}

// The row of honeycombs: r19 are full, of r17. Doubled health is shown as in
// Kazooie, as half as many of which the first ones are red.
extern "C" void tooie_kz_health_row(uint8_t* rdram, recomp_context* ctx) {
    g_red = 0;
    const uint32_t total = static_cast<uint32_t>(ctx->r17);
    if (!shows_doubled(rdram, ctx, total)) return;
    const uint32_t row = total / 2;
    const uint32_t full = static_cast<uint32_t>(ctx->r19);
    if (full > row) g_red = full - row;
    ctx->r17 = static_cast<int32_t>(row);
}

// How long that row is, from the total in r2.
extern "C" void tooie_kz_health_length(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t total = static_cast<uint32_t>(ctx->r2);
    if (shows_doubled(rdram, ctx, total)) ctx->r2 = static_cast<int32_t>(total / 2);
}

// Honeycomb r16 is about to be drawn with the picture in r5.
extern "C" void tooie_kz_health_picture(uint8_t* rdram, recomp_context* ctx) {
    if (!g_red_sprite || static_cast<uint32_t>(ctx->r16) >= g_red) return;
    uint32_t red = 0;
    {
        Game game(rdram, ctx);
        game.call(kLoadSprite, kRedHealthSprite);
        red = game.result();
    }
    if (red != 0) ctx->r5 = static_cast<int32_t>(red);
}
