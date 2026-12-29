#ifndef __TOOIE_KAZOOIE_OBJECT_TOOLS_HPP__
#define __TOOIE_KAZOOIE_OBJECT_TOOLS_HPP__

#include <cstdint>
#include <functional>
#include <vector>

#include "collectables.hpp"
#include "game_call.hpp"

// What Kazooie's enemies, characters and puzzles have in common, for every
// world: moving, turning, animating, talking and making other objects.
//
// All of it was read from Tooie's code. docs/porting-a-world.md says how.
namespace tooie::kazooie {

struct Vec {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};
float distance(const Vec& a, const Vec& b);
float flat_distance(const Vec& a, const Vec& b); // ignoring height
// The shortest way round from one yaw to another, from -180 to 180.
float yaw_difference(float from, float to);
// `length` away in the direction that something with this yaw faces.
Vec ahead(const Vec& from, float yaw, float length);

namespace actor {
// More words of its own, after kNumber and kStep. The game leaves them alone
// as long as none of its own movement functions are used on the object.
constexpr uint32_t kOwnA = 0x24;
constexpr uint32_t kOwnB = 0x28;
constexpr uint32_t kOwnC = 0x2C;
constexpr uint32_t kOwnD = 0x30;
constexpr uint32_t kHealth = 0x5C;    // three bytes, for the classes of hit
constexpr uint32_t kStateBits = 0x72; // u16, state in the top 6
constexpr uint32_t kZoneBits = 0x76;  // u16, layout record's radius >> 7
} // namespace actor

// More messages, as kTouched. The argument is the marker of what did it.
constexpr uint32_t kHurt = 0x3F;
constexpr uint32_t kKilled = 0x40;
// The player stands on this solid object. It comes in every frame, even with
// kNoContact, which stops the three above, but not during a beak buster, only
// after it. For things that take one, see Thing::watch_for_buster.
constexpr uint32_t kStoodOn = 0x91;

// What the player attacks with. The numbers are Kazooie's, and Tooie's go on.
enum class Attack : uint32_t {
    None = 0,
    BeakBuster = 1,
    BeakBarge = 2,
    BeakBomb = 3,
    Claw = 4,
    RatATatRap = 5,
    Wonderwing = 6,
    Roll = 7,
    BillDrill = 0xB,
};

// ActorDef's function_2c for objects that take these messages.
constexpr uint32_t kDefaultMessages = 0x80108ED0;

// Bits of ActorDef's flags. 0x8, 0x40 and 0x1000 of flags_24 mean the same as in
// Kazooie's spawn flags.
constexpr uint32_t kSolid = 0x800;       // flags_24: can be stood on
constexpr uint32_t kBendsAtPoints = 0x8; // flags_24, for some models
constexpr uint32_t kReferencePoints = 0x40; // flags_24, for reference_point
// flags_24, as in Kazooie: drawn after everything else. For see-through parts, which
// would otherwise hide what is drawn behind them later.
constexpr uint32_t kDrawnLast = 0x20000;
// flags_24, as in Kazooie: for models that reach far from where they stand. Without
// it an object is only drawn and solid near the part of the map its middle is in.
constexpr uint32_t kReachesFar = 0x400;
constexpr uint32_t kNoContact = 0x2;     // flags_3c: passes through others
// As for most of Tooie's, but without two bits. With 0x800 Tooie never calls the
// object's update function. With 0x2000 it is drawn where it goes, but what the
// player and eggs touch stays where it was made (func_800FF62C).
constexpr uint32_t kUsualFlags = 0x80000400; // flags_3c

// Animation flags of Tooie's object records.
constexpr uint16_t kLoop = 0x1;
constexpr uint16_t kOnce = 0x2;
constexpr uint16_t kFrozenAtEnd = 0x84;
constexpr uint16_t kFrozenAtStart = 0x44;
constexpr uint16_t kNoBlend = 0x200; // from the animation before

// Tooie's tables have no entry for this marker, so an object that has it is only
// ever told that the player touched it.
constexpr uint16_t kPlainMarker = 0x380;

// A few vectors on the game's stack. Make it before Game, which puts its own
// room below.
class StackRoom {
public:
    explicit StackRoom(recomp_context* ctx)
        : ctx_(ctx), was_(ctx->r29),
          base_(static_cast<int32_t>(static_cast<uint32_t>(was_) - kSize)) {
        ctx->r29 = base_;
    }
    ~StackRoom() { ctx_->r29 = was_; }
    StackRoom(const StackRoom&) = delete;
    StackRoom& operator=(const StackRoom&) = delete;
    gpr vector(uint32_t index) const { return base_ + 0x10 + index * 0x10; }

private:
    static constexpr uint32_t kSize = 0x50; // called functions use the first 0x10
    recomp_context* ctx_;
    gpr was_;
    gpr base_;
};

using AfterTalk = void (*)(Game& game, uint8_t* rdram, gpr speaker);

// One object, for as long as one of its functions runs. Making another object
// can move them all in memory, so never keep the result of
// actor() across a spawn, say or give: ask for it again.
class Thing {
public:
    Thing(uint8_t* rdram, recomp_context* ctx) : Thing(rdram, ctx, ctx->r4) {}
    Thing(uint8_t* rdram, recomp_context* ctx, gpr actor);

    Game& game() { return game_; }
    gpr actor() const { return actor_; }
    uint8_t* memory() const { return rdram_; }

    // Its own words.
    int32_t word(uint32_t offset) const;
    void set_word(uint32_t offset, int32_t value);
    float number(uint32_t offset) const;
    void set_number(uint32_t offset, float value);
    // The memory asked for with ActorDef::local_size. 0 if there is none.
    gpr local();

    // Kazooie's frames since the last one, which it counts at 30 a second.
    float frames();

    Vec position() const;
    void set_position(const Vec& to);
    float yaw() const;
    void set_yaw(float yaw);
    void turn_towards(float yaw, float degrees_a_frame);
    void set_scale(float scale);
    float scale() const;
    void set_solid(bool solid);
    // Changes how it and the player affect each other: see ActorDef::marker.
    void set_marker_kind(uint16_t kind);
    // Enemies lose a little health with every hit. This puts it back, for the
    // ones that count hits themselves.
    void restore_health();

    uint32_t state() const;
    // A point of the model that moves with it, as last drawn. The object needs
    // kReferencePoints. False if it has not been drawn yet.
    bool reference_point(uint32_t index, Vec& where);

    // Starts the animation of that state from where the record says, or from
    // `at` (0 to 1), forwards or backwards.
    void set_state(uint32_t state);
    void set_state(uint32_t state, float at, bool forwards = true);
    bool animation_at(float at); // passing this point in this frame
    bool animation_done(); // for one that plays once
    float animation_time();
    void set_animation_seconds(float seconds);
    bool plays_forwards();
    void play_forwards(bool forwards);

    int32_t player(); // the one being played
    Vec player_position();
    bool player_within(float radius);
    float yaw_to_player();
    // In the middle of a beak buster, or of Tooie's bill drill unless this object
    // ignores it (drill_rules.hpp).
    bool player_busts();
    bool drill_ignored() const;
    // Call this in every update, with a word of the object's own. Then kStoodOn
    // is a beak buster's landing if buster_landed says so.
    void watch_for_buster(uint32_t word);
    bool buster_landed(uint32_t word) const;
    // The moment it lands, while kStoodOn only comes once it is over. Call this
    // in every update, with two more words of the object's own.
    bool buster_lands(uint32_t height_word, uint32_t falling_word);
    // The same, but only on this: within `reach` of its middle and at least `above`
    // over where it stands, so not on the ground beside it.
    bool buster_strikes(uint32_t height_word, uint32_t falling_word, float reach,
                        float above);
    Attack player_attack(); // as it counts against this object

    // Where a line first meets the map, if it does. Objects are not part of it.
    bool meets_map(const Vec& from, const Vec& to, Vec& where);
    bool find_floor(const Vec& near, Vec& floor);

    // Follows the ground along `yaw`, or stays put and returns false at a wall,
    // a drop, or `limit` from `home`.
    bool walk(float length, float yaw, const Vec& home, float limit);

    // Makes one of Kazooie's objects. 0 if it isn't ported or there is no room.
    gpr spawn(uint32_t kazooie_id, const Vec& position, float yaw = 0.0F);
    // These do nothing if it has been collected already.
    void give_jiggy(uint32_t number, const Vec& position);
    void give_note(int number, const Vec& position);
    void remove();

    // Says something, and then calls `after` with the speaker. False if
    // something else is being said: try again later, unless it doesn't matter.
    // Without any text (one that is not understood) `after` is called at once,
    // so that a puzzle can always be finished.
    bool say(uint32_t text, uint32_t mask, AfterTalk after = nullptr);
    // The same for words that nobody in particular says: the player doesn't turn
    // to this object, and it may be gone before they end.
    bool remark(uint32_t text, uint32_t mask = 0);
    bool someone_talks();
    int32_t text_shown(); // Kazooie's number, or -1

    // Kazooie's own numbers. A sound that goes on until it is stopped isn't played.
    void sound(uint32_t sound, float pitch = 1.0F);
    void music(uint32_t track);

    // Calls `see` with every object that isn't being removed. It must not make or
    // remove any.
    void each_actor(const std::function<void(gpr actor)>& see);
    // Another object, from a marker kept from earlier.
    gpr actor_of(gpr marker);

private:
    int32_t player_movement(); // Tooie's number, or 0
    gpr put(uint32_t slot, const Vec& value); // three floats for a call
    void refresh();

    uint8_t* rdram_;
    recomp_context* ctx_;
    StackRoom stack_;
    Game game_;
    gpr marker_;
    gpr actor_;
};

Vec position_of(uint8_t* rdram, gpr actor);
// As in the layout: kActorBase + Kazooie's number for a ported one.
uint32_t actor_id(uint8_t* rdram, gpr actor);

// Which of several objects of one kind have been used up, by where they stand,
// until the player leaves the world. Kazooie keeps this with the map.
class UsedPlaces {
public:
    // `level_flag` is one that nothing else uses.
    explicit UsedPlaces(uint32_t level_flag) : flag_(level_flag) {}
    bool used(const Vec& place);
    void use(const Vec& place);
    uint32_t count();
    bool last(const Vec& place); // whether this was the latest

private:
    void forget_if_new_visit();
    uint32_t flag_;
    std::vector<Vec> places_;
};

} // namespace tooie::kazooie

#endif
