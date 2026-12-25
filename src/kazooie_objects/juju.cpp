#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <string_view>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"
#include "tooie_recomp.h"

// Juju, the totem pole: four turning heads. An egg in the mouth of the lowest
// one makes it go and the rest drop, and the fourth leaves a Jiggy. From
// MM/ch/juju.c and MM/ch/jujuhitbox.c.
//
// One unseen object looks after the four heads. Kazooie counts an egg that hits
// anything near the foot of the pole; here it has to hit the lowest head.
namespace tooie::kazooie {
namespace {

constexpr int32_t kHeads = 4;
constexpr float kHeadHeight = 250.0F;
constexpr uint16_t kEggTargetMarker = 0x155; // only eggs can hurt it

// --- A head

enum HeadStep : int32_t {
    kTurning = 0,
    kWaitingToFall = 1,
    kFalling = 2,
    kGoing = 3,
};
constexpr uint32_t kWasHit = actor::kNumber;
constexpr uint32_t kTurnSpeed = actor::kOwnA; // degrees a frame
constexpr uint32_t kFallTo = actor::kOwnB;

constexpr float kFallSpeed = 25.0F; // these three a frame
constexpr float kGoSpeed = 100.0F;
constexpr float kGoShrink = 0.85F;
constexpr float kGoFrames = 12.0F;
constexpr float kMouth = 90.0F; // how far to either side of it an egg may come

void head_update(uint8_t* rdram, recomp_context* ctx) {
    Thing head(rdram, ctx);
    const float frames = head.frames();
    const float timer = head.number(actor::kTimer) - frames;
    head.set_number(actor::kTimer, timer);
    Vec at = head.position();
    switch (head.word(actor::kStep)) {
    case kTurning:
        head.set_yaw(head.yaw() + head.number(kTurnSpeed) * frames);
        break;
    case kWaitingToFall:
        if (timer <= 0.0F) head.set_word(actor::kStep, kFalling);
        break;
    case kFalling:
        at.y = std::max(at.y - kFallSpeed * frames, head.number(kFallTo));
        head.set_position(at);
        if (at.y > head.number(kFallTo)) break;
        head.set_word(actor::kStep, kTurning);
        head.sound(0x3);
        break;
    case kGoing:
        head.set_solid(false); // eggs and Banjo go through it, as in Kazooie
        if (timer <= 0.0F) {
            head.remove();
            break;
        }
        head.set_position(ahead(at, head.yaw() + 180.0F, kGoSpeed * frames));
        head.set_scale(head.scale() * (1.0F - (1.0F - kGoShrink) * frames));
        break;
    default: break;
    }
}

void head_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    // An egg that didn't count gave the head its health back, all 99 of it, so
    // from then on Tooie says that it is hurt, not killed.
    const bool hit = message == kHurt || message == kKilled;
    if (hit) {
        Thing head(rdram, ctx);
        head.restore_health();
        const float off = yaw_difference(head.yaw(), head.yaw_to_player());
        if (off > -kMouth && off < kMouth) head.set_word(kWasHit, 1);
    }
    ctx->r2 = message == kTouched || hit;
}

// --- The pole

enum PoleStep : int32_t { kNew = 0, kStanding = 1, kWon = 2 };
constexpr float kTalkWithin = 250.0F;
constexpr float kTalkBeyond = 80.0F;
constexpr float kFirstWait = 3.0F; // frames, and then more for each head above
constexpr float kNextWait = 5.0F;
constexpr float kJiggyAfter = 37.5F;
constexpr float kJiggyHeight = 20.0F;

uint32_t heads_gone() { return save().flag_bits(kLevelFlags + mm::kHeadsGone, 3); }

// Fewer heads turn faster.
float turn_speed(int32_t heads) {
    return static_cast<float>(11 - heads * 2) / 2.0F;
}

// The markers of the heads, lowest first; 0 for one that has gone.
class Heads {
public:
    explicit Heads(Thing& pole) : pole_(pole) {}
    gpr marker(int32_t index) {
        uint8_t* const rdram = pole_.memory();
        const gpr list = pole_.local();
        return list == 0 ? 0 : MEM_W(index * 4, list);
    }
    void set_marker(int32_t index, gpr marker) {
        uint8_t* const rdram = pole_.memory();
        const gpr list = pole_.local();
        if (list != 0) MEM_W(index * 4, list) = static_cast<int32_t>(marker);
    }
    gpr actor(int32_t index) {
        const gpr marker = this->marker(index);
        return marker == 0 ? 0 : pole_.actor_of(marker);
    }

private:
    Thing& pole_;
};

void give_jiggy(Thing& pole) {
    Vec at = pole.position();
    at.y += kJiggyHeight;
    pole.give_jiggy(mm::kJujuJiggy, at);
}

void set_up(Thing& pole) {
    uint8_t* const rdram = pole.memory();
    Heads heads(pole);
    for (int32_t i = 0; i < kHeads; i++) heads.set_marker(i, 0);
    const auto gone = static_cast<int32_t>(heads_gone());
    if (gone >= kHeads) { // the Jiggy may still be waiting to be picked up
        give_jiggy(pole);
        pole.remove();
        return;
    }
    Vec at = pole.position();
    for (int32_t i = gone; i < kHeads; i++) {
        const gpr head = pole.spawn(mm::kJujuHead, at, pole.yaw());
        at.y += kHeadHeight;
        if (head == 0) continue;
        write_float(rdram, head + kTurnSpeed, turn_speed(kHeads - gone));
        // Its marker stays where it is; the object may move.
        heads.set_marker(i, MEM_W(actor::kMarker, head));
    }
    pole.set_word(actor::kStep, kStanding);
}

bool steady(Thing& pole, Heads& heads, int32_t from) {
    uint8_t* const rdram = pole.memory();
    for (int32_t i = from; i < kHeads; i++) {
        const gpr head = heads.actor(i);
        if (head != 0 && MEM_W(actor::kStep, head) != kTurning) return false;
    }
    return true;
}

void drop(Thing& pole, Heads& heads, int32_t lowest) {
    uint8_t* const rdram = pole.memory();
    const gpr hit = heads.actor(lowest);
    MEM_W(actor::kStep, hit) = kGoing;
    write_float(rdram, hit + actor::kTimer, kGoFrames);
    heads.set_marker(lowest, 0);
    const int32_t gone = lowest + 1;
    save().set_flag_bits(kLevelFlags + mm::kHeadsGone, gone, 3);
    pole.sound(0x3F6);

    float wait = kFirstWait;
    for (int32_t i = gone; i < kHeads; i++, wait += kNextWait) {
        const gpr head = heads.actor(i);
        if (head == 0) continue;
        MEM_W(kWasHit, head) = 0;
        MEM_W(actor::kStep, head) = kWaitingToFall;
        write_float(rdram, head + actor::kTimer, wait);
        write_float(rdram, head + kFallTo,
                    position_of(rdram, head).y - kHeadHeight);
        write_float(rdram, head + kTurnSpeed, turn_speed(kHeads - gone));
    }
    if (gone < kHeads) {
        pole.music(0x2B);
        return;
    }
    pole.music(0x2D);
    pole.set_word(actor::kStep, kWon);
    pole.set_number(actor::kTimer, kJiggyAfter);
}

// KT_JUJU_TEST=1 beats the pole without a player: every three seconds it follows
// the path of an egg to the foot of the pole with Tooie's own search, logs what
// is in the way and counts it if it is the lowest head. KT_JUJU_TEST=old does
// the same with heads that leave their collision behind when they fall.
constexpr uint32_t kEggSearch = 0x800CD820; // (marker, from, to, radius)
constexpr uint32_t kTestRoom = kHeads * 4;  // two vectors, after the markers
constexpr float kEggRadius = 38.0F;

std::string_view test_mode() {
    static const char* const mode = std::getenv("KT_JUJU_TEST");
    return mode == nullptr ? std::string_view{} : std::string_view{mode};
}

void test(Thing& pole, Heads& heads, int32_t lowest) {
    uint8_t* const rdram = pole.memory();
    const float wait = pole.number(actor::kTimer) - pole.frames();
    pole.set_number(actor::kTimer, wait);
    const gpr room = pole.local();
    const gpr head = heads.actor(lowest);
    if (wait > 0.0F || room == 0 || head == 0 || !steady(pole, heads, lowest)) return;
    pole.set_number(actor::kTimer, 90.0F);
    const Vec foot = pole.position();
    const float path[6] = {foot.x + 400.0F, foot.y + 60.0F, foot.z,
                           foot.x,          foot.y + 60.0F, foot.z};
    for (uint32_t i = 0; i < 6; i++) write_float(rdram, room + kTestRoom + i * 4, path[i]);
    pole.game().call(kEggSearch, MEM_W(actor::kMarker, pole.actor()), room + kTestRoom,
                     room + kTestRoom + 12, std::bit_cast<int32_t>(kEggRadius));
    const gpr met = pole.game().result();
    int32_t which = -1;
    for (int32_t i = 0; i < kHeads; i++) {
        if (met != 0 && heads.marker(i) == met) which = i;
    }
    const gpr prop = MEM_W(0, heads.marker(lowest));
    std::fprintf(stderr,
                 "[juju] lowest head %d: drawn at height %.0f, touched at %d; an egg "
                 "at the foot meets %s %d\n",
                 lowest, position_of(rdram, head).y, MEM_H(6, prop),
                 met == 0 ? "nothing" : "head", which);
    if (which == lowest) MEM_W(kWasHit, head) = 1;
}

void stand(Thing& pole) {
    uint8_t* const rdram = pole.memory();
    if (!mm::level_flag(mm::kMetJuju) && pole.player_within(kTalkWithin) &&
        !pole.player_within(kTalkBeyond) && pole.remark(0xB44)) {
        mm::set_level_flag(mm::kMetJuju);
    }
    Heads heads(pole);
    const auto lowest = static_cast<int32_t>(heads_gone());
    if (lowest >= kHeads) return;
    if (!test_mode().empty()) test(pole, heads, lowest);
    for (int32_t i = lowest; i < kHeads; i++) {
        const gpr head = heads.actor(i);
        if (head == 0) continue;
        const bool hit = MEM_W(kWasHit, head) != 0;
        MEM_W(kWasHit, head) = 0; // the others only count once they are lowest
        if (i == lowest && hit && steady(pole, heads, lowest)) {
            drop(pole, heads, lowest);
            return;
        }
    }
}

void pole_update(uint8_t* rdram, recomp_context* ctx) {
    Thing pole(rdram, ctx);
    switch (pole.word(actor::kStep)) {
    case kNew: set_up(pole); break;
    case kStanding: stand(pole); break;
    case kWon:
        pole.set_number(actor::kTimer, pole.number(actor::kTimer) - pole.frames());
        if (pole.number(actor::kTimer) > 0.0F) break;
        give_jiggy(pole);
        pole.remove();
        break;
    default: break;
    }
}

} // namespace

void register_juju() {
    ActorDef pole;
    pole.kazooie_id = mm::kJujuTotem;
    pole.marker = kPlainMarker;
    pole.model = 0; // nothing to see
    pole.update = pole_update;
    pole.draw = 0x8010A730U; // draws nothing
    pole.local_size = kTestRoom + 24;
    pole.flags_3c = 0x80000602; // as Tooie's other unseen objects
    register_actor(pole);

    ActorDef head;
    head.kazooie_id = mm::kJujuHead;
    head.marker = kEggTargetMarker;
    head.model = tooie_asset(0x2E6);
    head.update = head_update;
    head.draw = 0x80101870U;
    head.flags_24 = kSolid;
    head.function_2c = kDefaultMessages;
    head.flags_3c = kUsualFlags | (test_mode() == "old" ? 0x2000U : 0U);
    head.on_message = head_message;
    register_actor(head);
}

} // namespace tooie::kazooie
