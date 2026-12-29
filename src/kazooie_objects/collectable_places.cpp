#include "collectable_places.hpp"

#include <cstdlib>

#include "../kazooie_layout.hpp"
#include "../kazooie_notes.hpp"
#include "honeycomb_tree.hpp"

// Follows func_80307164 (src/core2/gccube.c), and the functions that call it in
// ch/jiggy.c, ch/mumbotoken.c and code_42CB0.c, in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint8_t kZone = 0xA; // category

struct Range {
    uint32_t first; // zone id of number 1
    uint32_t count;
};
constexpr Range range_of(Collectable kind) {
    switch (kind) {
        case Collectable::Jiggy: return {0, 100};
        case Collectable::Honeycomb: return {100, 24};
        case Collectable::Token: return {200, 115};
    }
    return {0, 0};
}

constexpr uint32_t kSpiralMountain = 1;
constexpr uint32_t kMumbosMountain = 2;
constexpr float kAboveJuju = 2500.0F;

} // namespace

bool CollectablePlaces::add_map(uint32_t map, std::span<const uint8_t> layout) {
    std::vector<Record> records;
    if (!read_layout(layout, records)) return false;
    if (map == kSpiralMountain) move_honeycomb_tree(records);
    if (maps_.size() <= map) maps_.resize(map + 1);
    std::vector<Zone>& zones = maps_[map];
    zones.clear();
    for (const Record& record : records) {
        if (record.category != kZone) continue;
        zones.push_back({{record.position[0], record.position[1],
                          record.position[2]},
                         record.radius,
                         record.id});
    }
    return true;
}

uint32_t CollectablePlaces::number(Collectable kind, uint32_t map, float x,
                                   float y, float z) const {
    // Kazooie makes the same exception: one zone covers both of these.
    if (kind == Collectable::Honeycomb && map == kMumbosMountain) {
        return y > kAboveJuju ? 2 : 1;
    }
    if (map >= maps_.size()) return 0;
    const Range range = range_of(kind);
    uint32_t found = 0;
    int64_t nearest = 0;
    for (const Zone& zone : maps_[map]) {
        if (zone.id < range.first || zone.id >= range.first + range.count) continue;
        const int64_t dx = static_cast<int32_t>(x) - zone.centre[0];
        const int64_t dy = static_cast<int32_t>(y) - zone.centre[1];
        const int64_t dz = static_cast<int32_t>(z) - zone.centre[2];
        const int64_t radius = zone.radius;
        if (dx * dx + dz * dz >= radius * radius) continue;
        // Kazooie takes the first. In Click Clock Wood that gives the token at
        // the top of the tree the number of the one below it, and one of the
        // world's 25 can never be found. The heights tell them apart.
        if (found != 0 && std::abs(dy) >= nearest) continue;
        nearest = std::abs(dy);
        found = zone.id - range.first + 1;
    }
    return found;
}

uint32_t CollectablePlaces::level(Collectable kind, uint32_t number) const {
    const Range range = range_of(kind);
    if (number == 0 || number > range.count) return 0;
    if (kind == Collectable::Honeycomb && number <= 2) {
        return level_of_map(kMumbosMountain); // as in number()
    }
    for (uint32_t map = 0; map < maps_.size(); map++) {
        for (const Zone& zone : maps_[map]) {
            if (zone.id == range.first + number - 1) return level_of_map(map);
        }
    }
    return 0;
}

CollectablePlaces& collectable_places() {
    static CollectablePlaces places;
    return places;
}

} // namespace tooie::kazooie
