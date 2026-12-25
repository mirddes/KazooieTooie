#include "kazooie_models.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>

#include "kazooie_import.hpp"
#include "miniz.h"

// The placing of a sprite's corners follows spriteRender_drawWithSegment
// (src/core2/code_AEDA0.c) in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

struct Run {
    uint16_t first;
    uint16_t count;
};

// Which of Kazooie's asset numbers hold each kind of file. Level models are
// kazooie_import's. Kazooie's 256 letter pictures, from 0x8A3, are left out:
// they are only for text, which Tooie draws with its own.
constexpr Run kModels[] = {
    {0x2D1, 7},  {0x2DA, 4},  {0x2DF, 3},  {0x2E3, 7},   {0x2EB, 1},
    {0x2ED, 2},  {0x2F1, 1},  {0x2F4, 6},  {0x2FB, 2},   {0x2FF, 8},
    {0x308, 3},  {0x30D, 2},  {0x311, 2},  {0x318, 1},   {0x322, 5},
    {0x329, 1},  {0x32D, 42}, {0x358, 13}, {0x366, 2},   {0x369, 1},
    {0x36B, 1},  {0x36F, 23}, {0x387, 18}, {0x3A6, 4},   {0x3AD, 7},
    {0x3B6, 2},  {0x3BB, 8},  {0x3C5, 47}, {0x3F5, 5},   {0x3FF, 27},
    {0x41B, 5},  {0x421, 2},  {0x424, 6},  {0x42B, 8},   {0x434, 38},
    {0x45B, 11}, {0x467, 14}, {0x478, 4},  {0x47F, 33},  {0x4A1, 48},
    {0x4D2, 157}, {0x6DE, 1}, {0x6E1, 3},  {0x6E8, 1},   {0x6F1, 11},
    {0x7BA, 20}, {0x7CF, 2},  {0x7D2, 3},  {0x7D7, 2},   {0x87C, 2},
    {0x881, 12}, {0x88E, 21},
};
constexpr Run kAnimations[] = {
    {0x000, 4},  {0x005, 1},  {0x007, 6},   {0x00E, 4},  {0x015, 9},
    {0x021, 4},  {0x026, 17}, {0x038, 2},   {0x03C, 10}, {0x047, 3},
    {0x04B, 5},  {0x051, 35}, {0x076, 16},  {0x08C, 1},  {0x08F, 10},
    {0x09A, 2},  {0x09D, 18}, {0x0B0, 10},  {0x0BC, 34}, {0x0DF, 19},
    {0x0F4, 22}, {0x10B, 9},  {0x116, 2},   {0x11B, 112}, {0x18D, 24},
    {0x1A6, 93}, {0x204, 27}, {0x220, 18},  {0x233, 151},
};
constexpr Run kSprites[] = {
    {0x36D, 2}, {0x41A, 1}, {0x420, 1}, {0x42A, 1}, {0x45A, 1}, {0x466, 1},
    {0x475, 3}, {0x47C, 1}, {0x4A0, 1}, {0x572, 1}, {0x580, 1}, {0x5A9, 2},
    {0x5AC, 3}, {0x5B1, 2}, {0x5B8, 2}, {0x5C2, 1}, {0x5CF, 1}, {0x5D5, 2},
    {0x5DF, 1}, {0x606, 4}, {0x60C, 3}, {0x648, 1}, {0x68C, 1}, {0x693, 1},
    {0x6B1, 3}, {0x6B7, 2}, {0x6C1, 9}, {0x6D1, 13}, {0x6DF, 2}, {0x6E4, 4},
    {0x6E9, 1}, {0x6EB, 6}, {0x700, 6}, {0x708, 20}, {0x7D9, 15}, {0x7EA, 2},
    {0x7ED, 29}, {0x80C, 13}, {0x81B, 1}, {0x81D, 12}, {0x82A, 32}, {0x87E, 3},
};

// Animations that Tooie still has, byte for byte.
struct Twin {
    uint16_t kazooie;
    uint16_t tooie;
};
constexpr Twin kTwins[] = {
    {0x016, 0x016}, {0x02E, 0x02E}, {0x030, 0x030}, {0x059, 0x059},
    {0x05A, 0x05A}, {0x065, 0x065}, {0x067, 0x067}, {0x077, 0x077},
    {0x08C, 0x08C}, {0x08F, 0x08F}, {0x090, 0x090}, {0x098, 0x098},
    {0x0D4, 0x0D4}, {0x0D5, 0x0D5}, {0x0D6, 0x0D6}, {0x137, 0x025},
    {0x13C, 0x04A}, {0x161, 0x053}, {0x165, 0x054}, {0x16F, 0x3CB},
    {0x170, 0x3CC}, {0x171, 0x3CD}, {0x172, 0x3CE}, {0x1CE, 0x3A5},
    {0x1DC, 0x1DC}, {0x1DE, 0x1DE}, {0x1DF, 0x1DF}, {0x20A, 0x40D},
    {0x238, 0x238}, {0x2A1, 0x3CF}, {0x2A2, 0x3D0}, {0x2A3, 0x3D1},
    {0x2A4, 0x3D2}, {0x2A5, 0x3D3}, {0x2A6, 0x3D4}, {0x2A7, 0x3D5},
    {0x2A8, 0x3D6}, {0x2B9, 0x474},
};

// Runs of slots that the retail game leaves empty. The first and last of each
// stay unused, because an asset ends where the next slot's begins.
constexpr Run kFreeSlots[] = {
    {0x3358, 781}, {0x1B91, 159}, {0x1C6C, 141},
    {0x1E7E, 120}, {0x1736, 124}, {0x0E83, 131}, {0x16C3, 89},
};

constexpr uint32_t kTooieAssetTable = 0x5188;
constexpr uint32_t kTooieAssetData = 0x12B24;
constexpr uint8_t kPackedModel = 0x10; // asset flags
constexpr uint8_t kPackedAnimation = 0x16;
constexpr uint8_t kPackedSprite = 0x17;

struct Placed {
    uint16_t kazooie;
    uint16_t slot;
    uint8_t flags;
};
constexpr uint32_t kKazooieIds = 0x8A3;
struct Placement {
    std::array<uint16_t, kKazooieIds> slot_of{};
    std::vector<Placed> placed;
};

const Placement& placement() {
    static const Placement result = [] {
        Placement out;
        size_t run = 0;
        uint32_t used = 1;
        const auto place = [&](std::span<const Run> ids, uint8_t flags) {
            for (const Run& range : ids) {
                for (uint32_t i = 0; i < range.count; i++) {
                    const auto id = static_cast<uint16_t>(range.first + i);
                    if (out.slot_of[id] != 0) continue; // Tooie's own is used
                    if (used + 1 >= kFreeSlots[run].count) {
                        run++;
                        used = 1;
                    }
                    if (run >= std::size(kFreeSlots)) return;
                    out.slot_of[id] =
                        static_cast<uint16_t>(kFreeSlots[run].first + used++);
                    out.placed.push_back({id, out.slot_of[id], flags});
                }
            }
        };
        for (const Twin& twin : kTwins) out.slot_of[twin.kazooie] = twin.tooie;
        place(kModels, kPackedModel);
        place(kAnimations, kPackedAnimation);
        place(kSprites, kPackedSprite);
        return out;
    }();
    return result;
}

// --- Reading and writing the console's byte order ---------------------------
uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}
int32_t sbe16(std::span<const uint8_t> b, size_t at) {
    return static_cast<int16_t>(be16(b, at));
}
uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return be16(b, at) << 16 | be16(b, at + 2);
}
void put16(std::vector<uint8_t>& b, size_t at, uint32_t value) {
    b[at] = static_cast<uint8_t>(value >> 8);
    b[at + 1] = static_cast<uint8_t>(value);
}
void put32(std::vector<uint8_t>& b, size_t at, uint32_t value) {
    put16(b, at, value >> 16);
    put16(b, at + 2, value);
}
void add16(std::vector<uint8_t>& b, uint32_t value) {
    b.push_back(static_cast<uint8_t>(value >> 8));
    b.push_back(static_cast<uint8_t>(value));
}
void add32(std::vector<uint8_t>& b, uint32_t value) {
    add16(b, value >> 16);
    add16(b, value);
}
void pad(std::vector<uint8_t>& b, size_t unit) {
    while (b.size() % unit != 0) b.push_back(0);
}
size_t align8(size_t at) { return (at + 7) & ~size_t{7}; }

// The game's own packing: the size in units of 16 bytes, then raw deflate.
std::vector<uint8_t> pack(const std::vector<uint8_t>& data) {
    if (data.empty() || data.size() % 16 != 0 || data.size() / 16 > 0xFFFF) {
        return {};
    }
    std::vector<uint8_t> out(
        2 + mz_deflateBound(nullptr, static_cast<mz_ulong>(data.size())));
    put16(out, 0, static_cast<uint32_t>(data.size() / 16));
    mz_stream stream{};
    if (mz_deflateInit2(&stream, MZ_DEFAULT_LEVEL, MZ_DEFLATED, -MAX_WBITS, 9,
                        MZ_DEFAULT_STRATEGY) != MZ_OK) {
        return {};
    }
    stream.next_in = data.data();
    stream.avail_in = static_cast<mz_uint32>(data.size());
    stream.next_out = out.data() + 2;
    stream.avail_out = static_cast<mz_uint32>(out.size() - 2);
    const int status = mz_deflate(&stream, MZ_FINISH);
    const size_t produced = stream.total_out;
    mz_deflateEnd(&stream);
    if (status != MZ_STREAM_END) return {};
    out.resize(2 + produced);
    return out;
}

// --- Models ------------------------------------------------------------------
constexpr size_t kKazooieModelHeader = 0x38;
constexpr uint32_t kPopMatrix = 0xBD000000;  // Kazooie's drawing command
constexpr uint32_t kPopMatrixHigh = 0xD8380002; // Tooie's, which also says
constexpr uint32_t kPopMatrixLow = 0x00000040;  // how much to pop
constexpr uint32_t kReferencePoint = 10; // geometry command
constexpr size_t kKazooieAnimatedTextures = 4;
constexpr size_t kTooieAnimatedTextures = 7;
constexpr size_t kAnimatedTextureSize = 8;

// The vertices that follow bones one by one. Kazooie has one record for each
// position: s16[3] position, s8 bone, u8 count, s16[count] vertices, after an
// s16 number of records and 2 unused bytes. Tooie has one for each bone:
//   s16 has normals, s16 groups, and for each group
//   s16 bone, s16 positions, s16 vertices, s16[3] for each position, then the
//   vertices of each position, with -1 between positions and -2 at the end.
std::vector<uint8_t> convert_bone_vertices(std::span<const uint8_t> in,
                                           size_t at, uint32_t vertex_count) {
    struct Group {
        uint32_t bone = 0;
        uint32_t positions = 0;
        uint32_t vertices = 0;
        std::vector<uint8_t> coordinates;
        std::vector<uint8_t> indices;
    };
    if (at + 4 > in.size()) return {};
    const uint32_t records = be16(in, at);
    at += 4;
    std::vector<Group> groups;
    for (uint32_t i = 0; i < records; i++) {
        if (at + 8 > in.size()) return {};
        const auto bone = static_cast<uint32_t>(static_cast<int8_t>(in[at + 6]));
        const uint32_t count = in[at + 7];
        if (at + 8 + count * 2 > in.size()) return {};
        if (count != 0) { // some positions have no vertices left
            if (groups.empty() || groups.back().bone != bone) {
                groups.push_back({.bone = bone});
            }
            Group& group = groups.back();
            if (group.positions != 0) add16(group.indices, 0xFFFF);
            group.positions++;
            group.vertices += count;
            group.coordinates.insert(group.coordinates.end(), in.begin() + at,
                                     in.begin() + at + 6);
            for (uint32_t k = 0; k < count; k++) {
                const uint32_t vertex = be16(in, at + 8 + k * 2);
                if (vertex >= vertex_count) return {};
                add16(group.indices, vertex);
            }
        }
        at += 8 + count * 2;
    }
    std::vector<uint8_t> out;
    add16(out, 0);
    add16(out, static_cast<uint32_t>(groups.size()));
    for (const Group& group : groups) {
        add16(out, group.bone);
        add16(out, group.positions);
        add16(out, group.vertices);
        out.insert(out.end(), group.coordinates.begin(), group.coordinates.end());
        out.insert(out.end(), group.indices.begin(), group.indices.end());
        add16(out, 0xFFFE);
    }
    return out;
}

// --- Sprites -----------------------------------------------------------------
constexpr size_t kKazooieSpriteHeader = 0x10;
constexpr size_t kKazooieFrame = 20;
constexpr size_t kTooieSpriteHeader = 0x1C;
constexpr uint32_t kVertexSegment = 0x01000000;
constexpr uint32_t kTextureSegment = 0x02000000;

struct SpriteFormat {
    uint32_t kazooie; // type
    uint32_t tooie;
    uint32_t bits;    // for each pixel
    uint32_t colours; // in the palette
    uint32_t load;    // format to load it as, in place in a command
    uint32_t draw;    // format to draw it as
};
constexpr uint32_t kRgba = 0, kIndexed = 2, kIntensity = 4;
constexpr uint32_t format_bits(uint32_t format, uint32_t size) {
    return format << 21 | size << 19;
}
constexpr SpriteFormat kSpriteFormats[] = {
    {0x001, 0x001, 4, 16, format_bits(kIndexed, 2), format_bits(kIndexed, 0)},
    {0x004, 0x004, 8, 256, format_bits(kIndexed, 2), format_bits(kIndexed, 1)},
    {0x040, 0x040, 8, 0, format_bits(kIntensity, 2), format_bits(kIntensity, 1)},
    // Kazooie's one sprite of this type is drawn as colour indices without a
    // palette, which the console shows as plain brightness.
    {0x100, 0x040, 8, 0, format_bits(kIntensity, 2), format_bits(kIntensity, 1)},
    {0x400, 0x400, 16, 0, format_bits(kRgba, 2), format_bits(kRgba, 2)},
    {0x800, 0x800, 32, 0, format_bits(kRgba, 3), format_bits(kRgba, 3)},
};
// The one 4-bit brightness sprite, which Kazooie's sprite code cannot draw.
constexpr SpriteFormat kFourBitIntensity = {
    0x020, 0x040, 4, 0, format_bits(kIntensity, 2), format_bits(kIntensity, 0)};

// --- Boxes -------------------------------------------------------------------
std::map<uint16_t, ModelBox> g_boxes; // by Kazooie's asset number

// A model's vertices begin with s16[3] least and s16[3] most.
void keep_box(uint16_t kazooie_asset, std::span<const uint8_t> model) {
    const size_t vertices = be32(model, 0x10);
    if (vertices + 12 > model.size()) return;
    ModelBox box{.known = true};
    for (size_t i = 0; i < 3; i++) {
        box.least[i] = static_cast<int16_t>(be16(model, vertices + i * 2));
        box.most[i] = static_cast<int16_t>(be16(model, vertices + 6 + i * 2));
    }
    g_boxes[kazooie_asset] = box;
}

} // namespace

ModelBox model_box(uint16_t kazooie_asset) {
    const auto found = g_boxes.find(kazooie_asset);
    return found == g_boxes.end() ? ModelBox{} : found->second;
}

uint16_t tooie_asset(uint16_t kazooie_asset) {
    if (kazooie_asset >= kKazooieIds) return 0;
    return placement().slot_of[kazooie_asset];
}

std::vector<uint8_t> convert_object_model(std::span<const uint8_t> in,
                                          std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (in.size() < kKazooieModelHeader + 8) return fail("too short");
    const size_t commands = be32(in, 0x0C);
    if (commands + 8 > in.size()) return fail("no commands");
    const uint32_t command_count = be32(in, commands);
    if (command_count > (in.size() - commands - 8) / 8) {
        return fail("commands overrun");
    }

    // convert_model has no meaning for "pop matrix", which levels never use, so
    // it is given "do nothing" and the new command is filled in afterwards.
    std::vector<uint8_t> source{in.begin(), in.end()};
    std::vector<uint32_t> pops;
    for (uint32_t i = 0; i < command_count; i++) {
        const size_t at = commands + 8 + i * size_t{8};
        if (be32(in, at) != kPopMatrix || be32(in, at + 4) != 0) continue;
        put32(source, at, 0);
        pops.push_back(i);
    }
    std::vector<uint8_t> out = convert_model(source, error);
    if (out.empty()) return out;
    for (const uint32_t i : pops) {
        const size_t at = be32(out, 0x0C) + 8 + i * size_t{8};
        put32(out, at, kPopMatrixHigh);
        put32(out, at + 4, kPopMatrixLow);
    }

    // convert_model also moves the high reference points to other slots, to fit
    // Tooie's table. Kazooie's own numbers are needed here, since game code asks
    // for them, so they are put back.
    const size_t old_geometry = be32(in, 0x04);
    const size_t new_geometry = be32(out, 0x04);
    if (old_geometry == 0) return fail("no geometry list");
    for (size_t i = 0; old_geometry + i + 0x18 <= in.size(); i += 4) {
        const size_t from = old_geometry + i;
        if (be32(in, from) != kReferencePoint || be32(in, from + 4) != 0x18) {
            continue;
        }
        const uint32_t slot = be16(in, from + 8);
        put16(out, new_geometry + i + 8, slot);
    }

    if (const size_t from = be32(in, 0x28)) {
        const uint32_t vertices = be32(in, 0x10);
        const std::vector<uint8_t> list =
            convert_bone_vertices(in, from, be16(in, vertices + 0x14));
        if (list.empty()) return fail("bone vertices not understood");
        pad(out, 8);
        put32(out, 0x28, static_cast<uint32_t>(out.size()));
        out.insert(out.end(), list.begin(), list.end());
    }
    if (const size_t from = be32(in, 0x2C)) {
        const size_t size = kKazooieAnimatedTextures * kAnimatedTextureSize;
        if (from + size > in.size()) return fail("animated textures cut short");
        pad(out, 8);
        const size_t to = out.size();
        put32(out, 0x2C, static_cast<uint32_t>(to));
        out.insert(out.end(), in.begin() + from, in.begin() + from + size);
        out.resize(to + kTooieAnimatedTextures * kAnimatedTextureSize);
    }
    pad(out, 16);
    return out;
}

std::vector<uint8_t> convert_object_animation(std::span<const uint8_t> in,
                                              std::string& error) {
    // Both games use the same format: u16 first frame, last frame, tracks and 0,
    // then for each track u16 bone and axis, u16 keys, u32[keys].
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (in.size() < 8) return fail("too short");
    size_t at = 8;
    for (uint32_t i = 0; i < be16(in, 4); i++) {
        if (at + 4 > in.size()) return fail("a track is cut short");
        at += 4 + be16(in, at + 2) * size_t{4};
        if (at > in.size()) return fail("a track is cut short");
    }
    std::vector<uint8_t> out{in.begin(), in.end()};
    pad(out, 16);
    return out;
}

std::vector<uint8_t> convert_object_sprite(std::span<const uint8_t> in,
                                           std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (in.size() < kKazooieSpriteHeader) return fail("too short");
    const uint32_t frames = be16(in, 0);
    if (frames == 0 || frames > 40) return fail("bad number of frames");
    const SpriteFormat* format = nullptr;
    if (be16(in, 2) == kFourBitIntensity.kazooie) format = &kFourBitIntensity;
    for (const SpriteFormat& entry : kSpriteFormats) {
        if (be16(in, 2) == entry.kazooie) format = &entry;
    }
    if (format == nullptr) return fail("unknown picture format");
    const size_t palette_size = format->colours * size_t{2};
    // A palette takes the second half of the console's 4096-byte texture memory.
    const size_t texture_memory = palette_size != 0 ? 0x800 : 0x1000;
    const int32_t width = sbe16(in, 8);
    const int32_t height = sbe16(in, 0xA);
    const size_t base = kKazooieSpriteHeader + frames * size_t{4};
    if (in.size() < base) return fail("too short");

    // Kazooie builds the drawing commands each time it draws. Tooie keeps them
    // in the file:
    //   00 s16 frames, 02 s16 type, 04 s16[2] size, 08 s16[2] largest frame,
    //   0C s16[2] size for touching, 10 u16 animation, 12 u16 textures,
    //   14 u32 vertices, 18 u32 commands (all three are offsets),
    //   1C for each frame: s16[2] centre, s16 first command, s16 palette
    //      (counted from the picture), u32 picture (counted from the textures).
    std::vector<uint8_t> textures;
    std::vector<uint8_t> vertices;
    std::vector<uint8_t> commands;
    std::vector<uint8_t> out(kTooieSpriteHeader);
    const auto command = [&](uint32_t high, uint32_t low) {
        add32(commands, high);
        add32(commands, low);
    };

    int32_t largest_width = 0;
    int32_t largest_height = 0;
    int32_t touch_width = 1;
    int32_t touch_size = 1;
    for (uint32_t index = 0; index < frames; index++) {
        const size_t start = base + be32(in, kKazooieSpriteHeader + index * 4);
        if (start > in.size() || in.size() - start < kKazooieFrame) {
            return fail("a frame is outside the file");
        }
        const int32_t centre_x = sbe16(in, start);
        const int32_t centre_y = sbe16(in, start + 2);
        const int32_t frame_width = sbe16(in, start + 4);
        const int32_t frame_height = sbe16(in, start + 6);
        const uint32_t chunks = be16(in, start + 8);
        if (frame_width <= 0 || frame_height <= 0) return fail("bad frame");
        largest_width = std::max(largest_width, frame_width);
        largest_height = std::max(largest_height, frame_height);

        if (index == 0) {
            // How close Banjo must come, worked out as Kazooie does each time
            // (func_80331D20 in src/core2/code_A5BC0.c). Tooie only looks at
            // the height, so that gets the larger of the two.
            const int32_t left = sbe16(in, start + 0xC);
            const int32_t top = sbe16(in, start + 0xE);
            const int32_t right = sbe16(in, start + 0x10);
            const int32_t bottom = sbe16(in, start + 0x12);
            touch_width = std::max((right - left + 1) * width / frame_width, 1);
            touch_size = std::max((bottom - top + 1) * height / frame_height,
                                  touch_width);
        }

        size_t at = start + kKazooieFrame;
        const size_t palette = textures.size();
        if (palette_size != 0) {
            at = align8(at);
            if (at + palette_size > in.size()) return fail("palette cut short");
            textures.insert(textures.end(), in.begin() + at,
                            in.begin() + at + palette_size);
            at += palette_size;
        }

        add16(out, static_cast<uint32_t>(centre_x));
        add16(out, static_cast<uint32_t>(centre_y));
        add16(out, static_cast<uint32_t>(commands.size() / 8));
        add16(out, static_cast<uint32_t>(-static_cast<int32_t>(palette_size)));
        add32(out, static_cast<uint32_t>(textures.size()));

        command(0xE7000000, 0);
        if (palette_size != 0) {
            command(0xE3001001, 0x00008000); // 16-bit palette
            command(0xFD100000, kTextureSegment | static_cast<uint32_t>(palette));
            command(0xE8000000, 0);
            command(0xF5000100, 0x07000000);
            command(0xE6000000, 0);
            command(0xF0000000, 0x07000000 | (format->colours - 1) << 14);
            command(0xE7000000, 0);
        }
        if (format->colours == 256) command(0xE3000800, 0x00800000);

        const float across =
            static_cast<float>(width) / static_cast<float>(frame_width);
        const float down =
            static_cast<float>(height) / static_cast<float>(frame_height);
        for (uint32_t chunk = 0; chunk < chunks; chunk++) {
            if (at + 8 > in.size()) return fail("picture cut short");
            const int32_t x = sbe16(in, at);
            const int32_t y = sbe16(in, at + 2);
            const int32_t w = sbe16(in, at + 4);
            const int32_t h = sbe16(in, at + 6);
            // Rows go to the console 8 bytes at a time.
            const uint32_t row_bits = static_cast<uint32_t>(w) * format->bits;
            if (w <= 0 || h <= 0 || row_bits % 64 != 0) {
                return fail("bad picture size");
            }
            const size_t bytes = size_t{row_bits} / 8 * static_cast<size_t>(h);
            if (bytes > texture_memory) return fail("picture too big");
            at = align8(at + 8);
            if (at + bytes > in.size()) return fail("picture cut short");

            const auto texture = static_cast<uint32_t>(textures.size());
            textures.insert(textures.end(), in.begin() + at,
                            in.begin() + at + bytes);
            at += bytes;

            const auto first_vertex = static_cast<uint32_t>(vertices.size());
            for (int32_t iy = 0; iy < 2; iy++) {
                for (int32_t ix = 0; ix < 2; ix++) {
                    const auto px = static_cast<int32_t>(
                        static_cast<float>(x - centre_x + (w - 1) * ix) * across);
                    const auto py = static_cast<int32_t>(
                        static_cast<float>(centre_y - y - (h - 1) * iy) * down);
                    add16(vertices, static_cast<uint32_t>(px));
                    add16(vertices, static_cast<uint32_t>(py));
                    add32(vertices, 0);
                    add16(vertices, static_cast<uint32_t>(0x20 * (2 * w * ix - 1)));
                    add16(vertices, static_cast<uint32_t>(0x20 * (2 * h * iy - 1)));
                    add32(vertices, 0x00007F80);
                }
            }

            const uint32_t row = row_bits / 64; // in 8 bytes
            // 32-bit pixels are loaded whole, and all others 16 bits at a time.
            // Each half of the memory then holds half of a 32-bit row.
            const bool whole = format->bits == 32;
            const auto units = static_cast<uint32_t>(bytes / (whole ? 4 : 2));
            const uint32_t line = whole ? (row + 1) / 2 : row;
            command(0x01004008, kVertexSegment | first_vertex);
            command(0xFD000000 | format->load, kTextureSegment | texture);
            command(0xF5000000 | format->load, 0x07000000);
            command(0xE6000000, 0);
            command(0xF3000000,
                    0x07000000 | (units - 1) << 12 | (2048 + row - 1) / row);
            command(0xE7000000, 0);
            command(0xF5000000 | format->draw | line << 9, 0);
            command(0xF2000000, static_cast<uint32_t>(w - 1) << 14 |
                                    static_cast<uint32_t>(h - 1) << 2);
            command(0x06000206, 0x00000604);
        }
        command(0xE7000000, 0);
        if (palette_size != 0) command(0xE3001001, 0);
        if (format->colours == 256) command(0xE3000800, 0);
        command(0xDF000000, 0);
    }

    pad(out, 8);
    const size_t texture_start = out.size();
    if (commands.size() / 8 > 0x7FFF) return fail("too many commands");
    out.insert(out.end(), textures.begin(), textures.end());
    pad(out, 8);
    const size_t vertex_start = out.size();
    out.insert(out.end(), vertices.begin(), vertices.end());
    const size_t command_start = out.size();
    out.insert(out.end(), commands.begin(), commands.end());
    pad(out, 16);

    put16(out, 0x00, frames);
    put16(out, 0x02, format->tooie);
    put16(out, 0x04, static_cast<uint32_t>(width));
    put16(out, 0x06, static_cast<uint32_t>(height));
    put16(out, 0x08, static_cast<uint32_t>(largest_width));
    put16(out, 0x0A, static_cast<uint32_t>(largest_height));
    put16(out, 0x0C, static_cast<uint32_t>(touch_width));
    put16(out, 0x0E, static_cast<uint32_t>(touch_size));
    put16(out, 0x10, be16(in, 0xC));
    put16(out, 0x12, static_cast<uint32_t>(texture_start));
    put32(out, 0x14, static_cast<uint32_t>(vertex_start));
    put32(out, 0x18, static_cast<uint32_t>(command_start));
    return out;
}

std::vector<NewAsset> convert_objects(std::span<const uint8_t> rom,
                                      ObjectReport& report) {
    std::vector<NewAsset> assets;
    for (const Placed& placed : placement().placed) {
        NewAsset asset{.slot = placed.slot, .flags = placed.flags};
        const std::vector<uint8_t> source = read_asset(rom, placed.kazooie);
        std::string error = "missing";
        std::vector<uint8_t> file;
        uint32_t* count = &report.sprites;
        if (placed.flags == kPackedModel) {
            file = convert_object_model(source, error);
            if (!file.empty()) keep_box(placed.kazooie, source);
            count = &report.models;
        } else if (placed.flags == kPackedAnimation) {
            file = convert_object_animation(source, error);
            count = &report.animations;
        } else {
            file = convert_object_sprite(source, error);
        }
        if (!file.empty()) {
            asset.bytes = pack(file);
            if (asset.bytes.empty()) error = "cannot pack";
        }
        if (asset.bytes.empty()) {
            std::fprintf(stderr, "[kazooie] object asset 0x%03X: %s\n",
                         placed.kazooie, error.c_str());
            asset.flags = 0;
            report.failed++;
        } else {
            (*count)++;
            report.bytes += file.size();
        }
        assets.push_back(std::move(asset));
    }
    std::sort(assets.begin(), assets.end(),
              [](const NewAsset& a, const NewAsset& b) { return a.slot < b.slot; });
    // Each run of slots needs one more, which only says where the last ends.
    for (size_t i = 0; i < assets.size(); i++) {
        const uint16_t next = assets[i].slot + 1;
        if (i + 1 < assets.size() && assets[i + 1].slot == next) continue;
        assets.insert(assets.begin() + i + 1, NewAsset{.slot = next});
        i++;
    }
    return assets;
}

ObjectReport add_objects(std::vector<uint8_t>& tooie,
                         std::span<const uint8_t> kazooie) {
    const auto entry = [](uint32_t id) { return kTooieAssetTable + id * 4; };
    for (const Run& run : kFreeSlots) {
        for (uint32_t i = 0; i < run.count; i++) {
            if (be32(tooie, entry(run.first + i)) >> 8 !=
                be32(tooie, entry(run.first)) >> 8) {
                std::fprintf(stderr, "[kazooie] object asset slots are not free\n");
                return {};
            }
        }
    }
    ObjectReport report;
    for (const NewAsset& asset : convert_objects(kazooie, report)) {
        while ((tooie.size() - kTooieAssetData) % 16 != 0) tooie.push_back(0);
        const size_t offset = tooie.size() - kTooieAssetData;
        put32(tooie, entry(asset.slot),
              static_cast<uint32_t>(offset / 4) << 8 | asset.flags);
        tooie.insert(tooie.end(), asset.bytes.begin(), asset.bytes.end());
    }
    std::fprintf(stderr,
                 "[kazooie] %u object models, %u animations and %u sprites added, "
                 "%u failed, %zu bytes\n",
                 report.models, report.animations, report.sprites, report.failed,
                 report.bytes);
    return report;
}

} // namespace tooie::kazooie
