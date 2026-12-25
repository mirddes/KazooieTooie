#include "lair.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../kazooie_actors.hpp"
#include "../kazooie_notes.hpp"
#include "switches.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint8_t kObject = 6; // category, the same in both games
constexpr uint16_t kSlidingDoorCentre = 0x22A;

enum class Kind { NoteDoor, Picture, WorldDoor, Sign };
struct LairObject {
    Kind kind;
    uint16_t id;
    uint16_t model;
    uint16_t animation = 0;
};
constexpr std::array kObjects = {
    LairObject{Kind::NoteDoor, 0x203, 0x491},
    LairObject{Kind::Picture, 0x3B7, 0x48B},
    LairObject{Kind::Picture, 0x3BC, 0x538},
    LairObject{Kind::WorldDoor, 0x20E, 0x4A2}, // Mumbo's Mountain
    LairObject{Kind::WorldDoor, 0x20F, 0x4B4}, // Rusty Bucket Bay
    LairObject{Kind::WorldDoor, 0x210, 0x4AE}, // Bubblegloop Swamp
    LairObject{Kind::WorldDoor, 0x211, 0x4A3}, // Treasure Trove Cove
    LairObject{Kind::WorldDoor, 0x212, 0x4A7}, // Clanker's Cavern
    LairObject{Kind::WorldDoor, 0x226, 0x4BC}, // Gobi's Valley
    LairObject{Kind::WorldDoor, 0x228, 0x4BE}, // Mad Monster Mansion
    LairObject{Kind::WorldDoor, 0x234, 0x4D6}, // Click Clock Wood
    LairObject{Kind::WorldDoor, 0x235, 0x4D7}, // Freezeezy Peak, left
    LairObject{Kind::WorldDoor, 0x236, 0x4D8}, // Freezeezy Peak, right
    LairObject{Kind::WorldDoor, 0x2E5, 0x550, 0x271}, // the final battle
    LairObject{Kind::Sign, 0x2E3, 0x563},
};

bool is_lair_object(uint16_t id) {
    return std::any_of(kObjects.begin(), kObjects.end(),
                       [&](const LairObject& object) { return object.id == id; });
}

} // namespace

bool lair_doors_on() {
    static const bool on = [] {
        const char* const value = std::getenv("KT_LAIR_DOORS");
        return value == nullptr || std::strcmp(value, "0") != 0;
    }();
    return on;
}

uint32_t start_lair(const std::function<uint16_t(uint16_t)>& asset_for) {
    if (!lair_doors_on() || !asset_for) return 0;
    // A world door with no puzzle to open it would shut the player out.
    const bool puzzles = std::all_of(
        kObjects.begin(), kObjects.end(), [&](const LairObject& object) {
            return object.kind != Kind::Picture || asset_for(object.model) != 0;
        });
    uint32_t added = 0;
    for (const LairObject& object : kObjects) {
        const uint16_t model = asset_for(object.model);
        const uint16_t animation =
            object.animation != 0 ? asset_for(object.animation) : 0;
        if (model == 0 || (object.animation != 0 && animation == 0) ||
            (object.kind == Kind::WorldDoor && !puzzles)) {
            std::fprintf(stderr, "[kazooie] lair object 0x%03X left out\n",
                         object.id);
            continue;
        }
        switch (object.kind) {
            case Kind::NoteDoor: register_note_door(model); break;
            case Kind::Picture: register_jigsaw_picture(object.id, model); break;
            case Kind::WorldDoor:
                register_world_door(object.id, model, animation);
                break;
            case Kind::Sign: register_level_sign(model); break;
        }
        added++;
    }
    added += register_lair_switches(asset_for);
    added += register_lair_movers(asset_for);
    added += register_lair_breakables(asset_for);
    added += register_lair_witch_doors(asset_for);
    std::fprintf(stderr, "[kazooie] lair doors and puzzles on: %u objects\n",
                 added);
    return added;
}

std::vector<Record> lair_records(uint32_t map,
                                 const std::vector<Record>& kazooie) {
    std::vector<Record> out;
    if (level_of_map(map) != level_of_map(0x69)) return out;
    for (Record record : kazooie) {
        read_switch_jiggy(map, record);
        if (record.category != kObject) continue;
        if (record.id == kSlidingDoorCentre) set_sliding_door_centre(record);
        if (record.id == kFirstCauldronLanding || record.id == kSecondCauldronLanding) {
            set_cauldron_landing(map, record);
        }
        if (!is_lair_object(record.id)) continue;
        record.id = layout_actor_id(record.id);
        if (record.id != 0) out.push_back(record);
    }
    return out;
}

} // namespace tooie::kazooie
