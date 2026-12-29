#include "kazooie_layout.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <map>

#include "kazooie_actors.hpp"
#include "kazooie_models.hpp"

// Builds Tooie map layouts from Kazooie's. The door list below was taken from
// the Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0):
// sWarpFunctions in src/core2/code_AD110.c, with the map and entrance that each
// of its functions names in src/core2/code_956B0.c.
namespace tooie::kazooie {
namespace {

struct Door {
    uint8_t map;
    uint8_t entrance;
};
// Doors that Kazooie only opens at a certain point, or for a certain
// transformation, are always open for now.
constexpr Door kDoors[] = {
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x1A, 0x02}, {0x12, 0x02}, {0x00, 0x00}, {0x00, 0x00}, {0x47, 0x01},
    {0x0D, 0x06}, {0x07, 0x0A}, {0x07, 0x04}, {0x0B, 0x05}, {0x0D, 0x02},
    {0x12, 0x08}, {0x1B, 0x14}, {0x31, 0x10}, {0x65, 0x01}, {0x66, 0x01},
    {0x67, 0x01}, {0x68, 0x01}, {0x0E, 0x01}, {0x02, 0x01}, {0x0C, 0x02},
    {0x02, 0x02}, {0x0C, 0x01}, {0x02, 0x03}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x6B, 0x05},
    {0x71, 0x02}, {0x70, 0x02}, {0x70, 0x01}, {0x6B, 0x04}, {0x6B, 0x03},
    {0x6D, 0x01}, {0x62, 0x01}, {0x63, 0x01}, {0x64, 0x01}, {0x46, 0x06},
    {0x45, 0x06}, {0x46, 0x05}, {0x0B, 0x03}, {0x0B, 0x04}, {0x0B, 0x01},
    {0x0B, 0x02}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x77, 0x03}, {0x77, 0x04}, {0x6B, 0x02}, {0x6C, 0x01},
    {0x6A, 0x02}, {0x6B, 0x01}, {0x71, 0x01}, {0x6A, 0x01}, {0x48, 0x01},
    {0x41, 0x01}, {0x53, 0x01}, {0x27, 0x07}, {0x27, 0x08}, {0x27, 0x09},
    {0x11, 0x01}, {0x06, 0x01}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x69, 0x03}, {0x69, 0x02}, {0x00, 0x00}, {0x6E, 0x03}, {0x6E, 0x02},
    {0x6F, 0x01}, {0x69, 0x01}, {0x6E, 0x01}, {0x43, 0x08}, {0x44, 0x08},
    {0x45, 0x08}, {0x46, 0x08}, {0x13, 0x01}, {0x14, 0x01}, {0x15, 0x02},
    {0x15, 0x06}, {0x16, 0x07}, {0x12, 0x03}, {0x12, 0x04}, {0x12, 0x05},
    {0x12, 0x06}, {0x11, 0x01}, {0x10, 0x03}, {0x10, 0x04}, {0x0D, 0x03},
    {0x0D, 0x04}, {0x0D, 0x05}, {0x0A, 0x01}, {0x07, 0x0F}, {0x07, 0x0E},
    {0x05, 0x05}, {0x05, 0x06}, {0x07, 0x0C}, {0x07, 0x08}, {0x07, 0x03},
    {0x27, 0x01}, {0x90, 0x01}, {0x07, 0x06}, {0x07, 0x07}, {0x93, 0x05},
    {0x8E, 0x05}, {0x26, 0x01}, {0x26, 0x02}, {0x25, 0x01}, {0x24, 0x01},
    {0x00, 0x00}, {0x2B, 0x01}, {0x2F, 0x01}, {0x2F, 0x02}, {0x1D, 0x01},
    {0x2A, 0x01}, {0x28, 0x01}, {0x29, 0x01}, {0x2E, 0x01}, {0x2D, 0x01},
    {0x2C, 0x01}, {0x1B, 0x01}, {0x1B, 0x02}, {0x1B, 0x03}, {0x1B, 0x04},
    {0x1B, 0x05}, {0x1B, 0x06}, {0x1B, 0x07}, {0x1B, 0x08}, {0x1B, 0x09},
    {0x1B, 0x0A}, {0x1B, 0x0B}, {0x1B, 0x0C}, {0x1B, 0x0D}, {0x1B, 0x0E},
    {0x1B, 0x0F}, {0x1B, 0x10}, {0x1B, 0x11}, {0x1B, 0x12}, {0x30, 0x01},
    {0x22, 0x03}, {0x22, 0x01}, {0x22, 0x02}, {0x23, 0x01}, {0x02, 0x05},
    {0x3F, 0x01}, {0x39, 0x01}, {0x34, 0x04}, {0x3C, 0x01}, {0x3D, 0x01},
    {0x3B, 0x01}, {0x34, 0x01}, {0x35, 0x02}, {0x36, 0x01}, {0x37, 0x01},
    {0x3E, 0x01}, {0x38, 0x01}, {0x31, 0x01}, {0x31, 0x02}, {0x31, 0x03},
    {0x31, 0x04}, {0x31, 0x05}, {0x31, 0x06}, {0x31, 0x07}, {0x31, 0x08},
    {0x31, 0x09}, {0x31, 0x0A}, {0x31, 0x0B}, {0x31, 0x0C}, {0x3A, 0x01},
    {0x35, 0x01}, {0x31, 0x0D}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x40, 0x01},
    {0x40, 0x02}, {0x40, 0x03}, {0x40, 0x04}, {0x46, 0x01}, {0x43, 0x01},
    {0x44, 0x01}, {0x45, 0x01}, {0x12, 0x07}, {0x43, 0x09}, {0x44, 0x09},
    {0x45, 0x09}, {0x46, 0x09}, {0x4A, 0x01}, {0x4B, 0x01}, {0x4C, 0x01},
    {0x4D, 0x01}, {0x5E, 0x01}, {0x5F, 0x01}, {0x60, 0x01}, {0x00, 0x00},
    {0x43, 0x07}, {0x44, 0x07}, {0x45, 0x07}, {0x46, 0x07}, {0x6F, 0x03},
    {0x6F, 0x04}, {0x74, 0x01}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x07, 0x01},
    {0x77, 0x02}, {0x72, 0x02}, {0x27, 0x06}, {0x7F, 0x01}, {0x7A, 0x01},
    {0x75, 0x03}, {0x71, 0x03}, {0x72, 0x01}, {0x75, 0x01}, {0x74, 0x02},
    {0x6F, 0x05}, {0x76, 0x01}, {0x76, 0x02}, {0x76, 0x03}, {0x76, 0x04},
    {0x77, 0x01}, {0x79, 0x01}, {0x79, 0x02}, {0x6F, 0x02}, {0x5B, 0x01},
    {0x5A, 0x02}, {0x5C, 0x02}, {0x43, 0x06}, {0x44, 0x06}, {0x45, 0x05},
    {0x78, 0x01}, {0x78, 0x02}, {0x71, 0x04}, {0x79, 0x03}, {0x80, 0x01},
    {0x8C, 0x01}, {0x01, 0x12}, {0x69, 0x12}, {0x01, 0x13}, {0x31, 0x13},
    {0x8B, 0x04}, {0x25, 0x04}, {0x1B, 0x13}, {0x2C, 0x04}, {0x8D, 0x04},
    {0x40, 0x07}, {0x5E, 0x02}, {0x5F, 0x02}, {0x60, 0x02}, {0x61, 0x02},
    {0x43, 0x04}, {0x44, 0x04}, {0x45, 0x04}, {0x46, 0x04}, {0x92, 0x05},
    {0x12, 0x0A}, {0x69, 0x12}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
    {0x00, 0x00},
};

struct Entrance {
    uint16_t actor;
    uint8_t number;
};
// The object that marks each entrance. Tooie uses 0x2A and up for the spots
// beside its doors, so Kazooie's highest numbers move down to 0x1A and up.
constexpr Entrance kEntrances[] = {
    {0x001, 0x01}, {0x002, 0x02}, {0x015, 0x03}, {0x076, 0x04}, {0x077, 0x05},
    {0x078, 0x06}, {0x079, 0x07}, {0x07A, 0x08}, {0x07B, 0x09}, {0x07C, 0x0A},
    {0x07D, 0x0B}, {0x07E, 0x0C}, {0x07F, 0x0D}, {0x075, 0x0E}, {0x074, 0x0F},
    {0x073, 0x10}, {0x072, 0x11}, {0x103, 0x12}, {0x104, 0x13}, {0x105, 0x14},
    {0x106, 0x15}, {0x107, 0x16}, {0x158, 0x17}, {0x15A, 0x18}, {0x15C, 0x19},
    {0x1CD, 0x1A}, {0x1CE, 0x1B}, {0x1CF, 0x1C}, {0x1D0, 0x1D}, {0x1D1, 0x1E},
    {0x1D2, 0x1F}, {0x1D3, 0x20}, {0x1D4, 0x21}, {0x379, 0x22},
};

constexpr uint32_t kRecordSize = 20;
constexpr uint32_t kPropSize = sizeof(Prop);
constexpr uint8_t kObjectProp = 1; // flags of a prop
constexpr uint8_t kModelProp = 2;
constexpr uint32_t kNoteSprite = 0x6D6; // music_note.cpp makes these
// Many of Kazooie's pads are scenery that its player knows by the model
// (ba/marker.c). Tooie's player only knows Tooie's pads, so each becomes the
// Kazooie object that pads.cpp has one of those for.
struct Pad {
    uint32_t model;
    uint16_t object;
};
constexpr Pad kPads[] = {{0x2DD, 0x00B}, {0x2E8, 0x0E4}}; // spring and flight
constexpr uint16_t kPadRadius = 50;
constexpr size_t kLightSize = 36;
constexpr uint32_t kKazooieWarp = 3; // category
constexpr uint32_t kObject = 6;      // category, the same in both games
constexpr uint32_t kTooieWarp = 5;   // category
constexpr uint32_t kTooieMapBias = 0xA0;
constexpr uint32_t kCameraRegion = 9; // category, the same in both games

// Camera types, the same in both games.
constexpr uint8_t kNoCamera = 0;     // has no fields and no end
constexpr uint8_t kFixedCamera = 1;  // stays put and turns to follow Banjo
constexpr uint8_t kStillCamera = 2;  // stays put; only scripts use it
constexpr uint8_t kRailCamera = 3;   // follows at a distance towards a point
constexpr uint8_t kZoomCamera = 4;   // the normal camera, with other distances
constexpr uint32_t kMostCameras = 0x46; // as in Kazooie

constexpr uint8_t kLobbyMap = 0x69;
constexpr uint8_t kSpiralMountainMap = 0x01;
// Tooie's door from Spiral Mountain uses entrance 1 of the lair, so the lobby's
// own entrance 1 gets the first number that is free in both games.
constexpr uint8_t kLobbyEntrance1 = 0x23;

// What the lobby keeps from the layout of Tooie's lair.
constexpr Record kTooieLair[] = {
    // Cheato, in the corner between the green and the red wall and out of the way.
    // He is 358 from both, half of what he was from the nearest at (600, 0, -17).
    {{615, 0, 503}, 50, 6, 0x135, 231, 100, 0x198},
    {{0, 0, 1028}, 50, 6, 0x001, 180, 100, 0x100},   // entrance 1
    {{0, 0, 1202}, 50, 6, 0x053, 180, 100, 0x100},   // and its two door spots
    {{0, 118, 1701}, 50, 6, 0x02A, 180, 100, 0x100},
    {{1, -6, 1748}, 50, 6, 0x24E, 0, 37, 0x103},     // camera for leaving
    {{0, 56, 1838}, 233, 5, 0x00F, 0, 2, 0x100},     // to Spiral Mountain
    {{-200, 0, -765}, 51, 6, 0x4A6, 0, 100, 0x100},  // feathers that were in the
    {{0, 0, -765}, 51, 6, 0x4A6, 0, 100, 0x100},     // broken painting, now on
    {{200, 0, -765}, 51, 6, 0x4A6, 0, 100, 0x101},   // the floor before it
};

// A reader that remembers if it ever ran past the end.
struct Reader {
    std::span<const uint8_t> data;
    size_t at = 0;
    bool ok = true;

    bool next_is(uint8_t tag) {
        if (at >= data.size()) {
            ok = false;
            return false;
        }
        if (data[at] != tag) return false;
        at++;
        return true;
    }
    uint32_t number(size_t bytes) {
        if (data.size() - at < bytes) {
            ok = false;
            at = data.size();
            return 0;
        }
        uint32_t value = 0;
        while (bytes--) value = (value << 8) | data[at++];
        return value;
    }
    std::span<const uint8_t> take(size_t bytes) {
        if (data.size() - at < bytes) {
            ok = false;
            at = data.size();
            return {};
        }
        at += bytes;
        return data.subspan(at - bytes, bytes);
    }
};

void put(std::vector<uint8_t>& out, uint32_t value, int bytes) {
    while (bytes--) out.push_back(static_cast<uint8_t>(value >> (bytes * 8)));
}

// Copies `floats` numbers from a Kazooie camera to a field of a Tooie one.
void copy_field(Reader& in, std::vector<uint8_t>& out, uint8_t tag, int floats) {
    put(out, tag, 1);
    for (int i = 0; i < floats; i++) put(out, in.number(4), 4);
}

// Reads one camera's fields up to the 00 that ends them. Kazooie numbers the
// fields of each type from 1 (src/core2/code_336F0.c, code_33AB0.c,
// code_33310.c and code_33250.c in the Banjo-Kazooie decompilation), and Tooie
// has one set of numbers for all types.
bool read_camera(Reader& in, Camera& camera) {
    float position[3] = {};
    std::vector<uint8_t>& out = camera.fields;
    const bool follows = camera.type == kFixedCamera || camera.type == kRailCamera;
    if (!follows && camera.type != kStillCamera && camera.type != kZoomCamera) {
        return false;
    }
    while (!in.next_is(0x00)) {
        if (!in.ok) return false;
        if (camera.type == kZoomCamera) {
            if (!in.next_is(0x01)) return false;
            copy_field(in, out, 0x0F, 1); // which distances
        } else if (in.next_is(0x01)) {
            put(out, 0x03, 1);
            for (float& value : position) {
                const uint32_t bits = in.number(4);
                value = std::bit_cast<float>(bits);
                put(out, bits, 4);
            }
        } else if (camera.type == kStillCamera) {
            if (!in.next_is(0x02)) return false;
            copy_field(in, out, 0x04, 3); // angles
        } else if (in.next_is(0x02)) {
            copy_field(in, out, 0x06, 2); // speeds along and up
        } else if (in.next_is(0x03)) {
            copy_field(in, out, 0x07, 2); // turning speed
        } else if (in.next_is(0x04)) {
            // Kazooie keeps the point it looks at from the camera's position.
            put(out, 0x05, 1);
            for (const float value : position) {
                put(out, std::bit_cast<uint32_t>(
                             value + std::bit_cast<float>(in.number(4))), 4);
            }
        } else if (in.next_is(0x05)) {
            // Walls, fixed height and bee. Kazooie leaves old pointers in the rest
            // of the word, and Tooie has uses for more of its bits.
            put(out, 0x0D, 1);
            put(out, in.number(4) & 7, 4);
        } else if (camera.type == kRailCamera && in.next_is(0x06)) {
            copy_field(in, out, 0x0B, 1); // nearest
            copy_field(in, out, 0x0C, 1); // furthest
        } else {
            return false;
        }
    }
    return in.ok;
}

// The part after the cubes: 03, then for each camera 01, its number, 02, its
// type and its fields, and 00 after the last (src/core2/nc/cameranodelist.c).
bool read_cameras(Reader& in, std::vector<Camera>& cameras) {
    in.next_is(0x00); // the end of the cubes
    while (in.next_is(0x02)) {}
    if (!in.next_is(0x03)) return in.ok;
    while (!in.next_is(0x00)) {
        Camera camera{};
        if (!in.next_is(0x01)) return false;
        camera.id = static_cast<uint16_t>(in.number(2));
        if (!in.next_is(0x02)) return false;
        camera.type = static_cast<uint8_t>(in.number(1));
        if (camera.type == kNoCamera) continue; // a number not used
        if (camera.id >= kMostCameras || !read_camera(in, camera)) return false;
        cameras.push_back(std::move(camera));
    }
    return in.ok;
}

// Whether a piece of scenery is a pad, which is then added to the objects.
bool add_pad(std::span<const uint8_t> raw, std::vector<Record>& records) {
    if ((raw[11] & (kObjectProp | kModelProp)) != kModelProp) return false;
    const uint32_t model = kFirstPropModel + (uint32_t{raw[0]} << 4 | raw[1] >> 4);
    const auto pad = std::ranges::find(kPads, model, &Pad::model);
    if (pad == std::end(kPads)) return false;
    Record record{};
    for (size_t axis = 0; axis < 3; axis++) {
        record.position[axis] =
            static_cast<int16_t>(raw[4 + axis * 2] << 8 | raw[5 + axis * 2]);
    }
    record.radius = kPadRadius;
    record.category = kObject;
    record.id = pad->object;
    record.yaw = static_cast<uint16_t>(raw[2] * 2 % 360);
    record.value = raw[10];
    records.push_back(record);
    return true;
}

void add_prop(std::span<const uint8_t> raw, std::vector<Prop>& props) {
    Prop prop;
    std::copy_n(raw.begin(), prop.size(), prop.begin());
    if (prop[11] & kObjectProp) return;
    const bool is_model = (prop[11] & kModelProp) != 0;
    const uint32_t number = uint32_t{prop[0]} << 4 | prop[1] >> 4;
    const uint32_t asset = number + (is_model ? kFirstPropModel : kFirstPropSprite);
    if (number >= kKazooieProps || prop_asset(number, is_model) == 0) {
        std::fprintf(stderr, "[kazooie] no %s 0x%X for a piece of scenery\n",
                     is_model ? "model" : "sprite", asset);
        return;
    }
    if (!is_model && asset == kNoteSprite) return;
    prop[0] |= kKazooieProps >> 4;
    props.push_back(prop);
}

} // namespace

uint16_t prop_asset(uint32_t number, bool is_model) {
    return tooie_asset(static_cast<uint16_t>(
        number + (is_model ? kFirstPropModel : kFirstPropSprite)));
}

bool read_layout(std::span<const uint8_t> file, std::vector<Record>& records,
                 std::vector<Camera>* cameras, std::vector<Prop>* props,
                 std::vector<RawRecord>* places) {
    Reader in{file};
    if (!in.next_is(0x01) || !in.next_is(0x01)) return false;
    int32_t size[3];
    int32_t low[3];
    for (int32_t& value : low) value = static_cast<int32_t>(in.number(4));
    for (int axis = 0; axis < 3; axis++) {
        size[axis] = static_cast<int32_t>(in.number(4)) - low[axis] + 1;
        if (!in.ok || size[axis] < 1 || size[axis] > 256) return false;
    }
    const int32_t cubes = size[0] * size[1] * size[2];
    for (int32_t cube = 0; cube < cubes; cube++) {
        // Each cube runs until a 01.
        while (!in.next_is(0x01)) {
            if (!in.ok) return false;
            if (in.next_is(0x00)) {
                in.take(24);
                continue;
            }
            if (in.next_is(0x02)) {
                in.take(12);
                continue;
            }
            if (!in.next_is(0x03)) return false;
            if (in.next_is(0x0A)) {
                const uint32_t count = in.number(1);
                if (in.next_is(0x0B)) {
                    for (uint32_t i = 0; i < count; i++) {
                        const auto raw = in.take(kRecordSize);
                        if (!in.ok) return false;
                        if (places != nullptr) {
                            Reader words{raw};
                            RawRecord& place = places->emplace_back();
                            for (uint32_t& word : place) word = words.number(4);
                        }
                        Reader field{raw};
                        Record record{};
                        for (int16_t& value : record.position) {
                            value = static_cast<int16_t>(field.number(2));
                        }
                        const uint32_t kind = field.number(2);
                        record.radius = static_cast<uint16_t>(kind >> 7);
                        record.category = static_cast<uint8_t>((kind >> 1) & 0x3F);
                        record.id = static_cast<uint16_t>(field.number(2));
                        field.number(2);
                        const uint32_t turn = field.number(4);
                        record.yaw = static_cast<uint16_t>(turn >> 23);
                        record.value = turn & 0x7FFFFF;
                        // The last two bits of a region say if it is for
                        // walking, swimming, flying or all of them.
                        const uint32_t link = field.number(4);
                        record.last_word = link;
                        if (record.category == kCameraRegion) {
                            record.flags |= link & 3;
                        }
                        // Bit 0 marks a different kind of record, for camera
                        // and flight paths.
                        if ((kind & 1) == 0) records.push_back(record);
                    }
                }
            } else if (in.next_is(0x06)) {
                const uint32_t count = in.number(1);
                if (in.next_is(0x07)) in.take(count * kRecordSize);
            }
            if (in.next_is(0x08)) {
                const uint32_t count = in.number(1);
                if (in.next_is(0x09)) {
                    for (uint32_t i = 0; i < count; i++) {
                        const auto raw = in.take(kPropSize);
                        if (!in.ok) return false;
                        if (!add_pad(raw, records) && props != nullptr) {
                            add_prop(raw, *props);
                        }
                    }
                }
            }
        }
    }
    if (!in.ok) return false;
    if (cameras != nullptr && !read_cameras(in, *cameras)) {
        std::fprintf(stderr, "[kazooie] a layout's cameras were not understood\n");
        cameras->clear();
    }
    return true;
}

std::vector<Record> convert_records(const std::vector<Record>& kazooie,
                                    MapNumber map_number,
                                    const std::vector<Camera>& cameras) {
    std::vector<Record> out;
    for (Record record : kazooie) {
        if (record.category == kKazooieWarp) {
            if (record.id >= std::size(kDoors)) continue;
            const Door door = kDoors[record.id];
            const uint32_t map = door.map ? map_number(door.map) : 0;
            if (map == 0) continue;
            record.category = kTooieWarp;
            record.id = static_cast<uint16_t>(map - kTooieMapBias);
            record.yaw = 0;
            record.value = door.entrance;
            if (door.map == kLobbyMap && door.entrance == 1) {
                record.value = kLobbyEntrance1;
            }
            out.push_back(record);
        } else if (record.category == kCameraRegion) {
            // Kazooie does nothing in a region with a still camera.
            const bool used = std::any_of(
                cameras.begin(), cameras.end(), [&](const Camera& camera) {
                    return camera.id == record.id && camera.type != kStillCamera;
                });
            if (used) out.push_back(record);
        } else if (record.category == kObject) {
            const auto entrance =
                std::find_if(std::begin(kEntrances), std::end(kEntrances),
                             [&](const Entrance& e) { return e.actor == record.id; });
            if (entrance != std::end(kEntrances)) {
                record.id = entrance->number;
                record.radius = 50;
                record.value = 100;
            } else {
                // Objects keep Kazooie's radius: some store a number in it.
                record.id = layout_actor_id(record.id);
                if (record.id == 0) continue; // not ported yet
            }
            out.push_back(record);
        }
    }
    return out;
}

std::vector<Record> convert_lobby(const std::vector<Record>& kazooie,
                                  MapNumber map_number,
                                  const std::vector<Camera>& cameras) {
    std::vector<Record> out(std::begin(kTooieLair), std::end(kTooieLair));
    const uint32_t outside = map_number(kSpiralMountainMap) - kTooieMapBias;
    for (Record record : convert_records(kazooie, map_number, cameras)) {
        if (record.category == kTooieWarp && record.id == outside) continue;
        if (record.category == kObject && record.id == 1) {
            record.id = kLobbyEntrance1;
        }
        out.push_back(record);
    }
    return out;
}

// The last part of the file: 04, then the lights, 00, and 00 for the end. Each
// light is 01, 02 and a position, 03 and two radii, 04 and a colour
// (src/core2/gclights.c in the Banjo-Kazooie decompilation).
std::vector<uint8_t> read_lights(std::span<const uint8_t> file) {
    const auto is_light = [&](size_t at) {
        return at + kLightSize + 2 <= file.size() && file[at] == 1 &&
               file[at + 1] == 2 && file[at + 14] == 3 && file[at + 23] == 4;
    };
    for (size_t start = 0; start + 1 < file.size(); start++) {
        if (file[start] != 4 || !is_light(start + 1)) continue;
        size_t end = start + 1;
        while (is_light(end)) end += kLightSize;
        if (file[end] != 0 || file[end + 1] != 0) continue;
        return {file.begin() + start + 1, file.begin() + end};
    }
    return {};
}

// Only the cameras that a region turns on: most of Kazooie's are for scripts.
// By number, and each number once, as in all of Tooie's own layouts. Its loader
// has to move the others along to put one in the middle.
std::vector<Camera> cameras_in_use(const std::vector<Record>& records,
                                   const std::vector<Camera>& cameras) {
    std::map<uint32_t, Camera> by_number;
    for (const Camera& camera : cameras) {
        const bool used = std::any_of(
            records.begin(), records.end(), [&](const Record& record) {
                return record.category == kCameraRegion && record.id == camera.id;
            });
        if (used) by_number[camera.id] = camera;
    }
    std::vector<Camera> out;
    for (auto& [number, camera] : by_number) out.push_back(std::move(camera));
    return out;
}

std::vector<uint8_t> write_layout(const std::vector<Record>& records,
                                  const std::vector<uint8_t>& lights,
                                  const std::vector<Camera>& all_cameras,
                                  const std::vector<Prop>& props) {
    const std::vector<Camera> cameras = cameras_in_use(records, all_cameras);
    std::vector<uint8_t> out;
    put(out, 0x06, 1);
    if (!cameras.empty()) {
        uint32_t room = 0; // for the highest number
        for (const Camera& camera : cameras) room = std::max(room, camera.id + 1u);
        put(out, 0x14, 1);
        put(out, room, 4);
        for (const Camera& camera : cameras) {
            put(out, 0x01, 1);
            put(out, camera.id, 4);
            put(out, 0x02, 1);
            put(out, camera.type, 4);
            out.insert(out.end(), camera.fields.begin(), camera.fields.end());
            put(out, 0x00, 1);
        }
    }
    put(out, 0x00, 1);
    put(out, 0x07, 1);
    if (!records.empty()) {
        put(out, 0x0A, 1);
        put(out, static_cast<uint32_t>(records.size()), 4);
    }
    uint32_t link = 0; // the record's own number, from 1
    for (const Record& record : records) {
        for (const int16_t value : record.position) {
            put(out, static_cast<uint16_t>(value), 2);
        }
        put(out, (uint32_t{record.radius} << 7) | (uint32_t{record.category} << 1),
            2);
        put(out, record.id, 2);
        put(out, 0, 2);
        put(out, (uint32_t{record.yaw} << 23) | record.value, 4);
        link += 0x200000;
        put(out, link | record.flags, 4);
    }
    if (!props.empty()) {
        put(out, 0x08, 1);
        put(out, static_cast<uint32_t>(props.size()), 4);
        for (const Prop& prop : props) out.insert(out.end(), prop.begin(), prop.end());
    }
    put(out, 0x01, 1);
    // Everything in its own colours, and Kazooie's lights where it has any. Kazooie has
    // no light from the sky that makes the far side of a character darker, so all of
    // it is even here (block 5) and the sun (block 9) adds nothing.
    put(out, 0x04, 1);
    const size_t count = std::min<size_t>(lights.size() / kLightSize, 0xFF);
    if (count != 0) {
        put(out, 0x07, 1);
        put(out, static_cast<uint32_t>(count), 1);
        out.insert(out.end(), lights.begin(), lights.begin() + count * kLightSize);
    }
    for (const uint32_t block : {0x05u, 0x06u}) {
        put(out, block, 1);
        put(out, 0x04, 1);
        for (int i = 0; i < 3; i++) put(out, 0xFF, 4);
    }
    put(out, 0x09, 1);
    put(out, 0x02, 1);
    for (const uint32_t value : {0u, 0x3F800000u, 0u}) put(out, value, 4);
    put(out, 0x04, 1);
    for (int i = 0; i < 3; i++) put(out, 0, 4);
    put(out, 0x00, 1); // end of lighting
    put(out, 0x0500, 2);
    while (out.size() % 16 != 0) out.push_back(0);
    return out;
}

} // namespace tooie::kazooie
