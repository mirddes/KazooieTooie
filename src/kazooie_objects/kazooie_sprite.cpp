#include "kazooie_sprite.hpp"

#include <algorithm>

// The placing of a sprite's corners and the order of its frames follow
// spriteRender_drawWithSegment (src/core2/code_AEDA0.c) and func_8032CD60
// (src/core2/code_A5BC0.c) in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// Kazooie builds the drawing commands each time it draws a sprite. Tooie keeps
// them in the file:
//   00 s16 frames, 02 s16 type, 04 s16[2] size, 08 s16[2] texture size,
//   0C s16 width and 0E s16 height that count for touching,
//   10 u16 animation, 12 u16 textures, 14 u32 vertices,
//   18 u32 drawing commands (the last three are offsets),
//   1C for each frame: s16[2] centre, s16 first command, s16 palette (counted
//      from the picture), u32 picture (counted from the textures).
// The commands find the vertices in segment 1 and the textures in segment 2.
namespace tooie::kazooie {
namespace {

constexpr size_t kKazooieHeader = 0x10;
constexpr size_t kKazooieFrame = 20;
constexpr size_t kTooieHeader = 0x1C;
constexpr uint32_t kSixteenColours = 1;
constexpr size_t kPaletteSize = 0x20;
constexpr uint32_t kVertexSegment = 0x01000000;
constexpr uint32_t kTextureSegment = 0x02000000;
constexpr size_t kTextureMemory = 0x800; // the half the palette leaves free

uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}
int32_t sbe16(std::span<const uint8_t> b, size_t at) {
    return static_cast<int16_t>(be16(b, at));
}
uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return be16(b, at) << 16 | be16(b, at + 2);
}
size_t align8(size_t at) { return (at + 7) & ~size_t{7}; }

void add16(std::vector<uint8_t>& out, uint32_t value) {
    out.push_back(static_cast<uint8_t>(value >> 8));
    out.push_back(static_cast<uint8_t>(value));
}
void add32(std::vector<uint8_t>& out, uint32_t value) {
    add16(out, value >> 16);
    add16(out, value);
}
void set16(std::vector<uint8_t>& out, size_t at, uint32_t value) {
    out[at] = static_cast<uint8_t>(value >> 8);
    out[at + 1] = static_cast<uint8_t>(value);
}
void set32(std::vector<uint8_t>& out, size_t at, uint32_t value) {
    set16(out, at, value >> 16);
    set16(out, at + 2, value);
}

} // namespace

std::vector<uint8_t> convert_sprite(std::span<const uint8_t> in,
                                    std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (in.size() < kKazooieHeader) return fail("too short");
    const uint32_t frames = be16(in, 0);
    if (frames == 0 || frames > 32) return fail("bad number of frames");
    if (be16(in, 2) != kSixteenColours) return fail("not a 16-colour sprite");
    const int32_t width = sbe16(in, 8);
    const int32_t height = sbe16(in, 0xA);
    const size_t base = kKazooieHeader + frames * size_t{4};
    if (in.size() < base) return fail("too short");

    std::vector<uint8_t> textures;
    std::vector<uint8_t> vertices;
    std::vector<uint8_t> commands;
    std::vector<uint8_t> out(kTooieHeader);
    const auto command = [&](uint32_t high, uint32_t low) {
        add32(commands, high);
        add32(commands, low);
    };

    int32_t largest_width = 0;
    int32_t largest_height = 0;
    int32_t touch_width = 1;
    int32_t touch_size = 1;
    for (uint32_t index = 0; index < frames; index++) {
        const size_t start = base + be32(in, kKazooieHeader + index * 4);
        if (start > in.size() || in.size() - start < kKazooieFrame) {
            return fail("a frame is outside the file");
        }
        const int32_t centre_x = sbe16(in, start);
        const int32_t centre_y = sbe16(in, start + 2);
        const int32_t frame_width = sbe16(in, start + 4);
        const int32_t frame_height = sbe16(in, start + 6);
        const uint32_t chunks = be16(in, start + 8);
        if (frame_width <= 0 || frame_height <= 0 || chunks == 0 || chunks > 16) {
            return fail("bad frame");
        }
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
            touch_size = std::max(
                (bottom - top + 1) * height / frame_height, touch_width);
        }

        // Everything the console loads has to start on 8 bytes, from the start
        // of the file; the picture data keeps to that throughout.
        size_t at = align8(start + kKazooieFrame);
        if (at + kPaletteSize > in.size()) return fail("palette cut short");
        const size_t palette = textures.size();
        textures.insert(textures.end(), in.begin() + at,
                        in.begin() + at + kPaletteSize);
        at += kPaletteSize;

        add16(out, static_cast<uint32_t>(centre_x));
        add16(out, static_cast<uint32_t>(centre_y));
        add16(out, static_cast<uint32_t>(commands.size() / 8));
        add16(out, static_cast<uint32_t>(-static_cast<int32_t>(kPaletteSize)));
        add32(out, static_cast<uint32_t>(textures.size()));

        command(0xE7000000, 0);
        command(0xE3001001, 0x00008000); // 16-bit palette
        command(0xFD100000, kTextureSegment | static_cast<uint32_t>(palette));
        command(0xE8000000, 0);
        command(0xF5000100, 0x07000000);
        command(0xE6000000, 0);
        command(0xF0000000, 0x0703C000);
        command(0xE7000000, 0);

        const float across = static_cast<float>(width) / frame_width;
        const float down = static_cast<float>(height) / frame_height;
        for (uint32_t chunk = 0; chunk < chunks; chunk++) {
            if (at + 8 > in.size()) return fail("picture cut short");
            const int32_t x = sbe16(in, at);
            const int32_t y = sbe16(in, at + 2);
            const int32_t w = sbe16(in, at + 4);
            const int32_t h = sbe16(in, at + 6);
            // Rows go to the console 8 bytes, or 16 pixels, at a time.
            if (w <= 0 || h <= 0 || w % 16 != 0) return fail("bad picture size");
            const size_t bytes = static_cast<size_t>(w) * h / 2;
            if (bytes > kTextureMemory) return fail("picture too big");
            at = align8(at + 8);
            if (at + bytes > in.size()) return fail("picture cut short");

            const auto texture = static_cast<uint32_t>(textures.size());
            textures.insert(textures.end(), in.begin() + at,
                            in.begin() + at + bytes);
            textures.resize(align8(textures.size()));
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

            const uint32_t row = static_cast<uint32_t>(w) / 16; // in 8 bytes
            const auto halves = static_cast<uint32_t>(bytes / 2);
            command(0x01004008, kVertexSegment | first_vertex);
            command(0xFD500000, kTextureSegment | texture);
            command(0xF5500000, 0x07000000);
            command(0xE6000000, 0);
            command(0xF3000000,
                    0x07000000 | (halves - 1) << 12 | (2048 + row - 1) / row);
            command(0xE7000000, 0);
            command(0xF5400000 | row << 9, 0);
            command(0xF2000000, static_cast<uint32_t>(w - 1) << 14 |
                                    static_cast<uint32_t>(h - 1) << 2);
            command(0x06000206, 0x00000604);
        }
        command(0xE7000000, 0);
        command(0xE3001001, 0);
        command(0xDF000000, 0);
    }

    while (out.size() % 8 != 0) add16(out, 0);
    const size_t texture_start = out.size();
    if (texture_start > 0x7FFF || commands.size() / 8 > 0x7FFF) {
        return fail("too many frames");
    }
    out.insert(out.end(), textures.begin(), textures.end());
    const size_t vertex_start = out.size();
    out.insert(out.end(), vertices.begin(), vertices.end());
    const size_t command_start = out.size();
    out.insert(out.end(), commands.begin(), commands.end());
    while (out.size() % 16 != 0) out.push_back(0);

    set16(out, 0x00, frames);
    set16(out, 0x02, kSixteenColours);
    set16(out, 0x04, static_cast<uint32_t>(width));
    set16(out, 0x06, static_cast<uint32_t>(height));
    set16(out, 0x08, static_cast<uint32_t>(largest_width));
    set16(out, 0x0A, static_cast<uint32_t>(largest_height));
    set16(out, 0x0C, static_cast<uint32_t>(touch_width));
    set16(out, 0x0E, static_cast<uint32_t>(touch_size));
    set16(out, 0x10, be16(in, 0xC));
    set16(out, 0x12, static_cast<uint32_t>(texture_start));
    set32(out, 0x14, static_cast<uint32_t>(vertex_start));
    set32(out, 0x18, static_cast<uint32_t>(command_start));
    return out;
}

SpriteAnimation sprite_animation(std::span<const uint8_t> sprite) {
    SpriteAnimation animation;
    if (sprite.size() < kKazooieHeader) return animation;
    const uint32_t bits = be32(sprite, 0xC);
    animation.frames = std::max(be16(sprite, 0), uint32_t{1});
    animation.ticks = bits >> 28;
    animation.mode = (bits >> 25) & 7;
    animation.backwards = (bits >> 23) & 3;
    return animation;
}

SpriteFrame sprite_frame(const SpriteAnimation& animation, uint32_t tick,
                         uint32_t seed) {
    const auto frames = static_cast<int32_t>(animation.frames);
    if (animation.mode == 0 || animation.ticks == 0 || frames < 2) return {};
    // Modes 1 and 2 show the frames and then the same ones going back, without
    // repeating the first or last. Mode 1 mirrors the way back, which makes half
    // a turn into a whole one.
    const bool turns = animation.mode == 1 || animation.mode == 2;
    const int32_t steps = animation.mode == 3 ? frames
                                              : (frames - (turns ? 1 : 0)) * 2;
    const auto offset = static_cast<int32_t>(seed * steps / 32);
    int32_t step = static_cast<int32_t>(tick / animation.ticks % steps);
    step = (step + offset) % steps;

    bool backwards = animation.backwards == 2;
    if (animation.backwards == 1) backwards = (seed & 2) != 0;
    const bool second_half = step >= frames;
    const bool mirrored =
        (animation.mode == 1 || animation.mode == 4) && second_half;
    const bool reversed =
        (animation.mode == 2 || animation.mode == 4) && second_half;
    if (mirrored != (backwards != reversed)) step = steps - step;
    if (backwards) step += turns ? 1 : -1;
    step = step < 0 ? step + frames : step % frames;
    return {static_cast<uint32_t>(step), mirrored};
}

} // namespace tooie::kazooie
