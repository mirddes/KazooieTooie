#include "hill_bridge.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_save.hpp"
#include "librecomp/addresses.hpp"
#include "object_ids.hpp"
#include "object_tools.hpp"
#include "tooie_kazooie.h"
#include "tooie_recomp.h"

// In Tooie the bridge has come down, and what hangs from the lair's side is the ladder up
// to it. The molehill at the top of the mountain has two things to explain. Here it has a
// third line, and the bridge is mended for good in that file once it has been picked. The
// new bridge is an object of its own, so nothing of the level changes: the old one still
// hangs there. The new one stops short of it, so that there is room to climb up.
namespace tooie::kazooie {
namespace {

// --- the model --------------------------------------------------------------------------
// The posts on both sides are Tooie's own. The hill is at the high z.
constexpr int kHillZ = -400, kHillY = 1800;
constexpr int kLairZ = -2802, kLairY = 1784;
constexpr int kLadderZ = -2711; // what hangs there
constexpr int kGap = 84;        // to it: one plank
constexpr int kHalfWidth = 125;
constexpr int kRailX = 104; // the old ones are at 100, and would flicker in the same place
constexpr int kRailHeight = 81;
constexpr float kSag = 60.0F;
constexpr int kMiddleY = 1790, kMiddleZ = -1500; // where the object is

// One picture has three planks, and one length of railing with its post.
constexpr int kLengths = 9;
constexpr float kLastLength = 30.0F / 32.0F; // it ends with a plank, not between two
constexpr int kPicture = 2048;               // in a vertex

constexpr size_t kHeader = 0x50;
constexpr uint32_t kMagic = 0xB;
constexpr uint32_t kType = 0x110; // the level's: how its pictures get smaller far away
// The level's pictures: 16 colours, then 32 by 32 and the smaller ones.
constexpr uint32_t kPlanks = 0x1EE80;
constexpr uint32_t kRailing = 0x1F1A0;
constexpr uint32_t kPictureSize = 0x320;
constexpr uint32_t kPictureFormat = 0x80012020; // with its width and height
constexpr uint32_t kBothWays = 0x07014050;
constexpr uint32_t kAlong = 0x07094050; // a railing ends at its top
constexpr uint32_t kWood = 0x00010500; // solid from both sides, and how it sounds
constexpr int kCube = 1300;

void add16(std::vector<uint8_t>& b, int value) {
    b.push_back(static_cast<uint8_t>(value >> 8));
    b.push_back(static_cast<uint8_t>(value));
}
void add32(std::vector<uint8_t>& b, uint32_t value) {
    add16(b, static_cast<int>(value >> 16));
    add16(b, static_cast<int>(value & 0xFFFF));
}
void set32(std::vector<uint8_t>& b, size_t at, uint32_t value) {
    for (size_t i = 0; i < 4; i++) b[at + i] = static_cast<uint8_t>(value >> (24 - i * 8));
}
uint32_t get32(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 24 | uint32_t{b[at + 1]} << 16 | uint32_t{b[at + 2]} << 8 |
           b[at + 3];
}
void fill(std::vector<uint8_t>& b, size_t unit) {
    while (b.size() % unit != 0) b.push_back(0);
}

struct Vertex {
    int x, y, z, s, t;
};
using Triangle = std::array<uint32_t, 3>;

// Where the deck is, `along` lengths from the hill, and which part of a picture that is.
struct Spot {
    int y, z, picture;
};
Spot spot(int i) {
    const float along = i < kLengths ? static_cast<float>(i)
                                     : static_cast<float>(kLengths - 1) + kLastLength;
    const float all = static_cast<float>(kLengths - 1) + kLastLength;
    const float z = static_cast<float>(kHillZ) +
                    along / all * static_cast<float>(kLadderZ + kGap - kHillZ);
    const float over = (z - static_cast<float>(kHillZ)) / static_cast<float>(kLairZ - kHillZ);
    const float y = static_cast<float>(kHillY) + over * static_cast<float>(kLairY - kHillY) -
                    4.0F * kSag * over * (1.0F - over);
    return {static_cast<int>(std::lround(y)) - kMiddleY,
            static_cast<int>(std::lround(z)) - kMiddleZ,
            static_cast<int>(std::lround(along * static_cast<float>(kPicture)))};
}

void add_picture(std::vector<uint8_t>& commands, uint32_t place, uint32_t repeats) {
    const auto command = [&](uint32_t high, uint32_t low) {
        add32(commands, high);
        add32(commands, low);
    };
    command(0xFD100000, 0x02000000 | place); // its colours
    command(0xF5000100, 0x06000000);
    command(0xF0000000, 0x0603C000);
    command(0xE3001001, 0x00008000);
    command(0xFD500000, 0x02000000 | (place + 0x20)); // and the picture
    command(0xF5500000, repeats);
    command(0xE6000000, 0);
    command(0xF3000000, 0x0717F400);
    command(0xE7000000, 0);
}

// --- in the game ------------------------------------------------------------------------
constexpr uint16_t kBridgeId = 0x3F3; // ours
constexpr uint16_t kSeenFrom = 30000; // from anywhere in the world
constexpr uint32_t kDraw = 0x80101870;
uint16_t g_slot = 0;

bool mended() { return save().flag(kBridgeFlag); }

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing bridge(rdram, ctx);
    bridge.set_solid(mended());
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    if (mended()) LOOKUP_FUNC(kDraw)(rdram, ctx);
}

// Tooie's molehills (chmole_training).
constexpr uint32_t kHill = 0x48;  // float: which one it is
constexpr uint32_t kTopic = 0x54; // float: what is being explained; before that, the hill
constexpr float kTopHill = 7.0F;
constexpr int32_t kTheirLines = 2; // how many it has
constexpr uint32_t kAnyTopic = 0x10; // one of its own
constexpr uint32_t kTalkStep = 0x58; // float, for sumole's entry 17
constexpr float kUntilClosed = 2.0F; // the step that waits until no words are on screen
constexpr uint32_t kSameAsTheirs = 7;

constexpr uint32_t kTooieFlag = 0x800DA298; // (flag)
constexpr uint32_t kLivingFace = 0x578;     // what the molehills go by
constexpr uint8_t kBottles = 0x83;          // his portraits, as Tooie's texts have them
constexpr uint8_t kGhost = 0x1D;

constexpr uint32_t kMendedText = kOwnTexts + 0x20;
// No table of the game's strings has this number, nor do kazooie_start.cpp and lair_silo.cpp.
constexpr int32_t kLine = 0x6F;
constexpr std::string_view kWords = "FIX THE BRIDGE";

bool g_asked = false; // the third line has been picked, and he hasn't answered yet

bool offered(uint8_t* rdram, gpr hill, uint32_t which) {
    return g_slot != 0 && save().enabled() && !mended() &&
           read_float(rdram, hill + which) == kTopHill;
}

} // namespace

std::vector<uint8_t> make_bridge(std::span<const uint8_t> mountain, std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (mountain.size() < kHeader + 8 || get32(mountain, 0) != kMagic) return fail("no level");
    const uint32_t pictures = get32(mountain, kHeader + 4) >> 16;
    const size_t entries = kHeader + 8;
    const size_t data = entries + pictures * size_t{8};
    if (data + kRailing + kPictureSize > mountain.size()) return fail("no pictures");
    for (const uint32_t wanted : {kPlanks, kRailing}) {
        bool found = false;
        for (uint32_t i = 0; i < pictures; i++) {
            const size_t at = entries + i * size_t{8};
            found = found || (get32(mountain, at) == wanted &&
                              get32(mountain, at + 4) == kPictureFormat);
        }
        if (!found) return fail("not the pictures expected");
    }

    // The deck, then a railing on each side.
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    const auto strip = [&](auto&& pair) {
        const auto first = static_cast<uint32_t>(vertices.size());
        for (int i = 0; i <= kLengths; i++) {
            for (const Vertex& v : pair(spot(i))) vertices.push_back(v);
        }
        for (uint32_t i = 0; i < kLengths; i++) {
            const uint32_t at = first + i * 2;
            triangles.push_back({at, at + 1, at + 2});
            triangles.push_back({at + 1, at + 3, at + 2});
        }
    };
    strip([](const Spot& s) {
        return std::array{Vertex{-kHalfWidth, s.y, s.z, 0, s.picture},
                          Vertex{kHalfWidth, s.y, s.z, kPicture, s.picture}};
    });
    for (const int x : {-kRailX, kRailX}) {
        strip([x](const Spot& s) {
            return std::array{Vertex{x, s.y, s.z, s.picture, 0},
                              Vertex{x, s.y + kRailHeight, s.z, s.picture, kPicture}};
        });
    }
    constexpr uint32_t kStrip = (kLengths + 1) * 2;
    constexpr uint32_t kStripTriangles = kLengths * 2;
    static_assert(kStrip <= 32); // vertices at once

    std::vector<uint8_t> commands;
    const auto command = [&](uint32_t high, uint32_t low) {
        add32(commands, high);
        add32(commands, low);
    };
    // As the level draws the old one.
    command(0xD9C0F9FB, 0);
    command(0xD9FFFFFF, 0x00200004);
    command(0xD7001202, 0x80008000);
    for (uint32_t part = 0; part < 3; part++) {
        if (part != 2) add_picture(commands, part * kPictureSize, part == 0 ? kBothWays : kAlong);
        if (part == 0) {
            command(0xFC269804, 0x1F14FFFF);
            command(0xE2001E01, 0x00000001);
            command(0xDE000000, 0x03000040);
        }
        command(0x01000000 | kStrip << 12 | kStrip << 1, 0x01000000 | part * kStrip * 16);
        for (uint32_t i = 0; i < kStripTriangles; i++) {
            const Triangle& t = triangles[part * kStripTriangles + i];
            const uint32_t from = part * kStrip;
            command(0x05000000 | (t[0] - from) << 17 | (t[1] - from) << 9 | (t[2] - from) << 1, 0);
        }
    }
    command(0xE3001001, 0);
    command(0xE2001E01, 0);
    command(0xDE000000, 0x07000000);
    command(0xDF000000, 0);

    std::vector<uint8_t> out(kHeader);
    set32(out, 0x00, kMagic);
    set32(out, 0x08, static_cast<uint32_t>(kHeader) << 16 | kType);
    set32(out, 0x44, static_cast<uint32_t>(triangles.size()) << 16 |
                         static_cast<uint32_t>(vertices.size()));
    set32(out, 0x48, 0x42C80000); // 100, as the level's

    add32(out, 8 + 2 * 8 + 2 * kPictureSize);
    add16(out, 2);
    add16(out, 0);
    for (uint32_t i = 0; i < 2; i++) {
        add32(out, i * kPictureSize);
        add32(out, kPictureFormat);
    }
    for (const uint32_t from : {kPlanks, kRailing}) {
        const auto start = mountain.begin() + static_cast<std::ptrdiff_t>(data + from);
        out.insert(out.end(), start, start + kPictureSize);
    }
    fill(out, 8);

    set32(out, 0x0C, static_cast<uint32_t>(out.size()));
    add32(out, static_cast<uint32_t>(commands.size() / 8));
    add32(out, 0);
    out.insert(out.end(), commands.begin(), commands.end());

    // The vertices, after their limits, their middle and how far they reach from it and
    // from the object.
    set32(out, 0x10, static_cast<uint32_t>(out.size()));
    std::array<int, 3> least{INT16_MAX, INT16_MAX, INT16_MAX}, most{INT16_MIN, INT16_MIN, INT16_MIN};
    for (const Vertex& v : vertices) {
        const std::array<int, 3> at = {v.x, v.y, v.z};
        for (size_t i = 0; i < 3; i++) {
            least[i] = std::min(least[i], at[i]);
            most[i] = std::max(most[i], at[i]);
        }
    }
    double reach = 0, reach_middle = 0;
    for (size_t i = 0; i < 3; i++) {
        const double furthest = std::max(std::abs(least[i]), std::abs(most[i]));
        reach += furthest * furthest;
        reach_middle += (most[i] - least[i]) * (most[i] - least[i]) / 4.0;
    }
    for (const int value : least) add16(out, value);
    for (const int value : most) add16(out, value);
    for (size_t i = 0; i < 3; i++) add16(out, (least[i] + most[i]) / 2);
    add16(out, static_cast<int>(std::ceil(std::sqrt(reach_middle))));
    add16(out, static_cast<int>(std::ceil(std::sqrt(reach))));
    add16(out, static_cast<int>(vertices.size() * 2));
    for (const Vertex& v : vertices) {
        for (const int value : {v.x, v.y, v.z, 0, v.s, v.t}) add16(out, value);
        add32(out, 0xFEFEFEFF);
    }

    // What is solid, by cubes. It has few triangles, so every cube has them all.
    set32(out, 0x1C, static_cast<uint32_t>(out.size()));
    constexpr int kAcross = 2; // from -1 to 0 each way
    for (const int number : {-1, -1, -1, 0, 0, 0}) add16(out, number);
    static_assert(kHillZ - kMiddleZ < kCube && kMiddleZ - kLadderZ < kCube);
    add16(out, kAcross);
    add16(out, kAcross * kAcross);
    add16(out, kAcross * kAcross * kAcross);
    add16(out, kCube);
    add16(out, static_cast<int>(triangles.size()));
    add16(out, 0);
    for (int i = 0; i < kAcross * kAcross * kAcross; i++) {
        add16(out, 0);
        add16(out, static_cast<int>(triangles.size()));
    }
    for (size_t i = 0; i < triangles.size(); i++) {
        for (const uint32_t v : triangles[i]) add16(out, static_cast<int>(v));
        add16(out, static_cast<int>(i));
        add32(out, kWood);
    }
    fill(out, 8);

    // One step: draw it all.
    set32(out, 0x04, static_cast<uint32_t>(out.size()));
    add32(out, 3);
    add32(out, 0);
    add16(out, 0);
    add16(out, static_cast<int>(triangles.size()));
    fill(out, 16);
    return out;
}

void register_bridge(uint16_t slot) {
    ActorDef def;
    def.kazooie_id = kBridgeId;
    def.marker = kPlainMarker;
    def.model = slot;
    def.update = update;
    def.draw = draw;
    def.draw_distance = kSeenFrom;
    def.flags_24 = kSolid | kReachesFar;
    def.flags_3c = kUsualFlags | kNoContact;
    if (register_actor(def)) g_slot = slot;
}

void add_bridge(std::vector<Record>& records) {
    if (g_slot == 0) return;
    records.push_back({{0, kMiddleY, kMiddleZ}, 100, 6, layout_actor_id(kBridgeId), 0, 100, 0x100});
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" void tooie_kz_hill_lines(uint8_t* rdram, recomp_context* ctx) {
    if (!offered(rdram, ctx->r4, kTopic)) return;
    ctx->r5 = kTheirLines + 1;
    ctx->r6 = kTheirLines + 1;
}

extern "C" void tooie_kz_hill_line(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kSetLine = 0x80087CF8; // (list, line, string)
    // Only the top hill's own lines come this way, so a list that isn't told about a
    // third line is one that hasn't room for it.
    if (g_slot == 0 || !save().enabled() || mended()) return;
    const gpr list = ctx->r16;
    Game game(rdram, ctx);
    game.call(kSetLine, list, kTheirLines, kLine);
}

extern "C" void tooie_kz_hill_picked(uint8_t* rdram, recomp_context* ctx) {
    if (static_cast<int32_t>(ctx->r6) != kTheirLines) return;
    if (!offered(rdram, ctx->r4, kHill)) return;
    write_float(rdram, ctx->r4 + kTopic, static_cast<float>(kAnyTopic));
    g_asked = true;
}

extern "C" void tooie_kz_hill_move(recomp_context* ctx) {
    if (g_asked) ctx->r4 = -1; // it is about no move
}

extern "C" void tooie_kz_hill_answers(uint8_t* rdram, recomp_context* ctx) {
    if (!g_asked) return;
    g_asked = false;
    const gpr hill = ctx->r16;
    save().set_flag(kBridgeFlag, true);
    std::fprintf(stderr, "[mountain] Bottles mends the bridge\n");
    {
        Game game(rdram, ctx);
        game.call(kTooieFlag, kLivingFace);
        set_own_text(kMendedText, game.result() != 0 ? kBottles : kGhost,
                     {"THAT OLD BRIDGE? CONSIDER IT FIXED!",
                      "I RAN ONE PLANK SHORT AT THE FAR END, SO MIND THE GAP. "
                      "YOU CAN STILL CLIMB UP THE OLD BRIDGE THERE."});
        Conversation talk;
        talk.text = kMendedText;
        talk.mask = kSameAsTheirs;
        talk.look_at = hill + actor::kPosition;
        start_conversation(game, rdram, talk);
    }
    // Whatever Tooie would have said is over before it begins.
    write_float(rdram, hill + kTalkStep, kUntilClosed);
}

extern "C" int tooie_kz_hill_words(uint8_t* rdram, recomp_context* ctx) {
    if (g_slot == 0 || static_cast<int16_t>(ctx->r5) != kLine) return 0;
    static gpr at = 0;
    if (at == 0) {
        const auto* const room =
            static_cast<uint8_t*>(recomp::alloc(rdram, kWords.size() + 1));
        if (room == nullptr) return 0;
        at = static_cast<int32_t>(static_cast<uint32_t>(room - rdram) + 0x80000000U);
    }
    for (size_t i = 0; i < kWords.size(); i++) MEM_B(i, at) = kWords[i];
    MEM_B(kWords.size(), at) = 0;
    ctx->r2 = at;
    return 1;
}
