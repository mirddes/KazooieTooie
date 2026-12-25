#include <algorithm>
#include <array>

#include "../kazooie_audio.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "door_scene.hpp"
#include "lair.hpp"
#include "lair_game.hpp"

// What four of the worlds' witch switches open in the lair, with a Jiggy behind
// each: the eyes of Grunty's picture in Clanker's room, the hat of her statue, a
// door of the advent calendar and Gobi's sarcophagus. From func_803880BC,
// lair_func_803894B0, func_803882B0 and func_80389934 in src/lair/lairspawnqueue.c
// in the Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Each looks at the switch's own flag, so it still opens later if the player left
// before the scene. Kazooie also throws pieces of the hat about, where it fades away
// for now.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kLeftEye = 0x259;
constexpr uint16_t kRightEye = 0x25A;
constexpr uint16_t kHat = 0x21B;
constexpr uint16_t kCalendarDoor = 0x23A;
constexpr uint16_t kSarcophagus = 0x255;

constexpr uint16_t kLeftEyeModel = 0x507;
constexpr uint16_t kRightEyeModel = 0x508;

// File progress: the switch, and what it has done.
constexpr uint32_t kClankersSwitch = kProgressFlags + 0x9A;
constexpr uint32_t kEyesUp = kProgressFlags + 0x9B;
constexpr uint32_t kLeftPressed = kProgressFlags + 0x9C;
constexpr uint32_t kRightPressed = kProgressFlags + 0x9D;
constexpr uint32_t kEyesScene = 0x9D; // for start_switch_scene
constexpr uint32_t kSwampsSwitch = kProgressFlags + 0x9F;
constexpr uint32_t kHatGone = kProgressFlags + 0xA1;
constexpr uint32_t kPeaksSwitch = kProgressFlags + 0x47;
constexpr uint32_t kCalendarOpen = kProgressFlags + 0x48;
constexpr uint32_t kGobisSwitch = kProgressFlags + 0xA0;
constexpr uint32_t kSarcophagusOpen = kProgressFlags + 0xA2;

constexpr uint32_t kJiggyTune = 0x3D;
constexpr uint32_t kSolvedTune = 0x2D;

constexpr uint32_t kWaited = actor::kOwnA; // f32 frames

// --- The eyes ------------------------------------------------------------------

constexpr uint32_t kBuster = actor::kOwnA;
constexpr uint32_t kPlayerHeight = actor::kOwnB;
constexpr uint32_t kPlayerFalls = actor::kOwnC;
constexpr uint32_t kHome = actor::kOwnD; // f32 height in the map
constexpr uint16_t kSwitchMarker = 0x343; // as Tooie's own switches
constexpr float kEyeDepth = 51.0F;
constexpr float kEyeRises = 1.7F; // a frame
constexpr float kEyeSinks = 4.5F;
constexpr float kEyeEdge = 30.0F; // Banjo's feet may be this far off it
constexpr float kEyeAbove = 60.0F;
enum EyeStep : int32_t { kNew = 0, kHidden, kRising, kReady, kSinking };

bool is_left(const Thing& eye) {
    return actor_id(eye.memory(), eye.actor()) == kActorBase + kLeftEye;
}

// Both eyes stand at the same place, and only their models are apart. So the
// distance to where they stand can't say which one the player is over.
bool player_over(Thing& eye) {
    const ModelBox box = model_box(is_left(eye) ? kLeftEyeModel : kRightEyeModel);
    const float size = eye.scale();
    if (!box.known || size <= 0.0F) return false;
    const Vec player = eye.player_position();
    const Vec at = eye.position();
    const Vector from = turn({player.x - at.x, player.y - at.y, player.z - at.z},
                             -eye.yaw());
    const auto within = [&](float value, size_t axis, float below, float above) {
        return value >= static_cast<float>(box.least[axis]) * size - below &&
               value <= static_cast<float>(box.most[axis]) * size + above;
    };
    return within(from.x, 0, kEyeEdge, kEyeEdge) &&
           within(from.y, 1, kEyeEdge, kEyeAbove) &&
           within(from.z, 2, kEyeEdge, kEyeEdge);
}

void press_eye(Thing& eye) {
    eye.sound(0x9B);
    save().set_flag(is_left(eye) ? kLeftPressed : kRightPressed, true);
    eye.set_word(actor::kStep, kSinking);
    if (save().flag(kLeftPressed) && save().flag(kRightPressed)) {
        eye.music(kSolvedTune);
        start_switch_scene(eye.memory(), kEyesScene);
    }
}

void set_height(Thing& thing, float height) {
    Vec at = thing.position();
    at.y = height;
    thing.set_position(at);
}

void start_eye(Thing& eye) {
    if (is_left(eye)) { // Kazooie's map only has this one
        if (!save().flag(kRightPressed) &&
            eye.spawn(kRightEye, eye.position(), eye.yaw()) == 0) {
            return; // no room for it: try again
        }
        if (save().flag(kLeftPressed)) return eye.remove();
    }
    const float home = eye.position().y;
    eye.set_number(kHome, home);
    const bool up = save().flag(kEyesUp);
    if (!up) set_height(eye, home - kEyeDepth);
    eye.set_word(actor::kStep, up ? kReady : kHidden);
}

void update_eye(uint8_t* rdram, recomp_context* ctx) {
    Thing eye(rdram, ctx);
    eye.watch_for_buster(kBuster);
    const bool lands = eye.buster_lands(kPlayerHeight, kPlayerFalls);
    const float home = eye.number(kHome);
    switch (eye.word(actor::kStep)) {
        case kNew: start_eye(eye); break;
        case kHidden:
            if (!save().flag(kClankersSwitch)) break;
            if (is_left(eye)) lair_sound_everywhere(eye.game(), rdram, 0x3F6, 0.75F);
            eye.set_word(actor::kStep, kRising);
            break;
        case kRising: {
            const float height = eye.position().y + kEyeRises * eye.frames();
            set_height(eye, std::min(height, home));
            if (height < home) break;
            save().set_flag(kEyesUp, true);
            eye.set_word(actor::kStep, kReady);
            break;
        }
        case kReady:
            if (lands && player_over(eye)) press_eye(eye);
            break;
        case kSinking: {
            const float height = eye.position().y - kEyeSinks * eye.frames();
            if (height < home - kEyeDepth) return eye.remove();
            set_height(eye, height);
            break;
        }
        default: break;
    }
}

void on_eye_message(uint8_t* rdram, recomp_context* ctx) {
    const bool stood_on = static_cast<uint32_t>(ctx->r5) == kStoodOn;
    if (stood_on) {
        Thing eye(rdram, ctx);
        if (eye.word(actor::kStep) == kReady && eye.buster_landed(kBuster)) {
            press_eye(eye); // if the strike itself was missed
        }
    }
    ctx->r2 = stood_on;
}

// --- The statue's hat ------------------------------------------------------------

constexpr float kHatWaits = 22.0F; // frames
constexpr float kHatFades = 12.0F;
enum HatStep : int32_t { kHatNew = 0, kHatOn, kHatFading };

void update_hat(uint8_t* rdram, recomp_context* ctx) {
    Thing hat(rdram, ctx);
    const float waited = hat.number(kWaited) + hat.frames();
    switch (hat.word(actor::kStep)) {
        case kHatNew:
            if (save().flag(kHatGone)) return hat.remove();
            hat.set_word(actor::kStep, kHatOn);
            break;
        case kHatOn:
            if (!save().flag(kSwampsSwitch)) break;
            hat.set_number(kWaited, waited);
            if (waited < kHatWaits) break;
            save().set_flag(kHatGone, true);
            lair_sound_everywhere(hat.game(), rdram, 0x114, 0.8F);
            hat.set_solid(false);
            hat.set_number(kWaited, 0.0F);
            hat.set_word(actor::kStep, kHatFading);
            break;
        case kHatFading:
            if (waited >= kHatFades) {
                return hat.remove();
            }
            hat.set_number(kWaited, waited);
            set_opacity(rdram, hat.actor(), 255.0F * (1.0F - waited / kHatFades));
            break;
        default: break;
    }
}

// --- The advent calendar's door ----------------------------------------------------

constexpr float kDoorFalls = 1.1F; // degrees a frame
constexpr float kDoorTuneAt = 42.0F;
constexpr float kDoorDown = 90.0F;
constexpr int kDoorSound = 0x18; // goes on until it is stopped
enum DoorStep : int32_t { kDoorNew = 0, kDoorShut, kDoorFalling, kDoorOpen };

void update_calendar_door(uint8_t* rdram, recomp_context* ctx) {
    Thing door(rdram, ctx);
    switch (door.word(actor::kStep)) {
        case kDoorNew: {
            const bool open = save().flag(kCalendarOpen);
            if (open) door.set_number(actor::kPitch, kDoorDown);
            door.set_word(actor::kStep, open ? kDoorOpen : kDoorShut);
            break;
        }
        case kDoorShut:
            if (!save().flag(kPeaksSwitch)) break;
            lair_sound_everywhere(door.game(), rdram, kDoorSound, 0.5F);
            door.set_word(actor::kStep, kDoorFalling);
            break;
        case kDoorFalling: {
            const float before = door.number(actor::kPitch);
            const float pitch = before + kDoorFalls * door.frames();
            if (before <= kDoorTuneAt && pitch > kDoorTuneAt) door.music(kJiggyTune);
            door.set_number(actor::kPitch, std::min(pitch, kDoorDown));
            if (pitch < kDoorDown) break;
            save().set_flag(kCalendarOpen, true);
            stop_sound(kDoorSound);
            door.set_word(actor::kStep, kDoorOpen);
            break;
        }
        default: break;
    }
}

// --- The sarcophagus -----------------------------------------------------------------

constexpr uint16_t kLidAnimation = 0x218;
constexpr float kLidWaits = 25.0F; // frames
enum LidState : uint32_t { kLidShut = 1, kLidOpening = 2, kLidOpen = 3 };

void update_sarcophagus(uint8_t* rdram, recomp_context* ctx) {
    Thing lid(rdram, ctx);
    if (lid.state() == kLidShut) {
        const bool waiting = lid.number(kWaited) > 0.0F;
        if (!waiting && save().flag(kSarcophagusOpen)) return lid.set_state(kLidOpen);
        if (!save().flag(kGobisSwitch)) return;
        save().set_flag(kSarcophagusOpen, true);
        const float waited = lid.number(kWaited) + std::max(lid.frames(), 0.01F);
        lid.set_number(kWaited, waited);
        if (waited < kLidWaits) return;
        lid.set_state(kLidOpening);
        lair_sound_everywhere(lid.game(), rdram, 0x3F6, 0.6F);
        lid.music(kJiggyTune);
    } else if (lid.state() == kLidOpening && lid.animation_done()) {
        lid.set_state(kLidOpen);
        lair_sound_everywhere(lid.game(), rdram, 0x7F, 1.0F);
    }
}

} // namespace

uint32_t register_lair_witch_doors(const AssetFor& asset_for) {
    struct Kind {
        uint16_t id;
        uint16_t model;
        GameFunction update;
    };
    const std::array kinds = {
        Kind{kLeftEye, kLeftEyeModel, update_eye},
        Kind{kRightEye, kRightEyeModel, update_eye},
        Kind{kHat, 0x4AD, update_hat},
        Kind{kCalendarDoor, 0x4D9, update_calendar_door},
        Kind{kSarcophagus, 0x509, update_sarcophagus},
    };
    uint32_t added = 0;
    for (const Kind& kind : kinds) {
        const bool eye = kind.id == kLeftEye || kind.id == kRightEye;
        ActorDef def;
        def.kazooie_id = kind.id;
        def.marker = eye ? kSwitchMarker : kPlainMarker;
        def.model = asset_for(kind.model);
        if (def.model == 0) continue;
        def.update = kind.update;
        def.flags_24 = kSolid | kReachesFar;
        def.flags_3c = kUsualFlags | kNoContact;
        if (eye) {
            def.function_2c = kDefaultMessages;
            def.on_message = on_eye_message;
        }
        if (kind.id == kSarcophagus) {
            constexpr float kStill = 1.0e8F;
            const uint16_t lid = asset_for(kLidAnimation);
            if (lid == 0) continue;
            def.flags_24 |= kBendsAtPoints;
            def.start_state = kLidShut;
            def.animations = {{},
                              {kStill, lid, kFrozenAtStart},
                              {1.0F, lid, kOnce},
                              {1.0F, lid, kFrozenAtEnd}};
        }
        if (register_actor(def)) added++;
    }
    return added;
}

} // namespace tooie::kazooie
