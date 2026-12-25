#include "drips.hpp"

#include <bit>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_pieces.hpp"
#include "object_tools.hpp"
#include "tooie_recomp.h"

// Water that drips from a ceiling, and the ring and the sound it makes where it
// falls into water. On a floor a drop only disappears. From src/core2/ch/drips.c in
// the Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// The object is a spot that nobody sees. The drops and rings are Tooie's particles,
// which are Kazooie's with other addresses: Tooie moves them, ends a drop where it
// meets the map, and then calls drop_lands.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kDrips = 0x354;
constexpr uint16_t kDropModel = 0x8A0;
constexpr uint16_t kRippleSprite = 0x70C;
constexpr int kRippleSound = 0x413;

constexpr uint16_t kSeenFrom = 5000;
constexpr float kFullTurn = 360.0F;
constexpr float kSpread = 400.0F; // each way from the spot, along x and z
constexpr int32_t kFall = -650;
constexpr float kDropSeconds = 7.0F; // for one that never lands
constexpr float kDropScale = 0.1F;

constexpr float kWaterReach = 4.0F; // above and below where a drop landed
constexpr float kAboveWater = 2.0F;
constexpr uint32_t kOnlyWater = 0xF800FF0F; // surfaces a line doesn't stop at
constexpr float kRippleStart = 0.1F;
constexpr float kRippleLeast = 1.0F; // its last size
constexpr float kRippleMost = 1.4F;
constexpr float kRippleLeastSeconds = 1.0F;
constexpr float kRippleMostSeconds = 1.4F;
constexpr float kRippleFadesFrom = 0.5F; // of its time
constexpr uint32_t kRippleColour = 0xFFFFFE00; // Kazooie's not quite white
constexpr float kLowestPitch = 1.0F;
constexpr float kHighestPitch = 1.4F;
constexpr uint32_t kVolume = 20000;
constexpr float kSoundNear = 0.0F;
constexpr float kSoundFar = 3500.0F;

// Tooie's particles. An emitter goes away by itself after its last particle.
constexpr uint32_t kNewEmitter = 0x800B53A4;
constexpr uint32_t kEmit = 0x800BA22C;
constexpr uint32_t kSetSprite = 0x800BA3FC;
constexpr uint32_t kSetAcceleration = 0x800BA450;
constexpr uint32_t kSetCallback = 0x800BA544; // (emitter, position) at the last bounce
constexpr uint32_t kSetBounces = 0x800BA54C;
constexpr uint32_t kSetFade = 0x800BA594;
constexpr uint32_t kSetDrawMode = 0x800BA5A8;
constexpr uint32_t kSetModel = 0x800BA670;
constexpr uint32_t kSetPosition = 0x800BA75C;
constexpr uint32_t kSetFirstScale = 0x800BA7C4;
constexpr uint32_t kSetLastScale = 0x800BA7FC;
constexpr uint32_t kSetColour = 0x800BAB60; // three bytes
constexpr uint32_t kSetInterval = 0x800BA894;
constexpr uint32_t kSetLifetime = 0x800BA8F8;
constexpr uint32_t kLiesFlat = 0x1; // a draw mode
constexpr uint32_t kLineMeetsMap = 0x800BEF00;

gpr bits(float value) { return std::bit_cast<int32_t>(value); }

// An emitter for one particle, at the game's own vector.
class Emitter {
public:
    explicit Emitter(Game& game) : game_(game) {
        game_.call(kNewEmitter, 1);
        emitter_ = game_.result();
        set(kSetPosition, game_.vector());
    }
    void set(uint32_t what, gpr value) { game_.call(what, emitter_, value); }
    void set_range(uint32_t what, float least, float most) {
        game_.call(what, emitter_, bits(least), bits(most));
    }
    void set_fall(int32_t speed_up) {
        // Least and most, each x, y and z, in whole numbers.
        game_.set_argument(4, std::bit_cast<float>(int32_t{0}));
        game_.set_argument(5, std::bit_cast<float>(speed_up));
        game_.set_argument(6, std::bit_cast<float>(int32_t{0}));
        game_.call(kSetAcceleration, emitter_, 0, speed_up, 0);
    }
    void emit() { set(kEmit, 1); }

private:
    Game& game_;
    gpr emitter_ = 0;
};

void make_ripple(Game& game, gpr colour) {
    Emitter ripple(game);
    ripple.set(kSetSprite, tooie_asset(kRippleSprite));
    ripple.set(kSetDrawMode, kLiesFlat);
    ripple.set(kSetColour, colour);
    ripple.set_range(kSetFirstScale, kRippleStart, kRippleStart);
    ripple.set_range(kSetLastScale, kRippleLeast, kRippleMost);
    ripple.set_range(kSetInterval, 0.0F, 0.0F);
    ripple.set_range(kSetLifetime, kRippleLeastSeconds, kRippleMostSeconds);
    ripple.set_range(kSetFade, 0.0F, kRippleFadesFrom);
    ripple.emit();
}

// Tooie calls this from its particles, with the emitter and where the drop met the
// map. The drop is taken away afterwards.
void drop_lands(uint8_t* rdram, recomp_context* ctx) {
    const gpr landed = ctx->r5;
    const Vec at{read_float(rdram, landed), read_float(rdram, landed + 4),
                 read_float(rdram, landed + 8)};
    const StackRoom room(ctx);
    Game game(rdram, ctx);
    const auto put = [&](uint32_t slot, float height) {
        const gpr vector = room.vector(slot);
        write_float(rdram, vector, at.x);
        write_float(rdram, vector + 4, height);
        write_float(rdram, vector + 8, at.z);
        return vector;
    };
    // The game moves the end of the line to where it meets the water.
    const gpr end = put(1, at.y + kWaterReach);
    game.call(kLineMeetsMap, put(0, at.y - kWaterReach), end, room.vector(2),
              static_cast<int32_t>(kOnlyWater));
    if (game.result() == 0) return;

    game.set_vector(at.x, read_float(rdram, end + 4) + kAboveWater, at.z);
    const gpr colour = room.vector(3);
    MEM_W(0, colour) = static_cast<int32_t>(kRippleColour);
    make_ripple(game, colour);
    play_sound_at(game, kazooie_sound(kRippleSound),
                  game.random(kLowestPitch, kHighestPitch), kVolume, game.vector(),
                  kSoundNear, kSoundFar);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing spot(rdram, ctx);
    Game& game = spot.game();
    // The layout has how often in the way the spot is turned: the chance of a drop in
    // each of Kazooie's frames is its yaw out of a full turn. One has none at all.
    const float chance = spot.yaw() / kFullTurn * spot.frames();
    if (!game.chance(chance)) return;
    const Vec at = spot.position();
    const float x = at.x + game.random(-kSpread, kSpread);
    const float z = at.z + game.random(-kSpread, kSpread);
    game.set_vector(x, at.y, z);

    static const GameFunction lands(drop_lands);
    Emitter drop(game);
    drop.set(kSetModel, tooie_asset(kDropModel));
    drop.set_fall(kFall);
    drop.set(kSetBounces, 1);
    drop.set(kSetCallback, static_cast<int32_t>(lands.address()));
    drop.set_range(kSetInterval, 0.0F, 0.01F);
    drop.set_range(kSetLifetime, kDropSeconds, kDropSeconds);
    drop.set_range(kSetFirstScale, kDropScale, kDropScale);
    drop.set_range(kSetLastScale, kDropScale, kDropScale);
    drop.emit();
}

void draw_nothing(uint8_t*, recomp_context*) {}

} // namespace

void register_drips() {
    if (!piece_on("drips")) return;
    if (tooie_asset(kDropModel) == 0 || tooie_asset(kRippleSprite) == 0) return;
    ActorDef def;
    def.kazooie_id = kDrips;
    def.marker = kPlainMarker;
    def.model = 0xFFFF;
    def.update = update;
    def.update_second = {};
    def.draw = draw_nothing;
    def.unknown_18 = kSeenFrom; // the game doesn't update it from further away
    def.flags_3c = kUsualFlags | kNoContact;
    register_actor(def);
}

} // namespace tooie::kazooie
