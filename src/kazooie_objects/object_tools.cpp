#include "object_tools.hpp"
#include "../kazooie_audio.hpp"
#include "lair_game.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_save.hpp"
#include "drill_rules.hpp"
#include "tooie_recomp.h"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kActorOfMarker = 0x80106790;
constexpr uint32_t kFirstActor = 0x801067C4;
constexpr uint32_t kNextActor = 0x8010682C;
constexpr uint32_t kSpawnObject = 0x80108474;
constexpr uint32_t kLocalMemory = 0x80100094;
constexpr uint32_t kSetState = 0x80102424;
constexpr uint32_t kSetAnimationTime = 0x80101EE4;
constexpr uint32_t kSetAnimationSeconds = 0x80101CDC;
constexpr uint32_t kAnimationIsAt = 0x80101E14;
constexpr uint32_t kAnimationDone = 0x80101DDC;
constexpr uint32_t kAnimationOf = 0x80104248;
constexpr uint32_t kAnimationTime = 0x8008B2B4;
constexpr uint32_t kAnimationDirection = 0x8008B188;
constexpr uint32_t kPlayerStates = 0x80135490; // a pointer for each player
constexpr uint32_t kMovementState = 0x8009E6F8;
constexpr uint32_t kPlayerAttack = 0x800F52B8; // (player, marker)
constexpr int32_t kBeakBusterState = 0x0F;
constexpr int32_t kBillDrillState = 0xB6;
constexpr float kFallsBy = 4.0F; // in a frame, at the least
constexpr float kLandsWithin = 8.0F; // frames after a beak buster
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00;
constexpr uint32_t kReferencePoint = 0x800DBEFC;
constexpr uint32_t kLineMeetsMap = 0x800BEF00;

constexpr uint32_t kForwardsByte = 0x1B; // of an animation, bit 7
constexpr uint32_t kMapParts = 0x004A0021; // what Tooie's own objects bump into
constexpr uint32_t kKindOffset = 0x24; // of a marker, in the top 10 bits
constexpr uint32_t kSolidByte = 0xB; // of a prop
constexpr uint8_t kSolidBit = 0x8;
constexpr uint32_t kRemovedByte = 0x65; // of an object
constexpr uint8_t kRemovedBit = 0x2;
constexpr float kFramesASecond = 30.0F;
constexpr float kLongestFrame = 3.0F; // in frames, after a pause

// For walking.
constexpr float kChest = 60.0F;
constexpr float kReach = 60.0F;
constexpr float kStepUp = 60.0F;
constexpr float kStepDown = 60.0F;

constexpr float kFloorAbove = 100.0F;
constexpr float kFloorBelow = 2000.0F;

gpr bits(float value) { return static_cast<gpr>(std::bit_cast<int32_t>(value)); }

float wrap(float yaw) {
    yaw = std::fmod(yaw, 360.0F);
    return yaw < 0.0F ? yaw + 360.0F : yaw;
}

Vec read_vec(uint8_t* rdram, gpr at) {
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

void write_vec(uint8_t* rdram, gpr at, const Vec& value) {
    write_float(rdram, at, value.x);
    write_float(rdram, at + 4, value.y);
    write_float(rdram, at + 8, value.z);
}

} // namespace

float distance(const Vec& a, const Vec& b) {
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

float flat_distance(const Vec& a, const Vec& b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}

float yaw_difference(float from, float to) {
    const float turn = wrap(to - from);
    return turn >= 180.0F ? turn - 360.0F : turn;
}

Vec ahead(const Vec& from, float yaw, float length) {
    const float angle = yaw * std::numbers::pi_v<float> / 180.0F;
    return {from.x + std::sin(angle) * length, from.y,
            from.z + std::cos(angle) * length};
}

Vec position_of(uint8_t* rdram, gpr actor) {
    return read_vec(rdram, actor + actor::kPosition);
}

uint32_t actor_id(uint8_t* rdram, gpr actor) {
    return static_cast<uint32_t>(MEM_W(0x6C, actor)) >> 9 & 0xFFF;
}

Thing::Thing(uint8_t* rdram, recomp_context* ctx, gpr actor)
    : rdram_(rdram), ctx_(ctx), stack_(ctx), game_(rdram, ctx),
      marker_(MEM_W(actor::kMarker, actor)), actor_(actor) {}

void Thing::refresh() { actor_ = actor_of(marker_); }

gpr Thing::actor_of(gpr marker) {
    game_.call(kActorOfMarker, marker);
    return game_.result();
}

void Thing::each_actor(const std::function<void(gpr actor)>& see) {
    uint8_t* const rdram = rdram_;
    const gpr place = put(0, {}); // where the game keeps how far it has got
    game_.call(kFirstActor, place);
    for (gpr actor = game_.result(); actor != 0; actor = game_.result()) {
        if ((MEM_BU(kRemovedByte, actor) & kRemovedBit) == 0) see(actor);
        game_.call(kNextActor, place);
    }
}

gpr Thing::put(uint32_t slot, const Vec& value) {
    const gpr at = stack_.vector(slot);
    write_vec(rdram_, at, value);
    return at;
}

int32_t Thing::word(uint32_t offset) const {
    uint8_t* const rdram = rdram_;
    return MEM_W(offset, actor_);
}

void Thing::set_word(uint32_t offset, int32_t value) {
    uint8_t* const rdram = rdram_;
    MEM_W(offset, actor_) = value;
}

float Thing::number(uint32_t offset) const {
    return read_float(rdram_, actor_ + offset);
}

void Thing::set_number(uint32_t offset, float value) {
    write_float(rdram_, actor_ + offset, value);
}

gpr Thing::local() {
    game_.call(kLocalMemory, actor_, 0);
    return game_.result();
}

float Thing::frames() {
    return std::min(game_.seconds() * kFramesASecond, kLongestFrame);
}

Vec Thing::position() const { return position_of(rdram_, actor_); }

void Thing::set_position(const Vec& to) {
    write_vec(rdram_, actor_ + actor::kPosition, to);
}

float Thing::yaw() const { return number(actor::kYaw); }

void Thing::set_yaw(float yaw) {
    set_number(actor::kYaw, wrap(yaw));
    set_number(actor::kYawTarget, wrap(yaw));
}

void Thing::turn_towards(float yaw, float degrees_a_frame) {
    const float most = degrees_a_frame * frames();
    const float turn = yaw_difference(this->yaw(), yaw);
    set_yaw(this->yaw() + std::clamp(turn, -most, most));
}

void Thing::set_scale(float scale) { set_number(actor::kScale, scale); }
float Thing::scale() const { return number(actor::kScale); }

void Thing::set_solid(bool solid) {
    uint8_t* const rdram = rdram_;
    const gpr prop = MEM_W(0, marker_);
    const uint8_t others = MEM_BU(kSolidByte, prop) & ~kSolidBit;
    MEM_B(kSolidByte, prop) =
        static_cast<int8_t>(others | (solid ? kSolidBit : 0));
}

void Thing::set_marker_kind(uint16_t kind) {
    uint8_t* const rdram = rdram_;
    const int32_t others = MEM_HU(kKindOffset, marker_) & 0x3F;
    MEM_H(kKindOffset, marker_) = static_cast<int16_t>(kind << 6 | others);
}

void Thing::restore_health() {
    uint8_t* const rdram = rdram_;
    for (int i = 0; i < 3; i++) MEM_B(actor::kHealth + i, actor_) = 99;
}

bool Thing::reference_point(uint32_t index, Vec& where) {
    uint8_t* const rdram = rdram_;
    // Tooie's own objects ask this first: without it this one was not drawn and
    // the table is not its own any more.
    if (!(MEM_W(0x7C, actor_) & 0x1000)) return false;
    const gpr table = MEM_W(4, marker_);
    const gpr at = put(0, {});
    game_.call(kReferencePoint, table, index, at);
    where = read_vec(rdram, at);
    return where.x != 0.0F || where.y != 0.0F || where.z != 0.0F;
}

uint32_t Thing::state() const {
    uint8_t* const rdram = rdram_;
    return MEM_HU(actor::kStateBits, actor_) >> 10;
}

void Thing::set_state(uint32_t state) { game_.call(kSetState, actor_, state); }

void Thing::set_state(uint32_t state, float at, bool forwards) {
    set_state(state);
    game_.call(kSetAnimationTime, actor_, bits(at));
    play_forwards(forwards);
}

bool Thing::animation_at(float at) {
    game_.call(kAnimationIsAt, actor_, bits(at));
    return game_.result() != 0;
}

bool Thing::animation_done() {
    game_.call(kAnimationDone, actor_);
    return game_.result() != 0;
}

float Thing::animation_time() {
    game_.call(kAnimationOf, actor_);
    if (game_.result() == 0) return 0.0F;
    game_.call(kAnimationTime, game_.result());
    return ctx_->f0.fl;
}

void Thing::set_animation_seconds(float seconds) {
    game_.call(kSetAnimationSeconds, actor_, bits(seconds));
}

bool Thing::plays_forwards() {
    uint8_t* const rdram = rdram_;
    game_.call(kAnimationOf, actor_);
    const gpr animation = game_.result();
    return animation == 0 || (MEM_BU(kForwardsByte, animation) & 0x80) != 0;
}

void Thing::play_forwards(bool forwards) {
    game_.call(kAnimationOf, actor_);
    if (game_.result() == 0) return;
    game_.call(kAnimationDirection, game_.result(), forwards ? 1 : 0);
}

int32_t Thing::player_movement() {
    uint8_t* const rdram = rdram_;
    const gpr player_state =
        MEM_W(0, static_cast<int32_t>(kPlayerStates + this->player() * 4));
    if (player_state == 0) return 0;
    game_.call(kMovementState, player_state);
    return game_.result();
}

bool Thing::player_busts() {
    const int32_t movement = player_movement();
    return movement == kBeakBusterState ||
           (movement == kBillDrillState && !drill_ignored());
}

bool Thing::drill_ignored() const {
    return ignores_drill(actor_id(rdram_, actor_) - kActorBase);
}

void Thing::watch_for_buster(uint32_t word) {
    // A drill starts as a beak buster, so what is left of that doesn't count either.
    const bool drills = player_movement() == kBillDrillState && drill_ignored();
    const float left = player_busts() ? kLandsWithin : number(word) - frames();
    set_number(word, drills ? 0.0F : std::max(left, 0.0F));
}

bool Thing::buster_lands(uint32_t height_word, uint32_t falling_word) {
    const float height = player_position().y;
    const float fell = number(height_word) - height;
    set_number(height_word, height);
    if (!player_busts()) {
        set_word(falling_word, 0);
        return false;
    }
    if (fell > kFallsBy) {
        // Not a fall from before it, which ends as the player stops in the air to
        // start one. That looked like a landing.
        if (player_attack() != Attack::None) set_word(falling_word, 1);
        return false;
    }
    const bool lands = word(falling_word) != 0;
    set_word(falling_word, 0);
    return lands;
}

bool Thing::buster_strikes(uint32_t height_word, uint32_t falling_word, float reach,
                           float above) {
    if (!buster_lands(height_word, falling_word)) return false;
    const Vec player = player_position();
    const Vec at = position();
    return flat_distance(player, at) <= reach && player.y - at.y >= above &&
           player.y - at.y <= reach * 2.0F;
}

bool Thing::buster_landed(uint32_t word) const { return number(word) > 0.0F; }

Attack Thing::player_attack() {
    game_.call(kPlayerAttack, player(), marker_);
    return static_cast<Attack>(game_.result());
}

int32_t Thing::player() {
    game_.call(kCurrentPlayer);
    return game_.result();
}

Vec Thing::player_position() {
    const int32_t player = this->player();
    const gpr at = put(0, {});
    game_.call(kPlayerPosition, player, at);
    return read_vec(rdram_, at);
}

bool Thing::player_within(float radius) {
    return distance(position(), player_position()) < radius;
}

float Thing::yaw_to_player() {
    const Vec from = position();
    const Vec to = player_position();
    return wrap(std::atan2(to.x - from.x, to.z - from.z) * 180.0F /
                std::numbers::pi_v<float>);
}

bool Thing::walk(float length, float yaw, const Vec& home, float limit) {
    const Vec from = position();
    Vec to = ahead(from, yaw, length);
    if (flat_distance(to, home) > limit &&
        flat_distance(to, home) > flat_distance(from, home)) {
        return false;
    }
    Vec chest = from;
    chest.y += kChest;
    Vec where;
    if (meets_map(chest, ahead(chest, yaw, length + kReach), where)) {
        return false;
    }
    const Vec above{to.x, to.y + kStepUp, to.z};
    const Vec below{to.x, to.y - kStepDown, to.z};
    if (!meets_map(above, below, where)) return false;
    to.y = where.y;
    set_position(to);
    return true;
}

gpr Thing::spawn(uint32_t kazooie_id, const Vec& position, float yaw) {
    const uint16_t id = layout_actor_id(kazooie_id);
    if (id == 0) return 0;
    game_.call(kSpawnObject, id, put(0, position), static_cast<int32_t>(yaw));
    const gpr made = game_.result();
    refresh();
    return made;
}

void Thing::give_jiggy(uint32_t number, const Vec& position) {
    spawn_jiggy(game_, rdram_, number, put(0, position));
    refresh();
}

void Thing::give_note(int number, const Vec& position) {
    if (number < 0) return;
    spawn_note(game_, rdram_, static_cast<uint32_t>(number), put(0, position));
    refresh();
}

void Thing::remove() { remove_actor(game_, actor_); }

bool Thing::meets_map(const Vec& from, const Vec& to, Vec& where) {
    const gpr start = put(0, from);
    const gpr end = put(1, to); // the game moves it to where the line stops
    game_.call(kLineMeetsMap, start, end, put(2, {}), kMapParts);
    if (game_.result() == 0) return false;
    where = read_vec(rdram_, end);
    return true;
}

bool Thing::find_floor(const Vec& near, Vec& floor) {
    return meets_map({near.x, near.y + kFloorAbove, near.z},
                     {near.x, near.y - kFloorBelow, near.z}, floor);
}

bool Thing::say(uint32_t text, uint32_t mask, AfterTalk after) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    talk.speaker = actor_;
    talk.look_at = put(0, position());
    if (after != nullptr) {
        talk.on_end = [after](Talk& t, int32_t) {
            after(t.game, t.rdram, t.speaker);
        };
    }
    const bool started = start_conversation(game_, rdram_, talk);
    refresh();
    if (started) return true;
    if (someone_talks()) return false;
    if (after != nullptr) after(game_, rdram_, actor_);
    return true;
}

bool Thing::remark(uint32_t text, uint32_t mask) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    const bool started = start_conversation(game_, rdram_, talk);
    refresh();
    return started || !someone_talks();
}

bool Thing::someone_talks() { return talking(game_); }
int32_t Thing::text_shown() { return current_conversation(game_); }

void Thing::sound(uint32_t sound, float pitch) {
    // Nothing here would stop one that goes on by itself.
    if (sound_goes_on(static_cast<int>(sound))) return;
    const Vec at = position();
    lair_sound(game_, sound, pitch, {at.x, at.y, at.z});
}
void Thing::music(uint32_t track) { play_tune(static_cast<int>(track)); }

void UsedPlaces::forget_if_new_visit() {
    if (!save().flag(kLevelFlags + flag_)) places_.clear();
}

bool UsedPlaces::used(const Vec& place) {
    forget_if_new_visit();
    return std::ranges::any_of(
        places_, [&](const Vec& p) { return distance(p, place) < 1.0F; });
}

void UsedPlaces::use(const Vec& place) {
    if (used(place)) return;
    places_.push_back(place);
    save().set_flag(kLevelFlags + flag_, true);
}

uint32_t UsedPlaces::count() {
    forget_if_new_visit();
    return static_cast<uint32_t>(places_.size());
}

bool UsedPlaces::last(const Vec& place) {
    return used(place) && distance(places_.back(), place) < 1.0F;
}

} // namespace tooie::kazooie
