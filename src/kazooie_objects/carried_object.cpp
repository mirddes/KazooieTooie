#include "carried_object.hpp"

#include <algorithm>
#include <map>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "object_tools.hpp"

// From core2/levelcollectible.c and ba/carry.c in Kazooie. Tooie still has all of
// Banjo's side of it, for the things that he gives to its own characters: this
// does what its objects of that kind do (chpickups).
namespace tooie::kazooie {
namespace {

enum Step : int32_t { kWaiting = 0, kHeld = 1, kFlying = 2, kLanded = 3 };

constexpr uint32_t kSpeedX = actor::kOwnA; // a frame, while it flies
constexpr uint32_t kSpeedY = actor::kOwnB;
constexpr uint32_t kSpeedZ = actor::kOwnC;
constexpr uint32_t kFloor = actor::kOwnD;
constexpr float kThrownUp = 28.0F;
constexpr float kFalls = 5.0F; // faster each frame

constexpr uint32_t kPlayers = 0x80135490; // a pointer for each
constexpr uint32_t kWantItem = 0x8008E9A0;   // (player record, object number)
constexpr uint32_t kTellPlayer = 0x800904C8; // (what to do)
constexpr uint32_t kHoldWanted = 0x12;       // makes the object if need be
constexpr uint32_t kHeldMarker = 0x8008FDEC;
constexpr uint32_t kThrowHeld = 0x80090818; // whether it can
constexpr uint32_t kThrowTo = 0x80090768;   // (position)
constexpr uint32_t kThrownTo = 0x800F5D44;  // (player number, out)
constexpr uint32_t kHoldBits = 0x65;        // u8 of the object
constexpr uint8_t kInHands = 0x80;
constexpr uint8_t kLetGo = 0x40;

std::map<uint32_t, CarriedKind> g_kinds; // by Tooie's object number

const CarriedKind* kind_of(uint8_t* rdram, gpr actor) {
    const auto found = g_kinds.find(actor_id(rdram, actor));
    return found == g_kinds.end() ? nullptr : &found->second;
}

const CarriedKind* kind_of(uint16_t kazooie_id) {
    const auto found = g_kinds.find(kActorBase + kazooie_id);
    return found == g_kinds.end() ? nullptr : &found->second;
}

bool flag(uint32_t level_flag) { return save().flag(kLevelFlags + level_flag); }

uint32_t bits_of(const CarriedKind& kind) { return kind.count > 1 ? 2 : 1; }
uint32_t held(const CarriedKind& kind) {
    return save().flag_bits(kLevelFlags + kind.level_flag_held, bits_of(kind));
}
void set_held(const CarriedKind& kind, uint32_t count) {
    save().set_flag_bits(kLevelFlags + kind.level_flag_held, count, bits_of(kind));
}
uint32_t given(const CarriedKind& kind) {
    return save().flag_bits(kLevelFlags + kind.level_flag_given, bits_of(kind));
}

UsedPlaces& taken(const CarriedKind& kind) {
    static std::map<uint16_t, UsedPlaces> places;
    return places.try_emplace(kind.kazooie_id, kind.level_flag_taken).first->second;
}

gpr held_marker(Thing& thing) {
    thing.game().call(kHeldMarker);
    return thing.game().result();
}

void init(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    const CarriedKind* const kind = kind_of(rdram, thing.actor());
    // One in the map, when the player comes back with it in the pack.
    if (kind != nullptr && !flag(kind->level_flag_held) && kind->count == 1) return;
    if (kind != nullptr && kind->count > 1 && current_kazooie_map(rdram) == kind->home_map) return;
    thing.set_word(actor::kStep, kHeld);
}

// It takes the time to get there that it takes to come down there.
void throw_it(Thing& thing) {
    uint8_t* const rdram = thing.memory();
    const Vec from = thing.position();
    const int32_t player = thing.player();
    const gpr at = thing.game().vector();
    thing.game().call(kThrownTo, player, at);
    const Vec to{read_float(rdram, at), read_float(rdram, at + 4),
                 read_float(rdram, at + 8)};
    float frames = 0.0F;
    float height = from.y;
    float speed = kThrownUp;
    while (frames < 200.0F && (height >= to.y || speed >= 0.0F)) {
        frames += 1.0F;
        speed -= kFalls;
        height += speed;
    }
    thing.set_number(kSpeedX, (to.x - from.x) / frames);
    thing.set_number(kSpeedY, kThrownUp);
    thing.set_number(kSpeedZ, (to.z - from.z) / frames);
    thing.set_number(kFloor, to.y);
    MEM_B(kHoldBits, thing.actor()) =
        static_cast<int8_t>(MEM_BU(kHoldBits, thing.actor()) & ~(kInHands | kLetGo));
    thing.set_word(actor::kStep, kFlying);
}

void fly(Thing& thing, const CarriedKind& kind) {
    const float frames = std::min(thing.frames(), 3.0F);
    Vec at = thing.position();
    const float speed = thing.number(kSpeedY) - kFalls * frames;
    thing.set_number(kSpeedY, speed);
    at.x += thing.number(kSpeedX) * frames;
    at.y += speed * frames;
    at.z += thing.number(kSpeedZ) * frames;
    const float floor = thing.number(kFloor);
    if (speed >= 0.0F || at.y > floor) {
        thing.set_position(at);
        return;
    }
    at.y = floor;
    thing.set_position(at);
    thing.set_word(actor::kStep, kLanded);
    if (kind.pick_up_sound != 0) thing.sound(kind.pick_up_sound);
    if (kind.tune != 0) thing.music(kind.tune);
    save().set_flag_bits(kLevelFlags + kind.level_flag_given,
                         std::min(given(kind) + 1, kind.count), bits_of(kind));
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    const CarriedKind* const kind = kind_of(rdram, thing.actor());
    if (kind == nullptr) return;
    const uint8_t bits = MEM_BU(kHoldBits, thing.actor());
    switch (thing.word(actor::kStep)) {
    case kWaiting:
        if (kind->count > 1 ? taken(*kind).used(thing.position())
                            : flag(kind->level_flag_given)) {
            thing.remove();
        }
        break;
    case kHeld:
        if ((bits & kLetGo) != 0) {
            set_held(*kind, held(*kind) - 1);
            throw_it(thing);
        } else if (static_cast<uint32_t>(held_marker(thing)) !=
                   static_cast<uint32_t>(MEM_W(actor::kMarker, thing.actor()))) {
            thing.remove(); // back into the pack
        }
        break;
    case kFlying: fly(thing, *kind); break;
    default: break;
    }
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        const gpr player = ctx->r6;
        Thing thing(rdram, ctx);
        const CarriedKind* const kind = kind_of(rdram, thing.actor());
        if (kind != nullptr && thing.word(actor::kStep) == kWaiting &&
            held(*kind) + given(*kind) < kind->count &&
            may_collect(thing.game(), rdram, player)) {
            set_held(*kind, held(*kind) + 1);
            if (kind->count > 1) taken(*kind).use(thing.position());
            if (kind->tune != 0) thing.music(kind->tune);
            if (kind->pick_up_sound != 0) thing.sound(kind->pick_up_sound);
            if (kind->first_time_flag != 0) {
                say_once(thing.game(), rdram, kind->first_time_flag, kTalkQueue);
            }
            thing.set_word(actor::kStep, kHeld); // goes in its next update
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

bool has_carried(uint16_t kazooie_id) {
    const CarriedKind* const kind = kind_of(kazooie_id);
    return kind != nullptr && held(*kind) > 0;
}

bool take_carried(Thing& character, uint16_t kazooie_id, float shows, float gives,
                  std::optional<Vec> lands) {
    if (!has_carried(kazooie_id) || !character.player_within(shows)) return false;
    uint8_t* const rdram = character.memory();
    const int32_t player = character.player();
    const gpr record =
        MEM_W(0, static_cast<gpr>(static_cast<int32_t>(kPlayers + player * 4)));
    if (record == 0) return false;
    // Again in every frame, or he puts it away.
    Game& game = character.game();
    game.call(kWantItem, record, kActorBase + kazooie_id);
    game.call(kTellPlayer, kHoldWanted);
    if (!character.player_within(gives)) return false;
    // Only if what he holds is this.
    const gpr held = held_marker(character);
    if (held == 0) return false;
    const gpr object = character.actor_of(held);
    if (object == 0 || actor_id(rdram, object) != kActorBase + kazooie_id) return false;
    game.call(kThrowHeld);
    if (game.result() == 0) return false;
    const Vec at = lands.value_or(character.position());
    game.set_vector(at.x, at.y, at.z);
    game.call(kThrowTo, game.vector());
    return true;
}

void register_carried(const CarriedKind& kind) {
    ActorDef def;
    def.kazooie_id = kind.kazooie_id;
    def.marker = kPlainMarker;
    def.model = tooie_asset(kind.model);
    def.start_state = 0;
    def.init = init;
    def.update = update;
    def.shadow_scale = 0.6F;
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.on_message = on_message;
    if (register_actor(def)) g_kinds[kActorBase + kind.kazooie_id] = kind;
}

} // namespace tooie::kazooie
