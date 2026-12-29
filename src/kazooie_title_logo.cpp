#include "kazooie_title_logo.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// Both logos are 256 x 128 pictures, cut into tiles of 32 x 32 that a flat model
// puts side by side. Kazooie's says BANJO-KAZOOIE and Tooie's BANJO-TOOIE, at the
// same size. KAZOOIE lies whole on top of BANJO in the first, in red, and takes
// BANJO's place and blue in the second.
namespace tooie::kazooie {
namespace {

constexpr int kWidth = 256;
constexpr int kHeight = 128;
constexpr int kTile = 32;
constexpr uint32_t kRgba32 = 8;
constexpr size_t kTileBytes = kTile * kTile * size_t{4};

struct Pixel {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 0;
};

struct Picture {
    std::vector<Pixel> pixels = std::vector<Pixel>(size_t{kWidth} * kHeight);

    static bool inside(int x, int y) {
        return x >= 0 && x < kWidth && y >= 0 && y < kHeight;
    }
    Pixel& at(int x, int y) { return pixels[static_cast<size_t>(y * kWidth + x)]; }
    Pixel get(int x, int y) const {
        return inside(x, y) ? pixels[static_cast<size_t>(y * kWidth + x)] : Pixel{};
    }
};

uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}
uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return be16(b, at) << 16 | be16(b, at + 2);
}
int sbe16(std::span<const uint8_t> b, size_t at) {
    return static_cast<int16_t>(be16(b, at));
}

// --- The models -------------------------------------------------------------

// Where the two games' models and drawing commands differ.
struct Format {
    size_t header;       // where the texture list is
    size_t texture_size; // of an entry in it
    size_t size_field;   // the width and height in an entry
    bool kazooie;
    int tile_units;      // the side of a tile, as the model measures it
};
constexpr Format kKazooieFormat{0x38, 16, 8, true, 100};
constexpr Format kTooieFormat{0x50, 8, 6, false, 250};

struct Corner {
    int x, y, s, t;
};
struct Triangle {
    std::array<Corner, 3> corners;
    size_t texture; // where its pixels are in the file
};

bool read_triangles(std::span<const uint8_t> file, const Format& format,
                    std::vector<Triangle>& out) {
    if (file.size() < format.header + 8 || be32(file, 0) != 0xB) return false;
    const uint32_t textures = be16(file, format.header + 4);
    const size_t entries = format.header + 8;
    const size_t pixels = entries + textures * format.texture_size;
    if (pixels + textures * kTileBytes > file.size()) return false;
    for (uint32_t i = 0; i < textures; i++) {
        const size_t entry = entries + i * format.texture_size;
        if (be32(file, entry) != i * kTileBytes || be16(file, entry + 4) != kRgba32 ||
            file[entry + format.size_field] != kTile ||
            file[entry + format.size_field + 1] != kTile) {
            return false;
        }
    }
    const size_t vertices = size_t{be32(file, 0x10)} + 0x18;
    const size_t commands = be32(file, 0xC);
    if (vertices > file.size() || commands + 8 > file.size()) return false;
    const uint32_t count = be32(file, commands);
    if (count > (file.size() - commands - 8) / 8) return false;

    std::array<size_t, 64> loaded{}; // each one's place in the file
    size_t texture = pixels;
    const auto add = [&](uint32_t word) {
        Triangle triangle{};
        for (size_t i = 0; i < 3; i++) {
            const size_t at = loaded[(word >> (16 - 8 * i) & 0xFF) / 2 % loaded.size()];
            if (at == 0) return false;
            triangle.corners[i] = {sbe16(file, at), sbe16(file, at + 2),
                                   sbe16(file, at + 8), sbe16(file, at + 10)};
        }
        triangle.texture = texture;
        out.push_back(triangle);
        return true;
    };
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t w0 = be32(file, commands + 8 + i * size_t{8});
        const uint32_t w1 = be32(file, commands + 12 + i * size_t{8});
        const uint32_t op = w0 >> 24;
        if (op == 0xFD) {
            const uint32_t offset = w1 & 0xFFFFFF;
            if (offset % kTileBytes != 0 || offset / kTileBytes >= textures) return false;
            texture = pixels + offset;
        } else if (op == (format.kazooie ? 0x04U : 0x01U)) {
            const uint32_t n = format.kazooie ? w0 >> 10 & 0x3F : w0 >> 12 & 0xFF;
            const uint32_t first = format.kazooie ? (w0 >> 16 & 0xFF) / 2
                                                  : (w0 >> 1 & 0x7F) - n;
            const size_t from = vertices + (w1 & 0xFFFFFF);
            if (first > loaded.size() || n > loaded.size() - first ||
                from + n * size_t{16} > file.size()) {
                return false;
            }
            for (uint32_t j = 0; j < n; j++) loaded[first + j] = from + j * size_t{16};
        } else if (op == (format.kazooie ? 0xBFU : 0x05U)) {
            if (!add(format.kazooie ? w1 : w0)) return false;
        } else if (op == (format.kazooie ? 0xB1U : 0x06U)) {
            if (!add(w0) || !add(w1)) return false;
        }
    }
    return !out.empty();
}

// Calls visit(offset in the file, x, y) for every pixel of every tile, with its
// place in the whole picture. The corners' texture coordinates say which way up
// a tile is: some are upside down.
template <typename Visit>
bool visit_pixels(std::span<const uint8_t> file, const Format& format, Visit&& visit) {
    std::vector<Triangle> triangles;
    if (!read_triangles(file, format, triangles)) return false;
    int left = INT16_MAX;
    int top = INT16_MIN;
    for (const Triangle& triangle : triangles) {
        for (const Corner& corner : triangle.corners) {
            left = std::min(left, corner.x);
            top = std::max(top, corner.y);
        }
    }
    size_t last = 0;
    for (const Triangle& triangle : triangles) {
        if (triangle.texture == last) continue; // the other half of the same tile
        last = triangle.texture;
        const auto& [a, b, c] = triangle.corners;
        const double area = double(b.s - a.s) * (c.t - a.t) - double(c.s - a.s) * (b.t - a.t);
        if (area == 0) return false;
        for (int t = 0; t < kTile; t++) {
            for (int s = 0; s < kTile; s++) {
                const double from_s = s * 64.0 - a.s;
                const double from_t = t * 64.0 - a.t;
                const double u = (from_s * (c.t - a.t) - from_t * (c.s - a.s)) / area;
                const double v = (from_t * (b.s - a.s) - from_s * (b.t - a.t)) / area;
                const double x = a.x + u * (b.x - a.x) + v * (c.x - a.x);
                const double y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
                visit(triangle.texture + static_cast<size_t>(t * kTile + s) * 4,
                      static_cast<int>(std::floor((x - left) * kTile / format.tile_units)),
                      static_cast<int>(std::floor((top - y) * kTile / format.tile_units)));
            }
        }
    }
    return true;
}

bool read_picture(std::span<const uint8_t> file, const Format& format, Picture& out) {
    bool fits = true;
    const bool read = visit_pixels(file, format, [&](size_t at, int x, int y) {
        if (Picture::inside(x, y)) {
            out.at(x, y) = {file[at], file[at + 1], file[at + 2], file[at + 3]};
        } else {
            fits = false;
        }
    });
    return read && fits;
}

// --- The letters ------------------------------------------------------------

// The inside of a letter, without its yellow edge.
bool is_blue(const Pixel& p) { return p.a > 200 && p.b > 100 && p.b > p.r + 40; }
bool is_red(const Pixel& p) { return p.a > 200 && p.r > 110 && p.g * 3 < p.r; }

constexpr int kReach = 9;

// How far the nearest such pixel is, or kReach if it is no nearer than that.
template <typename Test>
std::vector<float> distances(const Picture& picture, Test&& test) {
    std::vector<float> out(picture.pixels.size(), float{kReach});
    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            if (!test(picture.get(x, y))) continue;
            for (int dy = -kReach; dy <= kReach; dy++) {
                for (int dx = -kReach; dx <= kReach; dx++) {
                    if (!Picture::inside(x + dx, y + dy)) continue;
                    float& best = out[static_cast<size_t>((y + dy) * kWidth + x + dx)];
                    best = std::min(best, std::hypot(float(dx), float(dy)));
                }
            }
        }
    }
    return out;
}

struct Spot {
    float x, y, radius;
};
// The light spots that BANJO has in Tooie's logo, for KAZOOIE. Places are those
// of Kazooie's picture.
constexpr Spot kSpots[] = {
    {51, 75, 3.5F},  {58, 81, 3},     {53, 86, 2.5F},  {75, 98, 5},     {58, 103, 3},
    {96, 77, 3},     {86, 93, 3},     {103, 96, 4},    {107, 104, 2.5F},
    {118, 81, 3.5F}, {125, 86, 2.5F}, {114, 111, 4.5F}, {136, 104, 3.5F}, {129, 101, 2.5F},
    {160, 69, 3},    {165, 75, 2.5F}, {140, 95, 3.5F}, {164, 87, 3.5F}, {135, 82, 2.5F},
    {190, 79, 3.5F}, {196, 85, 2.5F}, {169, 100, 4},   {175, 105, 3},   {167, 92, 2.5F},
    {195, 100, 2.5F}, {205, 78, 3},   {208, 88, 2.5F}, {204, 101, 4},
    {220, 77, 3},    {229, 74, 2.5F}, {222, 105, 3.5F}, {229, 101, 2.5F}, {236, 105, 3},
};

uint8_t mix(float from, float to, float share) {
    return static_cast<uint8_t>(std::clamp(from + (to - from) * share, 0.0F, 255.0F) + 0.5F);
}

// Red to blue. Where a letter's red runs into its golden edge, as much of the
// colour changes as was red.
Pixel recolour(const Pixel& p, int x, int y) {
    if (p.r == 0) return p;
    const float gold = std::clamp((float(p.g) / p.r - 0.12F) / 0.45F, 0.0F, 1.0F);
    float spot = 0;
    for (const Spot& s : kSpots) {
        const float edge = s.radius + 0.5F - std::hypot(float(x) - s.x, float(y) - s.y);
        spot = std::max(spot, std::clamp(edge, 0.0F, 1.0F));
    }
    const float light = float(p.r) / 255; // darker in the shadow of the next letter
    return {mix(float(mix(4, 0, spot)) * light, p.r, gold),
            mix(float(mix(4, 105, spot)) * light, std::max(float(p.g), p.r * 0.57F), gold),
            mix(float(mix(255, 235, spot)) * light, p.b, gold), p.a};
}

// KAZOOIE alone, in blue.
Picture blue_kazooie(const Picture& logo) {
    const std::vector<float> to_red = distances(logo, is_red);
    const std::vector<float> to_blue = distances(logo, is_blue);
    Picture out;
    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            const bool dash = x < 43;
            const bool trademark = x >= 235 && y < 70;
            const Pixel p = logo.get(x, y);
            if (dash || trademark || p.a == 0) continue;
            const auto i = static_cast<size_t>(y * kWidth + x);
            if (is_blue(p) || to_red[i] >= 5) continue;
            if (to_blue[i] < 5 && (to_red[i] > 2.5F || p.b > p.r)) continue;
            out.at(x, y) = recolour(p, x, y);
        }
    }
    return out;
}

// Tooie's logo without BANJO, and with its dash further right.
Picture tooie_alone(const Picture& logo) {
    constexpr int kDashLeft = 209;
    constexpr int kDashBottom = 60;
    constexpr int kDashMove = 21;
    // The J hides a part of the second O, which the first O has too.
    constexpr int kHiddenLeft = 138, kHiddenRight = 163, kHiddenTop = 62, kHiddenBottom = 86;
    constexpr int kBetweenOsX = 37, kBetweenOsY = 2;

    const std::vector<float> to_red = distances(logo, is_red);
    const std::vector<float> to_blue = distances(logo, is_blue);
    Picture out;
    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            const Pixel p = logo.get(x, y);
            if (x >= kDashLeft && y < kDashBottom) {
                if (Picture::inside(x + kDashMove, y)) out.at(x + kDashMove, y) = p;
                continue;
            }
            const bool trademark = y >= kDashBottom && ((x >= 220 && y < 78) || (x >= 217 && y < 72));
            if (trademark) continue;
            const auto i = static_cast<size_t>(y * kWidth + x);
            const bool hidden = x >= kHiddenLeft && x < kHiddenRight && y >= kHiddenTop &&
                                y < kHiddenBottom && to_blue[i] < 7;
            if (hidden) {
                out.at(x, y) = logo.get(x - kBetweenOsX, y - kBetweenOsY);
            } else if (y >= kDashBottom - 4 && to_red[i] < to_blue[i]) {
                out.at(x, y) = p;
            } else if (y >= kHiddenTop && to_blue[i] >= kReach) {
                out.at(x, y) = p;
            }
        }
    }
    return out;
}

void lay_over(Picture& under, const Picture& over, int move_x, int move_y) {
    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            const Pixel top = over.get(x - move_x, y - move_y);
            if (top.a == 0) continue;
            Pixel& bottom = under.at(x, y);
            const float share = float(top.a) / 255;
            const float rest = float(bottom.a) / 255 * (1 - share);
            const float alpha = share + rest;
            const auto blend = [&](uint8_t a, uint8_t b) {
                return static_cast<uint8_t>((a * share + b * rest) / alpha + 0.5F);
            };
            bottom = {blend(top.r, bottom.r), blend(top.g, bottom.g), blend(top.b, bottom.b),
                      static_cast<uint8_t>(alpha * 255 + 0.5F)};
        }
    }
}

} // namespace

std::vector<uint8_t> make_title_logo(std::span<const uint8_t> tooie,
                                     std::span<const uint8_t> kazooie,
                                     std::string& error) {
    // Where KAZOOIE goes, from its place in Kazooie's picture. Tooie's model has
    // no tiles in some of its corners, and this keeps out of those.
    constexpr int kMoveX = -13;
    constexpr int kMoveY = -38;

    Picture theirs;
    if (!read_picture(kazooie, kKazooieFormat, theirs)) {
        error = "Kazooie's logo isn't as expected";
        return {};
    }
    Picture ours;
    if (!read_picture(tooie, kTooieFormat, ours)) {
        error = "Tooie's logo isn't as expected";
        return {};
    }
    Picture logo = tooie_alone(ours);
    lay_over(logo, blue_kazooie(theirs), kMoveX, kMoveY);

    std::vector<uint8_t> out(tooie.begin(), tooie.end());
    visit_pixels(tooie, kTooieFormat, [&](size_t at, int x, int y) {
        const Pixel p = logo.get(x, y);
        out[at] = p.r;
        out[at + 1] = p.g;
        out[at + 2] = p.b;
        out[at + 3] = p.a;
    });
    return out;
}

} // namespace tooie::kazooie
