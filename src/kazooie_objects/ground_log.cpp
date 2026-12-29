#include "ground_log.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace tooie::kazooie {
namespace {

constexpr size_t kHeader = 0x38;
constexpr uint32_t kMipmapCombine = 0xFC269804;
constexpr uint32_t kTriangles1 = 0xBF;
constexpr uint32_t kTriangles2 = 0xB1;
constexpr uint32_t kVertices = 0x04;

uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return (uint32_t{b[at]} << 24) | (uint32_t{b[at + 1]} << 16) |
           (uint32_t{b[at + 2]} << 8) | b[at + 3];
}

} // namespace

void log_ground(uint32_t model_id, std::span<const uint8_t> in) {
    static const char* const wanted = std::getenv("KT_GROUND_LOG");
    if (wanted == nullptr || std::strtoul(wanted, nullptr, 0) != model_id) return;
    if (in.size() < kHeader + 8) return;
    std::fprintf(stderr, "[ground] model %04X type %04X\n", model_id,
                 be32(in, 0x08) & 0xFFFF);
    const uint32_t textures = be32(in, kHeader + 4) >> 16;
    for (uint32_t i = 0; i < textures; i++) {
        const size_t at = kHeader + 8 + i * size_t{16};
        if (at + 16 > in.size()) return;
        std::fprintf(stderr, "[ground] texture %u: %08X %08X %08X\n", i,
                     be32(in, at), be32(in, at + 4), be32(in, at + 8));
    }
    const size_t commands = be32(in, 0x0C);
    if (commands + 8 > in.size()) return;
    const uint32_t count = static_cast<uint32_t>(std::min<size_t>(
        be32(in, commands), (in.size() - commands - 8) / 8));
    const auto word = [&](uint32_t command) {
        return be32(in, commands + 8 + command * size_t{8});
    };
    // The state commands of every list that uses it, from the start of the list, in
    // Kazooie's own form. Triangles only as a count.
    const auto log_list = [&](uint32_t first, uint32_t end) {
        std::fprintf(stderr, "[ground] list at %u\n", first);
        uint32_t drawn = 0;
        for (uint32_t i = first; i < end; i++) {
            const uint32_t op = word(i) >> 24;
            if (op == kTriangles1 || op == kTriangles2) {
                drawn += op == kTriangles2 ? 2 : 1;
                continue;
            }
            if (op == kVertices) continue;
            if (drawn != 0) std::fprintf(stderr, "[ground]   %u triangles\n", drawn);
            drawn = 0;
            std::fprintf(stderr, "[ground]   %08X %08X\n", word(i),
                         be32(in, commands + 12 + i * size_t{8}));
        }
    };
    uint32_t first = 0;
    bool mipmapped = false;
    for (uint32_t i = 0; i < count; i++) {
        constexpr uint32_t kEnd = 0xB8;
        mipmapped = mipmapped || word(i) == kMipmapCombine;
        if (word(i) >> 24 != kEnd) continue;
        if (mipmapped) log_list(first, i + 1);
        first = i + 1;
        mipmapped = false;
    }
}

} // namespace tooie::kazooie
