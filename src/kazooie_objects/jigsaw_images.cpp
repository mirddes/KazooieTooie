#include "jigsaw_images.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <utility>

#include "lair_progress.hpp"

namespace tooie::kazooie {
namespace {

// Where each picture is: the map's model, and the lower left corner and size on the
// wall, across and up. The wall is found from the picture's own pieces.
struct Place {
    uint16_t model;
    float left;
    float bottom;
    float width;
    float height;
};
constexpr std::array<Place, kPictures> kPlaces = {{
    {0x14F3, -3169.4F, 400.0F, 400.0F, 400.0F}, // Mumbo's Mountain
    {0x14F4, -231.0F, 100.0F, 400.0F, 400.0F},  // Treasure Trove Cove
    {0x14F4, -189.0F, 799.0F, 400.0F, 400.0F},  // Clanker's Cavern
    {0x14FB, 300.0F, 700.0F, 400.0F, 400.0F},   // Bubblegloop Swamp
    {0x1501, 3000.0F, 124.0F, 400.0F, 400.0F},  // Freezeezy Peak
    {0x14FD, -1392.0F, 401.0F, 400.0F, 400.0F}, // Gobi's Valley
    {0x1504, -202.0F, 931.0F, 400.0F, 400.0F},  // Mad Monster Mansion
    {0x1504, 7225.0F, 1825.0F, 400.0F, 400.0F}, // Rusty Bucket Bay
    {0x14F5, 794.0F, -78.0F, 400.0F, 400.0F},   // Click Clock Wood
    {0x150F, 166.0F, 181.0F, 555.0F, 571.0F},   // the final battle
    {0x150F, 829.0F, 543.0F, 395.0F, 394.0F},   // double health
}};
constexpr float kDepth = 120.0F; // the frame stands out this much at most
constexpr uint32_t kSamples = 3; // each way in a pixel

using Point = std::array<float, 3>;
float dot(const Point& a, const Point& b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
Point cross(const Point& a, const Point& b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]};
}
Point minus(const Point& a, const Point& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
bool normalize(Point& p) {
    const float length = std::sqrt(dot(p, p));
    if (length < 0.001F) return false;
    for (float& x : p) x /= length;
    return true;
}

// Reads past the end give 0, and `good` says that it happened.
class Reader {
public:
    explicit Reader(std::span<const uint8_t> data) : data_(data) {}
    uint8_t u8(size_t at) {
        if (at < data_.size()) return data_[at];
        good = false;
        return 0;
    }
    uint16_t u16(size_t at) {
        return static_cast<uint16_t>(u8(at) << 8 | u8(at + 1));
    }
    int16_t s16(size_t at) { return static_cast<int16_t>(u16(at)); }
    uint32_t u32(size_t at) {
        return static_cast<uint32_t>(u16(at)) << 16 | u16(at + 2);
    }
    size_t size() const { return data_.size(); }
    bool good = true;

private:
    std::span<const uint8_t> data_;
};

using Colour = std::array<float, 3>; // 0 to 255
Colour colour_5551(uint16_t c) {
    const auto part = [&](int shift) {
        return static_cast<float>((c >> shift & 31) * 255) / 31.0F;
    };
    return {part(11), part(6), part(1)};
}

struct Texture {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<Colour> pixels;

    const Colour& at(float s, float t) const { // in texels, which repeat
        const auto wrap = [](float x, uint32_t size) {
            const auto whole = static_cast<int32_t>(std::floor(x + 0.5F));
            const auto n = static_cast<int32_t>(size);
            return static_cast<size_t>((whole % n + n) % n);
        };
        return pixels[wrap(t, height) * width + wrap(s, width)];
    }
};

struct Vertex {
    Point at{};
    float s = 0.0F;
    float t = 0.0F;
    Colour colour{};
};
struct Triangle {
    std::array<uint32_t, 3> corners{};
    uint32_t texture = 0;
};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::map<uint32_t, std::vector<uint32_t>> meshes; // vertices by number
    std::vector<Texture> textures;
};

std::optional<Texture> read_texture(Reader& in, size_t entry, size_t data) {
    enum : uint32_t { kFourBit = 1, kEightBit = 2, k16Bit = 4, k32Bit = 8 };
    Texture out;
    size_t at = data + in.u32(entry);
    const uint32_t type = in.u16(entry + 4);
    out.width = in.u8(entry + 8);
    out.height = in.u8(entry + 9);
    if (out.width == 0 || out.height == 0) return std::nullopt;
    const size_t palette = at;
    if (type == kFourBit) at += 16 * 2;
    if (type == kEightBit) at += 256 * 2;
    const uint32_t count = out.width * out.height;
    for (uint32_t i = 0; i < count; i++) {
        switch (type) {
            case kFourBit: {
                const uint32_t pair = in.u8(at + i / 2);
                const uint32_t index = i % 2 == 0 ? pair >> 4 : pair & 15;
                out.pixels.push_back(colour_5551(in.u16(palette + index * 2)));
                break;
            }
            case kEightBit:
                out.pixels.push_back(
                    colour_5551(in.u16(palette + size_t{in.u8(at + i)} * 2)));
                break;
            case k16Bit: out.pixels.push_back(colour_5551(in.u16(at + i * 2))); break;
            case k32Bit:
                out.pixels.push_back({static_cast<float>(in.u8(at + i * 4)),
                                      static_cast<float>(in.u8(at + i * 4 + 1)),
                                      static_cast<float>(in.u8(at + i * 4 + 2))});
                break;
            default: return std::nullopt;
        }
    }
    return out;
}

std::optional<Model> read_model(std::span<const uint8_t> data) {
    Reader in(data);
    if (in.u32(0) != 0xB) return std::nullopt;
    const size_t textures = in.u16(0x08);
    const size_t commands = in.u32(0x0C);
    const size_t vertices = in.u32(0x10) + 0x18;
    const size_t meshes = in.u32(0x24);
    const uint32_t texture_count = in.u16(textures + 4);
    const size_t texture_data = textures + 8 + size_t{texture_count} * 16;
    if (!in.good || commands == 0 || meshes == 0) return std::nullopt;

    Model model;
    std::vector<uint32_t> starts;
    for (uint32_t i = 0; i < texture_count; i++) {
        const size_t entry = textures + 8 + size_t{i} * 16;
        starts.push_back(in.u32(entry));
        model.textures.push_back(
            read_texture(in, entry, texture_data).value_or(Texture{}));
    }

    std::array<uint32_t, 64> loaded{};
    uint32_t texture = texture_count;
    uint32_t most = 0;
    const uint32_t command_count = in.u32(commands);
    for (uint32_t i = 0; i < command_count && in.good; i++) {
        const uint32_t w0 = in.u32(commands + 8 + size_t{i} * 8);
        const uint32_t w1 = in.u32(commands + 12 + size_t{i} * 8);
        const auto add = [&](uint32_t indices) {
            Triangle triangle;
            triangle.texture = texture;
            for (uint32_t c = 0; c < 3; c++) {
                const uint32_t slot = (indices >> (16 - 8 * c) & 0xFF) / 2;
                triangle.corners[c] = loaded[slot % loaded.size()];
                most = std::max(most, triangle.corners[c]);
            }
            model.triangles.push_back(triangle);
        };
        switch (w0 >> 24) {
            case 0x04: { // vertices
                const uint32_t first = (w0 >> 16 & 0xFF) / 2;
                const uint32_t count = w0 >> 10 & 0x3F;
                for (uint32_t v = 0; v < count && first + v < loaded.size(); v++) {
                    loaded[first + v] = (w1 & 0xFFFFFF) / 16 + v;
                }
                break;
            }
            case 0xFD: { // the image, or its palette, which is stored just before it
                const uint32_t address = w1 & 0xFFFFFF;
                texture = texture_count;
                for (uint32_t t = 0; t < texture_count; t++) {
                    if (starts[t] <= address &&
                        (texture == texture_count || starts[t] > starts[texture])) {
                        texture = t;
                    }
                }
                break;
            }
            case 0xBF: add(w1); break;
            case 0xB1:
                add(w0);
                add(w1);
                break;
            default: break;
        }
    }
    if (vertices + (size_t{most} + 1) * 16 > in.size()) return std::nullopt;
    for (uint32_t i = 0; i <= most; i++) {
        const size_t at = vertices + size_t{i} * 16;
        Vertex v;
        for (uint32_t axis = 0; axis < 3; axis++) v.at[axis] = in.s16(at + axis * 2);
        v.s = static_cast<float>(in.s16(at + 8)) / 64.0F;
        v.t = static_cast<float>(in.s16(at + 10)) / 64.0F;
        for (uint32_t c = 0; c < 3; c++) v.colour[c] = in.u8(at + 12 + c);
        model.vertices.push_back(v);
    }

    size_t at = meshes + 2;
    for (int32_t left = in.s16(meshes); left > 0 && in.good; left--) {
        std::vector<uint32_t>& mesh = model.meshes[in.u16(at)];
        const uint32_t count = in.u16(at + 2);
        for (uint32_t i = 0; i < count && in.good; i++) {
            mesh.push_back(in.u16(at + 4 + size_t{i} * 2));
        }
        at += 4 + size_t{count} * 2;
    }
    if (!in.good) return std::nullopt;
    return model;
}

// The wall a picture is on: across, up, and out towards who looks at it.
struct Wall {
    Point right{};
    Point up{};
    Point out{};
    float depth = 0.0F;
};

std::optional<Wall> find_wall(const Model& model, const std::vector<char>& is_piece) {
    Wall wall;
    std::vector<uint32_t> corners;
    for (const Triangle& triangle : model.triangles) {
        const auto& c = triangle.corners;
        if (!is_piece[c[0]] || !is_piece[c[1]] || !is_piece[c[2]]) continue;
        const Point& a = model.vertices[c[0]].at;
        const Point side = cross(minus(model.vertices[c[1]].at, a),
                                 minus(model.vertices[c[2]].at, a));
        for (uint32_t axis = 0; axis < 3; axis++) wall.out[axis] += side[axis];
        corners.insert(corners.end(), c.begin(), c.end());
    }
    if (corners.empty() || !normalize(wall.out)) return std::nullopt;
    wall.right = cross({0.0F, 1.0F, 0.0F}, wall.out);
    if (!normalize(wall.right)) return std::nullopt;
    wall.up = cross(wall.out, wall.right);
    std::vector<float> depths;
    for (const uint32_t corner : corners) {
        depths.push_back(dot(model.vertices[corner].at, wall.out));
    }
    std::ranges::sort(depths);
    wall.depth = depths[depths.size() / 2];
    return wall;
}

class Canvas {
public:
    static constexpr uint32_t kWide = kJigsawWidth * kSamples;
    static constexpr uint32_t kHigh = kJigsawHeight * kSamples;

    Canvas() : nearest_(kWide * kHigh, -std::numeric_limits<float>::infinity()),
               colours_(kWide * kHigh) {}

    // Corners are in samples from the top left, and out from the wall.
    void draw(const std::array<Point, 3>& p, const std::array<const Vertex*, 3>& v,
              const Texture& texture, float bias) {
        // Seen from the front, the corners go round the way a clock doesn't.
        const float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) -
                           (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (area >= -0.001F) return;
        const auto [left, right] = range(p[0][0], p[1][0], p[2][0], kWide);
        const auto [top, bottom] = range(p[0][1], p[1][1], p[2][1], kHigh);
        for (uint32_t y = top; y < bottom; y++) {
            for (uint32_t x = left; x < right; x++) {
                const float px = static_cast<float>(x) + 0.5F;
                const float py = static_cast<float>(y) + 0.5F;
                std::array<float, 3> weight;
                weight[1] = ((px - p[0][0]) * (p[2][1] - p[0][1]) -
                             (p[2][0] - p[0][0]) * (py - p[0][1])) / area;
                weight[2] = ((p[1][0] - p[0][0]) * (py - p[0][1]) -
                             (px - p[0][0]) * (p[1][1] - p[0][1])) / area;
                weight[0] = 1.0F - weight[1] - weight[2];
                if (std::ranges::min(weight) < -0.0001F) continue;
                const auto mix = [&](auto value) {
                    return weight[0] * value(0) + weight[1] * value(1) +
                           weight[2] * value(2);
                };
                const float depth = mix([&](int i) { return p[i][2]; });
                if (std::abs(depth) > kDepth) continue;
                const size_t at = size_t{y} * kWide + x;
                if (depth + bias < nearest_[at]) continue;
                nearest_[at] = depth + bias;
                const Colour& texel = texture.at(mix([&](int i) { return v[i]->s; }),
                                                 mix([&](int i) { return v[i]->t; }));
                for (uint32_t c = 0; c < 3; c++) {
                    colours_[at][c] =
                        texel[c] * mix([&](int i) { return v[i]->colour[c]; }) / 255.0F;
                }
            }
        }
    }

    // Empty if more than a few places were left bare.
    std::vector<uint16_t> image() const {
        const auto bare = std::ranges::count(nearest_,
                                             -std::numeric_limits<float>::infinity());
        if (static_cast<size_t>(bare) > nearest_.size() / 50) return {};
        std::vector<uint16_t> out;
        for (uint32_t y = 0; y < kJigsawHeight; y++) {
            for (uint32_t x = 0; x < kJigsawWidth; x++) {
                Colour sum{};
                for (uint32_t i = 0; i < kSamples * kSamples; i++) {
                    const size_t at = size_t{y * kSamples + i / kSamples} * kWide +
                                      x * kSamples + i % kSamples;
                    for (uint32_t c = 0; c < 3; c++) sum[c] += colours_[at][c];
                }
                uint32_t packed = 1; // opaque
                for (uint32_t c = 0; c < 3; c++) {
                    const float level = sum[c] / (kSamples * kSamples) * 31.0F / 255.0F;
                    const auto five = static_cast<uint32_t>(
                        std::clamp(level + 0.5F, 0.0F, 31.0F));
                    packed |= five << (11 - 5 * c);
                }
                out.push_back(static_cast<uint16_t>(packed));
            }
        }
        return out;
    }

private:
    static std::pair<uint32_t, uint32_t> range(float a, float b, float c,
                                               uint32_t size) {
        const auto most = static_cast<float>(size);
        const float low = std::clamp(std::floor(std::min({a, b, c})), 0.0F, most);
        const float high = std::clamp(std::ceil(std::max({a, b, c})), 0.0F, most);
        return {static_cast<uint32_t>(low), static_cast<uint32_t>(high)};
    }

    std::vector<float> nearest_;
    std::vector<Colour> colours_;
};

std::array<std::vector<uint16_t>, kPictures> g_images;

} // namespace

std::vector<uint16_t> draw_picture(std::span<const uint8_t> data, uint32_t picture) {
    if (picture_cost(picture) == 0) return {};
    const std::optional<Model> model = read_model(data);
    if (!model) return {};
    std::vector<char> is_piece(model->vertices.size());
    for (uint32_t i = 0; i < picture_cost(picture); i++) {
        const auto mesh = model->meshes.find(square_mesh(picture, i));
        if (mesh == model->meshes.end()) return {};
        for (const uint32_t vertex : mesh->second) {
            if (vertex < is_piece.size()) is_piece[vertex] = 1;
        }
    }
    const std::optional<Wall> wall = find_wall(*model, is_piece);
    if (!wall) return {};

    // As high as the picture. What is beside it on the wall fills the rest.
    const Place& place = kPlaces[picture - 1];
    const float scale = static_cast<float>(Canvas::kHigh) / place.height;
    const float left =
        place.left - (static_cast<float>(Canvas::kWide) / scale - place.width) / 2.0F;
    const float top = place.bottom + place.height;
    Canvas canvas;
    for (const Triangle& triangle : model->triangles) {
        if (triangle.texture >= model->textures.size()) continue;
        const Texture& texture = model->textures[triangle.texture];
        if (texture.pixels.empty()) continue;
        std::array<Point, 3> points;
        std::array<const Vertex*, 3> corners;
        bool piece = true;
        for (uint32_t i = 0; i < 3; i++) {
            corners[i] = &model->vertices[triangle.corners[i]];
            const Point& at = corners[i]->at;
            points[i] = {(dot(at, wall->right) - left) * scale,
                         (top - dot(at, wall->up)) * scale,
                         dot(at, wall->out) - wall->depth};
            piece = piece && is_piece[triangle.corners[i]] != 0;
        }
        // A piece and the empty square under it are in the same place.
        canvas.draw(points, corners, texture, piece ? 1.0F : 0.0F);
    }
    return canvas.image();
}

std::span<const uint16_t> jigsaw_image(uint32_t picture) {
    if (picture < 1 || picture > kPictures) return {};
    return g_images[picture - 1];
}

uint32_t read_jigsaw_images(
    const std::function<std::vector<uint8_t>(uint32_t)>& asset) {
    uint32_t drawn = 0;
    for (uint32_t picture = 1; picture <= kPictures; picture++) {
        std::vector<uint16_t>& image = g_images[picture - 1];
        image = draw_picture(asset(kPlaces[picture - 1].model), picture);
        if (!image.empty()) drawn++;
    }
    return drawn;
}

} // namespace tooie::kazooie
