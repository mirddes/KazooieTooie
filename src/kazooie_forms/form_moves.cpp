#include "form_moves.hpp"

#include <bit>
#include <cmath>
#include <concepts>

#include "../kazooie_objects/game_call.hpp"

// From bs/ant.c, bs/pumpkin.c, bs/walrus.c and bs/croc.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0). Kazooie's helper
// functions are still in Tooie, so the moves call those. Which is which was
// worked out from Tooie's own forms, mostly Stony (bsstonehead).
namespace tooie::kazooie {
namespace {

// --- Kazooie's numbers

constexpr float kSlowestSpeed = 30.0F;
constexpr float kJumpSpeed = 693.5F;
constexpr float kGravity = -1200.0F;
constexpr uint32_t kJumpNearGround = 0x82; // units above it
constexpr uint32_t kHurtNearGround = 0x5A;

using When = DieStep::When;

constexpr std::array<FormMoves, kFormCount> kForms{{
    {
        .form = Form::Termite, .model = 0x34F, .blinks = true,
        .idle = 0x5E, .idle_seconds = 1.2F,
        .walk = 0x5F, .walk_seconds = 0.8F, .walk_start = 0.0F,
        .top_speed = 500.0F, .walk_slowest = 0.44F, .walk_fastest = 0.2F,
        .steps = {0.2781F, 0.7781F},
        .jump = 0x60, .jump_start = 0.2987F, .jump_up = {0.4423F, 1.0F},
        .jump_smooth = true, .jump_turns = false, .jump_low = {},
        .jump_hang = {0.5026F, 5.0F}, .jump_near = {1.0F, 1.0F},
        .jump_land = {},
        .fall_start = 0.4423F, .fall_seconds = 1.9F, .fall_steers = false,
        .fall_waits = false, .fall_height = 0x5A, .fall_near = {1.0F, 2.0F},
        .fall_land = {},
        .hurt = 0x28, .hurt_seconds = 1.4F, .hurt_split = 0.4899F,
        .hurt_land_seconds = 0.0F,
        .die = 0x29, .die_up = {0.523F, 1.6F}, .die_speed = 510.0F,
        .die_step_count = 1,
        .die_steps = {{{When::Landed, {1.0F, 1.6F}, 0.0F, true}}},
        .die_slows = 1,
    },
    {
        .form = Form::Pumpkin, .model = 0x36F, .blinks = false,
        .idle = 0xA0, .idle_seconds = 0.8F,
        .walk = 0xA0, .walk_seconds = 0.8F, .walk_start = 0.0F,
        .top_speed = 500.0F, .walk_slowest = 0.44F, .walk_fastest = 0.2F,
        .steps = {0.3F, 0.0F},
        .jump = 0xA1, .jump_start = 0.0F, .jump_up = {0.3941F, 1.2F},
        .jump_smooth = true, .jump_turns = true, .jump_low = {0.8059F, 0.7F},
        .jump_hang = {0.662F, 1.2F}, .jump_near = {0.8059F, 1.2F},
        .jump_land = {1.0F, 1.2F},
        .fall_start = 0.662F, .fall_seconds = 0.7F, .fall_steers = false,
        .fall_waits = true, .fall_height = 0x82, .fall_near = {0.8059F, 0.7F},
        .fall_land = {1.0F, 1.2F},
        .hurt = 0x236, .hurt_seconds = 1.3F, .hurt_split = 0.45F,
        .hurt_land_seconds = 0.5F,
        .die = 0x188, .die_up = {0.1439F, 3.5F}, .die_speed = 510.0F,
        .die_step_count = 5,
        .die_steps = {{{When::NearGround, {0.1571F, 3.5F}, 0.0F, false},
                       {When::Landed, {0.2F, 2.9F}, 0.0F, true},
                       {When::Stopped, {0.355F, 2.9F}, 400.0F, false},
                       {When::NearGround, {0.36F, 2.9F}, 0.0F, false},
                       {When::Landed, {1.0F, 2.9F}, 0.0F, true}}},
        .die_slows = 3,
    },
    {
        .form = Form::Walrus, .model = 0x359, .blinks = true,
        .idle = 0x11F, .idle_seconds = 4.0F,
        .walk = 0x120, .walk_seconds = 0.8F, .walk_start = 0.0F,
        .top_speed = 400.0F, .walk_slowest = 0.6F, .walk_fastest = 0.4F,
        .steps = {0.3F, 0.0F},
        .jump = 0x121, .jump_start = 0.1F, .jump_up = {0.514F, 1.0F},
        .jump_smooth = false, .jump_turns = false, .jump_low = {0.8501F, 0.7F},
        .jump_hang = {0.6734F, 3.0F}, .jump_near = {0.8501F, 1.0F},
        .jump_land = {1.0F, 1.0F},
        .fall_start = 0.662F, .fall_seconds = 0.7F, .fall_steers = true,
        .fall_waits = true, .fall_height = 0x82, .fall_near = {0.8501F, 0.7F},
        .fall_land = {1.0F, 1.0F},
        .hurt = 0x19C, .hurt_seconds = 1.0F, .hurt_split = 1.0F,
        .hurt_land_seconds = 0.0F,
        .die = 0x19D, .die_up = {0.4454F, 2.2F}, .die_speed = 420.0F,
        .die_step_count = 1,
        .die_steps = {{{When::Landed, {1.0F, 2.2F}, 400.0F, true}}},
        .die_slows = 1,
    },
    {
        .form = Form::Crocodile, .model = 0x374, .blinks = true,
        .idle = 0xE1, .idle_seconds = 1.0F,
        .walk = 0xE0, .walk_seconds = 0.8F, .walk_start = 0.4F,
        .top_speed = 375.0F, .walk_slowest = 0.5F, .walk_fastest = 0.3F,
        .steps = {0.1F, 0.6F},
        .jump = 0x11C, .jump_start = 0.1F, .jump_up = {0.35F, 1.0F},
        .jump_smooth = false, .jump_turns = false, .jump_low = {0.6538F, 0.7F},
        .jump_hang = {0.5036F, 3.0F}, .jump_near = {0.6538F, 1.0F},
        .jump_land = {1.0F, 1.0F},
        .fall_start = 0.5036F, .fall_seconds = 0.7F, .fall_steers = true,
        .fall_waits = true, .fall_height = 0x82, .fall_near = {0.6538F, 0.7F},
        .fall_land = {1.0F, 1.0F},
        .hurt = 0x11D, .hurt_seconds = 1.0F, .hurt_split = 0.7518F,
        .hurt_land_seconds = 0.0F,
        .die = 0x11E, .die_up = {0.3966F, 1.7F}, .die_speed = 420.0F,
        .die_step_count = 2,
        .die_steps = {{{When::Landed, {0.7453F, 1.7F}, 400.0F, true},
                       {When::Landed, {1.0F, 1.7F}, 0.0F, true}}},
        .die_slows = 2,
    },
}};

constexpr uint32_t kBiteSound = 0x6D;
constexpr uint32_t kSmackSound = 0x4C;
constexpr uint32_t kYumSound = 0xAE;
constexpr uint32_t kCoughSound = 0xA0;
constexpr uint32_t kShakeSound = 0xC6;

// --- Tooie's functions. All take the player first.

namespace fn {
constexpr uint32_t kSetState = 0x8009E5C8;
constexpr uint32_t kNextGroupIs = 0x8009E74C;
constexpr uint32_t kPreviousGroupIs = 0x8009E77C;
constexpr uint32_t kUpdatePending = 0x800A02DC; // (state) state, or one waiting

constexpr uint32_t kAnimation = 0x8008CABC; // () the one being played
constexpr uint32_t kLoop = 0x8008CB3C;      // (animation, seconds)
constexpr uint32_t kLoopFrom = 0x8008CC34;  // (animation, seconds, start)
constexpr uint32_t kAnimationStopped = 0x8008CAEC;
constexpr uint32_t kAnimationAt = 0x8008CB10; // (time)
constexpr uint32_t kPlayTo = 0x8008CF1C;      // (end, seconds)
constexpr uint32_t kSpeedToSeconds = 0x8008C9F0;

// These take the animation instead.
constexpr uint32_t kReset = 0x8008AF24;
constexpr uint32_t kSetIndex = 0x8008AED4;
constexpr uint32_t kSetSeconds = 0x8008B1BC;
constexpr uint32_t kSetRange = 0x8008B1D4;
constexpr uint32_t kSetStart = 0x8008B24C;
constexpr uint32_t kSetPlayback = 0x8008B134;
constexpr uint32_t kSetSmooth = 0x8008B1A0;
constexpr uint32_t kStart = 0x8008B064;

constexpr uint32_t kSetModes = 0x8009FFD8; // (animation, yaw, roll, physics)
constexpr uint32_t kSetSpeed = 0x8009B9B0;
constexpr uint32_t kGetSpeed = 0x8009BB00;
constexpr uint32_t kSetDirection = 0x8009B9C0;
constexpr uint32_t kSetVelocity = 0x8009BA9C;
constexpr uint32_t kSetVelocityFlat = 0x8009BA68; // (yaw, speed)
constexpr uint32_t kSetVelocityUp = 0x8009BA58;
constexpr uint32_t kGetVelocityUp = 0x8009BB50;
constexpr uint32_t kSetGravity = 0x8009BCB4;
constexpr uint32_t kResetGravity = 0x8009BC6C;
constexpr uint32_t kSlowerThan = 0x8009BCD4;

constexpr uint32_t kSetYaw = 0x8009C914;
constexpr uint32_t kGetYawTarget = 0x8009C990;
constexpr uint32_t kGetYaw = 0x8009C984;
constexpr uint32_t kPitchSpeed = 0x8009BFE4;
constexpr uint32_t kSetPitch = 0x8009BF5C;
constexpr uint32_t kRollSpeed = 0x8009C554;
constexpr uint32_t kSetRoll = 0x8009C4CC;

constexpr uint32_t kSetFlag = 0x80095760;
constexpr uint32_t kClearFlag = 0x80095774;
constexpr uint32_t kFlag = 0x80095738;

constexpr uint32_t kStickZone = 0x8009EF10;
constexpr uint32_t kStickInZone = 0x8009EF1C;
constexpr uint32_t kStickDistance = 0x8009EF04;
constexpr uint32_t kStickAngle = 0x8009EEB8;
constexpr uint32_t kResetStickZones = 0x8009F1E0;
constexpr uint32_t kPressed = 0x80091A58;
constexpr uint32_t kReleased = 0x80091A30;
constexpr uint32_t kWantsToLook = 0x80097AD0;

constexpr uint32_t kOnGround = 0x8008E078;
constexpr uint32_t kShouldFall = 0x8008DD04;
constexpr uint32_t kNearGround = 0x8008DF8C; // (units)

constexpr uint32_t kSetSize = 0x800959C8;
constexpr uint32_t kResetSize = 0x80095A40;
constexpr uint32_t kHideKazooie = 0x800947EC; // (1, hide)
constexpr uint32_t kIdleSounds = 0x800909CC;
constexpr uint32_t kIdleSoundsOff = 0x80090A2C;
constexpr uint32_t kBlink = 0x8009D3A8;
constexpr uint32_t kEyesClose = 0x8009514C;
constexpr uint32_t kEyesOpen = 0x800951B4;
constexpr uint32_t kFootstep = 0x800A2CE8; // (time, foot)
constexpr uint32_t kLanding = 0x800A2E18;
constexpr uint32_t kSound = 0x8009DF18; // (sound, pitch, volume)
constexpr uint32_t kThud = 0x8009DF94;  // the same, from the other source
constexpr uint32_t kJumpVoice = 0x8009D7A4; // (lowest pitch, highest)
constexpr uint32_t kDieVoice = 0x8009D820;  // (pitch)

// Tooie's overlays, through the entries that never move.
constexpr uint32_t kBounceEnd = 0x800845D0;
constexpr uint32_t kBounceStart = 0x800845D8;   // (1 hurt or 2 bounced)
constexpr uint32_t kBounceAnimate = 0x800845E8; // (animation, split, s, s)
constexpr uint32_t kBounceDone = 0x80084600;    // landed and played
constexpr uint32_t kBounceLanded = 0x80084608;
constexpr uint32_t kDieStart = 0x80085210; // (speed, speed up, gravity)
constexpr uint32_t kDieUpdate = 0x80085228;
constexpr uint32_t kDieEnd = 0x80085230;
constexpr uint32_t kDroneStart = 0x80082FE0;
constexpr uint32_t kDroneUpdate = 0x80082FE8;
constexpr uint32_t kDroneEnd = 0x80082FF0;
constexpr uint32_t kLookState = 0x800848A8;
constexpr uint32_t kTransformState = 0x800848C8;
constexpr uint32_t kRestNextState = 0x800839B0;
constexpr uint32_t kRestEnd = 0x800839B8;
constexpr uint32_t kRestStart = 0x800839C8;
constexpr uint32_t kRestUpdate = 0x800839E8; // nonzero when over

constexpr uint32_t kInterpolate = 0x800F1214; // no player: f12, f14, a2

// What each kind of move does when something interrupts it.
constexpr uint32_t kInterrupt = 0x80099B94;
constexpr uint32_t kInterruptDrone = 0x80082FF8;
constexpr uint32_t kInterruptDie = 0x80085258;
} // namespace fn

constexpr uint32_t kButtonA = 8;
constexpr uint32_t kButtonB = 9;
constexpr uint32_t kShouldTransform = 0x19;

constexpr uint32_t kPlayOnce = 1;
constexpr uint32_t kPlayStopped = 3; // hold the first picture

constexpr uint32_t kPhysicsNormal = 2;
constexpr uint32_t kPhysicsFixedTurn = 3;
constexpr uint32_t kPhysicsAir = 6;

constexpr uint32_t kThudSound = 0x417; // Tooie's own
constexpr uint32_t kGroanSound = 0x428;

// Tooie leaves these parts of the player's record to the state it is in.
constexpr uint32_t kStep = 0x15C;
constexpr uint32_t kSlide = 0x16C;

// An argument as the game passes it: floats go in the same registers.
gpr word(float value) { return std::bit_cast<int32_t>(value); }
template <std::integral T> gpr word(T value) { return static_cast<gpr>(value); }

// The player during one call from the game.
class Player {
public:
    Player(uint8_t* rdram, recomp_context* ctx, uint32_t index)
        : self(ctx->r4), rdram(rdram), index(index), moves(kForms[index]),
          game_(rdram, ctx), ctx_(ctx) {}

    template <typename... Args> int32_t call(uint32_t function, Args... args) {
        call_on(self, function, args...);
        return game_.result();
    }
    // For the functions that take the animation instead of the player.
    template <typename... Args>
    void call_on(gpr first, uint32_t function, Args... args) {
        game_.call(function, first, word(args)...);
    }
    float call_float(uint32_t function) {
        call(function);
        return ctx_->f0.fl;
    }
    // The first of these is the game's last argument, the one on the stack.
    template <typename Last, typename... Args>
    void call_stack(uint32_t function, Last last, Args... args) {
        MEM_W(0, game_.vector() - 0x30) = static_cast<int32_t>(word(last));
        call(function, args...);
    }
    void call_vector(uint32_t function, float x, float y, float z) {
        game_.set_vector(x, y, z);
        call(function, game_.vector());
    }

    // For the functions that fill in three floats.
    std::array<float, 3> ask_vector(uint32_t function) {
        const gpr at = game_.vector();
        call(function, at);
        return {read_float(rdram, at), read_float(rdram, at + 4), read_float(rdram, at + 8)};
    }

    uint32_t state(Move move) const { return form_state(index, move); }
    void go(uint32_t state) { call(fn::kSetState, state); }
    bool pressed(uint32_t button) { return call(fn::kPressed, button) != 0; }
    bool on_ground() { return call(fn::kOnGround) != 0; }
    bool stopped() { return call(fn::kAnimationStopped) != 0; }
    bool stick_used() { return call(fn::kStickZone) > 0; }

    uint32_t step() const { return MEM_W(kStep, self); }
    void set_step(uint32_t step) {
        MEM_W(kStep, self) = static_cast<int32_t>(step);
    }

    void modes(uint32_t animation, uint32_t roll, uint32_t physics) {
        call_stack(fn::kSetModes, physics, animation, 1, roll);
    }
    void play_to(const Stretch& stretch) {
        if (stretch.end == 0.0F) return;
        call(fn::kPlayTo, stretch.end, stretch.seconds);
    }
    // Starts an animation that is played part by part.
    void start(uint16_t animation, float from, const Stretch& stretch,
               bool smooth, uint32_t playback) {
        const gpr control = call(fn::kAnimation);
        const auto set = [&](uint32_t function, auto... values) {
            call_on(control, function, values...);
        };
        set(fn::kReset);
        if (!smooth) set(fn::kSetSmooth, 0);
        set(fn::kSetIndex, form_asset(animation));
        set(fn::kSetSeconds, stretch.seconds);
        set(fn::kSetStart, from);
        if (stretch.end != 0.0F) set(fn::kSetRange, 0.0F, stretch.end);
        set(fn::kSetPlayback, playback);
        set(fn::kStart);
    }
    void loop(uint16_t animation, float seconds, float from = 0.0F) {
        if (from == 0.0F) {
            call(fn::kLoop, form_asset(animation), seconds);
        } else {
            call(fn::kLoopFrom, form_asset(animation), seconds, from);
        }
    }

    void blink() {
        if (moves.blinks) call(fn::kBlink, 0);
    }
    void steer() { steer_to(moves.top_speed); }
    void steer_to(float top_speed) {
        const float zone = call_float(fn::kStickInZone);
        float speed = 0.0F;
        if (stick_used()) {
            ctx_->f12.fl = zone;
            ctx_->f14.fl = kSlowestSpeed;
            call_on(0, fn::kInterpolate, 0, top_speed);
            speed = ctx_->f0.fl;
        }
        call(fn::kSetSpeed, speed);
    }
    void sound(uint32_t kazooie_sound, float low, float high) {
        const uint32_t sound = form_sound(kazooie_sound);
        if (sound == 0) return;
        const float pitch = game_.random(low, high);
        call(fn::kSound, sound, pitch, 0x7FFF);
    }

    // Every move of a form begins with enter and ends with leave. They do
    // something only when the form itself begins or ends.
    void enter() {
        if (call(fn::kPreviousGroupIs, kFirstGroup + index) != 0) return;
        call(fn::kPitchSpeed, 1000.0F, 12.0F);
        call(fn::kRollSpeed, 1000.0F, 12.0F);
        call(fn::kSetSize, 50.0F, 25.0F);
        call(fn::kSetFlag, 3);
        call(fn::kSetFlag, 4);
        call(fn::kHideKazooie, 1, 1);
    }
    void leave() {
        if (call(fn::kNextGroupIs, kFirstGroup + index) != 0) return;
        call(fn::kSetPitch, 0.0F);
        call(fn::kSetRoll, 0.0F);
        call(fn::kResetStickZones);
        call(fn::kHideKazooie, 1, 0);
        call(fn::kClearFlag, 3);
        call(fn::kClearFlag, 4);
        call(fn::kResetSize);
    }

    const gpr self;
    uint8_t* const rdram;
    const uint32_t index;
    const FormMoves& moves;

private:
    Game game_;
    recomp_context* ctx_;
};

// --- standing and walking

void idle_start(Player& p) {
    p.enter();
    p.loop(p.moves.idle, p.moves.idle_seconds);
    p.modes(1, 1, kPhysicsNormal);
    p.call(fn::kSetSpeed, 0.0F);
    p.call(fn::kIdleSounds);
}

// What the buttons ask for while on the ground.
uint32_t ground_moves(Player& p, uint32_t next) {
    if (p.call(fn::kShouldFall) != 0) next = p.state(Move::Fall);
    if (p.moves.form == Form::Crocodile && p.pressed(kButtonB)) {
        next = p.state(Move::Bite);
    }
    if (p.pressed(kButtonA)) next = p.state(Move::Jump);
    return next;
}

void idle_update(Player& p) {
    p.blink();
    uint32_t next = 0;
    if (p.call(fn::kWantsToLook) != 0) next = p.call(fn::kLookState);
    if (p.stick_used()) next = p.state(Move::Walk);
    next = ground_moves(p, next);
    p.go(p.call(fn::kUpdatePending, next));
}

void ground_end(Player& p) {
    p.leave();
    p.call(fn::kIdleSoundsOff);
}

void walk_start(Player& p) {
    p.enter();
    p.loop(p.moves.walk, p.moves.walk_seconds, p.moves.walk_start);
    p.modes(2, 1, kPhysicsNormal);
    p.call_stack(fn::kSpeedToSeconds, p.moves.walk_fastest, kSlowestSpeed,
                 p.moves.top_speed, p.moves.walk_slowest);
    p.call(fn::kIdleSounds);
}

void walk_update(Player& p) {
    p.blink();
    p.steer();
    for (size_t foot = 0; foot < p.moves.steps.size(); foot++) {
        if (p.moves.steps[foot] == 0.0F) continue;
        p.call(fn::kFootstep, p.moves.steps[foot], 4 - foot);
    }
    uint32_t next = 0;
    if (!p.stick_used() && p.call(fn::kSlowerThan, 1.0F) != 0) {
        next = p.state(Move::Idle);
    }
    p.go(ground_moves(p, next));
}

// --- in the air

void jump_start(Player& p) {
    const FormMoves& moves = p.moves;
    p.enter();
    p.start(moves.jump, moves.jump_start, moves.jump_up, moves.jump_smooth,
            kPlayOnce);
    p.modes(1, 3, kPhysicsAir);
    if (p.call_float(fn::kStickDistance) != 0.0F) {
        p.call(fn::kSetYaw, p.call_float(fn::kStickAngle));
    }
    const float yaw = p.call_float(fn::kGetYawTarget);
    p.call(fn::kSetDirection, yaw);
    p.steer();
    p.call(fn::kSetVelocityFlat, yaw, p.call_float(fn::kGetSpeed));
    p.call(fn::kSetVelocityUp, kJumpSpeed);
    p.call(fn::kSetGravity, kGravity);
    const bool termite = moves.form == Form::Termite;
    p.call(fn::kJumpVoice, termite ? 1.75F : 1.35F,
           termite ? 1.85F : 1.45F);
    p.set_step(0);
}

void jump_update(Player& p) {
    const FormMoves& moves = p.moves;
    p.steer();
    const float up = p.call_float(fn::kGetVelocityUp);
    if (p.call(fn::kReleased, kButtonA) != 0 && up > 0.0F) {
        p.call(fn::kResetGravity);
    }
    const auto near = [&] { return p.call(fn::kNearGround, kJumpNearGround) != 0; };
    const auto brace = [&](const Stretch& stretch) {
        if (!moves.blinks) p.call(fn::kEyesClose);
        p.play_to(stretch);
        p.set_step(2);
    };
    uint32_t next = 0;
    switch (p.step()) {
    case 0:
        if (moves.jump_turns && up >= 0.0F) break;
        if (moves.jump_low.end != 0.0F && near()) {
            brace(moves.jump_low);
        } else if (moves.jump_turns || p.stopped()) {
            p.play_to(moves.jump_hang);
            p.set_step(1);
        }
        break;
    case 1:
        if (near()) brace(moves.jump_near);
        break;
    case 2:
        p.blink();
        if (p.on_ground()) {
            p.call(fn::kLanding);
            p.play_to(moves.jump_land);
            p.set_step(3);
        }
        break;
    default:
        p.blink();
        if (p.stopped()) {
            p.call(fn::kSetSpeed, 0.0F);
            next = p.state(Move::Idle);
        }
        break;
    }
    if (p.on_ground()) {
        if (moves.form == Form::Termite) p.call(fn::kSetSpeed, 0.0F);
        if (p.stick_used()) next = p.state(Move::Walk);
        if (p.pressed(kButtonA)) next = p.state(Move::Jump);
    }
    if (moves.form == Form::Crocodile && p.pressed(kButtonB)) {
        next = p.state(Move::Bite);
    }
    p.go(next);
}

void jump_end(Player& p) {
    if (!p.moves.blinks) p.call(fn::kEyesOpen);
    p.call(fn::kResetGravity);
    p.leave();
}

void fall_start(Player& p) {
    p.enter();
    p.start(p.moves.jump, p.moves.fall_start, {0.0F, p.moves.fall_seconds},
            true, kPlayStopped);
    p.modes(1, 3, kPhysicsAir);
    p.set_step(0);
}

void fall_update(Player& p) {
    const FormMoves& moves = p.moves;
    p.blink();
    if (moves.fall_steers) p.steer();
    const bool landed = p.on_ground();
    if (p.step() == 0) {
        if (p.call(fn::kNearGround, moves.fall_height) != 0) {
            p.play_to(moves.fall_near);
            p.set_step(1);
        }
    } else if (p.step() == 1 && landed && moves.fall_waits) {
        p.call(fn::kLanding);
        p.call(fn::kSetSpeed, 0.0F);
        p.play_to(moves.fall_land);
        p.set_step(2);
    }
    uint32_t next = 0;
    if (landed && (!moves.fall_waits || p.stick_used() ||
                   (p.step() == 2 && p.stopped()))) {
        next = p.call(fn::kFlag, kShouldTransform) != 0
                   ? p.call(fn::kTransformState)
                   : p.state(Move::Idle);
    }
    p.go(next);
}

void fall_end(Player& p) { p.leave(); }

// --- being hit

void knocked_back(Player& p, uint32_t kind) {
    const FormMoves& moves = p.moves;
    p.enter();
    p.call(fn::kBounceStart, kind);
    p.call_stack(fn::kBounceAnimate, moves.hurt_land_seconds,
                 form_asset(moves.hurt), moves.hurt_split, moves.hurt_seconds);
    p.call(fn::kEyesClose);
    p.set_step(0);
}

void hurt_start(Player& p) { knocked_back(p, 1); }
void bounce_start(Player& p) { knocked_back(p, 2); }

void hurt_update(Player& p) {
    if (p.call(fn::kAnimationAt, 0.5F) != 0) p.call(fn::kEyesOpen);
    bool done = false;
    if (p.moves.hurt_land_seconds != 0.0F) {
        done = p.call(fn::kBounceDone) != 0;
    } else {
        if (p.step() == 0 && p.call(fn::kNearGround, kHurtNearGround) != 0) {
            p.play_to({1.0F, p.moves.hurt_seconds});
            p.set_step(1);
        }
        done = p.call(fn::kBounceLanded) != 0;
    }
    p.go(done ? p.state(Move::Idle) : 0);
}

void hurt_end(Player& p) {
    p.call(fn::kBounceEnd);
    p.call(fn::kEyesOpen);
    p.leave();
}

void die_start(Player& p) {
    p.enter();
    const float slide = 250.0F;
    p.call(fn::kDieStart, slide, p.moves.die_speed, kGravity);
    write_float(p.rdram, p.self + kSlide, slide);
    p.start(p.moves.die, 0.0F, p.moves.die_up, false, kPlayOnce);
    p.call(fn::kDieVoice, 1.8F);
    p.set_step(0);
}

bool die_step_due(Player& p, When when) {
    switch (when) {
    case When::NearGround:
        return p.call(fn::kNearGround, kHurtNearGround) != 0;
    case When::Landed: return p.on_ground();
    case When::Stopped: return p.stopped();
    }
    return false;
}

void die_update(Player& p) {
    p.call(fn::kDieUpdate);
    float slide = read_float(p.rdram, p.self + kSlide);
    p.call(fn::kSetSpeed, slide);
    const uint32_t step = p.step();
    if (step >= p.moves.die_slows) {
        slide = std::fmax(0.0F, slide - 10.0F);
    }
    if (step < p.moves.die_step_count &&
        die_step_due(p, p.moves.die_steps[step].when)) {
        const DieStep& now = p.moves.die_steps[step];
        p.play_to(now.play);
        if (now.thud) {
            p.call(fn::kThud, kThudSound, 0.8F, 18000);
            p.call(fn::kSound, kGroanSound, 1.8F, 18000);
        }
        if (now.hop != 0.0F) p.call(fn::kSetVelocityUp, now.hop);
        if (p.moves.form == Form::Termite) slide = 0.0F;
        p.set_step(step + 1);
    }
    write_float(p.rdram, p.self + kSlide, slide);
    p.go(0);
}

void die_end(Player& p) {
    p.call(fn::kDieEnd);
    p.leave();
}

// --- talking, and scenes that move the player

void rest_start(Player& p) {
    p.enter();
    p.call(fn::kRestStart); // plays what form_hooks.cpp gives for a rest
}

void rest_update(Player& p) {
    p.go(p.call(fn::kRestUpdate) != 0 ? p.call(fn::kRestNextState) : 0);
}

void rest_end(Player& p) {
    p.call(fn::kRestEnd);
    p.leave();
}

void drone_start(Player& p) {
    p.enter();
    p.call(fn::kDroneStart);
}

void drone_update(Player& p) { p.call(fn::kDroneUpdate); }

void drone_end(Player& p) {
    p.call(fn::kDroneEnd);
    p.leave();
}

// --- the crocodile's bite: three lunges

void lunge(Player& p) {
    const float yaw = p.call_float(fn::kGetYaw) * 3.14159265F / 180.0F;
    const float speed = p.on_ground() ? 500.0F : 400.0F;
    p.call_vector(fn::kSetVelocity, std::sin(yaw) * speed, 200.0F,
                  std::cos(yaw) * speed);
}

void bite_start(Player& p) {
    p.enter();
    p.loop(kBiteAnimation, 0.25F, 0.2F);
    p.modes(1, 1, kPhysicsFixedTurn);
    lunge(p);
    p.set_step(0);
}

void bite_update(Player& p) {
    p.blink();
    if (p.call(fn::kAnimationAt, 0.99F) != 0) {
        const uint32_t bites = p.step() + 1;
        p.set_step(bites);
        if (bites < 3) {
            lunge(p);
            const gpr control = p.call(fn::kAnimation);
            p.call_on(control, fn::kSetSeconds, bites == 1 ? 0.28F : 0.32F);
            if (bites == 2) p.call_on(control, fn::kSetPlayback, kPlayOnce);
        }
    }
    if (p.call(fn::kAnimationAt, 0.6F) != 0) p.sound(kBiteSound, 1.0F, 1.1F);
    uint32_t next = 0;
    // The last bite plays once, and may stop just before 0.99.
    if (p.step() >= 3 || (p.step() == 2 && p.stopped())) {
        next = p.state(p.call(fn::kShouldFall) != 0 ? Move::Fall : Move::Walk);
    }
    if (p.on_ground() && p.pressed(kButtonA)) next = p.state(Move::Jump);
    p.go(next);
}

void bite_end(Player& p) { p.leave(); }

#include "sled_moves.hpp"

// --- the crocodile with something in its mouth

bool g_ate_wrong = false;

void chew_start(Player& p) {
    p.enter();
    p.loop(kBiteAnimation, 0.25F);
    p.modes(1, 1, kPhysicsNormal);
    p.set_step(0);
    g_ate_wrong = false;
}

void chew_update(Player& p) {
    p.blink();
    p.steer();
    if (p.call(fn::kAnimationAt, 0.99F) != 0) {
        const uint32_t bites = p.step() + 1;
        p.set_step(bites);
        if (bites < 3) {
            const gpr control = p.call(fn::kAnimation);
            p.call_on(control, fn::kSetSeconds, bites == 1 ? 0.28F : 0.32F);
            if (bites == 2) p.call_on(control, fn::kSetPlayback, kPlayOnce);
        }
    }
    if (p.call(fn::kAnimationAt, 0.62F) != 0) p.sound(kSmackSound, 1.2F, 1.3F);
    if (p.step() == 2 && p.call(fn::kAnimationAt, 0.9F) != 0) {
        p.sound(kYumSound, 1.45F, 1.55F);
    }
    // The last one may stop just before 0.99, as in a bite.
    const bool done = p.step() >= 3 || (p.step() == 2 && p.stopped());
    p.go(done ? p.state(g_ate_wrong ? Move::Cough : Move::Idle) : 0);
}

void chew_end(Player& p) {
    g_ate_wrong = false;
    p.leave();
}

void cough_start(Player& p) {
    p.enter();
    p.start(kCoughAnimation, 0.0F, {0.0F, 2.41F}, true, kPlayOnce);
    p.modes(1, 2, kPhysicsFixedTurn);
    p.call(fn::kSetSpeed, 0.0F);
}

void cough_update(Player& p) {
    p.blink();
    if (p.call(fn::kAnimationAt, 0.3518F) != 0) p.sound(kCoughSound, 0.9F, 0.9F);
    if (p.call(fn::kAnimationAt, 0.5282F) != 0) p.sound(kCoughSound, 0.85F, 0.85F);
    if (p.call(fn::kAnimationAt, 0.6671F) != 0) p.sound(kShakeSound, 1.0F, 1.0F);
    p.go(p.stopped() ? p.state(Move::Idle) : 0);
}

void cough_end(Player& p) { p.leave(); }

// --- the table Tooie asks

template <uint32_t Index, void (*Run)(Player&)>
void run(uint8_t* rdram, recomp_context* ctx) {
    Player player(rdram, ctx, Index);
    Run(player);
}

template <uint32_t Index, void (*End)(Player&), void (*Start)(Player&),
          void (*Update)(Player&)>
FormState make(uint32_t flags, uint32_t interrupt = fn::kInterrupt) {
    return {flags,
            {GameFunction(run<Index, End>), GameFunction(run<Index, Start>),
             GameFunction(run<Index, Update>), GameFunction(interrupt)}};
}

using FormStates = std::array<FormState, static_cast<size_t>(Move::Count)>;

// The flags are those of Stony's same moves, and the small T. rex's for Hurt.
template <uint32_t Index> FormStates make_form() {
    return {{
        make<Index, ground_end, idle_start, idle_update>(0x100000),
        make<Index, ground_end, walk_start, walk_update>(0x100000),
        make<Index, jump_end, jump_start, jump_update>(0x100000),
        make<Index, fall_end, fall_start, fall_update>(0x100000),
        make<Index, hurt_end, hurt_start, hurt_update>(0x2000),
        make<Index, hurt_end, bounce_start, hurt_update>(0),
        make<Index, die_end, die_start, die_update>(4, fn::kInterruptDie),
        make<Index, rest_end, rest_start, rest_update>(0x10),
        make<Index, drone_end, drone_start, drone_update>(0x100008,
                                                          fn::kInterruptDrone),
        make<Index, bite_end, bite_start, bite_update>(0),
        make<Index, sled_end, sled_start, sled_update>(0x100000),
        make<Index, jump_end, sled_jump_start, sled_jump_update>(0x100000),
        make<Index, fall_end, sled_fall_start, sled_fall_update>(0x100000),
        make<Index, rest_end, rest_start, rest_update>(0x10),
        make<Index, drone_end, drone_start, drone_update>(0x100008,
                                                          fn::kInterruptDrone),
        make<Index, sled_lose_end, sled_lose_start, sled_lose_update>(0),
        make<Index, chew_end, chew_start, chew_update>(0),
        make<Index, cough_end, cough_start, cough_update>(0),
    }};
}

const std::array<FormStates, kFormCount>& all_states() {
    // Made when first asked for: GameFunction keeps a list of its own.
    static const std::array<FormStates, kFormCount> states{
        make_form<0>(), make_form<1>(), make_form<2>(), make_form<3>()};
    return states;
}

// Only the player's own functions are used in these, and nothing of a form's.
const std::array<FormState, 2>& banjo_race_states() {
    static const std::array<FormState, 2> states{
        make<0, banjo_sled_end, banjo_sled_start, banjo_sled_update>(0),
        make<0, banjo_loses_end, banjo_loses_start, banjo_loses_update>(0)};
    return states;
}

} // namespace

const FormMoves& form_moves(uint32_t index) { return kForms[index]; }

void chews_on_wrong_thing() { g_ate_wrong = true; }

const FormState* form_state_info(uint32_t state) {
    if (state == kBanjoSledState || state == kBanjoLosesState) {
        return &banjo_race_states()[state - kBanjoSledState];
    }
    const uint32_t place = state - kFirstState;
    const uint32_t index = place / kStatesPerForm;
    const uint32_t move = place % kStatesPerForm;
    if (state < kFirstState || index >= kFormCount ||
        move >= static_cast<uint32_t>(Move::Count)) {
        return nullptr;
    }
    return &all_states()[index][move];
}

} // namespace tooie::kazooie
