#include "vile_counters.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <vector>

#include "../kazooie_enemies/port/bridge.h"
#include "../kazooie_import.hpp"
#include "game_call.hpp"
#include "librecomp/addresses.hpp"
#include "tooie_kazooie.h"

// Follows src/core2/fx/common2score.c and src/core2/print.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint32_t kVileRoom = 0x10;

constexpr uint32_t kCursor = 0x80127658;     // where the frame's commands go
constexpr uint32_t kFlatView = 0x800E42F0;   // (cursor, wide): x and y in quarters
constexpr uint32_t kUsualView = 0x800E4640;  // (cursor)

// Kazooie's picture is 292 by 216, and Tooie's flat view 304 by 228.
constexpr float kWidth = 292.0F;
constexpr float kHeight = 216.0F;
constexpr float kAcross = 304.0F / kWidth;
constexpr float kDown = 228.0F / kHeight;

constexpr float kDigitWidth = 16.0F; // from one to the next

struct Picture {
    uint32_t stored_width = 0;
    uint32_t stored_height = 0;
    uint32_t width = 0; // what is drawn of it
    uint32_t height = 0;
    uint32_t pixel = 2; // bytes: 2 or 4
    std::vector<uint8_t> texels;
    uint32_t address = 0; // in the game's memory
};

struct Pictures {
    std::vector<Picture> sand;
    std::vector<Picture> player;
    std::vector<Picture> vile;
    std::vector<Picture> digits;
    bool read = false;
    bool in_memory = false;
} g_pictures;

uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}

size_t align8(size_t at) { return (at + 7) & ~size_t{7}; }

enum SpriteType : uint32_t { k256Colours = 4, k16Bits = 0x400, k32Bits = 0x800 };

// The first piece of each frame, or with `all_pieces` every piece of the first.
// Empty if anything is not as expected.
std::vector<Picture> read_pictures(std::span<const uint8_t> in, uint32_t wanted_type,
                                   bool all_pieces = false) {
    if (in.size() < 0x10 || be16(in, 2) != wanted_type) return {};
    const uint32_t frames = be16(in, 0);
    const size_t base = 0x10 + frames * size_t{4};
    if (frames == 0 || frames > 32 || in.size() < base) return {};
    const uint32_t stored = wanted_type == k32Bits ? 4 : wanted_type == k16Bits ? 2 : 1;

    std::vector<Picture> pictures;
    for (uint32_t frame = 0; frame < (all_pieces ? 1 : frames); frame++) {
        const size_t start =
            base + (be16(in, 0x10 + frame * 4) << 16 | be16(in, 0x12 + frame * 4));
        if (start > in.size() || in.size() - start < 20) return {};
        const uint32_t pieces = all_pieces ? be16(in, start + 8) : 1;
        size_t at = start + 20;
        const size_t palette = align8(at);
        if (wanted_type == k256Colours) at = palette + 512;
        for (uint32_t i = 0; i < pieces; i++) {
            if (at > in.size() || in.size() - at < 8) return {};
            Picture picture;
            picture.stored_width = be16(in, at + 4);
            picture.stored_height = be16(in, at + 6);
            picture.width = all_pieces ? be16(in, at) : picture.stored_width;
            picture.height = all_pieces ? be16(in, at + 2) : picture.stored_height;
            picture.pixel = std::max(stored, 2U);
            const uint32_t w = picture.stored_width;
            const uint32_t h = picture.stored_height;
            if (w == 0 || h == 0 || w > 64 || h > 64 || picture.width == 0 ||
                picture.height == 0 || picture.width > w || picture.height > h) {
                return {};
            }
            // It has to fit in the console's 4 KB, in rows of whole 8 bytes.
            const uint32_t row = (picture.width * 2 + 7) / 8 * 8 * (picture.pixel / 2);
            if (row * picture.height > 4096) return {};
            const size_t texels = align8(at + 8);
            const size_t size = size_t{w} * h * stored;
            if (texels > in.size() || in.size() - texels < size) return {};
            if (wanted_type == k256Colours) {
                for (size_t t = 0; t < size; t++) {
                    const size_t colour = palette + in[texels + t] * size_t{2};
                    picture.texels.push_back(in[colour]);
                    picture.texels.push_back(in[colour + 1]);
                }
            } else {
                picture.texels.assign(in.begin() + texels, in.begin() + texels + size);
            }
            at = texels + size;
            pictures.push_back(std::move(picture));
        }
    }
    return pictures;
}

// The digits are stored as light and see-through only, and get their colours from
// the middle of another picture.
void colour_digit(Picture& digit, const Picture& colours) {
    const auto at = [](uint32_t position, uint32_t size, uint32_t of) {
        const int32_t first = (static_cast<int32_t>(of) - static_cast<int32_t>(size)) >> 1;
        return static_cast<uint32_t>(std::clamp(first + static_cast<int32_t>(position), 0,
                                                static_cast<int32_t>(of) - 1));
    };
    for (uint32_t y = 0; y < digit.stored_height; y++) {
        for (uint32_t x = 0; x < digit.stored_width; x++) {
            const uint32_t from =
                at(y, digit.stored_height, colours.stored_height) * colours.stored_width +
                at(x, digit.stored_width, colours.stored_width);
            const uint32_t colour = be16(colours.texels, from * size_t{2});
            uint8_t* const texel = &digit.texels[(y * digit.stored_width + x) * size_t{4}];
            const uint32_t light = texel[2] / 0x1FU;
            texel[0] = static_cast<uint8_t>((colour >> 11 & 0x1F) * light);
            texel[1] = static_cast<uint8_t>((colour >> 6 & 0x1F) * light);
            texel[2] = static_cast<uint8_t>((colour >> 1 & 0x1F) * light);
        }
    }
}

gpr guest(uint32_t address) { return static_cast<gpr>(static_cast<int32_t>(address)); }

// Once, for good: they are never changed, and never freed.
bool put_in_memory(uint8_t* rdram) {
    if (g_pictures.in_memory) return true;
    const std::array lists = {&g_pictures.sand, &g_pictures.player, &g_pictures.vile,
                              &g_pictures.digits};
    size_t size = 0;
    for (const auto* list : lists) {
        for (const Picture& picture : *list) size += align8(picture.texels.size());
    }
    void* const memory = recomp::alloc(rdram, size + 8);
    if (memory == nullptr) {
        std::fprintf(stderr, "[kazooie] no memory for Mr. Vile's counters\n");
        g_pictures.read = false;
        return false;
    }
    uint32_t at = static_cast<uint32_t>(
        align8(static_cast<size_t>(static_cast<uint8_t*>(memory) - rdram))) + 0x80000000U;
    for (auto* list : lists) {
        for (Picture& picture : *list) {
            picture.address = at;
            for (size_t i = 0; i < picture.texels.size(); i++) {
                MEM_B(i, guest(at)) = static_cast<int8_t>(picture.texels[i]);
            }
            at += static_cast<uint32_t>(align8(picture.texels.size()));
            picture.texels.clear();
            picture.texels.shrink_to_fit();
        }
    }
    g_pictures.in_memory = true;
    return true;
}

// Puts commands at the game's cursor. Corners go between them and are jumped over.
class Commands {
public:
    explicit Commands(uint8_t* memory)
        : rdram(memory), at_(static_cast<uint32_t>(MEM_W(0, guest(kCursor)))) {
        sync();
        add(0xD9000000 | (~0x1F0605U & 0xFFFFFF), 0);
        add(0xD9FFFFFF, 0x280004);
        add(0xD7000002, 0x80008000);
        add(0xE3000A01, 0);          // one cycle
        add(0xE200001C, 0x00504240); // see-through, no depth
        add(0xE3001001, 0);          // no palette
        add(0xFCFFFFFF, 0xFFFCF279); // the picture as it is
    }
    ~Commands() {
        sync();
        MEM_W(0, guest(kCursor)) = static_cast<int32_t>(at_);
    }
    Commands(const Commands&) = delete;
    Commands& operator=(const Commands&) = delete;

    // From the top left of Kazooie's screen: the left edge and the top.
    void draw(const Picture& picture, float left, float top) {
        load(picture);
        const uint32_t start = at_ + 8;
        const uint32_t end = start + 64;
        add(0xDE010000, end); // go on from there
        for (uint32_t i = 0; i < 4; i++) {
            const float x = left + (i % 2 == 0 ? 0.0F : static_cast<float>(picture.width));
            const float y = top + (i < 2 ? 0.0F : static_cast<float>(picture.height));
            const auto put = [&](uint32_t offset, int value) {
                MEM_H(offset, guest(start + i * 16)) = static_cast<int16_t>(value);
            };
            put(0, static_cast<int>((x - kWidth / 2.0F) * kAcross * 4.0F));
            put(2, static_cast<int>((kHeight / 2.0F - y) * kDown * 4.0F));
            put(4, -20);
            put(6, 0);
            put(8, i % 2 == 0 ? 0 : static_cast<int>(picture.width - 1) << 6);
            put(10, i < 2 ? 0 : static_cast<int>(picture.height - 1) << 6);
            put(12, -1); // white
            put(14, -1);
        }
        at_ = end;
        add(0x01000000 | 4 << 12 | 4 << 1, start);
        add(0x06000206, 0x00000604);
    }

private:
    void add(uint32_t high, uint32_t low) {
        MEM_W(0, guest(at_)) = static_cast<int32_t>(high);
        MEM_W(4, guest(at_)) = static_cast<int32_t>(low);
        at_ += 8;
    }
    void sync() { add(0xE7000000, 0); }

    void load(const Picture& picture) {
        constexpr uint32_t kClamp = 0x00080200;
        const uint32_t size = picture.pixel == 4 ? 0x180000 : 0x100000;
        // Rows of 32 bits are kept in two halves, so they count as 16.
        const uint32_t row = (picture.width * 2 + 7) / 8;
        const uint32_t corner = (picture.width - 1) << 14 | (picture.height - 1) << 2;
        sync();
        add(0xFD000000 | size | (picture.stored_width - 1), picture.address);
        add(0xF5000000 | size | row << 9, 0x07000000 | kClamp);
        add(0xE6000000, 0);
        add(0xF4000000, 0x07000000 | corner);
        sync();
        add(0xF5000000 | size | row << 9, kClamp);
        add(0xF2000000, corner);
    }

    uint8_t* rdram; // the MEM_ macros need this name
    uint32_t at_;
};

// Each is given by its middle.
void draw_picture(Commands& out, const Picture& picture, float x, float y) {
    out.draw(picture, x - static_cast<float>(picture.width) / 2.0F,
             y - static_cast<float>(picture.height) / 2.0F);
}

void draw_number(Commands& out, int value, float x, float y) {
    for (const char c : std::to_string(std::max(value, 0))) {
        const Picture& digit = g_pictures.digits[static_cast<size_t>(c - '0')];
        out.draw(digit, x - static_cast<float>(digit.width) / 2.0F,
                 y - static_cast<float>(digit.stored_height) / 2.0F);
        x += kDigitWidth;
    }
}

const Picture& frame_of(const std::vector<Picture>& pictures, int frame) {
    return pictures[static_cast<size_t>(
        std::clamp(frame, 0, static_cast<int>(pictures.size()) - 1))];
}

} // namespace

void start_vile_counters(std::span<const uint8_t> rom) {
    constexpr uint32_t kHourglassSprite = 0x6DA;
    constexpr uint32_t kDigitSprite = 0x6ED;
    constexpr uint32_t kDigitColours = 0x6EE;
    constexpr uint32_t kVileSprite = 0x7E6;
    constexpr uint32_t kCrocodileSprite = 0x7E7;
    Pictures& p = g_pictures;
    p.sand = read_pictures(read_asset(rom, kHourglassSprite), k256Colours);
    p.player = read_pictures(read_asset(rom, kCrocodileSprite), k16Bits);
    p.vile = read_pictures(read_asset(rom, kVileSprite), k16Bits);
    p.digits = read_pictures(read_asset(rom, kDigitSprite), k32Bits, true);
    const std::vector<Picture> colours = read_pictures(read_asset(rom, kDigitColours), k16Bits);
    if (p.sand.empty() || p.player.empty() || p.vile.empty() || p.digits.size() < 10 ||
        colours.empty()) {
        std::fprintf(stderr, "[kazooie] no pictures for Mr. Vile's counters\n");
        return;
    }
    for (Picture& digit : p.digits) colour_digit(digit, colours.front());
    p.read = true;
}

void draw_vile_counters(uint8_t* rdram, recomp_context* ctx) {
    // There is no map at all while one is loading.
    constexpr uint32_t kCurrentMap = 0x80132DC2;
    if (!g_pictures.read || MEM_HU(0, guest(kCurrentMap)) == 0 ||
        current_kazooie_map(rdram) != kVileRoom) {
        return;
    }
    std::array<KzVileCounter, KZ_VILE_COUNTERS> counters{};
    kz_vile_counters(counters.data());
    if (std::ranges::none_of(counters, [](const KzVileCounter& c) { return c.shown != 0; })) {
        return;
    }
    if (!put_in_memory(rdram)) return;

    Game game(rdram, ctx);
    game.call(kFlatView, static_cast<int32_t>(kCursor), 0);
    {
        Commands out(rdram);
        const KzVileCounter& time = counters[KZ_VILE_TIME];
        const KzVileCounter& player = counters[KZ_VILE_PLAYER];
        const KzVileCounter& vile = counters[KZ_VILE_VILE];
        if (player.shown != 0) {
            draw_number(out, player.value, 56.0F, player.y);
            draw_picture(out, frame_of(g_pictures.player, player.frame), 28.0F, player.y);
        }
        if (vile.shown != 0) {
            draw_number(out, vile.value, vile.value > 9 ? 221.0F : 237.0F, vile.y);
            draw_picture(out, frame_of(g_pictures.vile, vile.frame), 263.0F, vile.y);
        }
        if (time.shown != 0) {
            const Picture& sand = frame_of(g_pictures.sand, time.frame);
            draw_number(out, time.value, 44.0F, time.y);
            draw_picture(out, sand, sand.width == 16 ? 25.0F : 24.0F, time.y);
        }
    }
    game.call(kUsualView, static_cast<int32_t>(kCursor));
}

} // namespace tooie::kazooie
