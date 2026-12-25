#include <algorithm>
#include <map>

#include "../kazooie_actors.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "carried_object.hpp"
#include "object_tools.hpp"
#include "treasure_cove.hpp"

// Captain Blubber, who wants the two gold pieces from his ship. From
// src/TTC/ch/blubber.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie).
//
// Different from Kazooie: at the end no camera moves, and he runs straight away
// from the player and is gone, where Kazooie has him follow a path.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kBlubber = 0x115;
constexpr uint16_t kGold = 0x2A;
constexpr uint32_t kShip = 0x05; // Kazooie's map
constexpr uint32_t kGoldWanted = 2;
constexpr uint32_t kJiggy = 0x14;

// Marked places.
constexpr uint16_t kHoldsGoldNear = 0x2B; // its radius says how near
constexpr uint16_t kFirstGold = 0x149;
constexpr uint16_t kSecondGold = 0x14A;
constexpr uint16_t kJiggyPlace = 0x14B;

// Level flags, for what Kazooie keeps in the objects themselves.
constexpr uint32_t kGoldHeld = 0x92;  // and the next: a number
constexpr uint32_t kGoldGiven = 0x94; // and the next
constexpr uint32_t kGoldTaken = 0x96;
constexpr uint32_t kMet = 0x9B;
constexpr uint32_t kSaidHalf = 0x9C;
constexpr uint32_t kGone = 0x9D;

enum State : uint32_t { kWalking = 1, kCrying = 2, kAsking = 3, kDancing = 4, kRunning = 5 };
enum Step : int32_t { kWaits = 0, kTurnsToPlayer = 1, kThanks = 2, kThanked = 3, kLeaves = 4 };

constexpr uint32_t kHomeX = actor::kOwnA; // and Y and Z
constexpr uint32_t kHeading = actor::kOwnD;

constexpr float kAwake = 2500.0F;
constexpr float kAsksWithin = 250.0F;
constexpr float kAsksBeyond = 80.0F;
constexpr float kGives = 200.0F;
constexpr float kPace = 4.0F; // a frame
constexpr float kRunPace = 8.0F;
constexpr float kTurn = 3.0F;
constexpr float kRoams = 400.0F;
constexpr float kCries = 0.007F; // the chance in each frame
constexpr float kWalksOn = 0.78F;
constexpr float kThanksAfter = 30.0F; // frames
constexpr float kRunsFor = 90.0F;
constexpr float kShrinksFor = 15.0F;
constexpr uint32_t kCry = 0x83;
constexpr uint32_t kFootstep = 0x26;

struct Place {
    Vec at;
    float radius;
};
std::map<uint16_t, Place> g_places;

const Place* place(uint16_t id) {
    const auto found = g_places.find(id);
    return found == g_places.end() ? nullptr : &found->second;
}

bool flag(uint32_t number) { return save().flag(kLevelFlags + number); }
void set_flag(uint32_t number) { save().set_flag(kLevelFlags + number, true); }

Vec home(const Thing& blubber) {
    return {blubber.number(kHomeX), blubber.number(kHomeX + 4), blubber.number(kHomeX + 8)};
}

void give_jiggy(Thing& blubber) {
    const Place* const marked = place(kJiggyPlace);
    blubber.give_jiggy(kJiggy, marked != nullptr ? marked->at : home(blubber));
}

void take_gold(Thing& blubber) {
    const Vec stands = blubber.position();
    const Place* const near = place(kHoldsGoldNear);
    const uint32_t given = save().flag_bits(kLevelFlags + kGoldGiven, 2);
    const Place* const lands = place(given == 0 ? kFirstGold : kSecondGold);
    const Vec player = blubber.player_position();
    if (near != nullptr ? flat_distance(player, near->at) > near->radius
                        : distance(player, stands) > kRoams) {
        return;
    }
    if (take_carried(blubber, kGold, kAwake, kGives, lands != nullptr ? lands->at : stands)) {
        set_flag(kMet);
    }
}

void roam(Thing& blubber) {
    const float frames = blubber.frames();
    if (blubber.state() == kWalking) {
        if (blubber.game().chance(kCries * frames)) return blubber.set_state(kCrying, 0.0F);
        blubber.turn_towards(blubber.number(kHeading), kTurn);
        if (!blubber.walk(kPace * frames, blubber.yaw(), home(blubber), kRoams) &&
            yaw_difference(blubber.yaw(), blubber.number(kHeading)) == 0.0F) {
            blubber.set_number(kHeading,
                               blubber.yaw() + blubber.game().random(120.0F, 180.0F));
        }
        if (blubber.animation_at(0.14F) || blubber.animation_at(0.68F)) {
            blubber.sound(kFootstep, 0.8F);
        }
        return;
    }
    if (blubber.animation_at(0.3F)) blubber.sound(kCry, 0.95F);
    if (blubber.animation_at(0.53F)) blubber.sound(kCry, 0.93F);
    if (blubber.animation_at(0.72F)) blubber.sound(kCry, 0.91F);
    if (blubber.animation_at(0.99F) && blubber.game().chance(kWalksOn)) {
        blubber.set_state(kWalking, 0.0F);
    }
}

void wait_for_gold(Thing& blubber) {
    if (!blubber.player_within(kAwake)) return;
    const uint32_t given = save().flag_bits(kLevelFlags + kGoldGiven, 2);
    if (given >= kGoldWanted) {
        blubber.set_word(actor::kStep, kTurnsToPlayer);
        blubber.set_number(actor::kTimer, 0.0F);
        blubber.set_state(kWalking, 0.0F);
        return;
    }
    if (blubber.state() == kAsking) {
        if (!blubber.someone_talks()) blubber.set_state(kCrying, 0.0F);
        return;
    }
    take_gold(blubber);
    if (given == 1 && !flag(kSaidHalf)) {
        if (has_carried(kGold)) {
            set_flag(kSaidHalf); // he has brought both
        } else if (blubber.remark(0xA0C, 4)) {
            set_flag(kSaidHalf);
        }
    }
    if (!flag(kMet) && given == 0 && !has_carried(kGold) && blubber.player_within(kAsksWithin) &&
        !blubber.player_within(kAsksBeyond) && blubber.say(0xA0B, 0xE)) {
        set_flag(kMet);
        blubber.set_state(kAsking, 0.0F);
        return;
    }
    roam(blubber);
}

void thanked(Game&, uint8_t* rdram, gpr blubber) {
    if (blubber != 0) MEM_W(actor::kStep, blubber) = kThanked;
}

void leave(Thing& blubber) {
    const float before = blubber.number(actor::kTimer);
    const float frames = blubber.frames();
    const float after = before + frames;
    blubber.set_number(actor::kTimer, after);
    Vec at = ahead(blubber.position(), blubber.yaw(), kRunPace * frames);
    Vec floor;
    if (blubber.find_floor(at, floor)) at.y = floor.y;
    blubber.set_position(at);
    if (blubber.animation_at(0.5F) || blubber.animation_at(0.97F)) {
        blubber.sound(kFootstep, 0.8F);
    }
    if (after > kRunsFor - kShrinksFor) blubber.set_scale(blubber.scale() * 0.8F);
    if (after >= kRunsFor) blubber.remove();
}

void init(uint8_t* rdram, recomp_context* ctx) {
    Thing blubber(rdram, ctx);
    const Vec at = blubber.position();
    blubber.set_number(kHomeX, at.x);
    blubber.set_number(kHomeX + 4, at.y);
    blubber.set_number(kHomeX + 8, at.z);
    blubber.set_number(kHeading, blubber.yaw());
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing blubber(rdram, ctx);
    switch (blubber.word(actor::kStep)) {
    case kWaits:
        if (flag(kGone)) { // earlier in this visit; the Jiggy may still be there
            give_jiggy(blubber);
            blubber.remove();
            return;
        }
        wait_for_gold(blubber);
        break;
    case kTurnsToPlayer:
        blubber.turn_towards(blubber.yaw_to_player(), kTurn);
        blubber.set_number(actor::kTimer, blubber.number(actor::kTimer) + blubber.frames());
        if (blubber.number(actor::kTimer) < kThanksAfter) break;
        if (!blubber.say(save().flag(kJiggyFlags + kJiggy) ? 0xA2A : 0xA0D, 0xF, thanked)) break;
        if (blubber.word(actor::kStep) == kTurnsToPlayer) blubber.set_word(actor::kStep, kThanks);
        blubber.set_state(kDancing, 0.0F);
        break;
    case kThanked:
        if (!flag(kGone)) {
            set_flag(kGone);
            give_jiggy(blubber);
        }
        if (!blubber.animation_at(0.99F)) break;
        blubber.set_word(actor::kStep, kLeaves);
        blubber.set_number(actor::kTimer, 0.0F);
        blubber.set_solid(false);
        blubber.set_yaw(blubber.yaw_to_player() + 180.0F);
        blubber.set_state(kRunning, 0.0F);
        break;
    case kLeaves: leave(blubber); break;
    default: break;
    }
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kShowPart = 0x800DF744; // (part, whether)
    constexpr uint32_t kDraw = 0x80101870;
    const gpr actor = ctx->r4;
    const gpr list = ctx->r5;
    Game game(rdram, ctx);
    game.call(kShowPart, 4, 0);
    game.call(kDraw, actor, list);
}

} // namespace

void remember_cove(const std::vector<Record>& records) {
    g_places.clear();
    for (const Record& record : records) {
        if (record.id != kHoldsGoldNear &&
            (record.id < kFirstGold || record.id > kJiggyPlace)) {
            continue;
        }
        if (record.category != 6 && record.category != 7 && record.category != 8) continue;
        g_places[record.id] = {{static_cast<float>(record.position[0]),
                                static_cast<float>(record.position[1]),
                                static_cast<float>(record.position[2])},
                               static_cast<float>(record.radius)};
    }
}

void register_blubber() {
    const uint16_t cry = tooie_asset(0xB6);
    ActorDef def;
    def.kazooie_id = kBlubber;
    def.marker = kPlainMarker;
    def.model = tooie_asset(0x370);
    def.start_state = kWalking;
    def.animations = {
        {},
        {2.0F, tooie_asset(0xB5), kLoop},
        {2.0F, cry, kLoop},
        {2.0F, cry, kLoop},
        {1.4F, tooie_asset(0xB7), kLoop},
        {0.8F, tooie_asset(0xB8), kLoop},
    };
    def.init = init;
    def.update = update;
    def.draw = draw;
    def.shadow_scale = 1.8F;
    def.flags_24 = kSolid;
    def.flags_3c = kUsualFlags | kNoContact;
    register_actor(def);

    register_carried({.kazooie_id = kGold,
                      .model = 0x3C7,
                      .level_flag_given = kGoldGiven,
                      .level_flag_held = kGoldHeld,
                      .first_time_flag = 0x9,
                      .tune = 0x2B,
                      .count = kGoldWanted,
                      .home_map = kShip,
                      .level_flag_taken = kGoldTaken});
}

} // namespace tooie::kazooie
