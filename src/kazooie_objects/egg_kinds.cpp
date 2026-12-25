#include "egg_kinds.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#include "../kazooie_import.hpp"
#include "../kazooie_notes.hpp"
#include "kazooie_sprite.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kLearned = 0x800C6E38; // (move)
constexpr float kShownFor = 1.0F;         // seconds, as for Tooie's nests

struct Kind {
    uint32_t item;   // Tooie's; these and the moves are from the table in chnests
    uint32_t move;   // 0 for none
    uint16_t asset;
    std::array<float, 3> colour;
};
constexpr std::array kKinds = {
    Kind{0x40, 0, 0, {}},
    Kind{0x41, 0x2C, 0x1B43, {1.0F, 0.2F, 0.1F}},   // fire
    Kind{0x43, 0x2D, 0x1B44, {0.3F, 0.85F, 0.2F}},  // grenade
    Kind{0x42, 0x2F, 0x1B45, {0.6F, 1.0F, 1.0F}},   // ice
    Kind{0x44, 0x2E, 0x1B46, {1.0F, 0.8F, 0.15F}},  // clockwork
};

std::array<bool, kKinds.size()> g_has_picture{};
size_t g_now = 0;
float g_seconds = 0.0F;

// Kazooie's sprites; see convert_object_sprite in kazooie_models.cpp.
constexpr size_t kHeader = 0x10;
constexpr size_t kFrame = 20;

size_t align8(size_t at) { return (at + 7) & ~size_t{7}; }
uint32_t half(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}

// The grey part of a colour stays, so that the shine is still white.
std::array<float, 3> dyed(std::array<float, 3> from, const std::array<float, 3>& dye) {
    const auto [low, high] = std::ranges::minmax(from);
    for (size_t i = 0; i < 3; i++) from[i] = low + (high - low) * dye[i];
    return from;
}

void dye_colours(std::span<uint8_t> at, uint32_t bits, const std::array<float, 3>& dye) {
    if (bits == 32) {
        for (size_t i = 0; i + 4 <= at.size(); i += 4) {
            const auto to = dyed({static_cast<float>(at[i]), static_cast<float>(at[i + 1]),
                                  static_cast<float>(at[i + 2])}, dye);
            for (size_t j = 0; j < 3; j++) at[i + j] = static_cast<uint8_t>(std::lround(to[j]));
        }
        return;
    }
    for (size_t i = 0; i + 2 <= at.size(); i += 2) {
        const uint32_t from = half(at, i);
        const auto to = dyed({static_cast<float>(from >> 11 & 31),
                              static_cast<float>(from >> 6 & 31),
                              static_cast<float>(from >> 1 & 31)}, dye);
        uint32_t colour = from & 1;
        for (size_t j = 0; j < 3; j++) {
            colour |= static_cast<uint32_t>(std::lround(to[j])) << (11 - 5 * j);
        }
        at[i] = static_cast<uint8_t>(colour >> 8);
        at[i + 1] = static_cast<uint8_t>(colour);
    }
}

bool dye_sprite(std::vector<uint8_t>& sprite, const std::array<float, 3>& dye) {
    if (sprite.size() < kHeader) return false;
    const uint32_t frames = half(sprite, 0);
    const uint32_t type = half(sprite, 2);
    const size_t palette = type == 0x001 ? 32 : type == 0x004 ? 512 : 0;
    const uint32_t bits = type == 0x400 ? 16 : type == 0x800 ? 32 : 0;
    if (palette == 0 && bits == 0) return false;
    const size_t base = kHeader + frames * size_t{4};
    if (sprite.size() < base) return false;
    const std::span<uint8_t> all(sprite);
    for (uint32_t i = 0; i < frames; i++) {
        const size_t start = base + (size_t{half(sprite, kHeader + i * 4)} << 16 |
                                     half(sprite, kHeader + i * 4 + 2));
        if (start + kFrame > sprite.size()) return false;
        size_t at = start + kFrame;
        if (palette != 0) {
            at = align8(at);
            if (at + palette > sprite.size()) return false;
            dye_colours(all.subspan(at, palette), 16, dye);
            continue;
        }
        for (uint32_t chunk = half(sprite, start + 8); chunk > 0; chunk--) {
            if (at + 8 > sprite.size()) return false;
            const size_t bytes = size_t{half(sprite, at + 4)} * half(sprite, at + 6) * bits / 8;
            at = align8(at + 8);
            if (at + bytes > sprite.size()) return false;
            dye_colours(all.subspan(at, bytes), bits, dye);
            at += bytes;
        }
    }
    return true;
}

} // namespace

void add_egg_pictures(std::span<const uint8_t> rom, std::vector<Asset>& assets) {
    for (size_t i = 1; i < kKinds.size(); i++) {
        std::vector<uint8_t> sprite = read_asset(rom, kBlueEggSprite);
        std::string error = "unknown picture format";
        std::vector<uint8_t> converted;
        if (dye_sprite(sprite, kKinds[i].colour)) converted = convert_sprite(sprite, error);
        if (converted.empty()) {
            std::fprintf(stderr, "[kazooie] no picture of other eggs: %s\n", error.c_str());
            return;
        }
        assets.push_back({kKinds[i].asset, std::move(converted)});
        g_has_picture[i] = true;
    }
}

void restart_egg_kinds() {
    g_now = 0;
    g_seconds = 0.0F;
}

void update_egg_kinds(Game& game) {
    g_seconds += game.seconds();
    if (g_seconds < kShownFor) return;
    g_seconds = 0.0F;
    for (size_t tried = 0; tried < kKinds.size(); tried++) {
        g_now = (g_now + 1) % kKinds.size();
        if (g_now == 0) return;
        if (!g_has_picture[g_now]) continue;
        game.call(kLearned, kKinds[g_now].move);
        if (game.result() != 0) return;
    }
}

uint32_t egg_item() { return kKinds[g_now].item; }
uint16_t egg_picture() { return kKinds[g_now].asset; }

} // namespace tooie::kazooie
