#include "egg_kinds.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <iterator>

namespace tooie::kazooie {
namespace {

constexpr uint32_t kLearned = 0x800C6E38; // (move)
constexpr float kShownFor = 1.0F;         // seconds, as for Tooie's nests

struct Kind {
    uint32_t item;   // Tooie's; these and the moves are from the table in chnests
    uint32_t move;   // 0 for none
    uint16_t tooie;  // Tooie's own sprite of the egg
    uint16_t asset;  // where our copy of it is kept
};
constexpr std::array kKinds = {
    Kind{0x40, 0, 0x9D7, 0x1B43},    // blue
    Kind{0x41, 0x2C, 0x9C1, 0x1B44}, // fire
    Kind{0x43, 0x2D, 0x9C2, 0x1B45}, // grenade
    Kind{0x42, 0x2F, 0x9C0, 0x1B46}, // ice
    Kind{0x44, 0x2E, 0x9C5, 0x1B47}, // clockwork
};

bool g_has_pictures = false;
size_t g_now = 0;
float g_seconds = 0.0F;

// Tooie's sprites; see convert_sprite in kazooie_sprite.cpp.
constexpr uint32_t kFrames = 10;
constexpr uint32_t kTrueColour = 0x400;
constexpr size_t kHeader = 0x1C;
constexpr size_t kFrame = 12;
constexpr size_t kVertex = 16;
// Four game frames for each picture, over and over, and as for Kazooie's eggs
// some turn the other way. Tooie's file has 0, which would keep them still.
constexpr uint32_t kTumbling = 0x4680;

uint32_t half(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}
void put_half(std::span<uint8_t> b, size_t at, uint32_t value) {
    b[at] = static_cast<uint8_t>(value >> 8);
    b[at + 1] = static_cast<uint8_t>(value);
}

// Tooie's eggs have their middle on their position. Kazooie's loose ones stand on
// it, so these are moved up. They are already the size of Kazooie's.
bool make_loose(std::span<uint8_t> sprite) {
    if (sprite.size() < kHeader + kFrames * kFrame) return false;
    if (half(sprite, 0) != kFrames || half(sprite, 2) != kTrueColour) return false;
    const size_t vertices = size_t{half(sprite, 0x14)} << 16 | half(sprite, 0x16);
    const size_t end = size_t{half(sprite, 0x18)} << 16 | half(sprite, 0x1A);
    if (vertices >= end || end > sprite.size() || (end - vertices) % kVertex != 0) {
        return false;
    }
    int32_t lowest = 0;
    for (size_t at = vertices; at < end; at += kVertex) {
        lowest = std::min<int32_t>(lowest, static_cast<int16_t>(half(sprite, at + 2)));
    }
    for (size_t at = vertices; at < end; at += kVertex) {
        put_half(sprite, at + 2, half(sprite, at + 2) - static_cast<uint32_t>(lowest));
    }
    for (size_t i = 0; i < kFrames; i++) {
        put_half(sprite, kHeader + i * kFrame + 2, half(sprite, 0xA) - 1);
    }
    put_half(sprite, 0x10, kTumbling);
    return true;
}

} // namespace

void add_egg_pictures(const TooieAsset& tooie_asset, std::vector<Asset>& assets) {
    std::vector<Asset> eggs;
    for (const Kind& kind : kKinds) {
        std::vector<uint8_t> sprite = tooie_asset(kind.tooie);
        if (!make_loose(sprite)) {
            std::fprintf(stderr, "[kazooie] cannot use Tooie's egg sprite 0x%03X\n",
                         kind.tooie);
            return;
        }
        eggs.push_back({kind.asset, std::move(sprite)});
    }
    std::ranges::move(eggs, std::back_inserter(assets));
    g_has_pictures = true;
}

void restart_egg_kinds() {
    g_now = 0;
    g_seconds = 0.0F;
}

void update_egg_kinds(Game& game) {
    if (!g_has_pictures) return;
    g_seconds += game.seconds();
    if (g_seconds < kShownFor) return;
    g_seconds = 0.0F;
    for (size_t tried = 0; tried < kKinds.size(); tried++) {
        g_now = (g_now + 1) % kKinds.size();
        if (g_now == 0) return;
        game.call(kLearned, kKinds[g_now].move);
        if (game.result() != 0) return;
    }
}

uint32_t egg_item() { return kKinds[g_now].item; }
uint16_t egg_picture() { return g_has_pictures ? kKinds[g_now].asset : 0; }

} // namespace tooie::kazooie
