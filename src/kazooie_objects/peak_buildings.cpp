#include <array>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"
#include "peak_buildings.hpp"
#include "tooie_recomp.h"

// The parts of Freezeezy Peak that are not in the level's own model: Mumbo's hut,
// a chimney and the outside of Boggy's igloo. They only stand there. The bridges
// of the race (0x22D to 0x22F) belong to the race, which makes and removes them.
// From src/FP/fpspawnqueue.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie).
namespace tooie::kazooie {
namespace {

struct Building {
    uint16_t id;
    uint16_t model;
};
constexpr std::array kBuildings = {
    Building{0x229, 0x4C3}, // a house's chimney
    Building{0x22B, 0x4C4}, // Mumbo's hut
    Building{0x22C, 0x4C5}, // a larger piece, not named in the original
    Building{0x3AE, 0x55B}, // Boggy's igloo
};
constexpr uint16_t kSeenFrom = 30000; // from anywhere in the world
constexpr uint32_t kDraw = 0x80101870;
// Set while the Twinklies' game is played: they are out of sight.
constexpr uint32_t kTwinkliesGame = 0xD;

void stand(uint8_t*, recomp_context*) {}

void draw(uint8_t* rdram, recomp_context* ctx) {
    if (mm::level_flag(kTwinkliesGame)) return;
    LOOKUP_FUNC(kDraw)(rdram, ctx);
}

} // namespace

void register_peak_buildings() {
    for (const Building& building : kBuildings) {
        ActorDef def;
        def.kazooie_id = building.id;
        def.marker = kPlainMarker;
        def.model = tooie_asset(building.model);
        if (def.model == 0) continue;
        def.update = stand;
        def.draw = draw;
        def.draw_distance = kSeenFrom;
        def.flags_24 = kSolid | kReachesFar;
        def.flags_3c = kUsualFlags | kNoContact;
        register_actor(def);
    }
}

} // namespace tooie::kazooie
