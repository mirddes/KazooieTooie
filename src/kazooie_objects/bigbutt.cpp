#include <algorithm>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"

// Bigbutt, the bull: grazes, charges at the player, and can be knocked over but
// not beaten. From core2/ch/bigbutt.c.
//
// Different from Kazooie: he keeps to a circle around where he starts, and has
// no dust.
namespace tooie::kazooie {
namespace {

enum State : uint32_t {
    kEat = 1,
    kWander = 2,
    kTrot = 3,
    kSlide = 4,
    kButt = 5,
    kPawGround = 6,
    kFace = 8, // turns to the player
    kCharge = 9,
    kOw = 12,
    kFall = 13,
    kLieThere = 14,
    kGetUp = 15,
};

// Tooie's marker for its warrior: it hurts the player who touches it, and every
// attack works on it.
constexpr uint16_t kEnemyMarker = 0x15A;

constexpr uint32_t kSpeed = actor::kNumber; // a frame
constexpr uint32_t kAim = actor::kStep;     // the yaw he turns to
constexpr uint32_t kHomeX = actor::kOwnA;
constexpr uint32_t kHomeZ = actor::kOwnB;
constexpr uint32_t kCalm = actor::kOwnC; // frames before he minds the player
constexpr uint32_t kPaws = actor::kOwnD; // scrapes left before he charges

constexpr float kLimit = 1500.0F; // from where he starts
constexpr float kNotices = 1200.0F;
constexpr float kSlidesFrom = 320.0F;
constexpr float kChargesSooner = 300.0F;
constexpr float kFirstSpeed = 13.0F;
constexpr float kTopSpeed = 30.0F;
constexpr float kSpeedsUp = 0.15F;
constexpr float kLunge = 5.7F;
constexpr float kLiesFor = 120.0F; // frames
constexpr float kCalmFor = 150.0F;
constexpr int32_t kPawings = 3;

Vec home(const Thing& bull) {
    return {bull.number(kHomeX), 0.0F, bull.number(kHomeZ)};
}

bool step(Thing& bull) {
    return bull.walk(bull.number(kSpeed) * bull.frames(), bull.yaw(), home(bull),
                     kLimit);
}

bool faces(const Thing& bull, float yaw, float within) {
    return std::abs(yaw_difference(bull.yaw(), yaw)) <= within;
}

// Turns away by some angle between these, to either side.
void aim_aside(Thing& bull, float from, float least, float most) {
    const float turn = bull.game().random(least, most);
    bull.set_number(kAim, from + (bull.game().chance(0.5F) ? turn : -turn));
}

void wander(Thing& bull) {
    bull.set_number(kSpeed, bull.game().random(3.5F, 4.9F));
    bull.set_state(kWander);
}

void lose_interest(Thing& bull) {
    wander(bull);
    aim_aside(bull, bull.number(kAim), 135.0F, 175.0F);
    bull.set_number(kCalm, kCalmFor);
}

void notice(Thing& bull) {
    if (bull.number(kCalm) > 0.0F) {
        bull.set_number(kCalm, bull.number(kCalm) - bull.frames());
    } else if (bull.player_within(kNotices)) {
        bull.set_state(kFace);
    }
}

// Things that happen about every `frames` frames.
bool now_and_then(Thing& bull, float frames) {
    return bull.game().chance(bull.frames() / frames);
}

void moo(Thing& bull) {
    if (bull.animation_at(0.4F) && bull.game().chance(0.14F)) {
        bull.sound(0x2B, bull.game().random(0.9F, 1.1F));
    }
}

void charge(Thing& bull) {
    if (bull.animation_at(0.35F)) bull.sound(0x2E);
    bull.set_number(kSpeed, std::min(kTopSpeed, bull.number(kSpeed) +
                                                    kSpeedsUp * bull.frames()));
    bull.set_number(kAim, bull.yaw_to_player());
    bull.turn_towards(bull.number(kAim), 9.0F);
    if (!step(bull)) {
        lose_interest(bull);
    } else if (bull.player_within(kSlidesFrom)) {
        bull.set_state(kSlide);
        bull.set_number(kSpeed, bull.number(kSpeed) + kLunge);
        bull.sound(0x18);
    }
}

void slide(Thing& bull) {
    const bool stopping = bull.animation_done();
    if (!stopping) bull.turn_towards(bull.yaw_to_player(), 1.0F);
    step(bull);
    if (!stopping) return;
    const float slower = bull.player_within(250.0F) ? 0.8F : 1.2F;
    const float speed = bull.number(kSpeed) - slower * bull.frames();
    bull.set_number(kSpeed, std::max(0.0F, speed));
    if (speed > 0.0F) return;
    bull.set_state(kEat, 0.65F);
    bull.sound(0x19);
}

void act(Thing& bull) {
    switch (bull.state()) {
    case kEat:
        moo(bull);
        if (bull.animation_at(0.55F) && bull.game().chance(0.35F)) {
            wander(bull);
            aim_aside(bull, bull.yaw(), 10.0F, 45.0F);
        }
        notice(bull);
        break;
    case kWander:
    case kTrot:
        moo(bull);
        bull.turn_towards(bull.number(kAim), bull.state() == kTrot ? 3.0F : 2.0F);
        if (!step(bull) && faces(bull, bull.number(kAim), 3.0F)) {
            aim_aside(bull, bull.yaw(), 90.0F, 150.0F);
        }
        if (now_and_then(bull, 16.0F)) {
            aim_aside(bull, bull.number(kAim), 10.0F, 20.0F);
        }
        if (bull.state() == kTrot) {
            if (now_and_then(bull, 200.0F)) wander(bull);
        } else if (now_and_then(bull, 400.0F)) {
            bull.set_state(kEat, 0.16F);
        } else if (now_and_then(bull, 120.0F)) {
            bull.set_state(kTrot);
            bull.set_number(kSpeed, bull.game().random(7.1F, 8.4F));
        }
        notice(bull);
        break;
    case kFace:
        bull.turn_towards(bull.yaw_to_player(), 4.0F);
        if (!bull.player_within(kNotices)) {
            bull.set_state(kEat, 0.16F);
        } else if (faces(bull, bull.yaw_to_player(), 3.0F)) {
            bull.set_word(kPaws, kPawings);
            bull.set_state(kPawGround);
        }
        break;
    case kPawGround:
        if (bull.animation_at(0.35F)) {
            bull.sound(0x3C);
            bull.set_word(kPaws, bull.word(kPaws) - 1);
        }
        if (!bull.player_within(kNotices)) {
            bull.set_state(kEat, 0.16F);
        } else if (!faces(bull, bull.yaw_to_player(), 33.0F)) {
            bull.set_state(kFace);
        } else if (bull.word(kPaws) <= 0 ||
                   (bull.word(kPaws) < kPawings &&
                    bull.player_within(kChargesSooner))) {
            bull.set_number(kSpeed, kFirstSpeed);
            bull.set_state(kCharge);
        }
        break;
    case kCharge: charge(bull); break;
    case kSlide: slide(bull); break;
    case kButt:
        if (bull.animation_done()) lose_interest(bull);
        break;
    case kOw:
    case kGetUp:
        if (bull.animation_done()) bull.set_state(kEat, 0.65F);
        break;
    case kFall:
        if (!bull.animation_done()) break;
        bull.set_state(kLieThere);
        bull.set_marker_kind(kPlainMarker);
        bull.set_number(actor::kTimer, kLiesFor);
        break;
    case kLieThere:
        bull.set_number(actor::kTimer, bull.number(actor::kTimer) - bull.frames());
        if (bull.number(actor::kTimer) > 0.0F) break;
        bull.set_marker_kind(kEnemyMarker);
        bull.restore_health();
        bull.set_state(kGetUp);
        break;
    default: break;
    }
}

void init(uint8_t* rdram, recomp_context* ctx) {
    Thing bull(rdram, ctx);
    const Vec at = bull.position();
    bull.set_number(kHomeX, at.x);
    bull.set_number(kHomeZ, at.z);
    bull.set_number(kAim, bull.yaw());
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing bull(rdram, ctx);
    act(bull);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    const bool ours =
        message == kTouched || message == kHurt || message == kKilled;
    if (ours) {
        Thing bull(rdram, ctx);
        bull.restore_health();
        const uint32_t state = bull.state();
        const bool down = state == kFall || state == kLieThere || state == kGetUp;
        if (message == kTouched) {
            if (state == kSlide && bull.number(kSpeed) >= 5.0F &&
                faces(bull, bull.yaw_to_player(), 80.0F)) {
                bull.set_state(kButt);
                bull.sound(0x1E);
            }
        } else if (!down) {
            bull.set_state(message == kHurt ? kOw : kFall);
            bull.sound(message == kHurt ? 0x2B : 0x143);
        }
    }
    ctx->r2 = ours;
}

} // namespace

void register_bigbutt() {
    const uint16_t eat = tooie_asset(0x33);
    const uint16_t walk = tooie_asset(0x36);
    const uint16_t run = tooie_asset(0x10);
    const uint16_t fall = tooie_asset(0x254);
    ActorDef def;
    def.kazooie_id = mm::kBigbutt;
    def.marker = kEnemyMarker;
    def.model = tooie_asset(0x353);
    def.start_state = kEat;
    // In the order of Kazooie's states. 7 and 10 are never used.
    def.animations = {
        {},
        {5.5F, eat, kLoop},
        {0.7F, walk, kLoop},
        {0.8F, run, kLoop},
        {0.9F, tooie_asset(0x21), kOnce},
        {1.1F, tooie_asset(0x32), kOnce},
        {0.6F, tooie_asset(0x35), kLoop},
        {},
        {1.3F, walk, kLoop},
        {0.6F, run, kLoop},
        {},
        {1.3F, walk, kLoop},
        {0.7F, tooie_asset(0x253), kOnce},
        {1.1F, fall, kOnce},
        {1.1F, fall, kFrozenAtEnd},
        {1.0F, tooie_asset(0x255), kOnce},
    };
    def.init = init;
    def.update = update;
    def.unknown_18 = 3200;
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
