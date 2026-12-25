#include <array>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "cove_buildings.hpp"
#include "object_tools.hpp"

// The parts of Treasure Trove Cove that are not in the level's own model: the
// lighthouse, and the stairs up to it. They only stand there. From
// src/TTC/code_26D0.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie). The lighthouse's door and the ship's
// hatch are in lair_breakables.cpp, with everything else that breaks.
namespace tooie::kazooie {
namespace {

struct Building {
    uint16_t id;
    uint16_t model;
};
constexpr uint16_t kLighthouse = 0x2E2;
constexpr uint16_t kLighthouseTop = 0x2DF; // no layout has it: the first makes it
constexpr std::array kBuildings = {
    Building{kLighthouse, 0x3BD},
    Building{kLighthouseTop, 0x3BE},
    Building{0x2E0, 0x3B6}, // stairs
    Building{0x2E1, 0x3B7},
};
constexpr uint16_t kSeenFrom = 30000; // from anywhere in the world

void update_lighthouse(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    if (thing.word(actor::kStep) != 0) return;
    thing.set_word(actor::kStep, 1);
    thing.spawn(kLighthouseTop, thing.position(), thing.yaw());
}

void stand(uint8_t*, recomp_context*) {}

} // namespace

void register_cove_buildings() {
    for (const Building& building : kBuildings) {
        ActorDef def;
        def.kazooie_id = building.id;
        def.marker = kPlainMarker;
        def.model = tooie_asset(building.model);
        if (def.model == 0) continue;
        def.update = building.id == kLighthouse ? update_lighthouse : stand;
        def.draw_distance = kSeenFrom;
        // The top has the ropes and the lattice.
        def.flags_24 = kSolid | kReachesFar |
                       (building.id == kLighthouseTop ? kDrawnLast : 0U);
        def.flags_3c = kUsualFlags | kNoContact;
        register_actor(def);
    }
}

} // namespace tooie::kazooie
