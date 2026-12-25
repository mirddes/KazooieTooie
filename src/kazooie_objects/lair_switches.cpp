#include <array>
#include <cmath>

#include "../kazooie_save.hpp"
#include "lair.hpp"
#include "lair_game.hpp"
#include "switches.hpp"

// The lair's witch switches, and the grate, pipes and bars that they move. From
// func_802D4928 in src/core2/code_4C020.c and src/lair/lairspawnqueue.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Not here yet: Kazooie's view of what each switch does. The switch for the
// flight pad changes nothing, because that pad is always there.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kBuster = actor::kOwnA;
constexpr uint32_t kPlayerHeight = actor::kOwnB;
constexpr uint32_t kPlayerFalls = actor::kOwnC;
constexpr uint16_t kSwitchMarker = 0x343; // as Tooie's own switches
constexpr uint16_t kPressAnimation = 0xD4;

struct Switch {
    uint16_t id;
    uint16_t model;
    std::array<uint8_t, 2> flags; // file progress, both set when pressed
};
constexpr std::array kSwitches = {
    Switch{0x214, 0x4AB, {0x1E, 0x1E}}, // the grate before a picture
    Switch{0x217, 0x4A9, {0x1F, 0x20}}, // two of Clanker's pipes
    Switch{0x219, 0x4AA, {0x21, 0x21}}, // and the third
    Switch{0x221, 0x4B5, {0x22, 0x23}}, // water
    Switch{0x222, 0x4B2, {0x24, 0x25}},
    Switch{0x223, 0x4B0, {0x26, 0x27}},
    Switch{0x23C, 0x4B8, {0x53, 0x54}}, // Click Clock Wood's podium
    Switch{0x248, 0x540, {0xC6, 0xC7}}, // the shock spring pad
};

struct Mover {
    uint16_t id;
    uint16_t model;
    uint32_t flag;
    float below;    // how far under its place in the map it waits
    float distance; // that it rises
    float speed;    // a frame
    bool goes_away; // once it has risen
    uint16_t start_sound;
    uint16_t end_sound;
};
constexpr std::array kMovers = {
    Mover{0x213, 0x4A8, kProgressFlags + 0x1E, 0, 380, 4, true, 0x9A, 0x7F},
    Mover{0x215, 0x4A4, kProgressFlags + 0x1F, 500, 500, 6, false, 0x3EC, 0x7F},
    Mover{0x216, 0x4A5, kProgressFlags + 0x20, 500, 500, 6, false, 0x3EC, 0x7F},
    Mover{0x218, 0x4A6, kProgressFlags + 0x21, 280, 280, 3, false, 0x3EC, 0x7F},
    // The bars under Grunty's statue, before the Jiggy from another world.
    Mover{0x21A, 0x4AC, kJiggyFlags + 0x37, 0, 200, 3, true, 0x9A, 0x7F},
};

template <typename List>
const auto& find(const List& list, const Thing& thing) {
    const uint32_t id = actor_id(thing.memory(), thing.actor()) - kActorBase;
    for (const auto& entry : list) {
        if (entry.id == id) return entry;
    }
    return list[0]; // never: only these are registered
}

Vector place_of(const Thing& thing) {
    const Vec at = thing.position();
    return {at.x, at.y, at.z};
}

// --- Switches ----------------------------------------------------------------

enum SwitchState : uint32_t { kUp = 1, kGoingDown = 2, kDown = 3 };

void press(Thing& thing) {
    lair_sound(thing.game(), 0x90, 1.0F, place_of(thing));
    thing.set_state(kGoingDown);
}

void update_switch(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    thing.watch_for_buster(kBuster);
    const bool struck = thing.buster_strikes(kPlayerHeight, kPlayerFalls, kSwitchReach,
                                             kSwitchTop);
    const Switch& which = find(kSwitches, thing);
    const bool pressed = save().flag(kProgressFlags + which.flags[1]);
    if (thing.state() == kUp && pressed) {
        thing.set_state(kDown); // on an earlier visit
    } else if (thing.state() == kUp && struck) {
        press(thing);
    } else if (thing.state() == kDown && !pressed) {
        thing.set_state(kUp); // the highest water has gone down again
    } else if (thing.state() == kGoingDown && thing.animation_done()) {
        for (const uint8_t flag : which.flags) {
            save().set_flag(kProgressFlags + flag, true);
        }
        thing.set_state(kDown);
    }
}

void on_switch_message(uint8_t* rdram, recomp_context* ctx) {
    const bool stood_on = static_cast<uint32_t>(ctx->r5) == kStoodOn;
    if (stood_on) {
        Thing thing(rdram, ctx);
        if (thing.state() == kUp && thing.buster_landed(kBuster)) {
            press(thing); // if the strike itself was missed
        }
    }
    ctx->r2 = stood_on;
}

// --- What they move ----------------------------------------------------------

constexpr uint32_t kHome = actor::kOwnA;  // f32 height in the map
constexpr uint32_t kRisen = actor::kOwnB; // f32
enum MoverStep : int32_t { kNew = 0, kWaiting, kRising, kThere };

void set_risen(Thing& thing, const Mover& mover, float risen) {
    thing.set_number(kRisen, risen);
    Vec at = thing.position();
    at.y = thing.number(kHome) - mover.below + risen;
    thing.set_position(at);
}

void update_mover(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    const Mover& mover = find(kMovers, thing);
    const bool wanted = save().flag(mover.flag);
    switch (thing.word(actor::kStep)) {
        case kNew:
            if (wanted && mover.goes_away) return thing.remove();
            thing.set_number(kHome, thing.position().y);
            set_risen(thing, mover, wanted ? mover.distance : 0.0F);
            thing.set_word(actor::kStep, wanted ? kThere : kWaiting);
            break;
        case kWaiting:
            if (!wanted) break;
            lair_sound_everywhere(thing.game(), rdram, mover.start_sound, 0.8F);
            thing.set_word(actor::kStep, kRising);
            break;
        case kRising: {
            const float risen = thing.number(kRisen) + mover.speed * thing.frames();
            if (risen < mover.distance) {
                set_risen(thing, mover, risen);
                break;
            }
            lair_sound_everywhere(thing.game(), rdram, mover.end_sound, 1.0F);
            if (mover.goes_away) return thing.remove();
            set_risen(thing, mover, mover.distance);
            thing.set_word(actor::kStep, kThere);
            break;
        }
        default: break;
    }
}

// --- The shock spring pad -----------------------------------------------------

// It circles the great urn once its switch is pressed. This unseen object puts
// Tooie's own pad there and moves it.
constexpr uint16_t kCirclingPad = 0x249;
constexpr uint16_t kShockSpringPad = 0x00B; // Tooie's own (pads.cpp)
constexpr uint16_t kUnseenMarker = 0x158;
constexpr uint32_t kPadActive = kProgressFlags + 0xC7;
constexpr float kDegreesAFrame = 2.5F;
constexpr float kRubsEvery = 20.0F; // frames

constexpr uint32_t kPad = actor::kOwnA;   // its marker
constexpr uint32_t kAngle = actor::kOwnB; // f32 degrees
constexpr uint32_t kRubbed = actor::kOwnC; // f32 frames since the last sound

Vec pad_place(const Thing& thing) {
    const float across = 2.0F * static_cast<float>(
        lair_layout_number(thing.memory(), thing.actor()));
    const Vector out = turn({across, 0.0F, 0.0F}, thing.number(kAngle));
    const Vec middle = thing.position();
    return {middle.x + out.x, middle.y, middle.z + out.z};
}

void update_circling_pad(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    if (thing.word(actor::kStep) == kNew) {
        if (lair_doors_on() && !save().flag(kPadActive)) return;
        thing.set_number(kAngle, thing.yaw());
        const gpr made = thing.spawn(kShockSpringPad, pad_place(thing));
        if (made == 0) return; // no room for it: try again
        thing.set_word(kPad, MEM_W(actor::kMarker, made));
        thing.set_word(actor::kStep, kThere);
        return;
    }
    thing.set_number(kAngle, std::fmod(thing.number(kAngle) +
                                           kDegreesAFrame * thing.frames(),
                                       360.0F));
    const Vec at = pad_place(thing);
    const gpr pad = thing.actor_of(thing.word(kPad));
    if (pad == 0) return;
    set_position(rdram, pad, {at.x, at.y, at.z});

    float rubbed = thing.number(kRubbed) + thing.frames();
    if (rubbed >= kRubsEvery) {
        rubbed = 0.0F;
        lair_sound(thing.game(), 0x3F6, 0.5F, {at.x, at.y, at.z});
    }
    thing.set_number(kRubbed, rubbed);
}

void draw_nothing(uint8_t*, recomp_context*) {}

} // namespace

void register_circling_pad() {
    ActorDef def;
    def.kazooie_id = kCirclingPad;
    def.marker = kUnseenMarker;
    def.model = 0xFFFF;
    def.update = update_circling_pad;
    def.update_second = {};
    def.draw = draw_nothing;
    register_actor(def);
}

uint32_t register_lair_switches(const AssetFor& asset_for) {
    const uint16_t press = asset_for(kPressAnimation);
    if (press == 0) return 0;
    uint32_t added = 0;
    for (const Switch& which : kSwitches) {
        ActorDef def;
        def.kazooie_id = which.id;
        def.marker = kSwitchMarker;
        def.model = asset_for(which.model);
        if (def.model == 0) continue;
        def.start_state = kUp;
        def.animations = {{}, {}, {0.15F, press, kOnce}, {0.15F, press, kFrozenAtEnd}};
        def.update = update_switch;
        def.flags_24 = kSolid | kBendsAtPoints;
        def.function_2c = kDefaultMessages;
        def.flags_3c = kUsualFlags | kNoContact;
        def.on_message = on_switch_message;
        if (register_actor(def)) added++;
    }
    return added;
}

uint32_t register_lair_movers(const AssetFor& asset_for) {
    uint32_t added = 0;
    for (const Mover& mover : kMovers) {
        ActorDef def;
        def.kazooie_id = mover.id;
        def.marker = kPlainMarker;
        def.model = asset_for(mover.model);
        if (def.model == 0) continue;
        def.update = update_mover;
        def.flags_24 = kSolid;
        def.flags_3c = kDoorFlags3c;
        if (register_actor(def)) added++;
    }
    return added;
}

} // namespace tooie::kazooie
