#include "honeycomb_tree.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>

#include "object_ids.hpp"

namespace tooie::kazooie {
namespace {

constexpr int kOldX = -2752;
constexpr int kOldZ = 37;
constexpr int kNewX = -3755;
constexpr int kNewZ = 102;
constexpr int kReach = 100;

constexpr float kTreeHeight = 549.0F; // of its foot, which is below the ground
constexpr float kOldGround = 600.0F;  // about
constexpr float kNewGround = 680.0F;  // in Tooie; Kazooie's is about the same
constexpr float kMostOff = 150.0F;

constexpr uint8_t kObject = 6; // category
constexpr uint8_t kZone = 0xA; // category
constexpr uint16_t kFirstHoneycombZone = 100; // as in collectable_places.cpp
constexpr uint16_t kHoneycombZones = 24;
constexpr uint8_t kModelProp = 2; // flags of a prop

int g_lift = static_cast<int>(kNewGround - kOldGround); // in Kazooie's mountain
int g_tooie_lift = 0;                                   // on top of that, in Tooie's

uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}
uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return be16(b, at) << 16 | be16(b, at + 2);
}

// The solid surface nearest to `about`, right above or below a point.
std::optional<float> ground(std::span<const uint8_t> model, int x, int z, float about) {
    if (model.size() < 0x38) return {};
    const size_t vertices = be32(model, 0x10);
    const size_t solid = be32(model, 0x1C);
    if (solid == 0 || solid + 0x18 > model.size() || vertices + 0x18 > model.size()) return {};
    const size_t triangles = solid + 0x18 + size_t{be16(model, solid + 0x10)} * 4;
    const size_t count = be16(model, solid + 0x14);
    if (triangles + count * 12 > model.size()) return {};
    std::optional<float> found;
    for (size_t i = 0; i < count; i++) {
        float corner[3][3];
        for (size_t j = 0; j < 3; j++) {
            const size_t vertex =
                vertices + 0x18 + size_t{be16(model, triangles + i * 12 + j * 2)} * 16;
            if (vertex + 16 > model.size()) return {};
            for (size_t axis = 0; axis < 3; axis++) {
                corner[j][axis] = static_cast<int16_t>(be16(model, vertex + axis * 2));
            }
        }
        float part[3];
        for (size_t j = 0; j < 3; j++) {
            const float* a = corner[(j + 1) % 3];
            const float* b = corner[(j + 2) % 3];
            part[j] = (a[0] - x) * (b[2] - z) - (b[0] - x) * (a[2] - z);
        }
        const bool inside = (part[0] >= 0 && part[1] >= 0 && part[2] >= 0) ||
                            (part[0] <= 0 && part[1] <= 0 && part[2] <= 0);
        const float whole = part[0] + part[1] + part[2];
        if (!inside || whole == 0.0F) continue;
        const float y =
            (part[0] * corner[0][1] + part[1] * corner[1][1] + part[2] * corner[2][1]) / whole;
        if (std::abs(y - about) > kMostOff) continue;
        if (!found || std::abs(y - about) < std::abs(*found - about)) found = y;
    }
    return found;
}

bool is_close(const int16_t position[3], int x, int z) {
    return std::abs(position[0] - x) <= kReach && std::abs(position[2] - z) <= kReach;
}

void move(int16_t position[3]) {
    position[0] += kNewX - kOldX;
    position[1] += static_cast<int16_t>(g_lift);
    position[2] += kNewZ - kOldZ;
}

} // namespace

void measure_honeycomb_tree(std::span<const uint8_t> model) {
    const std::optional<float> before = ground(model, kOldX, kOldZ, kOldGround);
    const std::optional<float> after = ground(model, kNewX, kNewZ, kNewGround);
    if (before && after) {
        // As deep in the ground as it was.
        g_lift = static_cast<int>(std::lround(*after - *before));
        g_tooie_lift = static_cast<int>(std::lround(kNewGround - *after));
    }
    std::fprintf(stderr, "[mountain] honeycomb tree: ground %s, height %d, %d in Tooie's\n",
                 before && after ? "found" : "not found",
                 static_cast<int>(kTreeHeight) + g_lift,
                 static_cast<int>(kTreeHeight) + g_lift + g_tooie_lift);
}

void move_honeycomb_tree(std::vector<Record>& records, std::vector<Prop>* props) {
    for (Record& record : records) {
        if (!is_close(record.position, kOldX, kOldZ)) continue;
        const bool pole = record.id == 0x26 || record.id == 0x27 || record.id == 0x28;
        const bool part = record.category == kObject && (pole || record.id == kHoneycombId);
        const bool zone = record.category == kZone && record.id >= kFirstHoneycombZone &&
                          record.id < kFirstHoneycombZone + kHoneycombZones;
        if (part || zone) move(record.position);
    }
    if (props == nullptr) return;
    for (Prop& prop : *props) {
        if ((prop[11] & kModelProp) == 0) continue; // grass and flowers stay
        int16_t position[3];
        for (size_t axis = 0; axis < 3; axis++) {
            position[axis] = static_cast<int16_t>(be16(prop, 4 + axis * 2));
        }
        if (!is_close(position, kOldX, kOldZ)) continue;
        move(position);
        for (size_t axis = 0; axis < 3; axis++) {
            prop[4 + axis * 2] = static_cast<uint8_t>(position[axis] >> 8);
            prop[5 + axis * 2] = static_cast<uint8_t>(position[axis]);
        }
    }
}

bool honeycomb_tree_in_tooie(int16_t position[3]) {
    if (!is_close(position, kNewX, kNewZ)) return false;
    position[1] += static_cast<int16_t>(g_tooie_lift);
    return true;
}

} // namespace tooie::kazooie
