#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "object_tools.hpp"
#include "tooie_kazooie.h"

// Grabbing ledges in Kazooie's rooms, which weren't made for it.
//
// Tooie looks for a floor's free edge near the player, among all triangles whose box is
// near, and doesn't check how far the edge itself is. Kazooie's floors are large
// triangles, and many go on under or behind other parts of the room. By the pit of the
// cauldron in the lobby of Freezeezy Peak, the edge that is found is 73 units behind the
// pit's wall, so the player hangs inside the wall and falls out of the room from there.
// So the way to where the player would hang has to be clear, and there has to be a floor
// somewhere under the place they would climb to.
//
// The rim of that pit is a ridge without a flat floor, which Tooie never takes for a
// ledge. The user wants to climb out there, so it is given here, side by side.
//
// Whoever still gets out of a room and falls with nothing below goes back to where they
// last stood, without losing health or a life. Tooie's own rooms are left alone.
namespace tooie::kazooie {
namespace {

// (from, to, normal, ignored); moves `to` to where the line meets the map.
constexpr uint32_t kLineMeetsMap = 0x800BEF00;
constexpr uint32_t kIgnored = 0x00420025; // as Tooie's ledge code has it

// The player's record, and the parts of it used here.
constexpr uint32_t kGround = 0x94;     // pointer
constexpr uint32_t kOnGround = 0x56;   // u8
constexpr uint32_t kMoveKind = 0x9C;   // how the walls stop the player
constexpr int32_t kOnFoot = 1;
constexpr int32_t kOnLedge = 7;
constexpr uint32_t kLedge = 0x98;      // pointer
constexpr uint32_t kSide = 0x00;       // three floats: level, from the player to the ledge
constexpr uint32_t kFound = 0x25;      // u8, why there is a ledge or not
constexpr uint8_t kLedgeFound = 1;
constexpr uint32_t kEdge = 0x0C;       // three floats: the edge, then where to hang
constexpr uint32_t kHang = 0x18;
constexpr uint32_t kSpeed = 0xC8;      // pointer
constexpr uint32_t kVelocity = 0x10;   // three floats
constexpr uint32_t kPlaces = 0xE4;     // pointer: this frame, and the two before
constexpr uint32_t kPlaceCount = 3;

// In the frames of Tooie's functions.
constexpr uint32_t kNewHang = 0x50; // in func_800972BC
constexpr uint32_t kLanding = 0x2C; // in func_80097530, level with the edge

// Where Tooie looks for an edge above the player's feet, how far below one the feet
// hang, and how far in front of it.
constexpr float kLowestEdge = 45.0F;
constexpr float kHighestEdge = 145.0F;
constexpr float kHangsBelow = 123.0F;
constexpr float kHangsBefore = 17.0F;

// The ridge around the pit in the lobby of Freezeezy Peak, from corner to corner.
constexpr uint32_t kPitRoom = 0x6F;
constexpr float kRimHeight = 1821.0F;
constexpr float kRimReach = 60.0F;  // level, from the player to the ridge
constexpr float kFromCorner = 40.0F; // so that the next side isn't in the way
struct Corner {
    float x, z;
};
constexpr std::array<Corner, 7> kRim = {{{191.0F, -2630.0F},
                                         {-15.0F, -2384.0F},
                                         {-337.0F, -2391.0F},
                                         {-532.0F, -2647.0F},
                                         {-453.0F, -2959.0F},
                                         {-159.0F, -3092.0F},
                                         {127.0F, -2946.0F}}};

constexpr float kKnees = 40.0F;
constexpr float kChest = 80.0F;
constexpr float kAboveFloor = 60.0F;
constexpr float kNothingBelow = 20000.0F;
constexpr float kFellPast = 300.0F; // below where the player last stood
constexpr float kFellFor = 1.0F;    // seconds with nothing below

struct Look { // for a ledge, from func_800972BC's entry to its end
    gpr ledge = 0;
    Vec at, side; // the player now, and which way the ledge is
    Vec from, edge, hang;
};
Look g_look;

struct Footing {
    gpr player = 0;
    uint32_t map = 0;
    bool known = false;
    Vec at;
    float falling = 0.0F; // seconds
};
Footing g_footing;

Vec read(uint8_t* rdram, gpr at) {
    return {read_float(rdram, at), read_float(rdram, at + 4), read_float(rdram, at + 8)};
}
void write(uint8_t* rdram, gpr at, const Vec& value) {
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}
// A pointer in the game's memory. Its sign has to be kept, so never add to MEM_W itself.
gpr pointer(uint8_t* rdram, gpr record, uint32_t place) { return MEM_W(place, record); }
Vec raised(const Vec& from, float height) { return {from.x, from.y + height, from.z}; }

struct Ledge {
    bool found = false;
    Vec side, edge, hang;
};

// The part of the pit's rim that the player is at, facing it.
Ledge rim_ledge(const Vec& at, const Vec& facing) {
    const float above = kRimHeight - at.y;
    if (above < kLowestEdge || above > kHighestEdge) return {};
    Ledge best;
    float straightest = 0.5F; // cosine; the sides are 51 degrees apart
    for (size_t i = 0; i < kRim.size(); i++) {
        const Corner& a = kRim[i];
        const Corner& b = kRim[(i + 1) % kRim.size()];
        const float length = std::hypot(b.x - a.x, b.z - a.z);
        const float along_x = (b.x - a.x) / length;
        const float along_z = (b.z - a.z) / length;
        const Vec side{along_z, 0.0F, -along_x}; // out of the pit
        const float straight = side.x * facing.x + side.z * facing.z;
        const float away = (a.x - at.x) * side.x + (a.z - at.z) * side.z;
        const float along = (at.x - a.x) * along_x + (at.z - a.z) * along_z;
        if (straight <= straightest || away < 0.0F || away > kRimReach || along < 0.0F ||
            along > length) {
            continue;
        }
        straightest = straight;
        const float place = std::clamp(along, kFromCorner, length - kFromCorner);
        const Vec edge{a.x + along_x * place, kRimHeight, a.z + along_z * place};
        best = {true, side, edge,
                {edge.x - side.x * kHangsBefore, kRimHeight - kHangsBelow,
                 edge.z - side.z * kHangsBefore}};
    }
    return best;
}

class Lines {
public:
    Lines(uint8_t* rdram, recomp_context* ctx) : rdram_(rdram), room_(ctx), game_(rdram, ctx) {}
    bool meet(const Vec& from, const Vec& to) {
        write(rdram_, room_.vector(0), from);
        write(rdram_, room_.vector(1), to);
        write(rdram_, room_.vector(2), {});
        game_.call(kLineMeetsMap, room_.vector(0), room_.vector(1), room_.vector(2), kIgnored);
        return game_.result() != 0;
    }
    bool floor_below(const Vec& at) {
        return meet(raised(at, kAboveFloor), raised(at, -kNothingBelow));
    }
    Game& game() { return game_; }

private:
    uint8_t* rdram_;
    StackRoom room_;
    Game game_;
};

} // namespace
} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" void tooie_kz_ledge_look(uint8_t* rdram, recomp_context* ctx) {
    g_look.ledge = 0;
    if (current_kazooie_map(rdram) == 0) return;
    const gpr player = ctx->r4;
    const gpr ledge = pointer(rdram, player, kLedge);
    g_look.ledge = ledge;
    g_look.at = read(rdram, ctx->r5);
    g_look.side = read(rdram, ledge + kSide);
    g_look.edge = read(rdram, ledge + kEdge);
    g_look.hang = read(rdram, ledge + kHang);
    // Someone who hangs already is moved along the ledge without being stopped by walls,
    // so what counts is where they last hung.
    const bool hanging = MEM_W(kMoveKind, pointer(rdram, player, kGround)) == kOnLedge;
    g_look.from = hanging ? g_look.hang : g_look.at;
}

extern "C" void tooie_kz_ledge_found(uint8_t* rdram, recomp_context* ctx) {
    const gpr ledge = g_look.ledge;
    g_look.ledge = 0;
    if (ledge == 0) return;
    bool found = ctx->r2 != 0;
    if (found) {
        const Vec hang = read(rdram, ctx->r29 + kNewHang);
        Lines lines(rdram, ctx);
        found = !lines.meet(raised(g_look.from, kChest), raised(hang, kChest)) &&
                !lines.meet(raised(g_look.from, kKnees), raised(hang, kKnees));
    }
    if (found) return;
    Ledge rim;
    if (current_kazooie_map(rdram) == kPitRoom) rim = rim_ledge(g_look.at, g_look.side);
    if (rim.found) {
        write(rdram, ledge + kSide, rim.side);
        MEM_B(kFound, ledge) = kLedgeFound;
    }
    if (rim.found || ctx->r2 != 0) {
        write(rdram, ledge + kEdge, rim.found ? rim.edge : g_look.edge);
        write(rdram, ledge + kHang, rim.found ? rim.hang : g_look.hang);
    }
    ctx->r2 = rim.found ? 1 : 0;
}

extern "C" void tooie_kz_ledge_climb(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r2 == 0 || current_kazooie_map(rdram) == 0) return;
    const Vec landing = read(rdram, ctx->r29 + kLanding);
    bool floor = false;
    {
        Lines lines(rdram, ctx);
        floor = lines.floor_below(landing);
    }
    if (!floor) ctx->r2 = 0;
}

extern "C" void tooie_kz_void(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t map = current_kazooie_map(rdram);
    const gpr player = ctx->r17;
    if (map == 0) {
        g_footing = {};
        return;
    }
    if (g_footing.player != player || g_footing.map != map) {
        g_footing = {.player = player, .map = map, .at = {}};
    }
    const gpr ground = pointer(rdram, player, kGround);
    const gpr places = pointer(rdram, player, kPlaces);
    const gpr velocity = pointer(rdram, player, kSpeed) + kVelocity;
    const Vec at = read(rdram, places);
    const bool stands = MEM_BU(kOnGround, ground) != 0;
    const bool falls = !stands && g_footing.known && read_float(rdram, velocity + 4) < 0.0F &&
                       at.y < g_footing.at.y - kFellPast;
    if (MEM_W(kMoveKind, ground) != kOnFoot || (!stands && !falls)) {
        g_footing.falling = 0.0F;
        return;
    }

    Lines lines(rdram, ctx);
    const bool floor = lines.floor_below(at);
    if (stands || floor) {
        g_footing.falling = 0.0F;
        if (stands && floor) {
            g_footing.at = at;
            g_footing.known = true;
        }
        return;
    }
    g_footing.falling += lines.game().seconds();
    if (g_footing.falling < kFellFor) return;

    g_footing.falling = 0.0F;
    for (uint32_t i = 0; i < kPlaceCount; i++) write(rdram, places + i * 12, g_footing.at);
    write(rdram, velocity, {});
    std::fprintf(stderr, "[kazooie] fell out of room %02X at %.0f, %.0f, %.0f: back to "
                         "%.0f, %.0f, %.0f\n",
                 map, at.x, at.y, at.z, g_footing.at.x, g_footing.at.y, g_footing.at.z);
}
