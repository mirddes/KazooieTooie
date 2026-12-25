#include <algorithm>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_models.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"

// The three pads around Conga. One goes when an orange that he threw lands on
// it, and the last leaves a Jiggy. From MM/ch/orangepad.c. They shrink instead
// of fading.
namespace tooie::kazooie {
namespace {

enum Step : int32_t { kThere = 0, kHit = 1 };

constexpr uint32_t kPads = 3;
constexpr float kPadRadius = 57.0F; // at full size
constexpr float kOrangeRadius = 35.0F;
constexpr float kPadHeight = 150.0F;
constexpr float kWarnWithin = 40.0F;
constexpr float kFadeFrames = 36.0F;
constexpr float kJiggyAfter = 18.0F; // frames
constexpr float kJiggyHeight = 50.0F;

UsedPlaces g_hit(mm::kPadsHit);

void give_jiggy(Thing& pad) {
    Vec at = pad.position();
    at.y += kJiggyHeight;
    pad.give_jiggy(mm::kPadJiggy, at);
}

void warn(Thing& pad) {
    if (mm::level_flag(mm::kWarnedAtPads) || !pad.player_within(kWarnWithin)) return;
    if (pad.remark(0xB3D)) mm::set_level_flag(mm::kWarnedAtPads);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing pad(rdram, ctx);
    if (pad.word(actor::kStep) == kThere) {
        const Vec at = pad.position();
        if (!g_hit.used(at)) {
            if (pad.number(actor::kOwnA) == 0.0F) {
                pad.set_number(actor::kOwnA, pad.scale());
            }
            warn(pad);
            return;
        }
        // Hit earlier in this visit. The Jiggy may still be waiting.
        if (g_hit.count() == kPads && g_hit.last(at)) give_jiggy(pad);
        pad.remove();
        return;
    }
    const float before = pad.number(actor::kTimer);
    const float after = before + pad.frames();
    pad.set_number(actor::kTimer, after);
    pad.set_scale(pad.number(actor::kOwnA) *
                  std::max(0.0F, 1.0F - after / kFadeFrames));
    if (before < kJiggyAfter && after >= kJiggyAfter && g_hit.count() == kPads &&
        g_hit.last(pad.position())) {
        give_jiggy(pad);
    }
    if (after >= kFadeFrames) pad.remove();
}

} // namespace

void orange_lands(Thing& orange, const Vec& at) {
    const auto id = static_cast<uint32_t>(layout_actor_id(mm::kOrangePad));
    uint8_t* const rdram = orange.memory();
    gpr nearest = 0;
    float nearest_distance = 0.0F;
    orange.each_actor([&](gpr other) {
        if (actor_id(rdram, other) != id) return;
        const Vec pad = position_of(rdram, other);
        const float away = flat_distance(pad, at);
        const float reach =
            kPadRadius * read_float(rdram, other + actor::kScale) + kOrangeRadius;
        if (away > reach || std::abs(pad.y - at.y) > kPadHeight) return;
        if (MEM_W(actor::kStep, other) != kThere || g_hit.used(pad)) return;
        if (nearest == 0 || away < nearest_distance) {
            nearest = other;
            nearest_distance = away;
        }
    });
    if (nearest == 0) return;
    MEM_W(actor::kStep, nearest) = kHit;
    write_float(rdram, nearest + actor::kTimer, 0.0F);
    g_hit.use(position_of(rdram, nearest));
    if (g_hit.count() < kPads) {
        orange.music(0x2B);
        return;
    }
    orange.music(0x2D);
    if (!mm::has_jiggy(mm::kPadJiggy)) orange.remark(0xB3B, kTalkQueue);
}

void register_orange_pads() {
    ActorDef def;
    def.kazooie_id = mm::kOrangePad;
    def.marker = kPlainMarker;
    def.model = tooie_asset(0x2EB);
    def.start_state = 0;
    def.update = update;
    def.draw = 0x80101870U;
    def.flags_24 = kSolid;
    def.flags_3c = kUsualFlags | kNoContact;
    register_actor(def);
}

} // namespace tooie::kazooie
