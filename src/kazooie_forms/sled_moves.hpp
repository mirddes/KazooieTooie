// Part of form_moves.cpp, in the middle of which it is included: the sleds of
// Freezeezy Peak's race. From bs/walrus.c, bs/sled.c and bs/timeout.c in the
// Banjo-Kazooie decompilation.

// --- the walrus on the sled

namespace fn {
constexpr uint32_t kGetVelocity = 0x8009BB24; // (three floats to fill in)
constexpr uint32_t kFloorNormal = 0x800963C0; // the same
constexpr uint32_t kYawToCamera = 0x8009F308;
constexpr uint32_t kUntouchable = 0x8008E944;
constexpr uint32_t kTouchable = 0x8008E95C;
constexpr uint32_t kFarCamera = 0x800A4DA4; // (which)
constexpr uint32_t kUsualCamera = 0x800A4E30;
constexpr uint32_t kShowKazooie = 0x800A0CF4;  // (1) her upper half
constexpr uint32_t kFollowsFloor = 0x800A34E4; // (whether)
constexpr uint32_t kFloorKind = 0x800961AC;    // (kind): 1 as usual, 8 on a ride
} // namespace fn

constexpr uint16_t kSledJumpAnimation = 0x19F;
constexpr uint16_t kSledLoseAnimation = 0x1A9;
constexpr uint16_t kBanjoSledAnimation = 0x228;
constexpr uint32_t kBanjoLosesAnimation = 0x77; // Tooie has the same one under this number
constexpr float kSledTopSpeed = 700.0F;
constexpr float kSledPush = 350.0F; // uphill, with A
constexpr uint32_t kPhysicsStill = 7;
constexpr uint32_t kCameraLosing = 0xA;
constexpr uint32_t kBanjoLosesSound = 0x3EB;
constexpr float kLosesFacing = 35.0F; // degrees to the side of the camera
constexpr float kLosesSeconds = 3.2F;
constexpr uint32_t kHeldFramesOfA = 0x800799E0;

// How long A has not been held, in frames. There is only one race and one player.
int g_since_a = 0;

void steer_sled(Player& p) {
    uint8_t* const rdram = p.rdram;
    const gpr held = static_cast<int32_t>(kHeldFramesOfA);
    g_since_a = MEM_W(0, held) != 0 ? 0 : g_since_a + 1;
    float top = kSledTopSpeed;
    const std::array<float, 3> moving = p.ask_vector(fn::kGetVelocity);
    const float speed = std::hypot(moving[0], moving[2]);
    if (speed > 30.0F) {
        const std::array<float, 3> floor = p.ask_vector(fn::kFloorNormal);
        const float against = (moving[0] * floor[0] + moving[2] * floor[2]) / speed;
        if (against < -0.2F && g_since_a < 3) top += kSledPush;
    }
    p.steer_to(top);
}

void sled_start(Player& p) {
    p.enter();
    p.loop(kSledAnimation, kSledSeconds);
    p.modes(2, 1, kPhysicsNormal);
    p.call_stack(fn::kSpeedToSeconds, 0.44F, kSlowestSpeed, 400.0F, 0.6F);
    p.call(fn::kIdleSounds);
}

void sled_update(Player& p) {
    p.blink();
    steer_sled(p);
    p.go(p.pressed(kButtonA) ? p.state(Move::SledJump) : 0);
}

void sled_end(Player& p) { ground_end(p); }

void sled_jump_start(Player& p) {
    p.enter();
    p.start(kSledJumpAnimation, 0.14F, {0.4285F, 1.0F}, false, kPlayOnce);
    p.modes(1, 3, kPhysicsAir);
    if (p.call_float(fn::kStickDistance) != 0.0F) {
        p.call(fn::kSetYaw, p.call_float(fn::kStickAngle));
    }
    const float yaw = p.call_float(fn::kGetYawTarget);
    p.call(fn::kSetDirection, yaw);
    steer_sled(p);
    p.call(fn::kSetVelocityFlat, yaw, p.call_float(fn::kGetSpeed));
    p.call(fn::kSetVelocityUp, kJumpSpeed);
    p.call(fn::kSetGravity, kGravity);
    p.call(fn::kJumpVoice, 1.35F, 1.45F);
    p.set_step(0);
}

void sled_jump_update(Player& p) {
    p.blink();
    steer_sled(p);
    if (p.call(fn::kReleased, kButtonA) != 0 &&
        p.call_float(fn::kGetVelocityUp) > 0.0F) {
        p.call(fn::kResetGravity);
    }
    uint32_t next = 0;
    if (p.step() == 0 && p.stopped()) {
        p.play_to({0.5058F, 7.0F});
        p.set_step(1);
    } else if (p.step() == 1 && p.call(fn::kNearGround, kJumpNearGround) != 0) {
        p.play_to({1.0F, 1.0F});
        p.set_step(2);
    } else if (p.step() == 2 && p.stopped()) {
        next = p.state(Move::Sled);
    }
    if (p.on_ground() && p.pressed(kButtonA)) next = p.state(Move::SledJump);
    p.go(next);
}

void sled_fall_start(Player& p) {
    p.enter();
    p.start(kSledJumpAnimation, 0.0F, {0.5058F, 1.0F}, true, kPlayStopped);
    p.modes(1, 3, kPhysicsAir);
    p.set_step(0);
}

void sled_fall_update(Player& p) {
    p.blink();
    p.steer();
    const bool landed = p.on_ground();
    if (p.step() == 0) {
        if (p.call(fn::kNearGround, kJumpNearGround) != 0) {
            p.play_to({1.0F, 1.0F});
            p.set_step(1);
        }
    } else if (p.step() == 1 && landed) {
        p.call(fn::kLanding);
        p.call(fn::kSetSpeed, 0.0F);
        p.set_step(2);
    }
    uint32_t next = 0;
    if (landed) {
        if (p.stick_used() || (p.step() == 2 && p.stopped())) next = p.state(Move::Sled);
        if (p.pressed(kButtonA)) next = p.state(Move::SledJump);
    }
    p.go(next);
}

// Losing: kazooie_enemies/port/race.c plays the tune and leaves the map in the end.
void face_the_camera(Player& p) {
    p.call(fn::kSetYaw, p.call_float(fn::kYawToCamera) + kLosesFacing);
}

void sled_lose_start(Player& p) {
    p.enter();
    p.start(kSledLoseAnimation, 0.0F, {1.0F, kLosesSeconds}, true, kPlayOnce);
    p.modes(1, 3, kPhysicsStill);
    p.call(fn::kSetSpeed, 0.0F);
    p.call(fn::kFarCamera, kCameraLosing);
    p.call(fn::kUntouchable);
    p.call(fn::kEyesClose);
}

void sled_lose_update(Player& p) {
    face_the_camera(p);
    p.go(0);
}

void sled_lose_end(Player& p) {
    p.call(fn::kUsualCamera);
    p.call(fn::kTouchable);
    p.call(fn::kEyesOpen);
    p.leave();
}

// --- Banjo on the scarf sled, which race.c moves along its path

void banjo_sled_start(Player& p) {
    p.loop(kBanjoSledAnimation, 1.8F);
    p.modes(1, 3, kPhysicsStill);
    p.call(fn::kSetSpeed, 0.0F);
    p.call(fn::kFollowsFloor, 0);
    p.call(fn::kFloorKind, 8);
}

void banjo_sled_update(Player& p) { p.go(0); }

void banjo_sled_end(Player& p) {
    p.call(fn::kFollowsFloor, 1);
    p.call(fn::kFloorKind, 1);
    p.call(fn::kSetRoll, 0.0F);
    p.call(fn::kSetPitch, 0.0F);
}

// --- Banjo losing the second race

void banjo_loses_start(Player& p) {
    const gpr control = p.call(fn::kAnimation);
    p.call_on(control, fn::kReset);
    p.call_on(control, fn::kSetIndex, kBanjoLosesAnimation);
    p.call_on(control, fn::kSetSeconds, kLosesSeconds);
    p.call_on(control, fn::kSetPlayback, kPlayOnce);
    p.call_on(control, fn::kStart);
    p.modes(1, 3, kPhysicsNormal);
    p.call(fn::kSetSpeed, 0.0F);
    p.call(fn::kFarCamera, kCameraLosing);
    face_the_camera(p);
    p.call(fn::kShowKazooie, 1);
    p.call(fn::kUntouchable);
}

void banjo_loses_update(Player& p) {
    if (p.call(fn::kAnimationAt, 0.0625F) != 0) p.call(fn::kEyesClose);
    if (const uint32_t sound = form_sound(kBanjoLosesSound);
        sound != 0 && p.call(fn::kAnimationAt, 0.18F) != 0) {
        p.call(fn::kSound, sound, 1.0F, 18000);
    }
    if (p.call(fn::kAnimationAt, 0.8421F) != 0) p.call(fn::kEyesOpen);
    p.go(0);
}

void banjo_loses_end(Player& p) {
    p.call(fn::kEyesOpen);
    p.call(fn::kUsualCamera);
    p.call(fn::kTouchable);
}
