#include "mountain_cliff.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>

// In Kazooie a ledge sticks out of the cliff beside the waterfall, and from it Banjo
// jumps to the honeycomb. In Tooie it has fallen into the lake. The shape of the ledge is
// read from Kazooie's level and takes the place of the pieces in Tooie's: their vertices,
// their drawing commands and their triangles. So nothing else in the model moves. It is
// drawn like Tooie's own ledge beside it: Kazooie's colours are far too bright there, and
// its grass is stored in a way that Tooie's level isn't set up for.
namespace tooie::kazooie {
namespace {

using Point = std::array<int16_t, 3>;
using Triangle = std::array<uint32_t, 3>; // vertex numbers

struct Region {
    Point least, most;
    bool holds(const Point& p) const {
        for (size_t i = 0; i < 3; i++) {
            if (p[i] < least[i] || p[i] > most[i]) return false;
        }
        return true;
    }
};
constexpr Region kLedge = {{-6780, 790, -1070}, {-6190, 1210, -560}};
constexpr Region kNeighbour = {{-6950, 790, -2040}, {-6470, 1310, -1510}}; // Tooie's
constexpr Region kPieces = {{-6700, 0, -1550}, {-5800, 450, -400}};

constexpr size_t kHeader = 0x50;
constexpr size_t kVertexSize = 16;
constexpr size_t kTriangleSize = 12; // of a solid one
constexpr size_t kBoxNode = 0x28;    // "draw what follows if this box is in view"
constexpr size_t kColour = 12;       // in a vertex
constexpr size_t kTablePlace = 6;    // in a vertex
constexpr uint32_t kOuterShade = 140; // of a ledge's rim in Tooie's mountain
constexpr uint32_t kDraw = 3;
constexpr uint32_t kDrawInBox = 13;
constexpr uint32_t kMostLoaded = 32; // vertices at once

// Drawing commands
constexpr uint32_t kLoadVertices = 0x01;
constexpr uint32_t kOneTriangle = 0x05;
constexpr uint32_t kTwoTriangles = 0x06;
constexpr uint32_t kEnd = 0xDF;
constexpr uint32_t kSetTile = 0xF5;
constexpr uint32_t kClampBoth = 0x00080200;
constexpr uint32_t kVertexSegment = 0x01000000;

struct Command {
    uint32_t w0, w1;
    uint32_t op() const { return w0 >> 24; }
};

constexpr Command kPaletteOff = {0xE3001001, 0}; // as each list of Tooie's ends

uint32_t get32(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 24 | uint32_t{b[at + 1]} << 16 | uint32_t{b[at + 2]} << 8 |
           b[at + 3];
}
uint16_t get16(std::span<const uint8_t> b, size_t at) {
    return static_cast<uint16_t>(b[at] << 8 | b[at + 1]);
}
void set16(std::vector<uint8_t>& b, size_t at, uint32_t value) {
    b[at] = static_cast<uint8_t>(value >> 8);
    b[at + 1] = static_cast<uint8_t>(value);
}
void set32(std::vector<uint8_t>& b, size_t at, uint32_t value) {
    set16(b, at, value >> 16);
    set16(b, at + 2, value);
}

// Where things are in a model.
struct Model {
    std::span<const uint8_t> bytes;
    size_t commands = 0, vertices = 0, cells = 0, triangles = 0;
    uint32_t command_count = 0, vertex_count = 0, cell_count = 0, triangle_count = 0;

    bool read(std::span<const uint8_t> from) {
        bytes = from;
        if (from.size() < kHeader + 8) return false;
        commands = get32(from, 0x0C);
        vertices = get32(from, 0x10);
        const size_t solid = get32(from, 0x1C);
        if (commands == 0 || vertices == 0 || solid == 0 || commands + 8 > from.size() ||
            vertices + 0x18 > from.size() || solid + 0x18 > from.size()) {
            return false;
        }
        command_count = get32(from, commands);
        commands += 8;
        vertex_count = get16(from, vertices + 0x16) / 2;
        vertices += 0x18;
        cell_count = get16(from, solid + 0x10);
        triangle_count = get16(from, solid + 0x14);
        cells = solid + 0x18;
        triangles = cells + cell_count * size_t{4};
        return command_count <= (from.size() - commands) / 8 &&
               vertices + vertex_count * kVertexSize <= from.size() &&
               triangles + triangle_count * kTriangleSize <= from.size();
    }
    Command command(uint32_t i) const {
        return {get32(bytes, commands + i * size_t{8}), get32(bytes, commands + i * size_t{8} + 4)};
    }
    Point point(uint32_t vertex) const {
        Point p{};
        for (size_t i = 0; i < 3; i++) {
            p[i] = static_cast<int16_t>(get16(bytes, vertices + vertex * kVertexSize + i * 2));
        }
        return p;
    }
    bool inside(const Region& region, const Triangle& t) const {
        return std::ranges::all_of(t, [&](uint32_t v) {
            return v < vertex_count && region.holds(point(v));
        });
    }
    Triangle solid(uint32_t i) const {
        const size_t at = triangles + i * kTriangleSize;
        return {get16(bytes, at), get16(bytes, at + 2), get16(bytes, at + 4)};
    }
};

// Follows which vertices the triangles are made of.
class Loaded {
public:
    void load(Command c) {
        const uint32_t count = c.w0 >> 12 & 0xFF;
        const uint32_t end = (c.w0 & 0xFF) / 2;
        const uint32_t first = (c.w1 & 0xFFFFFF) / kVertexSize;
        for (uint32_t i = 0; i < count && end >= count && end <= slots_.size(); i++) {
            slots_[end - count + i] = first + i;
        }
    }
    std::vector<Triangle> drawn(Command c) const {
        std::vector<Triangle> out;
        if (c.op() == kOneTriangle || c.op() == kTwoTriangles) out.push_back(corners(c.w0));
        if (c.op() == kTwoTriangles) out.push_back(corners(c.w1));
        return out;
    }

private:
    Triangle corners(uint32_t word) const {
        return {slots_[(word >> 16 & 0xFF) / 2], slots_[(word >> 8 & 0xFF) / 2],
                slots_[(word & 0xFF) / 2]};
    }
    std::array<uint32_t, 128> slots_{};
};

// A list that draws something in a region: its state before the first triangle, and its
// triangles in there. They are all level, or it is the side of something.
struct Drawing {
    std::vector<Command> state;
    std::vector<Triangle> triangles;
    bool level = true;
};

std::vector<Drawing> drawings_of(const Model& model, const Region& region) {
    std::vector<Drawing> out;
    uint32_t start = 0;
    for (uint32_t end = 0; end < model.command_count; end++) {
        if (model.command(end).op() != kEnd) continue;
        Loaded loaded;
        Drawing drawing;
        bool begun = false;
        for (uint32_t i = start; i < end; i++) {
            const Command c = model.command(i);
            const std::vector<Triangle> drawn = loaded.drawn(c);
            if (c.op() == kLoadVertices) loaded.load(c);
            else if (drawn.empty() && !begun) drawing.state.push_back(c);
            begun = begun || !drawn.empty();
            for (const Triangle& t : drawn) {
                if (!model.inside(region, t)) continue;
                drawing.triangles.push_back(t);
                const int16_t height = model.point(t[0])[1];
                drawing.level = drawing.level && model.point(t[1])[1] == height &&
                                model.point(t[2])[1] == height;
            }
        }
        start = end + 1;
        if (!drawing.triangles.empty()) out.push_back(std::move(drawing));
    }
    return out;
}

// A part of Tooie's drawing list: a box, and what to draw if it is in view.
struct Part {
    size_t box;           // its offset
    uint32_t first, last; // commands, with the one that ends them
};

std::optional<Part> part_at(const Model& model, size_t at) {
    if (at + kBoxNode + 16 > model.bytes.size() || get32(model.bytes, at) != kDrawInBox) {
        return {};
    }
    const size_t child = at + get16(model.bytes, at + 0x14);
    if (child + 12 > model.bytes.size() || get32(model.bytes, child) != kDraw) return {};
    Part part{at, get16(model.bytes, child + 8), 0};
    for (part.last = part.first; part.last < model.command_count; part.last++) {
        if (model.command(part.last).op() == kEnd) return part;
    }
    return {};
}

// Makes a box hold the ledge, and what it held already if `keep`. After its corners and
// the way to what is in it comes how far it reaches from its middle, in Tooie's up to a tenth over the corners.
void widen_box(std::vector<uint8_t>& model, size_t box, bool keep) {
    double square = 0;
    for (size_t axis = 0; axis < 3; axis++) {
        const size_t low = box + 8 + axis * 2;
        const size_t high = low + 6;
        int least = kLedge.least[axis], most = kLedge.most[axis];
        if (keep) {
            least = std::min<int>(least, static_cast<int16_t>(get16(model, low)));
            most = std::max<int>(most, static_cast<int16_t>(get16(model, high)));
        }
        set16(model, low, static_cast<uint16_t>(least));
        set16(model, high, static_cast<uint16_t>(most));
        square += static_cast<double>(most - least) * (most - least) / 4;
    }
    set16(model, box + 0x16, static_cast<uint32_t>(std::ceil(std::sqrt(square) * 1.1)));
}

} // namespace

std::vector<uint8_t> mend_cliff(std::span<const uint8_t> tooie,
                                std::span<const uint8_t> kazooie, std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    Model ours, theirs;
    if (!ours.read(tooie) || !theirs.read(kazooie)) return fail("model not understood");

    // The pieces in the lake: the parts that draw nothing else.
    std::vector<Part> parts;
    std::vector<uint32_t> freed; // their vertices
    for (size_t at = get32(tooie, 4); at + kBoxNode <= tooie.size(); at += 8) {
        if (const std::optional<Part> part = part_at(ours, at)) {
            Loaded loaded;
            std::vector<Triangle> drawn;
            for (uint32_t i = part->first; i < part->last; i++) {
                const Command c = ours.command(i);
                if (c.op() == kLoadVertices) loaded.load(c);
                for (const Triangle& t : loaded.drawn(c)) drawn.push_back(t);
            }
            const bool piece = !drawn.empty() && std::ranges::all_of(drawn, [&](const Triangle& t) {
                return ours.inside(kPieces, t);
            });
            if (piece) {
                parts.push_back(*part);
                for (const Triangle& t : drawn) freed.insert(freed.end(), t.begin(), t.end());
            }
        }
    }
    std::ranges::sort(freed);
    freed.erase(std::ranges::unique(freed).begin(), freed.end());
    if (parts.empty()) return fail("no fallen pieces");
    for (size_t i = 1; i < parts.size(); i++) {
        if (parts[i].first != parts[i - 1].last + 1) return fail("pieces not together");
    }

    // The ledge, its solid triangles once each: Kazooie repeats them for every cell.
    const std::vector<Drawing> ledge = drawings_of(theirs, kLedge);
    const std::vector<Drawing> neighbour = drawings_of(ours, kNeighbour);
    struct Solid {
        Triangle corners;
        std::array<uint8_t, 6> rest; // unused, and the kind of ground
    };
    std::vector<Solid> solid;
    for (uint32_t i = 0; i < theirs.triangle_count; i++) {
        const Triangle t = theirs.solid(i);
        if (!theirs.inside(kLedge, t)) continue;
        if (std::ranges::any_of(solid, [&](const Solid& s) { return s.corners == t; })) continue;
        Solid s{t, {}};
        std::copy_n(kazooie.begin() + theirs.triangles + i * kTriangleSize + 6, 6, s.rest.begin());
        solid.push_back(s);
    }
    if (ledge.empty() || solid.empty()) return fail("no ledge");

    // Its vertices, in those of the pieces.
    std::map<uint32_t, uint32_t> place; // Kazooie's number: the order here
    const auto give_place = [&](const Triangle& t) {
        for (const uint32_t v : t) place.emplace(v, static_cast<uint32_t>(place.size()));
    };
    uint32_t drawn_triangles = 0;
    for (const Drawing& d : ledge) {
        for (const Triangle& t : d.triangles) give_place(t);
        drawn_triangles += static_cast<uint32_t>(d.triangles.size());
    }
    const size_t loaded = place.size();
    for (const Solid& s : solid) give_place(s.corners);
    if (loaded > kMostLoaded || place.size() > freed.size() ||
        freed.back() - freed.front() + 1 != freed.size()) {
        return fail("no room for the vertices");
    }
    const uint32_t first_vertex = freed.front();
    std::vector<uint8_t> out(tooie.begin(), tooie.end());
    for (const auto& [from, to] : place) {
        const size_t at = ours.vertices + (first_vertex + to) * kVertexSize;
        std::copy_n(kazooie.begin() + theirs.vertices + from * kVertexSize, kVertexSize,
                    out.begin() + at);
        // Shaded as the cliff is where it meets it. Banjo takes on this colour too.
        std::array<uint8_t, 4> colour = {kOuterShade, kOuterShade, kOuterShade, 255};
        for (uint32_t v = 0; v < ours.vertex_count; v++) {
            if (ours.point(v) != theirs.point(from)) continue;
            std::copy_n(tooie.begin() + ours.vertices + v * kVertexSize + kColour, 4,
                        colour.begin());
            break;
        }
        std::ranges::copy(colour, out.begin() + at + kColour);
        // The vertex's place in the table that Tooie fills from all of them, and writes
        // back from. A place that nobody fills would be written back as it happens to be.
        std::copy_n(tooie.begin() + (at + kTablePlace), 2, out.begin() + at + kTablePlace);
    }

    std::vector<Command> commands;
    for (const Drawing& d : ledge) {
        const auto like = std::ranges::find(neighbour, d.level, &Drawing::level);
        if (like == neighbour.end()) return fail("no ledge beside it");
        for (Command c : like->state) {
            // Tooie's sides end where their picture does. Kazooie's go on over its edge.
            if (c.op() == kSetTile) c.w1 &= ~kClampBoth;
            commands.push_back(c);
        }
        commands.push_back({kLoadVertices << 24 | static_cast<uint32_t>(loaded) << 12 |
                                static_cast<uint32_t>(loaded) << 1,
                            kVertexSegment | first_vertex * static_cast<uint32_t>(kVertexSize)});
        for (const Triangle& t : d.triangles) {
            commands.push_back({kOneTriangle << 24 | place[t[0]] << 17 | place[t[1]] << 9 |
                                    place[t[2]] << 1,
                                0});
        }
        commands.push_back(kPaletteOff);
    }

    // Drawn by the first of the parts. The others have nothing left to draw.
    const uint32_t room = parts.back().last - parts.front().first + 1;
    if (commands.size() >= room) return fail("no room for the commands");
    commands.resize(room, {kEnd << 24, 0});
    for (uint32_t i = 0; i < room; i++) {
        const size_t at = ours.commands + (parts.front().first + i) * size_t{8};
        set32(out, at, commands[i].w0);
        set32(out, at + 4, commands[i].w1);
    }
    for (size_t i = 0; i < parts.size(); i++) {
        widen_box(out, parts[i].box, false);
        const size_t draw = parts[i].box + get16(tooie, parts[i].box + 0x14);
        set16(out, draw + 8, i == 0 ? parts[0].first : parts.back().last);
        set16(out, draw + 10, i == 0 ? drawn_triangles : 0);
    }
    // And the boxes around them all, or the ledge would vanish with the lake's bottom.
    for (size_t at = get32(tooie, 4); at < parts.front().box; at += 8) {
        if (get32(tooie, at) != kDrawInBox) continue;
        const auto next = static_cast<int32_t>(get32(tooie, at + 4));
        const uint32_t inside = get16(tooie, at + 0x14);
        if (inside == 0 || at + inside > parts.front().box) continue;
        if (next > 0 && at + next > parts.back().box) widen_box(out, at, true);
    }

    // The solid triangles are listed by cell, cubes of the map. The ledge goes to every
    // cell it reaches, in place of the pieces there, and fills their other places too.
    const size_t grid = ours.cells - 0x18;
    const int size = get16(tooie, grid + 0x12);
    const uint32_t across = get16(tooie, grid + 0x0C);
    const uint32_t layer = get16(tooie, grid + 0x0E);
    if (size == 0 || across == 0 || layer == 0) return fail("no cells");
    for (uint32_t cell = 0; cell < ours.cell_count; cell++) {
        const std::array<int, 3> number = {static_cast<int>(cell % across),
                                           static_cast<int>(cell % layer / across),
                                           static_cast<int>(cell / layer)};
        std::vector<const Solid*> here;
        for (const Solid& s : solid) {
            bool reaches = true;
            for (size_t axis = 0; axis < 3; axis++) {
                const int least = (static_cast<int16_t>(get16(tooie, grid + axis * 2)) +
                                   number[axis]) * size;
                int low = INT16_MAX, high = INT16_MIN;
                for (const uint32_t v : s.corners) {
                    low = std::min<int>(low, theirs.point(v)[axis]);
                    high = std::max<int>(high, theirs.point(v)[axis]);
                }
                reaches = reaches && high >= least && low <= least + size;
            }
            if (reaches) here.push_back(&s);
        }
        const uint32_t first = get16(tooie, ours.cells + cell * size_t{4});
        const uint32_t count = get16(tooie, ours.cells + cell * size_t{4} + 2);
        size_t put = 0;
        for (uint32_t i = first; i < first + count && i < ours.triangle_count; i++) {
            const Triangle t = ours.solid(i);
            const bool piece = std::ranges::all_of(t, [&](uint32_t v) {
                return std::ranges::binary_search(freed, v);
            });
            if (!piece) continue;
            const Solid& s = here.empty() ? solid[put % solid.size()] : *here[put % here.size()];
            const size_t at = ours.triangles + i * kTriangleSize;
            for (size_t corner = 0; corner < 3; corner++) {
                set16(out, at + corner * 2, first_vertex + place[s.corners[corner]]);
            }
            std::ranges::copy(s.rest, out.begin() + at + 6);
            put++;
        }
        if (put < here.size()) return fail("no room for the solid triangles");
    }
    while (out.size() % 16 != 0) out.push_back(0);
    return out;
}

} // namespace tooie::kazooie
