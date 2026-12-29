#include "caterpillars.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

#include "../kazooie_actors.hpp"
#include "../kazooie_enemies/port/eyrie_state.h"
#include "../kazooie_models.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_save.hpp"
#include "object_tools.hpp"
#include "pickup_counters.hpp"

// The caterpillars that Banjo collects in Click Clock Wood's summer and autumn, for the
// young eagle. From CCW/ch/caterpillar.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// As in Kazooie, they go into the pack, and near the eagle Banjo holds one over his head.
// The eagle decides when it is thrown: see ../kazooie_enemies/port/eyrie_shim.c.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kModel = 0x485; // Kazooie's
constexpr uint16_t kCrawls = 0x18D;
constexpr uint16_t kHangs = 0x18E;

constexpr uint32_t kHatched = kProgressFlags + 0xE6;
constexpr uint32_t kFedInSummer = kProgressFlags + 0xE7;
constexpr uint32_t kFirstOne = kVolatileFlags + 0xB2;
constexpr uint32_t kFirstOneText = 0xCC7;
constexpr uint32_t kAutumn = 0x45; // the map outside

constexpr uint32_t kSqueak = 0xAD;
constexpr uint32_t kPop = 0xC5;
constexpr uint32_t kDing = 0x2B;

constexpr float kReach = 50.0F;
constexpr float kPace = 65.0F; // a second, for the first part of each crawl
constexpr float kCrawlsUntil = 0.4F;
constexpr float kTurnsFrom = 0.65F;
constexpr float kSqueaksAt = 0.1F;
constexpr float kTurn = 100.0F; // degrees a second, at most
constexpr float kFar = 300.0F;  // to the next place, each way
constexpr float kNear = 50.0F;
constexpr float kThere = 10.0F;
constexpr float kStepHeight = 50.0F;
constexpr float kFlightSeconds = 0.3F;
constexpr float kArc = 50.0F;
constexpr float kHeldBelow = 25.0F; // where Banjo's hands would have it
constexpr float kHeldTurn = 90.0F;

constexpr uint32_t kHeldMarker = 0x8008FDEC;
constexpr uint32_t kHoldBits = 0x65; // u8 of the object
constexpr uint8_t kInHands = 0x80;
constexpr uint8_t kLetGo = 0x40;

enum Step : int32_t { kNew = 0, kCrawling = 1, kHeld = 2, kFlying = 3 };
enum State : uint32_t { kCrawlState = 1, kHangState = 2 };

// Its own memory.
constexpr uint32_t kHome = 0x0;  // where the layout has it
constexpr uint32_t kGoal = 0xC;  // or, in the air, where it was thrown from
constexpr uint32_t kTime = 0x18; // of the animation, or in the air, from 0 to 1
constexpr uint32_t kPutAt = 0x1C; // the height and yaw that Banjo's hands got from here
constexpr uint32_t kPutYaw = 0x20;
constexpr uint16_t kLocalSize = 0x24;

// The ones that are gone, until the player leaves the world.
struct Taken {
    uint32_t map;
    Vec home;
};
std::vector<Taken> g_taken;

bool is_taken(uint32_t map, const Vec& home) {
    if (!save().flag(kLevelFlags + KZ_CATERPILLARS_TAKEN)) g_taken.clear();
    return std::ranges::any_of(g_taken, [&](const Taken& taken) {
        return taken.map == map && distance(taken.home, home) < 1.0F;
    });
}
void take(uint32_t map, const Vec& home) {
    if (is_taken(map, home)) return;
    g_taken.push_back({map, home});
    save().set_flag(kLevelFlags + KZ_CATERPILLARS_TAKEN, true);
}

uint32_t held() {
    return save().flag_bits(kLevelFlags + KZ_CATERPILLARS_HELD, KZ_CATERPILLARS_HELD_BITS);
}

Vec read(Thing& thing, uint32_t offset) {
    uint8_t* const rdram = thing.memory();
    const gpr at = thing.local() + offset;
    return {read_float(rdram, at), read_float(rdram, at + 4), read_float(rdram, at + 8)};
}
void write(Thing& thing, uint32_t offset, const Vec& value) {
    uint8_t* const rdram = thing.memory();
    const gpr at = thing.local() + offset;
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}
float read_number(Thing& thing, uint32_t offset) {
    return read_float(thing.memory(), thing.local() + offset);
}
void write_number(Thing& thing, uint32_t offset, float value) {
    write_float(thing.memory(), thing.local() + offset, value);
}

bool in_hands(Thing& thing) {
    thing.game().call(kHeldMarker);
    const auto held_marker = static_cast<uint32_t>(thing.game().result());
    uint8_t* const rdram = thing.memory();
    return held_marker != 0 &&
           held_marker == static_cast<uint32_t>(MEM_W(actor::kMarker, thing.actor()));
}

// They come once the eagle has hatched, and outside in autumn only once he has eaten.
bool has_come(uint32_t map) {
    return save().flag(kHatched) && (map != kAutumn || save().flag(kFedInSummer));
}

void begin(Thing& thing) {
    uint8_t* const rdram = thing.memory();
    const bool banjos = (MEM_BU(kHoldBits, thing.actor()) & kInHands) != 0;
    if (banjos || in_hands(thing)) {
        thing.set_state(kHangState);
        // Not a height or yaw that anything has.
        write_number(thing, kPutAt, std::numeric_limits<float>::max());
        write_number(thing, kPutYaw, std::numeric_limits<float>::max());
        thing.set_word(actor::kStep, kHeld);
        return;
    }
    const uint32_t map = current_kazooie_map(rdram);
    const Vec home = thing.position();
    if (!has_come(map) || is_taken(map, home)) {
        thing.remove();
        return;
    }
    write(thing, kHome, home);
    write(thing, kGoal, home);
    write_number(thing, kTime, 0.0F);
    thing.set_state(kCrawlState, 0.0F);
    thing.set_animation_seconds(thing.game().random(1.9F, 2.1F));
    thing.set_word(actor::kStep, kCrawling);
}

// The ground there, unless it is a step up or down.
float ground(Thing& thing, const Vec& at) {
    const float height = thing.position().y;
    Vec floor;
    if (!thing.find_floor(at, floor)) return height;
    return std::abs(floor.y - height) > kStepHeight ? height : floor.y;
}

Vec next_goal(Thing& thing) {
    const Vec from = thing.position();
    const Vec home = read(thing, kHome);
    for (int i = 0; i < 10; i++) {
        Vec to = from;
        to.x += thing.game().random(-kFar, kFar);
        to.z += thing.game().random(-kFar, kFar);
        if (distance(from, to) < kNear || kz_eyrie_same_area(&home.x, &to.x) == 0) continue;
        to.y = ground(thing, to);
        return to;
    }
    return from;
}

void collect(Thing& thing) {
    const uint32_t before = held();
    take(current_kazooie_map(thing.memory()), read(thing, kHome));
    save().set_flag_bits(kLevelFlags + KZ_CATERPILLARS_HELD, before + 1,
                         KZ_CATERPILLARS_HELD_BITS);
    thing.sound(kPop);
    if (!save().flag(kFirstOne) && thing.remark(kFirstOneText, 4)) {
        save().set_flag(kFirstOne, true);
    }
    thing.remove();
    show_caterpillars(thing.game(), thing.memory(), before + 1, before);
}

void crawl(Thing& thing) {
    const float seconds = thing.frames() / 30.0F;
    const float before = read_number(thing, kTime);
    const float now = thing.animation_time();
    write_number(thing, kTime, now);

    Vec goal = read(thing, kGoal);
    if (distance(thing.position(), goal) < kThere) {
        goal = next_goal(thing);
        write(thing, kGoal, goal);
    }
    if (before <= kSqueaksAt && now > kSqueaksAt) {
        thing.sound(kSqueak, thing.game().random(0.78F, 0.81F));
    }
    const Vec at = thing.position();
    if (now > kTurnsFrom && flat_distance(at, goal) > 1.0F) {
        const float to = std::atan2(goal.x - at.x, goal.z - at.z) * 180.0F /
                         std::numbers::pi_v<float>;
        const float off = yaw_difference(thing.yaw(), to);
        const float side = std::abs(off) > 90.0F
                               ? std::copysign(1.0F, off)
                               : std::sin(off * std::numbers::pi_v<float> / 180.0F);
        thing.set_yaw(thing.yaw() + side * kTurn * seconds);
    }
    if (now <= kCrawlsUntil) {
        Vec to = ahead(at, thing.yaw(), kPace * seconds);
        to.y = ground(thing, to);
        thing.set_position(to);
    }
    if (thing.player_within(kReach) && held() < (1U << KZ_CATERPILLARS_HELD_BITS) - 1) {
        collect(thing);
    }
}

// Tooie puts what Banjo holds in his hands in every frame. A caterpillar goes a little
// lower and turned round, but only after Tooie has put it there again.
void hang(Thing& thing) {
    Vec at = thing.position();
    if (at.y != read_number(thing, kPutAt)) {
        at.y -= kHeldBelow;
        thing.set_position(at);
        write_number(thing, kPutAt, at.y);
    }
    if (thing.yaw() != read_number(thing, kPutYaw)) {
        thing.set_yaw(thing.yaw() + kHeldTurn);
        write_number(thing, kPutYaw, thing.yaw());
    }
}

void hold(Thing& thing) {
    uint8_t* const rdram = thing.memory();
    const uint8_t bits = MEM_BU(kHoldBits, thing.actor());
    if ((bits & kLetGo) != 0) { // the eagle has taken it off the count
        MEM_B(kHoldBits, thing.actor()) =
            static_cast<int8_t>(bits & ~(kInHands | kLetGo));
        write(thing, kGoal, thing.position());
        write_number(thing, kTime, 0.0F);
        thing.set_word(actor::kStep, kFlying);
    } else if (!in_hands(thing)) { // back into the pack
        thing.remove();
        show_caterpillars(thing.game(), rdram, held(), held());
    } else {
        hang(thing);
    }
}

void fly(Thing& thing) {
    const float part =
        std::min(read_number(thing, kTime) + thing.frames() / 30.0F / kFlightSeconds, 1.0F);
    write_number(thing, kTime, part);
    const Vec from = read(thing, kGoal);
    Vec to;
    kz_eyrie_beak(&to.x);
    thing.set_position({from.x + (to.x - from.x) * part,
                        from.y + (to.y - from.y) * part +
                            kArc * std::sin(part * std::numbers::pi_v<float>),
                        from.z + (to.z - from.z) * part});
    if (part < 1.0F) return;
    thing.music(kDing);
    thing.remove();
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    switch (thing.word(actor::kStep)) {
    case kNew: begin(thing); break;
    case kCrawling: crawl(thing); break;
    case kHeld: hold(thing); break;
    case kFlying: fly(thing); break;
    default: break;
    }
}

} // namespace

void register_caterpillars() {
    ActorDef def;
    def.kazooie_id = KZ_CATERPILLAR;
    def.marker = kPlainMarker;
    def.model = tooie_asset(kModel);
    def.start_state = kCrawlState;
    def.animations = {
        {},
        {2.0F, tooie_asset(kCrawls), kLoop},
        {2.0F, tooie_asset(kHangs), kLoop},
    };
    def.update = update;
    def.shadow_scale = 1.0F;
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.local_size = kLocalSize;
    register_actor(def);
}

} // namespace tooie::kazooie
