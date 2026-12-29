#include "tooies_mountain.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <utility>

extern "C" {
#include "mupen64plus-core/src/device/pif/n64_cic_nus_6105.h"
}

#include "../kazooie_actors.hpp"
#include "../kazooie_enemies/enemies.hpp"
#include "../kazooie_layout.hpp"
#include "../kazooie_pieces.hpp"
#include "hill_bridge.hpp"
#include "honeycomb_tree.hpp"
#include "miniz.h"
#include "object_ids.hpp"

namespace tooie::kazooie {
namespace {

// The layout's records, as in kazooie_layout.cpp.
constexpr uint8_t kObject = 6; // category
constexpr uint32_t kRecordSize = 20;
constexpr uint8_t kRecordsTag = 0x0A;
constexpr uint8_t kPropsTag = 0x08;
constexpr uint8_t kEndTag = 0x01;
constexpr uint32_t kFirstNumber = 1000; // Tooie's own stop far below
constexpr uint32_t kMostNumbers = 2048;
constexpr uint8_t kModelProp = 2;       // flags of a prop

// Kazooie's objects that come over. Not its doors, nor the sign by the bridge, which
// moves parts of Kazooie's own map.
constexpr uint16_t kPoles[] = {0x26, 0x27, 0x28}; // to climb the trees by
constexpr uint16_t kEnemies[] = {0x16E, 0x16F,         // Quarries and who counts them
                                 0x36D, 0x36E, 0x36F}; // Colliwobble, Bawl, Topper
constexpr uint16_t kLessons[] = {0x12B,         // Bottles, who makes his own molehill
                                 0x167, 0x3B9}; // his lessons in attacking and jumping

// The extra life in the cave behind the waterfall. Tooie still has the cave, but
// nothing in it. The other one is on the roof of Banjo's house, which is a ruin.
constexpr int kCaveX = -7108;
constexpr int kCaveZ = -3079;
constexpr int kCaveSize = 300;

struct Move {
    int16_t x, z, radius; // in Kazooie's
    int16_t by[3];
};
constexpr Move kMoves[] = {
    // The tree by the bridge would stand in the other hole. Now it is behind it.
    {966, 1807, 100, {0, 0, 293}},
    // The honeycomb on the stump, which Tooie has a little further back.
    {-1400, 4824, 20, {100, 1, -124}},
    // The ground is higher or lower there: a Colliwobble and three Quarries.
    {-2395, -1795, 20, {0, 16, 0}},
    {3594, -3473, 20, {0, 4, 0}},
    {3948, -1785, 20, {0, 46, 0}},
    {4223, -2699, 20, {0, -34, 0}},
    // Bottles, by lesson. The first would come up under his own dead body. At each of
    // the others Tooie has a molehill of its own, and he is in that.
    {3802, 5259, 20, {-352, 0, 0}},     // 1
    {2250, 2774, 20, {-1, 0, 1}},       // 2
    {-2336, 973, 20, {21, -2, 83}},     // 3
    {4675, 511, 20, {145, -1, -135}},   // 4
    {3271, -2673, 20, {3, 11, -1}},     // 5
    {-164, 3313, 20, {2, -10, -2}},     // 6
    {-1999, -2545, 20, {1, 3, -2}},     // 7
    {0, 0, 20, {0, 0, -149}},           // 8
    {4068, 1542, 20, {0, -20, 0}},      // what the attack lesson brings out
};

// The still camera of each of those lessons, and where Bottles is in Kazooie.
struct LessonView {
    uint32_t camera;
    int16_t bottles[3];
};
constexpr LessonView kLessonViews[] = {
    {1, {3802, -500, 5259}},   {0x12, {3802, -500, 5259}},
    {3, {2250, -34, 2774}},    {5, {-2336, 302, 973}},   {6, {4675, 400, 511}},
    {8, {3271, -110, -2673}},  {4, {-164, -190, 3313}},  {7, {-1999, 342, -2545}},
    {0x11, {0, 1800, 0}},
};

uint32_t g_joined_map = 0; // 0 until there is one

uint32_t be32(std::span<const uint8_t> b, size_t off) {
    return uint32_t{b[off]} << 24 | uint32_t{b[off + 1]} << 16 |
           uint32_t{b[off + 2]} << 8 | b[off + 3];
}

void put(std::vector<uint8_t>& out, uint32_t value, int bytes) {
    while (bytes--) out.push_back(static_cast<uint8_t>(value >> (bytes * 8)));
}

// Tooie's own layouts are encrypted, each with what the cartridge's security chip
// answers to a question made from the map's number (gldbDll).
std::array<uint8_t, 14> layout_key(uint32_t map) {
    constexpr int kNibbles = 30;
    std::array<char, kNibbles> question{};
    std::array<char, kNibbles + 2> answer{};
    for (uint32_t i = 0; i < 7; i++) {
        const uint32_t byte = (map >> (i * 2) | map << (16 - i * 2)) & 0xFF;
        question[i * 4] = static_cast<char>(byte >> 4);
        question[i * 4 + 1] = static_cast<char>(byte & 0xF);
    }
    n64_cic_nus_6105(question.data(), answer.data(), kNibbles);
    std::array<uint8_t, 14> key{};
    for (size_t i = 0; i < key.size(); i++) {
        key[i] = static_cast<uint8_t>(answer[i * 2] << 4 | (answer[i * 2 + 1] & 0xF));
    }
    return key;
}

std::vector<uint8_t> open_layout(std::span<const uint8_t> asset, uint32_t map) {
    if (asset.size() < 3) return {};
    std::vector<uint8_t> data(asset.begin(), asset.end());
    const std::array<uint8_t, 14> key = layout_key(map);
    for (size_t i = 0; i < data.size(); i++) data[i] ^= key[i % key.size()];
    const size_t room = (size_t{data[0]} << 8 | data[1]) * 16;
    std::vector<uint8_t> out(room);
    mz_stream stream{};
    if (mz_inflateInit2(&stream, -MAX_WBITS) != MZ_OK) return {};
    stream.next_in = data.data() + 2;
    stream.avail_in = static_cast<mz_uint32>(data.size() - 2);
    stream.next_out = out.data();
    stream.avail_out = static_cast<mz_uint32>(out.size());
    const int status = mz_inflate(&stream, MZ_FINISH);
    out.resize(stream.total_out);
    mz_inflateEnd(&stream);
    if (status != MZ_STREAM_END) return {};
    return out;
}

// Where the list of records starts: at its tag, before the count. What follows
// the list has to be the end of that part, so a chance match is never taken.
size_t find_records(std::span<const uint8_t> layout) {
    for (size_t at = 0; at + 7 < layout.size(); at++) {
        if (layout[at] != 7 || layout[at + 1] != kRecordsTag) continue;
        const uint32_t count = be32(layout, at + 2);
        if (count == 0 || count >= kFirstNumber) continue;
        const size_t end = at + 6 + size_t{count} * kRecordSize;
        if (end + 1 < layout.size() && layout[end] == kEndTag && layout[end + 1] == 4) {
            return at + 1;
        }
    }
    return 0;
}

bool in_cave(const Record& record) {
    return std::abs(record.position[0] - kCaveX) < kCaveSize &&
           std::abs(record.position[2] - kCaveZ) < kCaveSize;
}

int16_t prop_axis(const Prop& prop, size_t axis) {
    return static_cast<int16_t>(prop[4 + axis * 2] << 8 | prop[5 + axis * 2]);
}

} // namespace

void to_tooies_mountain(int16_t position[3]) {
    if (honeycomb_tree_in_tooie(position)) return;
    for (const Move& move : kMoves) {
        if (std::abs(position[0] - move.x) > move.radius ||
            std::abs(position[2] - move.z) > move.radius) {
            continue;
        }
        for (int axis = 0; axis < 3; axis++) position[axis] += move.by[axis];
        return;
    }
}

void move_lesson_view(uint32_t camera, float position[3]) {
    for (const LessonView& view : kLessonViews) {
        if (view.camera != camera) continue;
        int16_t moved[3] = {view.bottles[0], view.bottles[1], view.bottles[2]};
        to_tooies_mountain(moved);
        for (int axis = 0; axis < 3; axis++) {
            position[axis] += static_cast<float>(moved[axis] - view.bottles[axis]);
        }
        return;
    }
}

std::vector<uint8_t> join_mountains(std::span<const uint8_t> tooie,
                                    std::span<const uint8_t> kazooie) {
    std::vector<Record> records;
    std::vector<Prop> props;
    std::vector<RawRecord> places;
    if (kazooie.empty() || !read_layout(kazooie, records, nullptr, &props, &places)) {
        return {};
    }
    move_honeycomb_tree(records, &props);
    const std::vector<uint8_t> layout = open_layout(tooie, kTooiesMountain);
    const size_t list = find_records(layout);
    if (list == 0) {
        std::fprintf(stderr, "[mountain] Tooie's layout not understood\n");
        return {};
    }

    std::vector<Record> guests;
    int enemies = 0;
    int lessons = 0;
    for (Record& record : records) {
        if (record.category == kObject) to_tooies_mountain(record.position);
        if (record.category != kObject) continue;
        const bool enemy = std::ranges::find(kEnemies, record.id) != std::end(kEnemies);
        const bool lesson = std::ranges::find(kLessons, record.id) != std::end(kLessons);
        const bool pole = std::ranges::find(kPoles, record.id) != std::end(kPoles);
        const bool life = record.id == kExtraLifeId && in_cave(record);
        if (!enemy && !lesson && !life && !(pole && piece_on("scenery"))) continue;
        Record guest = record;
        guest.id = layout_actor_id(record.id);
        if (guest.id == 0) continue; // switched off
        enemies += enemy;
        lessons += lesson;
        guests.push_back(guest);
    }
    add_bridge(guests);
    enemy_records(kMountainGuests, records, std::move(places));
    // Its models are the trees. The rest is grass and flowers, and Tooie has its own.
    std::erase_if(props, [](const Prop& prop) { return (prop[11] & kModelProp) == 0; });
    if (!piece_on("scenery")) props.clear();
    for (Prop& prop : props) {
        int16_t position[3] = {prop_axis(prop, 0), prop_axis(prop, 1), prop_axis(prop, 2)};
        to_tooies_mountain(position);
        for (size_t axis = 0; axis < 3; axis++) {
            prop[4 + axis * 2] = static_cast<uint8_t>(position[axis] >> 8);
            prop[5 + axis * 2] = static_cast<uint8_t>(position[axis]);
        }
    }

    const uint32_t count = be32(layout, list + 1);
    const size_t end = list + 5 + size_t{count} * kRecordSize;
    std::vector<uint8_t> out(layout.begin(), layout.begin() + list + 1);
    put(out, count + static_cast<uint32_t>(guests.size()), 4);
    out.insert(out.end(), layout.begin() + list + 5, layout.begin() + end);
    uint32_t number = kFirstNumber;
    for (const Record& record : guests) {
        if (number >= kMostNumbers) return {};
        for (const int16_t value : record.position) put(out, static_cast<uint16_t>(value), 2);
        put(out, uint32_t{record.radius} << 7 | uint32_t{record.category} << 1, 2);
        put(out, record.id, 2);
        put(out, 0, 2);
        put(out, uint32_t{record.yaw} << 23 | record.value, 4);
        put(out, number++ << 21 | record.flags, 4);
    }
    if (!props.empty()) {
        put(out, kPropsTag, 1);
        put(out, static_cast<uint32_t>(props.size()), 4);
        for (const Prop& prop : props) out.insert(out.end(), prop.begin(), prop.end());
    }
    out.insert(out.end(), layout.begin() + end, layout.end());
    while (out.size() % 16 != 0) out.push_back(0);
    std::fprintf(stderr, "[mountain] Tooie's %u records, %d enemies, %d lessons, %zu poles and lives, %zu trees\n",
                 count, enemies, lessons, guests.size() - enemies - lessons, props.size());
    return out;
}

void use_joined_mountain(uint32_t map) { g_joined_map = map; }
uint32_t joined_mountain() { return g_joined_map; }

bool in_joined_mountain(uint8_t* rdram) {
    constexpr uint32_t kCurrentMap = 0x80132DC2;
    return g_joined_map != 0 &&
           MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap))) == kTooiesMountain;
}

} // namespace tooie::kazooie
