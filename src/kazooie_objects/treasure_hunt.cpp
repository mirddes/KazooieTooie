#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "lair_game.hpp"
#include "object_tools.hpp"
#include "treasure_cove.hpp"

// The treasure hunt in Treasure Trove Cove: a beak buster on each red X shows an
// arrow to the next, and the last has the treasure under it. From
// src/TTC/ch/treasurehunt.c and treasure.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kArrow = 0x53;
constexpr uint16_t kQuestionMark = 0x54;
constexpr uint16_t kRedX = 0x55;
constexpr uint16_t kTreasure = 0xF4;
constexpr uint32_t kJiggy = 0x11;
constexpr uint32_t kProgress = kLevelFlags + 0x98; // and the two after it: a number
constexpr int32_t kSteps = 6;

struct Step {
    Vec at;
    float x_yaw;
    float sign_yaw; // of what the X gives
};
constexpr std::array<Step, kSteps> kHunt = {{
    {{2904.0F, 2458.0F, -7351.0F}, 300.0F, 110.0F},
    {{-7007.0F, 2013.0F, 401.0F}, 180.0F, 210.0F},
    {{-3388.0F, 1519.0F, 5939.0F}, 220.0F, 270.0F},
    {{1399.0F, 1519.0F, 6126.0F}, 270.0F, 325.0F},
    {{5953.0F, 1819.0F, 56.0F}, 330.0F, 330.0F},
    {{7667.0F, 717.0F, 1676.0F}, 255.0F, 0.0F},
}};

constexpr uint32_t kShown = actor::kOwnA; // opacity
constexpr uint32_t kPlayerHeight = actor::kOwnB;
constexpr uint32_t kPlayerFalls = actor::kOwnC;
constexpr float kAppears = 5.0F; // a frame
constexpr float kXGoes = 200.0F / 30.0F;
constexpr float kReach = 170.0F;
constexpr uint16_t kSeenFrom = 30000; // from anywhere in the world

int32_t progress() { return static_cast<int32_t>(save().flag_bits(kProgress, 3)); }

// The first X is in the map. It has number 0, and the others get theirs when made.
void place_sign(Thing& maker, int32_t step) { // what the X before `step` gives
    if (step < 1 || step >= kSteps) return;
    const Step& place = kHunt[step - 1];
    Vec at = place.at;
    at.y += 8.0F;
    uint8_t* const rdram = maker.memory();
    const gpr sign = maker.spawn(step == kSteps - 1 ? kQuestionMark : kArrow, at,
                                 place.sign_yaw);
    if (sign != 0) MEM_W(actor::kNumber, sign) = step;
}

void place_x(Thing& maker, int32_t step) {
    if (step < 1 || step >= kSteps) return;
    const Step& place = kHunt[step];
    Vec at = place.at;
    at.y += 4.0F;
    uint8_t* const rdram = maker.memory();
    const gpr next = maker.spawn(kRedX, at, place.x_yaw);
    if (next != 0) MEM_W(actor::kNumber, next) = step;
}

void place_treasure(Thing& maker) {
    Vec at = kHunt[kSteps - 1].at;
    Vec floor;
    if (maker.find_floor(at, floor)) at.y = floor.y;
    uint8_t* const rdram = maker.memory();
    const gpr treasure = maker.spawn(kTreasure, at);
    if (treasure != 0) MEM_W(actor::kNumber, treasure) = kSteps;
}

// The marks lie on the ground: what stands nearer to the camera hides them, but they
// hide nothing themselves. The game's own objects have 1 here, for both.
void lie_flat(Thing& mark) {
    constexpr uint32_t kDepthByte = 0x7A; // the top two bits
    constexpr uint8_t kOnlyCompare = 2;
    uint8_t* const rdram = mark.memory();
    MEM_B(kDepthByte, mark.actor()) = static_cast<int8_t>(
        (MEM_BU(kDepthByte, mark.actor()) & 0x3F) | kOnlyCompare << 6);
}

// Appears, stays while its number is the player's, and goes.
void fade(Thing& mark, bool wanted, float goes) {
    const float frames = mark.frames();
    const float shown = std::clamp(
        mark.number(kShown) + (wanted ? kAppears : -goes) * frames, 0.0F, 255.0F);
    mark.set_number(kShown, shown);
    set_opacity(mark.memory(), mark.actor(), shown);
    lie_flat(mark);
    if (!wanted && shown <= 0.0F) mark.remove();
}

void sign_update(uint8_t* rdram, recomp_context* ctx) {
    Thing sign(rdram, ctx);
    fade(sign, sign.word(actor::kNumber) == progress(), kAppears);
}

void x_update(uint8_t* rdram, recomp_context* ctx) {
    Thing mark(rdram, ctx);
    const int32_t step = mark.word(actor::kNumber);
    if (mark.word(actor::kStep) == 0) {
        mark.set_word(actor::kStep, 1);
        mark.set_scale(step == kSteps - 1 ? 0.8F : 0.4F);
        if (step == 0 && progress() > 0) { // back in the map during the hunt
            place_sign(mark, progress());
            place_x(mark, progress());
            if (progress() == kSteps && !save().flag(kJiggyFlags + kJiggy)) {
                place_treasure(mark);
            }
            mark.remove();
            return;
        }
    }
    fade(mark, step >= progress(), kXGoes);
    if (step != progress()) return;
    if (!mark.buster_lands(kPlayerHeight, kPlayerFalls) || !mark.player_within(kReach)) return;
    const int32_t next = step + 1;
    save().set_flag_bits(kProgress, static_cast<uint32_t>(next), 3);
    if (next == kSteps) {
        mark.music(0x2D);
        mark.remark(0xA17, 4);
        place_treasure(mark);
        return;
    }
    mark.music(0x2B);
    if (step == 0 && !save().flag(kJiggyFlags + kJiggy)) mark.remark(0xA18, 4);
    if (step == 4) mark.remark(0xA19, 4);
    place_sign(mark, next);
    place_x(mark, next);
}

// --- The treasure

enum TreasureState : uint32_t { kComesUp = 1, kBounces = 2 };
constexpr float kCircle = 300.0F;
constexpr uint32_t kFromX = actor::kOwnA; // and Y and Z
constexpr uint32_t kAngle = actor::kOwnD;
constexpr uint32_t kBoing = 0x3F2;

void treasure_init(uint8_t* rdram, recomp_context* ctx) {
    Thing treasure(rdram, ctx);
    const Vec at = treasure.position();
    treasure.set_number(kFromX, at.x);
    treasure.set_number(kFromX + 4, at.y);
    treasure.set_number(kFromX + 8, at.z);
    treasure.set_number(kAngle, std::numbers::pi_v<float> / 2.0F);
    treasure.set_scale(0.5F);
}

void treasure_update(uint8_t* rdram, recomp_context* ctx) {
    Thing treasure(rdram, ctx);
    if (treasure.word(actor::kNumber) != kSteps) {
        // The map has one of its own, for the parade at the end of Kazooie. In play
        // only the last X makes it.
        treasure.remove();
        return;
    }
    if (treasure.word(actor::kStep) != 0) { // hit
        Vec at = treasure.position();
        treasure.give_jiggy(kJiggy, at);
        treasure.remove();
        return;
    }
    float circle = kCircle;
    if (treasure.state() == kComesUp) {
        circle *= std::clamp(treasure.animation_time(), 0.0F, 1.0F);
        if (treasure.animation_done()) {
            treasure.set_state(kBounces, 0.0F);
            treasure.sound(kBoing, 1.25F);
        }
    } else if (treasure.animation_at(0.99F)) {
        treasure.sound(kBoing, 1.25F);
    }
    constexpr float kRound = 2.0F * std::numbers::pi_v<float>;
    const float angle = std::fmod(treasure.number(kAngle) + 2.0F * treasure.frames() / kFrames *
                                                                circle / kCircle,
                                  kRound);
    treasure.set_number(kAngle, angle);
    treasure.set_position({treasure.number(kFromX) + circle * std::cos(angle),
                           treasure.number(kFromX + 4),
                           treasure.number(kFromX + 8) + circle * std::sin(angle)});
    treasure.set_yaw(angle / kDegrees);
}

void treasure_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        Thing treasure(rdram, ctx);
        if (treasure.state() == kBounces && treasure.player_attack() != Attack::None) {
            treasure.set_word(actor::kStep, 1);
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

void register_treasure_hunt() {
    constexpr std::array<std::array<uint16_t, 2>, 3> kMarks = {{
        {kArrow, 0x3E9}, {kQuestionMark, 0x3EB}, {kRedX, 0x3EA}}};
    for (const auto& [id, model] : kMarks) {
        ActorDef def;
        def.kazooie_id = id;
        def.marker = kPlainMarker;
        def.model = tooie_asset(model);
        def.update = id == kRedX ? x_update : sign_update;
        def.draw_distance = kSeenFrom;
        def.flags_24 = kReachesFar; // as in Kazooie
        def.flags_3c = kUsualFlags | kNoContact;
        register_actor(def);
    }
    ActorDef treasure;
    treasure.kazooie_id = kTreasure;
    treasure.marker = kPlainMarker;
    treasure.model = tooie_asset(0x42C);
    treasure.start_state = kComesUp;
    treasure.animations = {{}, {2.0F, tooie_asset(0x153), kOnce}, {0.33F, tooie_asset(0x166), kLoop}};
    treasure.init = treasure_init;
    treasure.update = treasure_update;
    treasure.shadow_scale = 1.7F;
    treasure.function_2c = kDefaultMessages;
    treasure.flags_3c = kUsualFlags;
    treasure.on_message = treasure_message;
    register_actor(treasure);
}

} // namespace tooie::kazooie
