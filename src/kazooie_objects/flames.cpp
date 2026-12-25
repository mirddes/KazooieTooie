#include "flames.hpp"

#include <bit>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_models.hpp"
#include "object_tools.hpp"

// What a torch, a candle or a fire does. From src/core2/ch/firefx.c and the table
// in src/core2/code_B62B0.c of the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// The flame that is seen is a piece of scenery or part of the room. This object
// stands in it unseen, with a model that has a size but draws nothing. It burns the
// player, crackles, and gives off smoke and sparks.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kFlame = 0x383;
constexpr uint16_t kFlameModel = 0x526;

// Tooie's marker for a thing of its own that takes one honeycomb, whichever attack
// the player is in the middle of, and that eggs do nothing to: the same numbers as
// Kazooie's table has for its flames. Only Wonderwing differs, which would bounce
// off this one and goes through Kazooie's.
constexpr uint16_t kBurningMarker = 0x2A1;

// Set by the layout: this radius makes one without a sound, and any direction but
// 0 makes one with smoke and sparks.
constexpr uint32_t kLayoutRadius = 0x76;
constexpr uint32_t kSilentRadius = 0x32;

// Its own words.
constexpr uint32_t kSound = actor::kNumber; // the game's sound source, 0 for none
constexpr uint32_t kWait = actor::kTimer;   // Kazooie's frames
constexpr uint32_t kMarkerNow = actor::kOwnA;

constexpr float kNear = 2000.0F; // it does nothing for a player further away
constexpr float kEvery = 4.0F;   // frames
constexpr float kSmokeOdds = 0.1F;
constexpr float kSparkOdds = 0.3F;
constexpr float kSeenSize = 50.0F;
constexpr float kWonderwingNear = 500.0F;

constexpr int kCrackling = 0x128;
constexpr float kCracklingPitch = 1.1F;
constexpr float kCracklingVolume = 7000.0F;
constexpr float kLoudWithin = 300.0F;
constexpr float kHeardWithin = 800.0F;
constexpr int kHiss = 0x96;

// Tooie's functions.
constexpr uint32_t kInView = 0x800E3E8C; // (position, size)
constexpr uint32_t kNewSound = 0x800C429C; // (sound, kind): its number
constexpr uint32_t kSoundVolume = 0x800C3058;
constexpr uint32_t kSoundPitch = 0x800C31DC;
constexpr uint32_t kSoundPlays = 0x800C3BDC; // it ends in a frame without this
constexpr uint32_t kEndsUnasked = 2;
constexpr uint32_t kNewEmitter = 0x800B53A4; // (how many particles)
constexpr uint32_t kEmit = 0x800BA22C;

gpr bits(float value) { return static_cast<gpr>(std::bit_cast<int32_t>(value)); }
gpr whole(float value) { return static_cast<gpr>(static_cast<int32_t>(value)); }

struct Range {
    float least;
    float most;
};

// One of Tooie's particle emitters, which are Kazooie's with whole numbers for
// distances and speeds.
class Emitter {
public:
    Emitter(Game& game, uint8_t* rdram, uint16_t sprite) : game_(game), rdram_(rdram) {
        game_.call(kNewEmitter, 1);
        at_ = game_.result();
        if (at_ != 0) game_.call(0x800BA3FC, at_, tooie_asset(sprite));
    }
    void pictures(int first, int last) { set(0x800BA5B0, first, last); }
    void alpha(int value) { set(0x800BA4B0, value); }
    void draw_mode(int mode) { set(0x800BA5A8, mode); }
    void start_scale(Range r) { range(0x800BA7C4, r); }
    void final_scale(Range r) { range(0x800BA7FC, r); }
    void interval(Range r) { range(0x800BA894, r); }
    void life(Range r) { range(0x800BA8F8, r); }
    void fade(Range r) { range(0x800BA594, r); }
    void position(const Vec& at) {
        game_.set_vector(at.x, at.y, at.z);
        set(0x800BA75C, game_.vector());
    }
    void start(const Vec& least, const Vec& most) { box(0x800BA6B0, least, most); }
    void velocity(const Vec& least, const Vec& most) { box(0x800BA930, least, most); }
    void acceleration(const Vec& least, const Vec& most) {
        box(0x800BA450, least, most);
    }
    void emit() {
        uint8_t* const rdram = rdram_;
        // Without its picture, in the second half word, the game would stop.
        if (at_ != 0 && MEM_HU(2, at_) != 0) game_.call(kEmit, at_, 1);
    }

private:
    void set(uint32_t function, gpr a, gpr b = 0) {
        if (at_ != 0) game_.call(function, at_, a, b);
    }
    void range(uint32_t function, Range r) { set(function, bits(r.least), bits(r.most)); }
    void box(uint32_t function, const Vec& least, const Vec& most) {
        if (at_ == 0) return;
        // The fifth argument and the two after it go on the stack.
        game_.set_argument(4, std::bit_cast<float>(static_cast<int32_t>(most.x)));
        game_.set_argument(5, std::bit_cast<float>(static_cast<int32_t>(most.y)));
        game_.set_argument(6, std::bit_cast<float>(static_cast<int32_t>(most.z)));
        game_.call(function, at_, whole(least.x), whole(least.y), whole(least.z));
    }

    Game& game_;
    uint8_t* rdram_;
    gpr at_ = 0;
};

void smoke(Game& game, uint8_t* rdram, const Vec& at, float scale) {
    Emitter smoke(game, rdram, 0x70D);
    smoke.pictures(1, 6);
    smoke.alpha(0x23);
    smoke.position(at);
    smoke.start({0.0F, 110.0F * scale, 0.0F}, {0.0F, 110.0F * scale, 0.0F});
    smoke.velocity({0.0F, 40.0F * scale, 0.0F}, {0.0F, 90.0F * scale, 0.0F});
    smoke.start_scale({2.6F * scale, 3.2F * scale});
    smoke.final_scale({5.0F * scale, 6.0F * scale});
    smoke.interval({0.0F, 0.01F});
    smoke.life({4.0F, 7.0F});
    smoke.fade({0.3F, 0.7F});
    smoke.draw_mode(4);
    smoke.emit();
}

void spark(Game& game, uint8_t* rdram, const Vec& at, float scale) {
    Emitter spark(game, rdram, 0x713);
    // Kazooie asks for pictures 1 to 6 of the one there is, and shows that one. Tooie
    // would draw what lies behind it.
    spark.pictures(0, 0);
    spark.position(at);
    spark.start({0.0F, 20.0F * scale, 0.0F}, {0.0F, 20.0F * scale, 0.0F});
    spark.velocity({-30.0F * scale, 120.0F * scale, -30.0F * scale},
                   {60.0F * scale, 360.0F * scale, 60.0F * scale});
    spark.acceleration({0.0F, -50.0F, 0.0F}, {0.0F, -90.0F, 0.0F});
    spark.start_scale({0.1F * scale, 0.2F * scale});
    spark.final_scale({0.2F * scale, 0.4F * scale});
    spark.interval({0.0F, 0.01F});
    spark.life({0.9F, 1.3F});
    spark.fade({0.3F, 0.7F});
    spark.draw_mode(4);
    spark.emit();
}

void init(uint8_t* rdram, recomp_context* ctx) {
    Thing flame(rdram, ctx);
    flame.set_word(actor::kStep, 0);
    flame.set_word(kSound, 0);
    flame.set_number(kWait, 0.0F);
    flame.set_word(kMarkerNow, kBurningMarker);
}

// In the first update, because what the layout says isn't all there before.
void light(Thing& flame, uint8_t* rdram) {
    flame.set_word(actor::kStep, 1);
    flame.set_solid(false);
    if (MEM_HU(kLayoutRadius, flame.actor()) >> 7 == kSilentRadius) return;
    // Tooie ends every sound source with the room.
    Game& game = flame.game();
    game.call(kNewSound, kazooie_sound(kCrackling), kEndsUnasked);
    const gpr sound = game.result();
    flame.set_word(kSound, static_cast<int32_t>(sound));
    if (sound != 0) game.call(kSoundPitch, sound, bits(kCracklingPitch));
}

bool in_view(Game& game, const Vec& at) {
    game.set_vector(at.x, at.y, at.z);
    game.call(kInView, game.vector(), bits(kSeenSize));
    return game.result() != 0;
}

void crackle(Thing& flame, float distance) {
    const gpr sound = flame.word(kSound);
    if (sound == 0) return;
    float part = 1.0F;
    if (distance >= kHeardWithin) part = 0.0F;
    else if (distance >= kLoudWithin) {
        part = 1.0F - (distance - kLoudWithin) / (kHeardWithin - kLoudWithin);
    }
    flame.game().call(kSoundVolume, sound, whole(kCracklingVolume * part));
    flame.game().call(kSoundPlays, sound);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing flame(rdram, ctx);
    if (flame.word(actor::kStep) == 0) light(flame, rdram);
    const Vec at = flame.position();
    const float away = distance(at, flame.player_position());
    if (away >= kNear) return;

    const bool through = away < kWonderwingNear && player_in_room(rdram) &&
                         flame.player_attack() == Attack::Wonderwing;
    const uint16_t marker = through ? kPlainMarker : kBurningMarker;
    if (flame.word(kMarkerNow) != marker) {
        flame.set_word(kMarkerNow, marker);
        flame.set_marker_kind(marker);
    }

    crackle(flame, away);

    if (flame.yaw() == 0.0F) return;
    const float wait = flame.number(kWait) + flame.frames();
    flame.set_number(kWait, std::fmod(wait, kEvery));
    if (wait < kEvery || !in_view(flame.game(), at)) return;
    const float scale = flame.scale();
    if (flame.game().chance(kSmokeOdds)) smoke(flame.game(), rdram, at, scale);
    if (flame.game().chance(kSparkOdds)) spark(flame.game(), rdram, at, scale);
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    const bool ours = message == kTouched || message == kHurt || message == kKilled;
    if (ours) {
        Thing flame(rdram, ctx);
        flame.restore_health(); // nothing puts it out
        // With the plain marker it is told of every touch.
        if (message == kTouched && flame.word(kMarkerNow) == kBurningMarker) {
            play_sound_at(flame.game(), kazooie_sound(kHiss), 1.0F, 32000,
                          flame.actor() + actor::kPosition, 1000.0F, 2000.0F);
        }
    }
    ctx->r2 = ours;
}

} // namespace

void register_flames() {
    ActorDef def;
    def.kazooie_id = kFlame;
    def.marker = kBurningMarker;
    def.model = tooie_asset(kFlameModel);
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.init = init;
    def.update = update;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
