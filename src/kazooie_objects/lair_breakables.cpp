#include <algorithm>
#include <array>

#include "../kazooie_save.hpp"
#include "lair.hpp"
#include "lair_game.hpp"

// The walls, grates and webs in the lair that the player breaks. From
// code_4C020_breakableObjectSfx in src/core2/code_4C020.c and
// src/lair/lairspawnqueue.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// Which attacks break each is from src/core2/code_B62B0.c. Kazooie also throws
// pieces about, where these fade away for now.
namespace tooie::kazooie {
namespace {

// Tooie's markers for things that any attack breaks, and that only eggs do.
// Neither hurts the player.
// Of the attacks, only those listed for each thing count: see on_message.
constexpr uint16_t kAnyAttack = 0x02A;
constexpr uint16_t kOnlyEggs = 0x155;

constexpr uint16_t kCoffin = 0x23E;
constexpr uint16_t kCoffinLid = 0x258;

constexpr uint32_t with(Attack attack) {
    return 1U << static_cast<uint32_t>(attack);
}
constexpr uint32_t kRap = with(Attack::RatATatRap) | with(Attack::Wonderwing);
constexpr uint32_t kRapOrBarge = kRap | with(Attack::BeakBarge);
constexpr uint32_t kBuster = with(Attack::BeakBuster) | with(Attack::BillDrill);
constexpr uint32_t kNoAttack = 0;

constexpr uint16_t kShipHatch = 0x10E;
constexpr uint16_t kLighthouseDoor = 0x13E;

struct Breakable {
    uint16_t id;
    uint16_t model;
    std::array<uint8_t, 2> flags; // file progress, for numbers 1 and 2
    uint16_t marker;
    uint16_t sound;
    float pitch;
    uint32_t attacks;
    int32_t eggs; // how many it takes, or 0 if they do nothing
};
constexpr std::array kBreakables = {
    Breakable{0x20D, 0x4A1, {0xC8, 0xC9}, kAnyAttack, 0x114, 1.0F,
              kRapOrBarge, 3}, // bricks
    Breakable{0x230, 0x4BF, {0xCB, 0xCC}, kOnlyEggs, 0x129, 0.8F,
              kNoAttack, 3},  // web
    Breakable{0x231, 0x4D5, {0xCA, 0xCA}, kOnlyEggs, 0x129, 1.0F,
              kNoAttack, 3},  // web
    Breakable{0x220, 0x4B7, {0xC2, 0xC2}, kAnyAttack, 0x82, 1.0F,
              kRapOrBarge, 2},  // grate
    Breakable{0x21E, 0x4B1, {0xCD, 0xCD}, kAnyAttack, 0x82, 1.0F,
              kRap, 2},  // grate
    Breakable{0x21F, 0x4B6, {0xCE, 0xCE}, kAnyAttack, 0x82, 1.0F,
              kRap, 2},  // grate
    Breakable{0x224, 0x4AF, {0xC3, 0xC3}, kAnyAttack, 0x82, 1.2F,
              kRapOrBarge | kBuster, 2},  // ice ball
    Breakable{0x227, 0x4BD, {0xC4, 0xC4}, kAnyAttack, 0xD, 1.0F,
              kRap | with(Attack::BeakBomb), 1},   // glass eye
    Breakable{0x225, 0x4B3, {0xC5, 0xC5}, kAnyAttack, 0xD9, 1.0F,
              kRapOrBarge | kBuster, 2},  // crate
    Breakable{0x1E1, 0x517, {0xA5, 0xA5}, kAnyAttack, 0x82, 0.7F,
              kRapOrBarge, 2},  // crypt gate
    Breakable{kCoffinLid, 0x511, {0x9E, 0x9E}, kAnyAttack, 0x114, 0.8F,
              kBuster, 0},
    // Not in the lair: Treasure Trove Cove's. Kazooie doesn't save these.
    Breakable{kLighthouseDoor, 0x3D6, {0, 0}, kAnyAttack, 0x11, 1.0F,
              kRapOrBarge | with(Attack::BeakBomb), 2}, // the lighthouse's door
    Breakable{kShipHatch, 0x3D2, {0, 0}, kAnyAttack, 0x11, 1.0F,
              kBuster, 0},
};
// Level flags for the ones that are whole again on the next visit.
constexpr uint32_t kBrokenFlags = kLevelFlags + 0xE0;

// The ice ball closes a pipe between the ice cave and Cheato. It showed through
// the rock from the tunnel to the swamp, so it is only shown while the camera
// has a clear view of its place from the cave or from the pipe.
constexpr uint16_t kIceBall = 0x224;
constexpr std::array kIceBallSeenFrom = {Vector{120, 136, 120}, Vector{-120, 136, -120}};

constexpr float kFadeFrames = 12.0F;
constexpr uint32_t kFaded = actor::kOwnA; // f32 frames
constexpr uint32_t kEggs = actor::kOwnB;
constexpr uint32_t kBusterWord = actor::kOwnC;
constexpr uint32_t kPlayerHeight = actor::kOwnD;
constexpr uint32_t kPlayerFalls = actor::kTimer;
constexpr float kReach = 180.0F;
constexpr float kTop = 0.0F; // the ship's hatch is level with the deck
enum Step : int32_t { kNew = 0, kWhole, kHit, kFading };

const Breakable& kind_of(const Thing& thing) {
    const uint32_t id = actor_id(thing.memory(), thing.actor()) - kActorBase;
    for (const Breakable& kind : kBreakables) {
        if (kind.id == id) return kind;
    }
    return kBreakables[0]; // never: only these are registered
}

// By the entrance that only the way down leads to.
bool came_down_the_lighthouse(uint8_t* rdram) {
    constexpr uint32_t kCurrentEntrance = 0x80132DC8;
    constexpr uint16_t kLighthouseBottom = 0xC;
    return MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentEntrance))) ==
           kLighthouseBottom;
}

uint32_t flag_of(const Thing& thing) {
    const Breakable& kind = kind_of(thing);
    if (kind.flags[0] == 0) return kBrokenFlags + (kind.id == kShipHatch ? 1 : 0);
    const uint32_t number = lair_layout_number(thing.memory(), thing.actor());
    return kProgressFlags + kind.flags[number == 1 ? 0 : 1];
}

bool in_view(uint8_t* rdram, recomp_context* ctx, gpr actor) {
    StackRoom room(ctx);
    Game game(rdram, ctx);
    const Vector at = position(rdram, actor);
    return std::ranges::any_of(kIceBallSeenFrom, [&](const Vector& from) {
        return camera_sees(game, rdram, room, {at.x + from.x, at.y + from.y, at.z + from.z});
    });
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    thing.watch_for_buster(kBusterWord);
    if ((kind_of(thing).attacks & kBuster) != 0 &&
        thing.buster_strikes(kPlayerHeight, kPlayerFalls, kReach, kTop) &&
        thing.word(actor::kStep) == kWhole) {
        thing.set_word(actor::kStep, kHit);
    }
    switch (thing.word(actor::kStep)) {
        case kNew:
            // Kazooie takes the lighthouse's door away for whoever comes down inside.
            if (kind_of(thing).id == kLighthouseDoor && came_down_the_lighthouse(rdram)) {
                save().set_flag(flag_of(thing), true);
            }
            if (save().flag(flag_of(thing))) return thing.remove();
            thing.set_word(actor::kStep, kWhole);
            break;
        case kWhole:
            if (kind_of(thing).id == kIceBall) {
                const gpr actor = thing.actor();
                set_opacity(rdram, actor, in_view(rdram, ctx, actor) ? 255.0F : 0.0F);
            }
            break;
        case kHit: {
            const Breakable& kind = kind_of(thing);
            const Vec at = thing.position();
            save().set_flag(flag_of(thing), true);
            lair_sound(thing.game(), kind.sound, kind.pitch, {at.x, at.y, at.z});
            thing.set_solid(false);
            thing.set_word(actor::kStep, kFading);
            break;
        }
        case kFading: {
            const float faded = thing.number(kFaded) + thing.frames();
            if (faded >= kFadeFrames) return thing.remove();
            thing.set_number(kFaded, faded);
            set_opacity(rdram, thing.actor(), 255.0F * (1.0F - faded / kFadeFrames));
            break;
        }
        default: break;
    }
}

// The player's attack, if it was one, or else an egg.
bool breaks(Thing& thing, uint32_t message) {
    const Breakable& kind = kind_of(thing);
    if (message == kStoodOn) {
        return (kind.attacks & kBuster) != 0 && thing.buster_landed(kBusterWord);
    }
    const auto attack = static_cast<uint32_t>(thing.player_attack());
    if (attack == static_cast<uint32_t>(Attack::BillDrill) && thing.drill_ignored()) {
        return false;
    }
    constexpr uint32_t kKnown = kRapOrBarge | kBuster | with(Attack::BeakBomb) |
                                with(Attack::Claw) | with(Attack::Roll);
    if (attack < 32 && (kKnown >> attack & 1) != 0) {
        return (kind.attacks >> attack & 1) != 0;
    }
    const int32_t eggs = thing.word(kEggs) + 1;
    thing.set_word(kEggs, eggs);
    return kind.eggs != 0 && eggs >= kind.eggs;
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    const bool ours = message == kHurt || message == kKilled || message == kStoodOn;
    if (ours) {
        Thing thing(rdram, ctx);
        if (thing.word(actor::kStep) == kWhole) {
            thing.restore_health(); // the eggs are counted here
            if (breaks(thing, message)) thing.set_word(actor::kStep, kHit);
        }
    }
    ctx->r2 = ours;
}

// The lid is a separate object, which Kazooie makes along with the coffin.
void update_coffin(uint8_t* rdram, recomp_context* ctx) {
    Thing coffin(rdram, ctx);
    if (coffin.word(actor::kStep) != kNew) return;
    coffin.set_word(actor::kStep, kWhole);
    if (save().flag(kProgressFlags + 0x9E)) return;
    const float size = coffin.scale();
    const gpr lid = coffin.spawn(kCoffinLid, coffin.position(), coffin.yaw());
    if (lid != 0) write_float(rdram, lid + actor::kScale, size);
}

} // namespace

uint32_t register_lair_breakables(const AssetFor& asset_for) {
    uint32_t added = 0;
    for (const Breakable& kind : kBreakables) {
        ActorDef def;
        def.kazooie_id = kind.id;
        def.marker = kind.marker;
        def.model = asset_for(kind.model);
        if (def.model == 0) continue;
        def.update = update;
        def.flags_24 = kSolid;
        def.function_2c = kDefaultMessages;
        def.flags_3c = kUsualFlags;
        def.on_message = on_message;
        if (kind.id == kIceBall) def.draw = kDrawSeeThrough;
        if (register_actor(def)) added++;
    }
    ActorDef coffin;
    coffin.kazooie_id = kCoffin;
    coffin.marker = kPlainMarker;
    coffin.model = asset_for(0x4E1);
    if (coffin.model == 0) return added;
    coffin.update = update_coffin;
    coffin.flags_3c = kUsualFlags | kNoContact;
    if (register_actor(coffin)) added++;
    return added;
}

} // namespace tooie::kazooie
