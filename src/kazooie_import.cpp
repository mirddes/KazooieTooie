#include "kazooie_import.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>

#include "kazooie_layout.hpp"
#include "kazooie_actors.hpp"
#include "kazooie_audio.hpp"
#include "kazooie_dialog.hpp"
#include "kazooie_forms/forms.hpp"
#include "kazooie_mm.hpp"
#include "kazooie_models.hpp"
#include "kazooie_mumbo/mumbo.hpp"
#include "kazooie_objects/collectables.hpp"
#include "kazooie_objects/treasure_cove.hpp"
#include "kazooie_enemies/enemies.hpp"
#include "kazooie_objects/door_scene.hpp"
#include "kazooie_objects/egg_kinds.hpp"
#include "kazooie_objects/extra_health.hpp"
#include "kazooie_objects/ground_log.hpp"
#include "kazooie_objects/jigsaw_game.hpp"
#include "kazooie_objects/lair.hpp"
#include "kazooie_objects/lair_game.hpp"
#include "kazooie_objects/lair_characters.hpp"
#include "kazooie_objects/lair_silo.hpp"
#include "kazooie_objects/pads.hpp"
#include "kazooie_objects/mountain_cliff.hpp"
#include "kazooie_objects/hill_bridge.hpp"
#include "kazooie_objects/honeycomb_tree.hpp"
#include "kazooie_objects/tooies_mountain.hpp"
#include "kazooie_objects/world_exit.hpp"
#include "kazooie_pieces.hpp"
#include "kazooie_voices.hpp"
#include "kazooie_progress.hpp"
#include "kazooie_start.hpp"
#include "kazooie_title.hpp"
#include "kazooie_title_logo.hpp"
#include "librecomp/game.hpp"
#include "miniz.h"
#include "recomp.h"
#include "ultramodern/ultramodern.hpp"

namespace tooie::kazooie {
namespace {

// --- Kazooie (US 1.0) ------------------------------------------------------
constexpr uint32_t kKazooieAssetTable = 0x5E90;
constexpr uint16_t kFirstLevelModel = 0x146B;
constexpr uint16_t kLastLevelModel = 0x1515;
constexpr uint16_t kLobbyOpaque = 0x14F3;
constexpr uint16_t kTitleModel = 0x149E;
constexpr uint16_t kLobbyTranslucent = 0x150B;
constexpr uint16_t kFirstLayout = 0x71C; // plus the map's number
constexpr uint8_t kLobbyMap = 0x69;
constexpr uint8_t kSandcastle = 0x0A;
constexpr uint8_t kCoveMap = 0x07;
constexpr uint16_t kSandcastleDoor = 250; // radius
// Tooie sorts a layout into cubes of this size, for every map but a few of its own.
constexpr int kCubeSize = 1300;

struct KazooieMap {
    uint8_t map;
    uint16_t opaque;
    uint16_t translucent;
};
// Which models each map draws, from Kazooie's own map list.
constexpr KazooieMap kKazooieMaps[] = {
    {0x01, 0x14CF, 0x14D0}, {0x02, 0x14AA, 0x14AB}, {0x05, 0x146F, 0x1470},
    {0x06, 0x146D, 0x146E}, {0x07, 0x146B, 0x146C}, {0x0A, 0x1471, 0x1472},
    {0x0B, 0x14ED, 0x14EE}, {0x0C, 0x14AC, 0x14AD}, {0x0D, 0x14D1, 0x14D2},
    {0x0E, 0x14AE, 0}, {0x10, 0x14D3, 0}, {0x11, 0x14D4, 0x14D5},
    {0x12, 0x1474, 0x1475}, {0x13, 0x1476, 0}, {0x14, 0x1478, 0x1479},
    {0x15, 0x147A, 0x147B}, {0x16, 0x147C, 0}, {0x1A, 0x147D, 0},
    {0x1B, 0x147F, 0x1480}, {0x1C, 0x1486, 0x1487}, {0x1D, 0x1482, 0x149B},
    {0x1E, 0x149D, 0x14A1}, {0x1F, 0x149E, 0x14A0}, {0x20, 0x14A9, 0x14A5},
    {0x21, 0x14EF, 0}, {0x22, 0x14F0, 0x14F1}, {0x23, 0x14F2, 0},
    {0x24, 0x1488, 0}, {0x25, 0x1495, 0x1496}, {0x26, 0x1485, 0x149A},
    {0x27, 0x14C8, 0x14C9}, {0x28, 0x1489, 0x148A}, {0x29, 0x148B, 0x148C},
    {0x2A, 0x148D, 0x148E}, {0x2B, 0x1483, 0x1484}, {0x2C, 0x148F, 0x1490},
    {0x2D, 0x1491, 0x1492}, {0x2E, 0x1493, 0x1494}, {0x2F, 0x1481, 0x1497},
    {0x30, 0x14AE, 0}, {0x31, 0x14B0, 0x14B1}, {0x34, 0x14B2, 0x14B3},
    {0x35, 0x14B4, 0x14B5}, {0x36, 0x14B6, 0x14B7}, {0x37, 0x14B8, 0},
    {0x38, 0x14BA, 0}, {0x39, 0x14BD, 0}, {0x3A, 0x14BE, 0x14BF},
    {0x3B, 0x14C1, 0x14C2}, {0x3C, 0x14C3, 0x14C4}, {0x3D, 0x14C0, 0x14C7},
    {0x3E, 0x14B9, 0}, {0x3F, 0x14BB, 0x14BC}, {0x40, 0x14D8, 0x14E3},
    {0x41, 0x14CA, 0x14CE}, {0x43, 0x14D9, 0x14E4}, {0x44, 0x14DA, 0x14E5},
    {0x45, 0x14DB, 0x14E6}, {0x46, 0x14DC, 0x14E7}, {0x47, 0x14AE, 0},
    {0x48, 0x14AE, 0}, {0x4A, 0x14AE, 0}, {0x4B, 0x14AE, 0}, {0x4C, 0x14AE, 0},
    {0x4D, 0x14AE, 0}, {0x53, 0x14CB, 0}, {0x5A, 0x14DD, 0}, {0x5B, 0x14DD, 0},
    {0x5C, 0x14DD, 0}, {0x5E, 0x14DE, 0}, {0x5F, 0x14DE, 0}, {0x60, 0x14DE, 0},
    {0x61, 0x14DE, 0}, {0x62, 0x14E0, 0}, {0x63, 0x14E1, 0x14E2},
    {0x64, 0x14E1, 0x14E2}, {0x65, 0x14DF, 0}, {0x66, 0x14DF, 0},
    {0x67, 0x14DF, 0}, {0x68, 0x14DF, 0}, {0x69, 0x14F3, 0x150B},
    {0x6A, 0x14F4, 0x150C}, {0x6B, 0x14F5, 0x1510}, {0x6C, 0x14F6, 0x150D},
    {0x6D, 0x14F7, 0x1512}, {0x6E, 0x14F8, 0x14A8}, {0x6F, 0x14F9, 0x14FA},
    {0x70, 0x14FB, 0x1507}, {0x71, 0x1500, 0x150E}, {0x72, 0x1501, 0x1511},
    {0x74, 0x14FD, 0}, {0x75, 0x14FE, 0}, {0x76, 0x1502, 0x1508},
    {0x77, 0x1503, 0x1509}, {0x78, 0x1504, 0x150A}, {0x79, 0x1505, 0},
    {0x7A, 0x14FF, 0}, {0x7B, 0x150F, 0}, {0x7C, 0x14A2, 0},
    {0x7D, 0x14CF, 0x14D0}, {0x7E, 0x14CF, 0x14D0}, {0x7F, 0x14CC, 0x14CD},
    {0x80, 0x1506, 0x1514}, {0x81, 0x150F, 0}, {0x82, 0x150F, 0},
    {0x83, 0x150F, 0}, {0x84, 0x150F, 0}, {0x85, 0x14CF, 0x14D0},
    {0x86, 0x14CF, 0x14D0}, {0x87, 0x14A6, 0}, {0x88, 0x14CF, 0x14D0},
    {0x89, 0x14A2, 0x14A4}, {0x8A, 0x14A2, 0x14A4}, {0x8B, 0x14C5, 0x14C6},
    {0x8C, 0x14A2, 0x14A4}, {0x8D, 0x1498, 0x1499}, {0x8E, 0x14E8, 0},
    {0x8F, 0x1473, 0}, {0x90, 0x14FC, 0x1515}, {0x91, 0x14A2, 0x14A4},
    {0x92, 0x147E, 0}, {0x93, 0x150F, 0x1513}, {0x94, 0x14CF, 0x14D0},
    {0x95, 0x14A9, 0x14A5}, {0x96, 0x14A9, 0x14A5}, {0x97, 0x14A9, 0x14A5},
    {0x98, 0x149F, 0x14A3}, {0x99, 0x149F, 0x14A3},
};

struct World {
    uint8_t start_map;
    uint8_t start_entrance;
    std::initializer_list<uint8_t> maps;
};
// Where Kazooie sends a player who falls or dies in each world, from its
// sGcSectionLevelEntrances. In the lair, and any other map that isn't listed,
// it is wherever they came in.
constexpr World kWorlds[] = {
    {0x02, 0x05, {0x02, 0x0C, 0x0E}},
    {0x07, 0x04, {0x05, 0x06, 0x07, 0x0A, 0x8F}},
    {0x0B, 0x05, {0x0B, 0x21, 0x22, 0x23}},
    {0x0D, 0x02, {0x0D, 0x10, 0x11, 0x47}},
    {0x27, 0x01, {0x27, 0x41, 0x48, 0x53, 0x7F}},
    {0x12, 0x08, {0x12, 0x13, 0x14, 0x15, 0x16, 0x1A, 0x92}},
    {0x40, 0x07, {0x40, 0x43, 0x44, 0x45, 0x46, 0x4A, 0x4B, 0x4C, 0x4D, 0x5A,
                  0x5B, 0x5C, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65,
                  0x66, 0x67, 0x68}},
    {0x31, 0x10, {0x31, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C,
                  0x3D, 0x3E, 0x3F, 0x8B}},
    {0x1B, 0x14, {0x1B, 0x1C, 0x1D, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B,
                  0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x8D}},
};

// --- Tooie (US 1.0, the retail ROM the game reads) ----------------------
constexpr uint32_t kTooieAssetTable = 0x5188;
constexpr uint32_t kTooieAssetCount = 0x3667;
constexpr uint32_t kTooieAssetData = 0x12B24;
constexpr uint32_t kPackedModel = 0x10; // asset flags
// The low four bits are the kind. For a model (0) the loader follows an offset at
// 0x2C, which in a layout is any number: it crashed or not by chance.
constexpr uint32_t kPackedLayout = 0x13;
// A run of 222 empty slots. See import_levels for why the first is skipped.
constexpr uint16_t kFreeSlots = 0x1A8A;
constexpr uint32_t kFreeSlotCount = 222;
constexpr uint16_t kFirstSlot = kFreeSlots + 1;
// gcmapDll's map table: {map, opaque model, translucent model, s16[4]}. It is
// compressed in the ROM, so it is changed in RDRAM once the game has loaded it.
constexpr uint32_t kMapOverlay = 672;
constexpr uint32_t kCounterOverlay = 845; // scinfobar
constexpr uint32_t kMapTableOffset = 0xF10;
// Where the game keeps the number of its title logo's model: the title screen's
// (chintrochar, twice) and that of the demo's first scenes (chattract).
struct LogoPlace {
    uint32_t overlay;
    uint32_t offset;
};
constexpr LogoPlace kLogoPlaces[] = {{440, 0x47F0}, {440, 0x4810}, {208, 0x484}};
constexpr uint32_t kMapRowSize = 14;
constexpr uint32_t kMapRows = 228;
constexpr uint8_t kDoorCategory = 5; // of a layout's records
constexpr uint8_t kEntranceCategory = 6;
constexpr uint32_t kDoorMapBias = 0xA0;
// gcsectionDll's list of maps: {map, flags, world, unused}.
constexpr uint32_t kSectionOverlay = 677;
constexpr uint32_t kSectionTableOffset = 0x216;
constexpr uint32_t kSectionRowSize = 6;
constexpr uint32_t kSectionRows = 226;
constexpr uint32_t kLairWorld = 0x13; // Spiral Mountain and Grunty's Lair
constexpr uint16_t kTooieLairMap = 0xAD;
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kCurrentEntrance = 0x80132DC8;
constexpr uint32_t kRestartMap = 0x80127050; // where a fall or a death returns to
constexpr uint32_t kRestartEntrance = 0x80127052;
constexpr uint32_t kTooieLayouts = 0x955; // plus the map's number
constexpr uint16_t kTooieLairModel = 0x1CFD;
constexpr uint16_t kTooiesMountainModel = 0x1CF9;
constexpr uint16_t kKazooiesMountainModel = 0x14CF;
constexpr const char* kSaveFile = "kazooietooie.bin";

// --- Model layout ----------------------------------------------------------
constexpr uint32_t kMagic = 0x0000000B;
constexpr uint32_t kKazooieHeader = 0x38;
constexpr uint32_t kTooieHeader = 0x50;

bool g_lobby_ready = false;
bool g_lobby_layout = false; // Kazooie's, in the slot of its own number
constexpr uint32_t kSpiralMountainMap = 0x01;
uint16_t g_mended_mountain = 0; // the slot of Tooie's with its cliff whole
bool g_title_scene = false; // Kazooie's title can be shown
uint16_t g_title_logo = 0;      // the slot of the logo of both games

uint16_t be16(std::span<const uint8_t> b, size_t off) {
    return static_cast<uint16_t>((b[off] << 8) | b[off + 1]);
}

uint32_t be32(std::span<const uint8_t> b, size_t off) {
    return (static_cast<uint32_t>(be16(b, off)) << 16) | be16(b, off + 2);
}

void put16(std::vector<uint8_t>& b, size_t off, uint32_t value) {
    b[off] = static_cast<uint8_t>(value >> 8);
    b[off + 1] = static_cast<uint8_t>(value);
}

void put32(std::vector<uint8_t>& b, size_t off, uint32_t value) {
    put16(b, off, value >> 16);
    put16(b, off + 2, value);
}

// F3DEX and F3DEX2 keep the smooth-shading and culling flags in different bits.
uint32_t geometry_mode(uint32_t mode) {
    uint32_t out = mode & 0x001F0005;
    if (mode & 0x00000200) out |= 0x00200000; // smooth shading
    if (mode & 0x00001000) out |= 0x00000200; // cull front
    if (mode & 0x00002000) out |= 0x00000400; // cull back
    return out;
}

// Rewrites one F3DEX command as the F3DEX2 command with the same meaning. The
// count of commands never changes, so the indices in the geometry list hold.
bool convert_command(uint32_t& w0, uint32_t& w1) {
    const uint32_t op = w0 >> 24;
    switch (op) {
        case 0x04: { // G_VTX
            const uint32_t first = ((w0 >> 16) & 0xFF) / 2;
            const uint32_t count = (w0 >> 10) & 0x3F;
            if (count == 0 || first + count > 32) return false;
            w0 = 0x01000000 | (count << 12) | ((first + count) << 1);
            return true;
        }
        case 0x06: // G_DL: every one calls a render mode in segment 3, whose
                   // first 24 entries mean the same thing in both games.
            if ((w1 >> 24) != 0x03 || (w1 & 0x00FFFFFF) >= 0xC0) return false;
            w0 = 0xDE000000 | (w0 & 0x00FFFFFF);
            return true;
        case 0xB1: // G_TRI2
            w0 = 0x06000000 | (w0 & 0x00FFFFFF);
            return true;
        case 0xBF: // G_TRI1
            w0 = 0x05000000 | (w1 & 0x00FFFFFF);
            w1 = 0;
            return true;
        case 0xB6: // G_CLEARGEOMETRYMODE
            w0 = 0xD9000000 | (~geometry_mode(w1) & 0x00FFFFFF);
            w1 = 0;
            return true;
        case 0xB7: // G_SETGEOMETRYMODE
            w0 = 0xD9FFFFFF;
            w1 = geometry_mode(w1);
            return true;
        case 0xB8: // G_ENDDL
            w0 = 0xDF000000;
            w1 = 0;
            return true;
        case 0xB9:   // G_SETOTHERMODE_L
        case 0xBA: { // G_SETOTHERMODE_H
            const uint32_t shift = (w0 >> 8) & 0xFF;
            const uint32_t length = w0 & 0xFF;
            if (length == 0 || shift + length > 32) return false;
            w0 = (op == 0xB9 ? 0xE2000000 : 0xE3000000) |
                 ((32 - shift - length) << 8) | (length - 1);
            return true;
        }
        case 0xBB: // G_TEXTURE
            w0 = 0xD7000000 | (w0 & 0x00FFFF00) | ((w0 & 0xFF) ? 2 : 0);
            return true;
        default: // RDP commands are identical.
            return op == 0x00 || op >= 0xE4;
    }
}

// With `padded`, the size is one that the data was rounded up to.
std::vector<uint8_t> inflate_raw(std::span<const uint8_t> data, size_t size,
                                 bool padded = false) {
    std::vector<uint8_t> out(size);
    mz_stream stream{};
    if (mz_inflateInit2(&stream, -MAX_WBITS) != MZ_OK) return {};
    stream.next_in = data.data();
    stream.avail_in = static_cast<mz_uint32>(data.size());
    stream.next_out = out.data();
    stream.avail_out = static_cast<mz_uint32>(size);
    mz_inflate(&stream, Z_FINISH);
    const size_t produced = stream.total_out;
    mz_inflateEnd(&stream);
    if (padded && size - produced < 16) return out;
    if (produced != size) return {};
    return out;
}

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

// Kazooie shows part of a room only while the camera is in one of a list of
// areas. Tooie has the same command with one more byte before the list, so read
// as is it tests the wrong areas and most of the room is missing. The longer
// command goes at the end of the model and a command that does nothing leads to
// it. Offsets in the list are relative to the command that holds them, and some
// are only 16 bits, so a second such step leads back to what is shown.
constexpr uint32_t kDrawNothing = 4;
constexpr uint32_t kDrawInAreas = 15;
constexpr uint32_t kTextureWrap = 16;
constexpr uint32_t kMipmapped = 0x2; // these three bits are in the model's type
constexpr uint32_t kAnyMipmaps = 0x182;

bool convert_areas(std::vector<uint8_t>& model, uint32_t first) {
    std::vector<uint32_t> waiting{first};
    std::set<uint32_t> seen;
    const size_t original_size = model.size();
    const auto half = [&](size_t at) {
        return static_cast<int16_t>(be16(model, at));
    };
    while (!waiting.empty()) {
        const uint32_t at = waiting.back();
        waiting.pop_back();
        if (!seen.insert(at).second) continue;
        if (at % 4 != 0 || at + size_t{12} > original_size) return false;
        const auto follow = [&](int32_t offset) {
            if (offset != 0) waiting.push_back(at + static_cast<uint32_t>(offset));
        };
        const auto next = static_cast<int32_t>(be32(model, at + 4));
        follow(next);
        switch (be32(model, at)) {
        case 1: // back to front
            if (at + size_t{0x28} > original_size) return false;
            follow(half(at + 0x22));
            follow(static_cast<int32_t>(be32(model, at + 0x24)));
            break;
        case 2: follow(model[at + 8]); break;                               // bone
        case 6: follow(static_cast<int32_t>(be32(model, at + 8))); break;   // call
        case 8:                                                             // near or far
            if (at + size_t{0x20} > original_size) return false;
            follow(static_cast<int32_t>(be32(model, at + 0x1C)));
            break;
        case 12: {                                                          // one of several
            const int count = half(at + 8);
            if (count < 0 || at + size_t{12} + count * size_t{4} > original_size) {
                return false;
            }
            for (int i = 0; i < count; i++) {
                follow(static_cast<int32_t>(be32(model, at + 12 + i * 4)));
            }
            break;
        }
        case 13: // box in view
            if (at + size_t{0x16} > original_size) return false;
            follow(half(at + 0x14));
            break;
        case 14: // ball in view
            if (at + size_t{0x12} > original_size) return false;
            follow(half(at + 0x10));
            break;
        case kDrawInAreas: {
            const int32_t shown = half(at + 8);
            follow(shown);
            const uint32_t count = model[at + 10];
            if (at + size_t{12} + count > original_size) return false;
            const std::vector<uint8_t> areas(model.begin() + at + 12,
                                             model.begin() + at + 12 + count);
            const uint8_t when = model[at + 11];
            while (model.size() % 8 != 0) model.push_back(0);
            const auto moved = static_cast<uint32_t>(model.size());
            const uint32_t back = moved + (0x0D + count + 7) / 8 * 8;
            model.resize(back + 8, 0);
            put32(model, moved, kDrawInAreas);
            put32(model, moved + 4, next == 0 ? 0 : at + next - moved);
            put16(model, moved + 8, shown == 0 ? 0 : back - moved);
            model[moved + 10] = static_cast<uint8_t>(count);
            // With nothing to show, neither "inside" nor "outside" applies.
            model[moved + 11] = shown == 0 ? 0 : when;
            std::copy(areas.begin(), areas.end(), model.begin() + moved + 13);
            put32(model, back, kDrawNothing);
            put32(model, back + 4, shown == 0 ? 0 : at + shown - back);
            put32(model, at, kDrawNothing);
            put32(model, at + 4, moved - at);
            break;
        }
        case kTextureWrap: {
            // Kazooie always sets up mipmaps here. Tooie takes the setup from the
            // model's type, and without one it draws from address 0.
            constexpr size_t kType = 0x0A;
            const uint32_t type = be16(model, kType);
            if ((type & kAnyMipmaps) == 0) put16(model, kType, type | kMipmapped);
            break;
        }
        default: break;
        }
    }
    return true;
}

} // namespace

std::vector<uint8_t> convert_model(std::span<const uint8_t> in,
                                   std::string& error) {
    const auto fail = [&](const char* why) {
        error = why;
        return std::vector<uint8_t>{};
    };
    if (in.size() < kKazooieHeader + 8 || be32(in, 0) != kMagic ||
        be16(in, 8) != kKazooieHeader) {
        return fail("not a Kazooie model");
    }

    // Textures: 16-byte entries become 8-byte ones, and the header is 0x18
    // larger, so everything after the entries moves by one constant distance.
    const uint32_t textures = be16(in, kKazooieHeader + 4);
    const size_t old_entries = kKazooieHeader + 8;
    const size_t new_entries = kTooieHeader + 8;
    const size_t old_data = old_entries + textures * 16;
    const size_t new_data = new_entries + textures * 8;
    if (old_data > in.size()) return fail("texture list overruns");
    const int64_t delta =
        static_cast<int64_t>(new_data) - static_cast<int64_t>(old_data);

    std::vector<uint8_t> out(new_data + (in.size() - old_data), 0);
    std::copy(in.begin() + old_data, in.end(), out.begin() + new_data);

    bool bad_offset = false;
    const auto moved = [&](size_t field) -> uint32_t {
        const uint32_t value = be32(in, field);
        if (value == 0) return 0;
        if (value < old_data || value >= in.size()) bad_offset = true;
        return static_cast<uint32_t>(value + delta);
    };

    put32(out, 0x00, kMagic);
    put32(out, 0x04, moved(0x04));               // geometry list
    put16(out, 0x08, kTooieHeader);              // texture list
    put16(out, 0x0A, be16(in, 0x0A));            // geometry type
    for (size_t field = 0x0C; field <= 0x2C; field += 4) {
        put32(out, field, moved(field));
    }
    put32(out, 0x44, be32(in, 0x30));            // triangle and vertex counts
    put32(out, 0x48, be32(in, 0x34));
    if (bad_offset) return fail("section offset out of range");

    put32(out, kTooieHeader,
          be32(in, kKazooieHeader) + static_cast<uint32_t>(8) -
              textures * 8 - 8);
    put16(out, kTooieHeader + 4, textures);
    for (uint32_t i = 0; i < textures; i++) {
        const size_t from = old_entries + i * 16;
        const size_t to = new_entries + i * 8;
        put32(out, to, be32(in, from));
        put16(out, to + 4, be16(in, from + 4));   // format
        put16(out, to + 6, be16(in, from + 8));   // width, height
    }

    // Vertices: Tooie stores the origin radius where Kazooie had the count, and
    // twice the count after it.
    const size_t vertices = be32(out, 0x10);
    if (vertices == 0 || vertices + 0x18 > out.size()) return fail("no vertices");
    const uint32_t vertex_count = be16(out, vertices + 0x14);
    const uint32_t origin_radius = be16(out, vertices + 0x16);
    if (vertices + 0x18 + vertex_count * 16 > out.size()) {
        return fail("vertices overrun");
    }
    put16(out, vertices + 0x14, origin_radius);
    put16(out, vertices + 0x16, vertex_count * 2);
    put16(out, 0x46, vertex_count);

    const size_t commands = be32(out, 0x0C);
    if (commands == 0 || commands + 8 > out.size()) return fail("no commands");
    const uint32_t command_count = be32(out, commands);
    if (command_count > (out.size() - commands - 8) / 8) {
        return fail("commands overrun");
    }
    for (uint32_t i = 0; i < command_count; i++) {
        const size_t at = commands + 8 + i * 8;
        uint32_t w0 = be32(out, at);
        uint32_t w1 = be32(out, at + 4);
        if (!convert_command(w0, w1)) {
            char text[96];
            std::snprintf(text, sizeof(text),
                          "unknown command %08X %08X at %u", w0, w1, i);
            return fail(text);
        }
        put32(out, at, w0);
        put32(out, at + 4, w1);
    }

    // Tooie reads seven animated textures where Kazooie has four.
    if (const uint32_t list = be32(out, 0x2C); list != 0 && list + 0x20 <= out.size()) {
        while (out.size() % 4 != 0) out.push_back(0);
        const std::vector<uint8_t> four(out.begin() + list, out.begin() + list + 0x20);
        put32(out, 0x2C, static_cast<uint32_t>(out.size()));
        out.insert(out.end(), four.begin(), four.end());
        out.insert(out.end(), 0x18, 0);
    }

    if (const uint32_t list = be32(out, 0x04); list != 0) {
        if (!convert_areas(out, list)) return fail("drawing list overruns");
    }

    // Collision has the same layout in both games. Kazooie marks what one falls
    // through (water) with either of two bits; for Tooie only the first means that,
    // and the other would make a floor of it: the pool by Treasure Trove Cove's ship
    // and the ponds of Mad Monster Mansion.
    if (const uint32_t list = be32(out, 0x1C); list != 0) {
        constexpr uint32_t kWater = 0x20000;
        constexpr uint32_t kOtherWater = 0x40000;
        if (list + size_t{0x18} > out.size()) return fail("collision overruns");
        const size_t triangles = list + size_t{0x18} + be16(out, list + 0x10) * size_t{4};
        const uint32_t count = be16(out, list + 0x14);
        if (triangles + count * size_t{12} > out.size()) return fail("collision overruns");
        for (uint32_t i = 0; i < count; i++) {
            const size_t at = triangles + i * size_t{12} + 8;
            const uint32_t flags = be32(out, at);
            if ((flags & kOtherWater) != 0) {
                put32(out, at, (flags & ~kOtherWater) | kWater);
            }
        }
    }
    while (out.size() % 16 != 0) out.push_back(0);
    return out;
}

std::vector<uint8_t> read_asset(std::span<const uint8_t> rom,
                                uint32_t asset_id) {
    const uint32_t count = be32(rom, kKazooieAssetTable);
    if (asset_id + 1 >= count) return {};
    const size_t entry = kKazooieAssetTable + 8 + asset_id * 8;
    const size_t base = kKazooieAssetTable + 8 + count * size_t{8};
    const size_t start = base + be32(rom, entry);
    const size_t end = base + be32(rom, entry + 8);
    if (end <= start || end > rom.size()) return {};
    const auto data = rom.subspan(start, end - start);
    if ((be16(rom, entry + 4) & 1) == 0) return {data.begin(), data.end()};
    if (data.size() < 6 || be16(data, 0) != 0x1172) return {};
    return inflate_raw(data.subspan(6), be32(data, 2));
}

uint16_t tooie_asset_id(uint16_t id) {
    if (id < kFirstLevelModel || id > kLastLevelModel) return 0;
    return static_cast<uint16_t>(kFirstSlot + (id - kFirstLevelModel));
}

uint32_t tooie_map(uint8_t map) {
    // The lobby takes the place of Tooie's own lair.
    if (map == kLobbyMap) return kTooieLairMap;
    for (const KazooieMap& entry : kKazooieMaps) {
        if (entry.map == map) return kKazooieMapBase + map;
    }
    return 0;
}

uint32_t layout_number(uint32_t map) {
    if (map == kTooiesMountain && joined_mountain() != 0) return joined_mountain();
    const bool lobby = map == kTooieLairMap && g_lobby_ready && g_lobby_layout;
    return lobby ? kKazooieMapBase + kLobbyMap : map;
}

uint8_t kazooie_map(uint32_t tooie_map) {
    if (tooie_map == kTooieLairMap) return kLobbyMap;
    for (const KazooieMap& entry : kKazooieMaps) {
        if (tooie_map == kKazooieMapBase + entry.map) return entry.map;
    }
    return 0;
}

// With KT_LISTDOORS set, logs every door for testing the links between maps.
static void list_doors(uint32_t map, const std::vector<Record>& records) {
    static const bool wanted = std::getenv("KT_LISTDOORS") != nullptr;
    if (!wanted) return;
    for (const Record& record : records) {
        if (record.category != kDoorCategory && record.category != kEntranceCategory) {
            continue;
        }
        const bool door = record.category == kDoorCategory;
        std::fprintf(stderr, "[kazooie] map 0x%02X %s at %d,%d,%d radius %u", map,
                     door ? "door" : "entrance", record.position[0],
                     record.position[1], record.position[2], record.radius);
        if (door) {
            std::fprintf(stderr, " to 0x%X entrance 0x%X\n",
                         record.id + kDoorMapBias, record.value);
        } else {
            std::fprintf(stderr, " number 0x%X\n", record.id);
        }
    }
}

// Grunty's taunts, and what the lair's doors need to know about the map. The
// lair's objects are already in the converted layout, as all objects are.
static void add_lair_records(uint32_t map, const std::vector<Record>& kazooie,
                             std::vector<Record>& converted) {
    lair_records(map, kazooie);
    add_lair_silos(map, converted);
    if (!piece_on("dialogue")) return;
    const std::vector<Record> taunts = taunt_records(map);
    converted.insert(converted.end(), taunts.begin(), taunts.end());
}

// Unpacked, or empty if either model is not as expected.
static std::vector<uint8_t> mended_mountain(std::span<const uint8_t> tooie,
                                            std::span<const uint8_t> kazooie) {
    const auto start_of = [&](uint32_t id) {
        return kTooieAssetData + (be32(tooie, kTooieAssetTable + id * 4) >> 8) * size_t{4};
    };
    const size_t first = start_of(kTooiesMountainModel);
    const size_t end = start_of(kTooiesMountainModel + 1);
    const std::vector<uint8_t> source = read_asset(kazooie, kKazooiesMountainModel);
    if (first + 2 >= end || end > tooie.size() || source.size() < 4) return {};
    std::string error;
    std::vector<uint8_t> mended;
    const std::vector<uint8_t> theirs = convert_model(source, error);
    if (!theirs.empty()) {
        mended = mend_cliff(inflate_raw(tooie.subspan(first + 2, end - first - 2),
                                        be16(tooie, first) * size_t{16}, true),
                            theirs, error);
    }
    std::fprintf(stderr, "[mountain] the cliff by the waterfall: %s\n",
                 mended.empty() ? error.c_str() : "whole again");
    return mended;
}

// The bridge that Bottles mends there, or nothing.
static std::vector<uint8_t> new_bridge(std::span<const uint8_t> tooie) {
    const auto start_of = [&](uint32_t id) {
        return kTooieAssetData + (be32(tooie, kTooieAssetTable + id * 4) >> 8) * size_t{4};
    };
    const size_t first = start_of(kTooiesMountainModel);
    const size_t end = start_of(kTooiesMountainModel + 1);
    if (first + 2 >= end || end > tooie.size()) return {};
    std::string error;
    std::vector<uint8_t> bridge =
        make_bridge(inflate_raw(tooie.subspan(first + 2, end - first - 2),
                                be16(tooie, first) * size_t{16}, true), error);
    std::fprintf(stderr, "[mountain] the new bridge: %s\n",
                 bridge.empty() ? error.c_str() : "ready");
    return bridge;
}

// Tooie's title logo as KAZOOIE-TOOIE, or nothing.
std::vector<uint8_t> title_logo(std::span<const uint8_t> tooie,
                                std::span<const uint8_t> kazooie) {
    const auto start_of = [&](uint32_t id) {
        return kTooieAssetData + (be32(tooie, kTooieAssetTable + id * 4) >> 8) * size_t{4};
    };
    const size_t first = start_of(kTooieLogoModel);
    const size_t end = start_of(kTooieLogoModel + 1);
    std::vector<uint8_t> logo;
    std::string error = "Tooie's logo is missing";
    if (first + 2 < end && end <= tooie.size()) {
        logo = make_title_logo(inflate_raw(tooie.subspan(first + 2, end - first - 2),
                                           be16(tooie, first) * size_t{16}, true),
                               read_asset(kazooie, kKazooieLogoModel), error);
    }
    std::fprintf(stderr, "[title] the logo: %s\n",
                 logo.empty() ? error.c_str() : "Kazooie-Tooie");
    return logo;
}

// Tooie leaves out objects that aren't in the thousand units around a level's model.
// The title's is flat, with most of its objects in the air: Kazooie's own list of maps
// adds a thousand to it each way (sMapModelDescriptions in core2/mapModel.c).
static void make_room_above(std::vector<uint8_t>& model) {
    constexpr size_t kVertices = 0x10; // where they are, and with them their limits
    constexpr int kMore = 1000;
    const size_t limits = be32(model, kVertices);
    if (limits + 12 > model.size()) return;
    for (size_t i = 0; i < 6; i++) { // the three least, then the three most
        const size_t at = limits + i * 2;
        const int wider = static_cast<int16_t>(be16(model, at)) + (i < 3 ? -kMore : kMore);
        model[at] = static_cast<uint8_t>(wider >> 8);
        model[at + 1] = static_cast<uint8_t>(wider);
    }
}

using Limits = std::array<int16_t, 6>; // of a model: the three least, then the three most

// The cube that a coordinate is in, rounded as the game does it.
static int cube_of(int value) {
    return value < 0 ? value / kCubeSize - 1 : value / kCubeSize;
}

// Tooie has cubes only where the level's model is, and it never looks for doors in
// what lies outside them. A few of Kazooie's doors lie just behind the last wall, so
// those move to the edge of the nearest cube.
static void keep_doors_in_cubes(uint32_t map, const Limits& limits,
                                std::vector<Record>& records) {
    for (Record& record : records) {
        if (record.category != kDoorCategory) continue;
        for (size_t axis = 0; axis < 3; axis++) {
            // One unit inside, as the game's division is not exact.
            const int least = cube_of(limits[axis]) * kCubeSize + 1;
            const int most = (cube_of(limits[axis + 3]) + 1) * kCubeSize - 1;
            const int at = std::clamp<int>(record.position[axis], least, most);
            if (at == record.position[axis]) continue;
            std::fprintf(stderr, "[kazooie] map 0x%02X: a door moved by %d to be found\n",
                         map, at - record.position[axis]);
            record.position[axis] = static_cast<int16_t>(at);
        }
    }
}

ImportResult import_levels(std::vector<uint8_t>& tooie,
                           std::span<const uint8_t> kazooie) {
    ImportResult result;
    constexpr uint32_t kLevelSlots = kLastLevelModel - kFirstLevelModel + 1;
    static_assert(kLevelSlots + 2 <= kFreeSlotCount);

    // An asset ends where the next slot begins, so a run of empty slots can be
    // pointed anywhere without disturbing its neighbours: the slot before the
    // first new asset is itself empty, and so is the one that ends the last.
    const auto entry = [](uint32_t id) { return kTooieAssetTable + id * 4; };
    for (uint32_t i = 0; i < kFreeSlotCount; i++) {
        if ((be32(tooie, entry(kFreeSlots + i)) >> 8) !=
            (be32(tooie, entry(kFreeSlots)) >> 8)) {
            std::fprintf(stderr, "[kazooie] asset slots are not free\n");
            return result;
        }
    }

    const auto append_at = [&](uint32_t slot) {
        while ((tooie.size() - kTooieAssetData) % 16 != 0) tooie.push_back(0);
        const size_t offset = tooie.size() - kTooieAssetData;
        put32(tooie, entry(slot), static_cast<uint32_t>(offset / 4) << 8);
    };

    std::map<uint32_t, Limits> limits; // of each level model
    for (uint32_t i = 0; i < kLevelSlots; i++) {
        const uint32_t id = kFirstLevelModel + i;
        append_at(kFirstSlot + i);
        const std::vector<uint8_t> source = read_asset(kazooie, id);
        if (source.size() < 4 || be32(source, 0) != kMagic) continue;
        std::string error;
        log_ground(id, source);
        std::vector<uint8_t> model = convert_model(source, error);
        if (model.empty()) {
            std::fprintf(stderr, "[kazooie] model 0x%04X: %s\n", id,
                         error.c_str());
            result.failed++;
            continue;
        }
        if (id == kTitleModel) make_room_above(model);
        constexpr size_t kVertices = 0x10; // where they are, and with them the limits
        if (const size_t at = be32(model, kVertices); at + 12 <= model.size()) {
            for (size_t k = 0; k < 6; k++) {
                limits[id][k] = static_cast<int16_t>(be16(model, at + k * 2));
            }
        }
        // Every model in the retail game is packed, and the loader only makes
        // room in memory for ones that are, so these have to be packed too.
        const std::vector<uint8_t> packed = pack(model);
        if (packed.empty()) {
            std::fprintf(stderr, "[kazooie] model 0x%04X: cannot pack\n", id);
            result.failed++;
            continue;
        }
        put32(tooie, entry(kFirstSlot + i),
              be32(tooie, entry(kFirstSlot + i)) | kPackedModel);
        tooie.insert(tooie.end(), packed.begin(), packed.end());
        result.models++;
        result.bytes += model.size();
    }
    append_at(kFirstSlot + kLevelSlots);

    measure_honeycomb_tree(read_asset(kazooie, kKazooiesMountainModel));

    // The sprites of the collectables, a little further on in the same run.
    uint32_t last_slot = kFirstSlot + kLevelSlots;
    std::vector<Asset> sprites;
    if (piece_on("collectables")) {
        sprites = start_collectables(kazooie);
        constexpr uint32_t kHoneycomb = 0xB4D; // Tooie's, of the health counter
        const auto start_of = [&](uint32_t id) {
            return kTooieAssetData + (be32(tooie, entry(id)) >> 8) * size_t{4};
        };
        const size_t first = start_of(kHoneycomb) + 2; // past the size
        const size_t end = start_of(kHoneycomb + 1);
        if (first < end && end <= tooie.size()) {
            std::vector<uint8_t> red = red_health_sprite(
                inflate_raw(std::span<const uint8_t>(tooie).subspan(first, end - first), 0x328),
                kazooie);
            if (red.empty()) std::fprintf(stderr, "[kazooie] no red honeycomb\n");
            else sprites.push_back({kRedHealthSprite, std::move(red)});
        }
        // Last, because the slots have to be filled in order.
        add_egg_pictures([&](uint16_t id) -> std::vector<uint8_t> {
            const size_t start = start_of(id);
            const size_t stop = start_of(id + 1);
            if (start + 2 >= stop || stop > tooie.size()) return {};
            return inflate_raw(std::span<const uint8_t>(tooie).subspan(start + 2, stop - start - 2),
                               be16(tooie, start) * size_t{16}, true);
        }, sprites);
    }
    for (const Asset& asset : sprites) {
        while (last_slot < asset.id) append_at(++last_slot);
        const std::vector<uint8_t> packed = pack(asset.data);
        put32(tooie, entry(asset.id), be32(tooie, entry(asset.id)) | kSpriteAssetFlags);
        tooie.insert(tooie.end(), packed.begin(), packed.end());
        append_at(++last_slot);
    }

    // Tooie's mountain with its cliff whole takes the next one. The original stays
    // as it is, and on_overlay_loaded tells the game which to use.
    if (piece_on("scenery") && last_slot + 1 < kFreeSlots + kFreeSlotCount) {
        const std::vector<uint8_t> packed = pack(mended_mountain(tooie, kazooie));
        if (!packed.empty()) {
            put32(tooie, entry(last_slot), be32(tooie, entry(last_slot)) | kPackedModel);
            tooie.insert(tooie.end(), packed.begin(), packed.end());
            g_mended_mountain = static_cast<uint16_t>(last_slot);
            append_at(++last_slot);
        }
    }

    // The logo is in a slot of its own in the same way.
    if (piece_on("logo") && last_slot + 1 < kFreeSlots + kFreeSlotCount) {
        const std::vector<uint8_t> packed = pack(title_logo(tooie, kazooie));
        if (!packed.empty()) {
            put32(tooie, entry(last_slot), be32(tooie, entry(last_slot)) | kPackedModel);
            tooie.insert(tooie.end(), packed.begin(), packed.end());
            g_title_logo = static_cast<uint16_t>(last_slot);
            append_at(++last_slot);
        }
    }

    if (piece_on("bridge") && last_slot + 1 < kFreeSlots + kFreeSlotCount) {
        const std::vector<uint8_t> packed = pack(new_bridge(tooie));
        if (!packed.empty()) {
            put32(tooie, entry(last_slot), be32(tooie, entry(last_slot)) | kPackedModel);
            tooie.insert(tooie.end(), packed.begin(), packed.end());
            register_bridge(static_cast<uint16_t>(last_slot)); // the layouts need it
            append_at(++last_slot);
        }
    }

    // The layouts go in another run of empty slots, in the same way.
    const uint32_t first_layout = kTooieLayouts + kKazooieMapBase;
    size_t scenery = 0;
    for (uint32_t map = 0; map < 0x100; map++) {
        append_at(first_layout + map);
        if (map == 0) { // Kazooie has none, so Tooie's mountain goes here
            const uint32_t from = be32(tooie, entry(kTooieLayouts + kTooiesMountain)) >> 8;
            const uint32_t to = be32(tooie, entry(kTooieLayouts + kTooiesMountain + 1)) >> 8;
            const std::vector<uint8_t> packed = pack(join_mountains(
                std::span<const uint8_t>(tooie).subspan(
                    kTooieAssetData + from * size_t{4}, (to - from) * size_t{4}),
                read_asset(kazooie, kFirstLayout + kSpiralMountainMap)));
            if (packed.empty()) continue;
            put32(tooie, entry(first_layout), be32(tooie, entry(first_layout)) | kPackedLayout);
            tooie.insert(tooie.end(), packed.begin(), packed.end());
            use_joined_mountain(kKazooieMapBase);
            continue;
        }
        std::vector<Record> records;
        std::vector<Camera> cameras;
        std::vector<Prop> props;
        std::vector<RawRecord> places;
        const std::vector<uint8_t> source = read_asset(kazooie, kFirstLayout + map);
        // The lobby is Tooie's own lair, but its layout is here with the others, and
        // layout_number finds it. There is not enough room in place of the lair's.
        const bool lobby = map == kLobbyMap;
        if (!lobby && tooie_map(static_cast<uint8_t>(map)) < kKazooieMapBase) continue;
        if (source.empty() || !read_layout(source, records, &cameras, &props, &places)) {
            std::fprintf(stderr, "[kazooie] layout of map 0x%02X not understood\n",
                         map);
            result.failed++;
            continue;
        }
        if (map == kSpiralMountainMap) {
            move_honeycomb_tree(records, &props);
            remember_mountain(records);
        }
        if (map == kCoveMap) remember_cove(records);
        enemy_records(map, records, std::move(places));
        if (!piece_on("cameras")) cameras.clear();
        if (std::getenv("KT_SCENE_LOG") != nullptr) { // for tests
            for (const Record& record : records) {
                if (record.category != 6) continue; // an object
                if (layout_actor_id(record.id) != 0) continue;
                std::fprintf(stderr, "[kazooie] map 0x%02X: object 0x%X not ported\n",
                             map, record.id);
            }
        }
        std::vector<Record> converted = lobby
                                            ? convert_lobby(records, tooie_map, cameras)
                                            : convert_records(records, tooie_map, cameras);
        if (map == kSandcastle) {
            // Banjo floats in front of this one, against its boards.
            for (Record& record : converted) {
                if (record.category != kDoorCategory) continue;
                record.radius = std::max(record.radius, kSandcastleDoor);
            }
        }
        // convert_records has the placed objects already. This adds the notes.
        if (piece_on("collectables")) {
            const std::vector<Record> notes = collectable_records(map, {});
            converted.insert(converted.end(), notes.begin(), notes.end());
        }
        add_lair_records(map, records, converted);
        read_door_views(map, source);
        if (piece_on("mumbo")) add_magic_places(map, source);
        add_loose_items(map, props, converted);
        fit_enemies(converted);
        for (const KazooieMap& level : kKazooieMaps) {
            if (level.map != map) continue;
            const auto found = limits.find(level.opaque);
            if (found != limits.end()) keep_doors_in_cubes(map, found->second, converted);
        }
        list_doors(map, converted);
        const std::vector<uint8_t> packed =
            pack(write_layout(converted, {}, cameras, props));
        scenery += props.size();
        put32(tooie, entry(first_layout + map),
              be32(tooie, entry(first_layout + map)) | kPackedLayout);
        tooie.insert(tooie.end(), packed.begin(), packed.end());
        result.layouts++;
        if (lobby) g_lobby_layout = true;
    }
    append_at(first_layout + 0x100);
    std::fprintf(stderr, "[kazooie] %zu pieces of scenery\n", scenery);

    const auto size_of = [&](uint16_t kazooie_id) {
        const uint32_t id = tooie_asset_id(kazooie_id);
        return (be32(tooie, entry(id + 1)) >> 8) - (be32(tooie, entry(id)) >> 8);
    };
    result.lobby = size_of(kLobbyOpaque) != 0 && size_of(kLobbyTranslucent) != 0;
    if (!piece_on("models")) return result;
    result.title = size_of(kTitleModel) != 0;
    const ObjectReport objects = add_objects(tooie, kazooie);
    std::fprintf(stderr, "[kazooie] %u object models, %u animations and %u sprites "
                 "added, %u failed\n",
                 objects.models, objects.animations, objects.sprites, objects.failed);
    return result;
}

// Everything ported from Kazooie. Before the layouts are made, because they
// leave out objects that are not registered.
static void start_pieces(std::span<const uint8_t> rom) {
    start_progress(rom);
    register_world_exit();
    register_pads();
    if (piece_on("models")) register_cauldron(tooie_asset);
    const bool audio = piece_on("music") && start_audio(rom);
    if (piece_on("dialogue")) {
        start_dialog(rom, piece_on("models"));
        start_lair_characters();
        if (audio) give_portraits_voices();
    }
    if (piece_on("mumbo")) {
        FormResources resources;
        resources.asset = [](uint32_t asset) -> uint32_t { return tooie_asset(asset); };
        if (audio) {
            resources.sound = [](uint32_t sound) -> uint32_t { return kazooie_sound(sound); };
        }
        start_forms(resources);
        register_mumbo();
    }
    if (piece_on("mountain")) start_mumbos_mountain();
    if (audio) use_kazooie_sounds();
    register_enemies();
    start_lair(tooie_asset); // off with KT_LAIR_DOORS=0
    if (piece_on("jigsaw")) {
        start_jigsaw([&](uint32_t asset) { return read_asset(rom, asset); });
    }
}

void import_if_present(const std::filesystem::path& folder) {
    const FoundRom found = find_rom(folder);
    if (found.path.empty()) {
        std::fprintf(stderr, found.wrong_version.empty()
                                 ? "[kazooie] no Banjo-Kazooie ROM found\n"
                                 : "[kazooie] not the US 1.0 Banjo-Kazooie ROM\n");
        return;
    }
    const std::vector<uint8_t> rom = load_rom(found.path);
    if (rom.empty()) {
        std::fprintf(stderr, "[kazooie] could not read the Banjo-Kazooie ROM\n");
        return;
    }
    const std::span<const uint8_t> loaded = recomp::get_rom();
    std::vector<uint8_t> tooie{loaded.begin(), loaded.end()};
    start_pieces(rom);
    allow_starts();
    const ImportResult result = import_levels(tooie, rom);
    if (result.models != 0) recomp::set_rom_contents(std::move(tooie));
    g_lobby_ready = result.lobby;
    g_title_scene = result.title;
    if (piece_on("title")) register_title(g_title_logo); // the import makes the logo
    std::fprintf(stderr, "[kazooie] %u level models and %u layouts added, %u failed, "
                 "%zu bytes\n",
                 result.models, result.layouts, result.failed, result.bytes);
}

// Keeps the place that Tooie returns to after a fall or a death where Kazooie
// would have it. Tooie only moves it when the world changes, and puts back its
// own choice when the player leaves Kazooie's maps.
void update_restart_point(uint8_t* rdram) {
    static uint32_t tooie_restart = 0; // map and entrance, 0 for none kept
    const auto address = [](uint32_t vram) {
        return static_cast<gpr>(static_cast<int32_t>(vram));
    };
    if (title_on(rdram)) return; // nobody plays there, so nothing comes back to it
    const uint32_t current = MEM_HU(0, address(kCurrentMap));
    const uint32_t old_map = MEM_HU(0, address(kRestartMap));
    const uint32_t old_entrance = MEM_HU(0, address(kRestartEntrance));
    if (old_map != 0 && kazooie_map(old_map) == 0) {
        tooie_restart = (old_map << 16) | old_entrance;
    }
    uint32_t map = current;
    uint32_t entrance = MEM_HU(0, address(kCurrentEntrance));
    if (const uint8_t here = kazooie_map(current)) {
        for (const World& world : kWorlds) {
            if (std::find(world.maps.begin(), world.maps.end(), here) ==
                world.maps.end()) {
                continue;
            }
            map = tooie_map(world.start_map);
            entrance = world.start_entrance;
        }
    } else {
        if (current == 0 || kazooie_map(old_map) == 0 || tooie_restart == 0) return;
        map = tooie_restart >> 16;
        entrance = tooie_restart & 0xFFFF;
    }
    if (map == old_map && entrance == old_entrance) return;
    MEM_H(0, address(kRestartMap)) = static_cast<int16_t>(map);
    MEM_H(0, address(kRestartEntrance)) = static_cast<int16_t>(entrance);
    std::fprintf(stderr, "[kazooie] falls now return to map 0x%X, entrance 0x%X\n",
                 map, entrance);
}

// The combined game keeps its own save file, which starts as a copy of the
// player's Tooie save if there is one. That save itself is never written to.
void use_combined_save() {
    const std::filesystem::path tooie_save = ultramodern::get_save_file_path();
    const std::filesystem::path combined = tooie_save.parent_path() / kSaveFile;
    std::error_code error;
    if (std::filesystem::exists(tooie_save, error) &&
        !std::filesystem::exists(combined, error)) {
        std::filesystem::copy_file(tooie_save, combined, error);
        if (error) {
            std::fprintf(stderr, "[kazooie] could not copy the Tooie save: %s\n",
                         error.message().c_str());
        }
    }
    ultramodern::change_save_file(u8"", std::filesystem::path(kSaveFile).stem().u8string());
    std::fprintf(stderr, "[kazooie] saving to %s\n", kSaveFile);
}

void before_overlay_call(uint8_t* rdram, uint32_t overlay_index,
                         uint32_t code_base, uint32_t a0, uint32_t a1) {
    if (!g_lobby_ready) return;
    // The game reads its save through an overlay, so this comes before that.
    static bool save_chosen = false;
    if (!save_chosen) {
        save_chosen = true;
        use_combined_save();
    }
    update_restart_point(rdram);
    static uint32_t last_map = 0;
    const uint32_t map_now =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (map_now != last_map) {
        last_map = map_now;
        if (!scene_keeps_level()) on_enter_map(kazooie_map(map_now));
    }
    if (overlay_index != kMapOverlay && overlay_index != kSectionOverlay) return;
    // Some of these functions are told which map they are for, and the rest work
    // on the current one. No other argument they take is in Kazooie's range.
    const uint32_t current =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    const KazooieMap* found = nullptr;
    for (const uint32_t map : {a0, a1, current}) {
        for (const KazooieMap& entry : kKazooieMaps) {
            if (map == kKazooieMapBase + entry.map) found = &entry;
        }
        if (found) break;
    }
    if (!found) return;
    // Both tables have room for one row before the zero that ends them.
    const auto map = static_cast<int16_t>(kKazooieMapBase + found->map);
    if (overlay_index == kSectionOverlay) {
        const gpr row = static_cast<int32_t>(code_base + kSectionTableOffset +
                                             kSectionRows * kSectionRowSize);
        MEM_H(0, row) = map;
        MEM_H(2, row) = 0;
        MEM_H(4, row) = static_cast<int16_t>(kLairWorld << 8);
        return;
    }
    const gpr row = static_cast<int32_t>(code_base + kMapTableOffset +
                                         kMapRows * kMapRowSize);
    MEM_H(0, row) = map;
    MEM_H(2, row) = static_cast<int16_t>(tooie_asset_id(found->opaque));
    MEM_H(4, row) = static_cast<int16_t>(tooie_asset_id(found->translucent));
}

uint32_t map_to_begin_in(uint32_t map) {
    return piece_on("title") && g_title_scene ? first_map(map) : map;
}

void on_overlay_loaded(uint8_t* rdram, uint32_t overlay_index,
                       uint32_t code_base) {
    if (overlay_index == kCounterOverlay && g_lobby_ready && piece_on("collectables")) {
        show_token_icon(rdram, code_base);
        show_caterpillar_icon(rdram, code_base);
    }
    if (piece_on("title") && g_title_scene) {
        put_title_in_loop(rdram, overlay_index, code_base);
    }
    for (const LogoPlace& place : kLogoPlaces) {
        if (g_title_logo == 0 || place.overlay != overlay_index) continue;
        const gpr at = static_cast<int32_t>(code_base + place.offset);
        if (MEM_HU(0, at) == kTooieLogoModel) MEM_H(0, at) = static_cast<int16_t>(g_title_logo);
    }
    if (overlay_index != kMapOverlay) return;
    const gpr table = static_cast<int32_t>(code_base + kMapTableOffset);
    for (uint32_t row = 0; row < kMapRows && g_mended_mountain != 0; row++) {
        const gpr at = table + row * kMapRowSize;
        if (MEM_HU(0, at) == kTooiesMountain && MEM_HU(2, at) == kTooiesMountainModel) {
            MEM_H(2, at) = static_cast<int16_t>(g_mended_mountain);
        }
    }
    if (!g_lobby_ready) return;
    for (uint32_t row = 0; row < kMapRows; row++) {
        const gpr at = table + row * kMapRowSize;
        if (MEM_HU(0, at) != kTooieLairMap) continue;
        if (MEM_HU(2, at) != kTooieLairModel) break;
        MEM_H(2, at) = static_cast<int16_t>(tooie_asset_id(kLobbyOpaque));
        MEM_H(4, at) = static_cast<int16_t>(tooie_asset_id(kLobbyTranslucent));
        std::fprintf(stderr, "[kazooie] map 0x%02X now loads the lair lobby\n",
                     kTooieLairMap);
        return;
    }
    std::fprintf(stderr, "[kazooie] Tooie's lair is missing from the map table\n");
}

void update_forms(uint8_t* rdram, recomp_context* ctx) {
    if (!piece_on("mumbo")) return;
    const auto form = static_cast<Form>(player_form(rdram, 0));
    // Without a form there may be no player to ask about, as between maps.
    if (form >= Form::Termite && form <= Form::Bee) update_magic(rdram, ctx, 0);
}

} // namespace tooie::kazooie
