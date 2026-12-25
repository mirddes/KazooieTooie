#include "kazooie_notes.hpp"

#include <algorithm>
#include <span>

namespace tooie::kazooie {
namespace {

constexpr uint8_t kLevelOfMap[kMapCount] = {
    0, 11, 1, 0, 0, 2, 2, 2, 0, 0, 2, 3, 1, 4, 1, 0,
    4, 4, 7, 7, 7, 7, 7, 0, 0, 0, 7, 10, 10, 10, 13, 13,
    13, 3, 3, 3, 10, 10, 10, 5, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 9, 0, 0, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    8, 5, 0, 8, 8, 8, 8, 4, 5, 0, 8, 8, 8, 8, 0, 0,
    0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 8, 8, 8, 0, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 0, 6, 6, 6, 6, 6, 6, 6, 13, 13, 13, 13, 5,
    6, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 9, 11, 10, 6, 2,
    12, 11, 7, 6, 13, 13, 13, 13, 13, 13,
};

// The nine worlds in Kazooie's level order. Levels 6 (the lair), 0xB (Spiral
// Mountain), 0xC (the last battle) and 0xD (cutscenes) have no notes.
constexpr uint8_t kWorldLevels[kWorldCount] = {1, 2, 3, 4, 5, 7, 8, 9, 0xA};

// Smashing the right hut drops the last five notes of worlds 0 and 3
// (BUNDLE_0_MM_HUT_MUSIC_NOTE, BUNDLE_B_BGS_HUT_MUSIC_NOTE); no map lists them.
constexpr uint32_t kPlacedNotes[kWorldCount] = {95,  100, 100, 95, 100,
                                                100, 100, 100, 100};

constexpr uint32_t kFirstSprite = 0x572;
constexpr uint32_t kNoteSprite = 0x6D6;
constexpr size_t kPropSize = 12;
constexpr size_t kNodeSize = 20;

class Reader {
public:
    explicit Reader(std::span<const uint8_t> data) : data_(data) {}

    bool failed() const { return failed_; }
    void fail() { failed_ = true; }

    bool take_if(uint8_t tag) {
        if (failed_ || at_ >= data_.size() || data_[at_] != tag) return false;
        at_++;
        return true;
    }

    std::span<const uint8_t> take(size_t count) {
        if (failed_ || data_.size() - at_ < count) {
            failed_ = true;
            return {};
        }
        const auto taken = data_.subspan(at_, count);
        at_ += count;
        return taken;
    }

    uint8_t byte() {
        const auto taken = take(1);
        return taken.empty() ? 0 : taken[0];
    }

    int32_t word() {
        const auto b = take(4);
        if (b.empty()) return 0;
        return static_cast<int32_t>(uint32_t{b[0]} << 24 | uint32_t{b[1]} << 16 |
                                    uint32_t{b[2]} << 8 | b[3]);
    }

private:
    std::span<const uint8_t> data_;
    size_t at_ = 0;
    bool failed_ = false;
};

int16_t half(std::span<const uint8_t> b, size_t at) {
    return static_cast<int16_t>(b[at] << 8 | b[at + 1]);
}

// Follows code7AF80_initCubeFromFile in Kazooie's code_A5BC0.c.
void read_cube(Reader& in, uint8_t map, std::vector<NotePlace>& notes) {
    if (in.take_if(0x0A)) {
        const size_t count = in.byte();
        if (in.take_if(0x0B)) in.take(count * kNodeSize);
    } else if (in.take_if(0x06)) {
        const size_t count = in.byte();
        if (in.take_if(0x07)) in.take(count * kNodeSize);
    }
    if (!in.take_if(0x08)) return;
    const size_t count = in.byte();
    if (!in.take_if(0x09)) return;
    const auto props = in.take(count * kPropSize);
    for (size_t at = 0; at < props.size(); at += kPropSize) {
        const auto prop = props.subspan(at, kPropSize);
        if (prop[11] & 3) continue; // an object or a model, not a sprite
        const uint32_t sprite =
            (static_cast<uint16_t>(half(prop, 0)) >> 4) + kFirstSprite;
        if (sprite != kNoteSprite) continue;
        notes.push_back({map, {half(prop, 4), half(prop, 6), half(prop, 8)}});
    }
}

// The objects are the first section that holds anything; nothing after them
// can hold a note.
bool read_notes(std::span<const uint8_t> layout, uint8_t map,
                std::vector<NotePlace>& notes) {
    Reader in(layout);
    while (in.take_if(0x02)) {}
    if (!in.take_if(0x01)) return !in.failed();
    in.take_if(0x01); // the grid has its own tag, the same as the section's
    int32_t low[3], high[3];
    for (int32_t& v : low) v = in.word();
    for (int32_t& v : high) v = in.word();
    int64_t cubes = 1;
    for (int axis = 0; axis < 3; axis++) {
        const int64_t width = int64_t{high[axis]} - low[axis] + 1;
        if (width < 1 || width > 0x1000) return false;
        cubes *= width;
    }
    for (int64_t cube = 0; cube < cubes && !in.failed(); cube++) {
        while (!in.failed() && !in.take_if(0x01)) {
            if (in.take_if(0x00)) {
                in.take(24);
            } else if (in.take_if(0x02)) {
                in.take(12);
            } else if (in.take_if(0x03)) {
                read_cube(in, map, notes);
            } else {
                in.fail();
            }
        }
    }
    return !in.failed() && in.take_if(0x00);
}

} // namespace

uint8_t level_of_map(uint32_t map) {
    return map < kMapCount ? kLevelOfMap[map] : 0;
}

int world_of_level(uint32_t level) {
    for (uint32_t world = 0; world < kWorldCount; world++) {
        if (kWorldLevels[world] == level) return static_cast<int>(world);
    }
    return -1;
}

bool NoteTable::build(
    const std::function<std::vector<uint8_t>(uint32_t map)>& read_layout,
    std::string& error) {
    notes_.clear();
    std::vector<NotePlace> all;
    for (uint32_t world = 0; world < kWorldCount; world++) {
        const size_t before = all.size();
        for (uint32_t map = 1; map < kMapCount; map++) {
            if (kLevelOfMap[map] != kWorldLevels[world]) continue;
            const std::vector<uint8_t> layout = read_layout(map);
            if (layout.empty()) continue;
            if (!read_notes(layout, static_cast<uint8_t>(map), all)) {
                error = "cannot read the layout of map " + std::to_string(map);
                return false;
            }
        }
        const size_t found = all.size() - before;
        if (found != kPlacedNotes[world]) {
            error = "world " + std::to_string(world) + " has " +
                    std::to_string(found) + " notes, not " +
                    std::to_string(kPlacedNotes[world]);
            return false;
        }
        all.resize(before + kNotesPerWorld); // map 0: dropped, not placed
    }
    notes_ = std::move(all);
    return true;
}

int NoteTable::dropped(uint32_t world, uint32_t index) {
    if (world >= kWorldCount || kPlacedNotes[world] + index >= kNotesPerWorld) {
        return -1;
    }
    return static_cast<int>(world * kNotesPerWorld + kPlacedNotes[world] +
                            index);
}

int NoteTable::find(uint32_t map, int x, int y, int z) const {
    if (map == 0) return -1;
    const auto found =
        std::find_if(notes_.begin(), notes_.end(), [&](const NotePlace& n) {
            return n.map == map && n.position[0] == x && n.position[1] == y &&
                   n.position[2] == z;
        });
    return found == notes_.end() ? -1 : static_cast<int>(found - notes_.begin());
}

} // namespace tooie::kazooie
