#include "mumbo.hpp"

#include <bit>
#include <cmath>
#include <numbers>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_forms/forms.hpp"
#include "../kazooie_objects/game_call.hpp"
#include "../kazooie_save.hpp"

// From ch/mumbo.c and mumbosign.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kMumboId = 0x7;
constexpr uint16_t kMumboModel = 0x3C6;
constexpr uint16_t kTalkerMarker = 0x186; // Tooie's Cheato: no reactions

// Kazooie's maps with a Mumbo in them.
constexpr uint32_t kMountainSkull = 0x0E;
constexpr uint32_t kMansionSkull = 0x30;
constexpr uint32_t kSwampSkull = 0x47;
constexpr uint32_t kPeakSkull = 0x48;
constexpr uint32_t kSpringSkull = 0x4A;
constexpr uint32_t kSummerSkull = 0x4B;
constexpr uint32_t kAutumnSkull = 0x4C;
constexpr uint32_t kCrypt = 0x7A;

constexpr uint32_t kFileFlags = 0x1000;
constexpr uint32_t kSessionFlags = 0x1800;
constexpr uint32_t kLevelFlags = 0x1900;
constexpr uint32_t kMetMumbo = kFileFlags + 0x11;
constexpr uint32_t kTransformedBefore = kFileFlags + 0x12;
constexpr uint32_t kPaid = kFileFlags + 0x90; // and the next four
constexpr uint32_t kSeenDinosaurJoke = kFileFlags + 0xBA;
constexpr uint32_t kMistakes = kFileFlags + 0xBB; // two bits
constexpr uint32_t kHadEnoughTokens = kFileFlags + 0xDC;
constexpr uint32_t kTransformedInCrypt = kFileFlags + 0xF7;
constexpr uint32_t kSpokeInSummer = kSessionFlags + 0x11;
constexpr uint32_t kSpokeInAutumn = kSessionFlags + 0x12;
constexpr uint32_t kSaidTooPoor = kLevelFlags + 0x3E;

// Kazooie's texts.
constexpr uint32_t kMeet = 0xD8F; // plus a form's number: what it can do
constexpr uint32_t kFirstMagic = 0xD90;
constexpr uint32_t kSummerText = 0xDA7;
constexpr uint32_t kAutumnText = 0xDA8;
constexpr uint32_t kEnoughTokens = 0xDAA;
constexpr uint32_t kNotEnoughTokens = 0xDAB;
constexpr uint32_t kTooPoor = 0xDAC;
constexpr uint32_t kCryptText = 0xDAD;
constexpr uint32_t kDinosaurStart = 0xDAE;
constexpr uint32_t kDinosaurMistake = 0xDAF; // then one for each mistake
constexpr uint32_t kLastMistake = 0xDB2;
constexpr uint32_t kTalkAsMumbo = 0xE;

constexpr uint32_t kTransformMusic = 0x1D;
constexpr uint32_t kPaidMusic = 0x2B;
constexpr uint32_t kRefusedMusic = 0x2C;
constexpr uint32_t kSnoreIn = 0x5D;
constexpr uint32_t kSnoreOut = 0x5E;
constexpr uint32_t kChant = 0x5F;
constexpr uint32_t kWakeGrunt = 0x41;

constexpr float kDinosaurOdds = 0.01F;
constexpr float kMistakeOdds = 0.05F;
constexpr uint32_t kMostMistakes = 3;
constexpr int32_t kNoticeRadius = 188;
constexpr int32_t kCircleRadius = 60;

// Tooie's functions.
constexpr uint32_t kSetState = 0x80102424;    // (object, state)
constexpr uint32_t kAnimationAt = 0x80101E14; // (object, time as bits)
constexpr uint32_t kSetSeconds = 0x80101CDC;  // (object, seconds as bits)
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00; // (player, out)
constexpr uint32_t kHoldPlayer = 0x800F8300;     // (player, 2, look at)
constexpr uint32_t kReleasePlayer = 0x800F82D4;  // (player, 0)
constexpr uint32_t kPressed = 0x80091A58;        // (player record, button)
constexpr uint32_t kOnGround = 0x8008E078;       // (player record)
constexpr uint32_t kPlayers = 0x80135490;
constexpr uint32_t kShowPart = 0x800DF744; // (part, whether)
constexpr uint32_t kDraw = 0x80101870; // the one that plays animations
constexpr uint32_t kButtonB = 9;
constexpr uint32_t kKeepPlayerOut = 0x8008FB10; // (position, top, bottom, radius)

constexpr uint16_t kLoop = 1;
constexpr uint16_t kOnce = 2;

// Kazooie's numbers for what Mumbo is doing.
enum State : uint32_t {
    Asleep = 1,
    Waking = 2,
    Talking = 3,
    Waiting = 4,
    Casting = 5,
    Reclining = 7,
    Sweeping = 8,
    Turning = 9,
};

// What the object remembers, in the part of its record that is its own.
constexpr uint32_t kForm = 0x1C;   // the form he gives
constexpr uint32_t kMeant = 0x20;  // after a mistake, the one he meant
constexpr uint32_t kCost = 0x24;
constexpr uint32_t kFacts = 0x28;
constexpr uint32_t kTurn = 0x2C;

constexpr uint32_t kEnough = 1;   // enough tokens when the player came in
constexpr uint32_t kJoking = 2;   // the dinosaur that Banjo never becomes
constexpr uint32_t kErred = 4;    // one mistake a visit
constexpr uint32_t kRepeat = 8;   // he has given this form before
constexpr uint32_t kCorrecting = 16;

uint32_t cost_of(Form form) {
    switch (form) {
    case Form::Termite: return 5;
    case Form::Crocodile: return 10;
    case Form::Walrus: return 15;
    case Form::Pumpkin: return 20;
    case Form::Bee: return 25;
    default: return 0;
    }
}

uint32_t paid_flag(Form form) {
    return kPaid + static_cast<uint32_t>(form) -
           static_cast<uint32_t>(Form::Termite);
}

// Kazooie looks for a marker object in the room; there is one for each skull.
Form form_here(uint32_t map) {
    switch (map) {
    case kMansionSkull:
    case kCrypt: return Form::Pumpkin;
    case kSwampSkull: return Form::Crocodile;
    case kPeakSkull: return Form::Walrus;
    case kSpringSkull: return Form::Bee;
    default: return Form::Termite;
    }
}

class Mumbo {
public:
    Mumbo(Game& game, uint8_t* rdram, gpr actor)
        : game_(game), rdram(rdram), actor_(actor),
          map_(current_kazooie_map(rdram)) {}

    void arrive() {
        const Form form = form_here(map_);
        put(kForm, static_cast<uint32_t>(form));
        put(kMeant, 0);
        put(kCost, price(form));
        put(kFacts, save().tokens_held() >= get(kCost) ? kEnough : 0);
        if (map_ == kSummerSkull) set_state(Reclining);
        if (map_ == kAutumnSkull) set_state(Sweeping);
    }

    void update() {
        block_player();
        switch (MEM_HU(0x72, actor_) >> 10) {
        case Asleep: sleep(); break;
        case Waking: wake(); break;
        case Waiting: wait(); break;
        case Casting: cast(); break;
        case Reclining: greet(kSpokeInSummer, kSummerText); break;
        case Sweeping:
            greet(kSpokeInAutumn, kAutumnText);
            sweep();
            break;
        case Turning: turn(); break;
        default: break;
        }
    }

private:
    uint32_t get(uint32_t field) const {
        return static_cast<uint32_t>(MEM_W(field, actor_));
    }
    void put(uint32_t field, uint32_t value) {
        MEM_W(field, actor_) = static_cast<int32_t>(value);
    }
    bool is(uint32_t fact) const { return (get(kFacts) & fact) != 0; }
    void set(uint32_t fact, bool value) {
        put(kFacts, value ? get(kFacts) | fact : get(kFacts) & ~fact);
    }
    Form given() const { return static_cast<Form>(get(kForm)); }

    void set_state(State state) { game_.call(kSetState, actor_, state); }
    bool at(float time) {
        game_.call(kAnimationAt, actor_, std::bit_cast<int32_t>(time));
        return game_.result() != 0;
    }
    void sound(uint32_t kazooie_sound) {
        const auto lookup = form_resources().sound;
        const uint32_t id = lookup == nullptr ? 0 : lookup(kazooie_sound);
        if (id == 0) return;
        play_sound_at(game_, id, 1.0F, 0x7FFF, actor_ + actor::kPosition,
                      1500.0F, 3000.0F);
    }
    void music(uint32_t kazooie_music) {
        play_tune(static_cast<int>(kazooie_music));
    }

    uint32_t player() {
        game_.call(kCurrentPlayer);
        return static_cast<uint32_t>(game_.result());
    }
    gpr player_record() {
        const gpr players = static_cast<int32_t>(kPlayers);
        return MEM_W(player() * 4, players);
    }
    Form player_is() { return static_cast<Form>(player_form(rdram, player())); }
    void hold_player() {
        game_.call(kHoldPlayer, player(), 2, actor_ + actor::kPosition);
    }
    void release_player() { game_.call(kReleasePlayer, player(), 0); }

    bool player_near(int32_t x, int32_t z, int32_t radius) {
        const gpr position = game_.vector();
        game_.call(kPlayerPosition, player(), position);
        const auto dx = x - static_cast<int32_t>(read_float(rdram, position));
        const auto dz = z - static_cast<int32_t>(read_float(rdram, position + 8));
        return dx * dx + dz * dz < radius * radius;
    }

    // Nobody walks through him or his chair, which is a little before him.
    void block_player() {
        const float yaw = read_float(rdram, actor_ + actor::kYaw) *
                          std::numbers::pi_v<float> / 180.0F;
        const gpr at = actor_ + actor::kPosition;
        game_.set_vector(read_float(rdram, at) + 10.0F * std::sin(yaw),
                         read_float(rdram, at + 4),
                         read_float(rdram, at + 8) + 10.0F * std::cos(yaw));
        game_.call(kKeepPlayerOut, game_.vector(), std::bit_cast<int32_t>(220.0F),
                   std::bit_cast<int32_t>(-20.0F), std::bit_cast<int32_t>(110.0F));
    }

    // What the player owes for a form now.
    uint32_t price(Form form) {
        if (map_ == kCrypt || player_is() != Form::Banjo) return 0;
        const uint32_t cost = cost_of(form);
        return cost == 0 || save().flag(paid_flag(form)) ? 0 : cost;
    }
    void take_tokens() {
        const uint32_t cost = get(kCost);
        put(kCost, 0);
        if (cost != 0 && save().spend_tokens(cost)) music(kPaidMusic);
    }

    void say(uint32_t text, uint32_t mask, bool face_him) {
        Conversation talk;
        talk.text = text;
        talk.mask = mask;
        talk.speaker = actor_;
        if (face_him) talk.look_at = actor_ + actor::kPosition;
        talk.on_end = [](Talk& ended, int32_t) {
            Mumbo(ended.game, ended.rdram, ended.speaker).said(ended.text);
        };
        // Never leave him, or the player, waiting for words that don't come.
        if (!start_conversation(game_, rdram, talk)) said(text);
    }

    void said(uint32_t text) {
        if (text >= kDinosaurMistake && text <= kLastMistake) {
            if (text == kDinosaurMistake) {
                set(kJoking, false);
            } else {
                put(kForm, get(kMeant));
                put(kMeant, 0);
                set(kCorrecting, true);
            }
            take_tokens();
            set_state(Casting);
            return;
        }
        switch (text) {
        case kMeet:
            say(is(kEnough) ? kEnoughTokens : kNotEnoughTokens, kTalkAsMumbo,
                true);
            return;
        case kFirstMagic:
            save().set_flag(kTransformedBefore, true);
            say_alone(kMeet + get(kForm), kTalkQueue);
            break;
        case kEnoughTokens:
            save().set_flag(kHadEnoughTokens, true);
            release_player();
            break;
        case kNotEnoughTokens: release_player(); break;
        case kDinosaurStart: set_state(Casting); return;
        default: break;
        }
        set_state(Waiting);
    }

    bool say_alone(uint32_t text, uint32_t mask) {
        Conversation talk;
        talk.text = text;
        talk.mask = mask;
        return start_conversation(game_, rdram, talk);
    }

    void sleep() {
        if (at(0.1F)) sound(kSnoreIn);
        if (at(0.4F)) sound(kSnoreOut);
        const bool near = map_ == kCrypt ? player_near(1107, 0, kNoticeRadius)
                                         : player_near(0, -107, kNoticeRadius);
        if (!near) return;
        set_state(Waking);
        if (!save().flag(kMetMumbo) ||
            (!save().flag(kHadEnoughTokens) && is(kEnough))) {
            hold_player();
        }
    }

    void wake() {
        if (at(0.25F)) sound(kWakeGrunt);
        if (!at(0.999F)) return;
        if (!save().flag(kMetMumbo)) {
            save().set_flag(kMetMumbo, true);
            set_state(Talking);
            say(kMeet, kTalkAsMumbo, true);
        } else if (!save().flag(kHadEnoughTokens) && is(kEnough)) {
            set_state(Talking);
            say(kEnoughTokens, kTalkAsMumbo, true);
        } else {
            set_state(Waiting);
        }
    }

    void wait() {
        const bool in_circle = map_ == kCrypt
                                   ? player_near(0x442, 0, kCircleRadius)
                                   : player_near(0, -90, kCircleRadius);
        if (!in_circle || talking(game_)) return;
        const gpr record = player_record();
        game_.call(kPressed, record, kButtonB);
        if (game_.result() == 0) return;
        game_.call(kOnGround, record);
        if (game_.result() == 0) return;

        const Form form = given();
        // Nothing is taken for a form that could not be given.
        if (player_is() == Form::Banjo && !form_ready(form)) return;
        put(kCost, price(form));
        if (save().tokens_held() < get(kCost)) {
            music(kRefusedMusic);
            if (!save().flag(kSaidTooPoor) && say_alone(kTooPoor, 0)) {
                save().set_flag(kSaidTooPoor, true);
            }
            return;
        }

        hold_player();
        const bool may_joke = player_is() == Form::Banjo && map_ != kCrypt &&
                              map_ != kMountainSkull;
        if (may_joke && !save().flag(kSeenDinosaurJoke) &&
            game_.chance(kDinosaurOdds)) {
            save().set_flag(kSeenDinosaurJoke, true);
            set(kJoking, true);
            set_state(Talking);
            say(kDinosaurStart, 6, false);
            return;
        }
        const uint32_t mistakes = save().flag_bits(kMistakes, 2);
        if (may_joke && !is(kErred) && mistakes < kMostMistakes &&
            game_.chance(kMistakeOdds)) {
            set(kErred, true);
            put(kMeant, get(kForm));
            put(kForm, static_cast<uint32_t>(Form::WashingMachine));
            save().set_flag_bits(kMistakes, mistakes + 1, 2);
        } else {
            take_tokens();
        }
        set_state(Casting);
    }

    void transform() {
        const Form now = player_is();
        const bool back = is(kJoking) ||
                          (get(kMeant) == 0 && !is(kCorrecting) &&
                           now != Form::Banjo && now != Form::WashingMachine);
        const Form next = back ? Form::Banjo : given();
        if (!transform_player(game_, rdram, player(), next) || back) return;
        set(kCorrecting, false);
        if (next == Form::WashingMachine) return;
        set(kRepeat, save().flag(paid_flag(next)));
        save().set_flag(paid_flag(next), true);
    }

    void cast() {
        if (at(0.01F)) {
            music(kTransformMusic);
            transform();
        }
        if (at(0.35F)) sound(kChant);
        if (at(0.56F)) stop_sound(kChant); // it would go on for ever
        if (!at(0.999F)) return;
        stop_sound(kChant);
        stop_tune(kTransformMusic);
        const bool joking = is(kJoking);
        if (!joking) release_player();
        if (player_is() != Form::Banjo) {
            set_state(Talking);
            explain();
        } else if (joking) {
            set_state(Talking);
            say(kDinosaurMistake, 6, false);
        } else {
            set_state(Waiting);
        }
    }

    // What he says once the player has changed.
    void explain() {
        if (get(kMeant) != 0) {
            say(kDinosaurMistake + save().flag_bits(kMistakes, 2), kTalkAsMumbo,
                true);
        } else if (!save().flag(kTransformedBefore)) {
            say(kFirstMagic, kTalkAsMumbo, true);
        } else if (!is(kRepeat)) {
            say(kMeet + get(kForm), 6, true);
        } else if (map_ == kCrypt && given() == Form::Pumpkin &&
                   !save().flag(kTransformedInCrypt)) {
            save().set_flag(kTransformedInCrypt, true);
            say(kCryptText, 6, true);
        } else {
            set_state(Waiting);
        }
    }

    // In summer and autumn he only talks.
    void greet(uint32_t spoke, uint32_t text) {
        if (save().flag(spoke) || !player_near(0, -107, kNoticeRadius)) return;
        if (say_alone(text, 7)) save().set_flag(spoke, true);
    }

    void sweep() {
        if (!at(0.99F)) return;
        if (game_.chance(0.4F)) {
            const float turn = game_.random(-0.953F, 0.953F);
            write_float(rdram, actor_ + kTurn,
                        turn + (turn >= 0.0F ? 0.476F : -0.476F));
            set_state(Turning);
        } else if (game_.chance(0.4F)) {
            const float seconds = game_.random(0.6F, 1.8F);
            game_.call(kSetSeconds, actor_, std::bit_cast<int32_t>(seconds));
        }
    }

    void turn() {
        const float yaw = read_float(rdram, actor_ + actor::kYaw) +
                          read_float(rdram, actor_ + kTurn);
        write_float(rdram, actor_ + actor::kYaw, yaw);
        write_float(rdram, actor_ + actor::kYawTarget, yaw);
        if (at(0.99F)) set_state(Sweeping);
    }

    Game& game_;
    uint8_t* rdram; // the name that MEM_W and the like expect
    gpr actor_;
    uint32_t map_;
};

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    Mumbo(game, rdram, actor).arrive();
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    Mumbo(game, rdram, actor).update();
}

// He holds something else in summer and in autumn.
void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4, second = ctx->r5, third = ctx->r6, last = ctx->r7;
    const uint32_t map = current_kazooie_map(rdram);
    const bool summer = map == kSummerSkull, autumn = map == kAutumnSkull;
    Game game(rdram, ctx);
    game.call(kShowPart, 4, !summer && !autumn);
    game.call(kShowPart, 5, summer);
    game.call(kShowPart, 6, !summer && !autumn);
    game.call(kShowPart, 7, summer);
    game.call(kShowPart, 8, autumn);
    game.call(kShowPart, 9, 0);
    game.call(kDraw, actor, second, third, last);
}

uint16_t asset(uint32_t kazooie_asset) {
    const auto lookup = form_resources().asset;
    return static_cast<uint16_t>(lookup == nullptr ? 0 : lookup(kazooie_asset));
}

struct Sign {
    uint16_t id;
    uint16_t model;
    Form form;
};
constexpr Sign kSigns[] = {
    {0x368, 0x301, Form::Termite}, {0x369, 0x304, Form::Pumpkin},
    {0x36A, 0x303, Form::Walrus},  {0x36B, 0x302, Form::Crocodile},
    {0x36C, 0x305, Form::Bee},
};

// Gone as soon as the form is paid for.
template <size_t number>
void update_sign(uint8_t* rdram, recomp_context* ctx) {
    if (!save().flag(paid_flag(kSigns[number].form))) return;
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    remove_actor(game, actor);
}

template <size_t number>
void register_sign() {
    ActorDef def;
    def.kazooie_id = kSigns[number].id;
    def.marker = kTalkerMarker;
    def.model = asset(kSigns[number].model);
    def.start_state = 0;
    def.gone_if_flag = static_cast<uint16_t>(paid_flag(kSigns[number].form));
    def.update = update_sign<number>;
    def.draw = kDraw;
    register_actor(def);
}

} // namespace

void register_mumbo() {
    ActorDef def;
    def.kazooie_id = kMumboId;
    def.marker = kTalkerMarker;
    def.model = asset(kMumboModel);
    def.animations = {
        {},
        {2.6F, asset(0x6A), kLoop},   // asleep
        {1.33F, asset(0x6B), kOnce},  // waking
        {6.67F, asset(0x6C), kLoop},  // talking
        {6.67F, asset(0x6C), kLoop},  // waiting
        {7.5F, asset(0x6D), kOnce},   // casting
        {0.67F, asset(0x6E), kLoop},
        {8.0F, asset(0x16E), kLoop},  // reclining
        {2.0F, asset(0x17F), kLoop},  // sweeping
        {0.7F, asset(0x180), kLoop},  // turning
    };
    def.init = init;
    def.update = update;
    def.draw = draw;
    register_actor(def);

    register_sign<0>();
    register_sign<1>();
    register_sign<2>();
    register_sign<3>();
    register_sign<4>();
}

} // namespace tooie::kazooie
