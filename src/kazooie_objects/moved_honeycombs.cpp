#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

#include "../kazooie_actors.hpp"
#include "../kazooie_layout.hpp"
#include "../kazooie_save.hpp"
#include "collectable_places.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "tooies_mountain.hpp"

// Spiral Mountain's six empty honeycombs of Kazooie's, for when the mountain is
// Tooie's: in a file begun there, or after it took the place of Kazooie's. Any
// that were not found are there instead: four where Kazooie has them, or as close
// as Tooie's mountain allows. A Colliwobble and the Quarries hide the other two, as
// in Kazooie. If those are switched off, the two lie where they would be dropped.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kMountain = 0x01; // Kazooie's map number
constexpr uint32_t kFirst = 0x13; // Kazooie's enum honeycomb_e
constexpr uint32_t kCount = 6;
constexpr uint32_t kColliwobbles = 0x17;
constexpr uint32_t kQuarries = 0x18;
constexpr uint32_t kColliwobbleId = 0x36D;
constexpr uint32_t kQuarrieId = 0x16F;
constexpr uint32_t kObjects = 6; // category

constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kSpawnObject = 0x80108474;
constexpr int kFramesToWait = 10; // for the map's own objects

struct Place {
    float x, y, z;
};
std::vector<Record> g_objects; // of Kazooie's mountain
int g_frames = 0;              // in Tooie's, with a player

gpr at(uint32_t address) { return static_cast<int32_t>(address); }

std::optional<Place> place_of(uint32_t number) {
    for (const Record& object : g_objects) {
        int16_t moved[3] = {object.position[0], object.position[1], object.position[2]};
        to_tooies_mountain(moved);
        const Place there{static_cast<float>(moved[0]), static_cast<float>(moved[1]),
                          static_cast<float>(moved[2])};
        const Place place{static_cast<float>(object.position[0]),
                          static_cast<float>(object.position[1]),
                          static_cast<float>(object.position[2])};
        if (number == kColliwobbles && object.id == kColliwobbleId) return there;
        if (number == kQuarries && object.id == kQuarrieId) return there;
        if (object.id == kHoneycombId &&
            collectable_places().number(Collectable::Honeycomb, kMountain, place.x,
                                        place.y, place.z) == number) {
            return there;
        }
    }
    return {};
}

} // namespace

void remember_mountain(const std::vector<Record>& records) {
    g_objects.clear();
    static const bool listed = std::getenv("KT_LIST_BOTTLES") != nullptr; // for tests
    for (const Record& record : records) {
        if (record.category != kObjects) continue;
        if (record.id != kHoneycombId && record.id != kColliwobbleId &&
            record.id != kQuarrieId) {
            continue;
        }
        g_objects.push_back(record);
        if (!listed) continue;
        std::fprintf(stderr, "[honeycombs] 0x%X at %d,%d,%d\n", record.id,
                     record.position[0], record.position[1], record.position[2]);
    }
}

void update_moved_honeycombs(uint8_t* rdram, recomp_context* ctx) {
    if (g_objects.empty()) return;
    if (MEM_HU(0, at(kCurrentMap)) != kTooiesMountain || !player_in_room(rdram)) {
        g_frames = 0;
        return;
    }
    if (g_frames > kFramesToWait || ++g_frames <= kFramesToWait) return;
    Game game(rdram, ctx);
    for (uint32_t number = kFirst; number < kFirst + kCount; number++) {
        if (save().flag(kHoneycombFlags + number)) continue;
        if (number == kColliwobbles && layout_actor_id(kColliwobbleId) != 0) continue;
        if (number == kQuarries && layout_actor_id(kQuarrieId) != 0) continue;
        const std::optional<Place> place = place_of(number);
        if (!place) {
            std::fprintf(stderr, "[kazooie] no place for honeycomb 0x%X\n", number);
            continue;
        }
        game.set_vector(place->x, place->y, place->z);
        game.call(kSpawnObject, layout_actor_id(kHoneycombId), game.vector(), 0);
        const gpr actor = game.result();
        if (actor != 0) MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    }
}

} // namespace tooie::kazooie
