#include <array>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_save.hpp"
#include "extra_lives.hpp"
#include "mumbos_mountain.hpp"
#include "object_ids.hpp"
#include "object_tools.hpp"
#include "tooie_recomp.h"

// The six mud huts. A beak buster on the roof smashes one, and each one smashed
// gives the next prize in a fixed order, ending with a Jiggy. From MM/ch/hut.c.
//
// Different from Kazooie: prizes are put on the ground around the hut and are
// not thrown. What
// is left of a hut can be stood on, as in Kazooie: it is only not solid while it
// falls.
namespace tooie::kazooie {
namespace {

enum State : uint32_t { kIntact = 0, kFalling = 1, kFlat = 2 };

constexpr float kRoof = 150.0F; // the player is at least this far up on it
constexpr uint32_t kBusted = actor::kNumber;
constexpr uint32_t kBuster = actor::kOwnA;
constexpr uint32_t kPlayerHeight = actor::kOwnB;
constexpr uint32_t kPlayerFalls = actor::kOwnC;
constexpr float kReach = 350.0F;
constexpr float kSinks = 160.0F;
constexpr float kPrizeRing = 220.0F;
constexpr float kPrizeHeight = 30.0F;
constexpr float kJiggyHeight = 125.0F;
constexpr uint32_t kNotesInHut = 5;
constexpr uint32_t kWorld = 0; // in NoteTable::dropped
constexpr uint32_t kHuts = 6;
constexpr uint32_t kPlanks = 0x4B; // Kazooie's, made as it breaks
constexpr uint32_t kSteam = 0x4D;

constexpr uint32_t kShowPart = 0x800DF744;
constexpr uint32_t kDrawSolid = 0x80101870;
constexpr uint32_t kRoofPart = 1;

UsedPlaces g_smashed(mm::kHutsSmashed);

Vec beside(Thing& hut, uint32_t index, uint32_t count) {
    const float yaw = hut.yaw() + 360.0F * static_cast<float>(index) /
                                      static_cast<float>(count);
    Vec at = ahead(hut.position(), yaw, kPrizeRing);
    Vec floor;
    if (hut.find_floor(at, floor)) at = floor;
    at.y += kPrizeHeight;
    return at;
}

void spill(Thing& hut, uint32_t kazooie_id, uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        hut.spawn(kazooie_id, beside(hut, i, count));
    }
}

void give_prize(Thing& hut, uint32_t smashed_before) {
    switch (smashed_before) {
    case 0:
        for (uint32_t i = 0; i < kNotesInHut; i++) {
            hut.give_note(NoteTable::dropped(kWorld, i),
                          beside(hut, i, kNotesInHut));
        }
        break;
    case 1: spill(hut, mm::kBlueEgg, 1); break; // a nest, for Kazooie's 5
    case 2: spill(hut, mm::kGrublin, 1); break;
    case 3: spill(hut, mm::kGreenJinjo, 1); break;
    case 4:
        if (!save().life_found(kHutLife)) hut.spawn(kExtraLifeId, beside(hut, 0, 1));
        break;
    case 5: {
        Vec at = hut.position();
        at.y += kJiggyHeight;
        hut.give_jiggy(mm::kHutJiggy, at);
        break;
    }
    default: break;
    }
}

void lie_flat(Thing& hut) {
    Vec at = hut.position();
    at.y -= kSinks;
    hut.set_position(at);
    hut.set_solid(true);
    hut.set_state(kFlat);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing hut(rdram, ctx);
    const Vec at = hut.position();
    hut.watch_for_buster(kBuster);
    if (hut.buster_lands(kPlayerHeight, kPlayerFalls) && hut.player_within(kReach) &&
        hut.player_position().y - at.y > kRoof) {
        hut.set_word(kBusted, 1);
    }
    switch (hut.state()) {
    case kIntact: {
        if (g_smashed.used(at)) { // smashed earlier in this visit
            // The Jiggy may still be waiting to be picked up.
            if (g_smashed.count() == kHuts && g_smashed.last(at)) {
                give_prize(hut, kHuts - 1);
            }
            lie_flat(hut);
            break;
        }
        if (hut.word(kBusted) != 0) {
            hut.sound(0x5B);
            hut.set_solid(false);
            hut.set_state(kFalling);
            const uint32_t before = g_smashed.count();
            g_smashed.use(at);
            hut.spawn(kPlanks, at);
            hut.spawn(kSteam, at);
            give_prize(hut, before);
        }
        break;
    }
    case kFalling:
        if (hut.animation_time() > 0.99F) lie_flat(hut);
        break;
    default: break;
    }
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const bool stood_on = static_cast<uint32_t>(ctx->r5) == kStoodOn;
    if (stood_on) {
        Thing hut(rdram, ctx);
        if (hut.player_position().y - hut.position().y > kRoof &&
            hut.buster_landed(kBuster)) {
            hut.set_word(kBusted, 1);
        }
    }
    ctx->r2 = stood_on;
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const recomp_context as_called = *ctx;
    {
        const Thing hut(rdram, ctx);
        const bool whole = hut.state() != kFlat;
        Game game(rdram, ctx);
        game.call(kShowPart, kRoofPart, whole ? 1 : 0);
    }
    *ctx = as_called;
    LOOKUP_FUNC(kDrawSolid)(rdram, ctx);
}

} // namespace

void register_huts() {
    const uint16_t smash = tooie_asset(0x4E);
    ActorDef def;
    def.kazooie_id = mm::kHut;
    def.marker = kPlainMarker;
    def.model = tooie_asset(0x7D7);
    def.start_state = kIntact;
    // As in Kazooie, what is left is the first picture of the animation again, sunk
    // and without its roof, and nothing blends into it.
    def.animations = {{},
                      {0.25F, smash, kOnce | kNoBlend},
                      {0.25F, smash, kFrozenAtStart | kNoBlend}};
    def.update = update;
    def.draw = draw;
    def.flags_24 = kSolid | kReachesFar;
    def.flags_3c = kUsualFlags | kNoContact;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
