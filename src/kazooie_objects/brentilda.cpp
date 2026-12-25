#include <algorithm>
#include <cmath>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "character.hpp"
#include "lair_characters.hpp"

// Brentilda, who heals the player and tells three facts about Grunty at each of
// her ten places. From lair/ch/brentilda.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kBrentildaId = 0x348;
constexpr uint16_t kMarker = 0x186; // Tooie's Cheato, who also only talks
constexpr uint16_t kModel = 0x539;
constexpr uint32_t kWand = 0x1F; // the reference point at its tip

constexpr uint32_t kMeetText = 0x10A1;
constexpr uint32_t kHealText = 0x10A2;
constexpr uint32_t kFarewellText = 0xD38;
constexpr uint32_t kFactTexts = 0x1080; // + 3 for each of her places, from 1
constexpr uint32_t kFacts = 3;

constexpr uint32_t kMetFlag = kProgressFlags + 0x96;
constexpr uint32_t kHealedFlags = kProgressFlags + 0xE9; // one for each place
constexpr uint32_t kAnswerFlags = kVolatileFlags + 0x20; // + 6 for each place
constexpr uint32_t kInParade = kVolatileFlags + 0x1F;

constexpr uint32_t kTune = 0x7A;
constexpr uint32_t kAppearJingle = 0x81;
constexpr uint32_t kFadeJingle = 0x8B;

constexpr int32_t kFaint = 0x40;
constexpr int32_t kSolid = 0xFF;
constexpr int32_t kFadeStep = 0xC;
constexpr float kFadeDistance = 500.0F;
constexpr float kTuneDistance = 600.0F;
constexpr float kTalkDistance = 300.0F;
constexpr float kFarAway = 2000.0F;

constexpr uint32_t kReferencePoint = 0x800DBEFC; // (table, number, out)
constexpr uint32_t kTwinkle = 0x80088AA8;
constexpr uint32_t kReferenceTable = 4; // in the marker
constexpr uint32_t kDrawnFlags = 0x7C;  // in the actor
constexpr int32_t kHasPoints = 0x1000;

enum State : uint32_t { kListening = 1, kTalking, kTalkingOn };

// Her own part of the object record.
constexpr uint32_t kFact = actor::kOwn;            // the last one told
constexpr uint32_t kFlags = actor::kOwn + 4;       // the four below
constexpr uint32_t kFrames = actor::kOwn + 8;
constexpr int32_t kAppeared = 1;
constexpr int32_t kFaded = 2;
constexpr int32_t kTunePlaying = 4;

uint32_t fact_of(uint8_t* rdram, gpr actor) {
    return static_cast<uint32_t>(MEM_W(kFact, actor));
}

void say(Talk& talk, uint32_t text, uint32_t mask);

void on_end(Talk& talk, int32_t) {
    if (talk.speaker == 0) return;
    const uint32_t place = layout_number(talk.rdram, talk.speaker);
    if (talk.text != kFactTexts + place * kFacts + kFacts - 1) {
        set_actor_state(talk.game, talk.speaker, kListening);
        return;
    }
    const uint32_t healed = kHealedFlags + place - 1;
    if (!save().flag(healed) && health(talk.game) < most_health(talk.game)) {
        say(talk, kHealText, 0xF);
    } else {
        say(talk, kFarewellText, 0xC);
    }
}

void on_trigger(Talk& talk, int32_t) {
    if (talk.text != kHealText) return;
    heal_fully(talk.game);
    if (talk.speaker == 0) return;
    save().set_flag(kHealedFlags + layout_number(talk.rdram, talk.speaker) - 1,
                    true);
}

// Which of a fact's three endings is the true one.
int32_t on_gap(Talk& talk, int32_t) {
    if (talk.speaker == 0) return 0;
    const uint32_t place = layout_number(talk.rdram, talk.speaker);
    const uint32_t fact = fact_of(talk.rdram, talk.speaker);
    return static_cast<int32_t>(
        save().flag_bits(kAnswerFlags + place * 6 + fact * 2, 2));
}

bool start(Game& game, uint8_t* rdram, gpr actor, uint32_t text, uint32_t mask) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    talk.speaker = actor;
    talk.look_at = actor + actor::kPosition;
    talk.on_end = on_end;
    talk.on_trigger = on_trigger;
    talk.on_gap = on_gap;
    return start_conversation(game, rdram, talk);
}

void say(Talk& talk, uint32_t text, uint32_t mask) {
    if (!start(talk.game, talk.rdram, talk.speaker, text, mask)) {
        set_actor_state(talk.game, talk.speaker, kListening);
    }
}

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    settle_quiz_answers();
    MEM_W(kFact, actor) = kFacts - 1;
    MEM_W(kFlags, actor) = 0;
    MEM_W(kFrames, actor) = 0;
    set_opacity(rdram, actor, kFaint);
}

// How far the player is, or a long way if they are on another floor.
float player_distance(Game& game, uint8_t* rdram, gpr actor) {
    const Place player = player_place(game, rdram);
    const Place here = actor_place(rdram, actor);
    const float up = player.y - here.y;
    if (up <= -100.0F || up >= 350.0F) return kFarAway;
    return std::hypot(player.x - here.x, player.z - here.z);
}

void sparkle_at_wand(Game& game, uint8_t* rdram, gpr actor) {
    // Tooie's own objects ask this first: without it she was not drawn and the
    // table is not hers any more.
    if (!(MEM_W(kDrawnFlags, actor) & kHasPoints)) return;
    // One read at a time: MEM_W gives 32 bits, and a guest address needs 64.
    const gpr marker = MEM_W(actor::kMarker, actor);
    const gpr table = MEM_W(kReferenceTable, marker);
    game.call(kReferencePoint, table, kWand, game.vector());
    game.call(kTwinkle, game.vector());
}

// She is faint until the player comes near.
void fade(Game& game, uint8_t* rdram, gpr actor, float distance) {
    const int32_t now = opacity(rdram, actor);
    int32_t flags = MEM_W(kFlags, actor);
    if (distance < kFadeDistance && now < kSolid) {
        set_opacity(rdram, actor, std::min(now + kFadeStep, kSolid));
        if (!(flags & kAppeared)) play_jingle(game, kAppearJingle);
        flags = (flags | kAppeared) & ~kFaded;
    } else if (distance > kFadeDistance && now > kFaint) {
        set_opacity(rdram, actor, std::max(now - kFadeStep, kFaint));
        if (!(flags & kFaded)) play_jingle(game, kFadeJingle);
        flags = (flags | kFaded) & ~kAppeared;
    }
    if (!save().flag(kInParade)) {
        if (distance < kTuneDistance && !(flags & kTunePlaying)) {
            start_character_tune(game, kTune);
            flags |= kTunePlaying;
        } else if (distance > kTuneDistance && (flags & kTunePlaying)) {
            stop_character_tune(game, kTune);
            flags &= ~kTunePlaying;
        }
    }
    MEM_W(kFlags, actor) = flags;
}

void listen(Game& game, uint8_t* rdram, gpr actor, float distance) {
    if (distance >= kTalkDistance || talking(game) || !player_can_talk(game)) {
        return;
    }
    if (!save().flag(kMetFlag)) {
        if (!start(game, rdram, actor, kMeetText, 0xA)) return;
        save().set_flag(kMetFlag, true);
        set_actor_state(game, actor, kTalking);
        return;
    }
    if (!talk_pressed(game)) return;
    const uint32_t before = fact_of(rdram, actor);
    const uint32_t fact = (before + 1) % kFacts;
    MEM_W(kFact, actor) = static_cast<int32_t>(fact); // on_gap needs it
    const uint32_t text =
        kFactTexts + layout_number(rdram, actor) * kFacts + fact;
    if (start(game, rdram, actor, text, 0xB)) {
        set_actor_state(game, actor, kTalking);
    } else {
        MEM_W(kFact, actor) = static_cast<int32_t>(before);
    }
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    keep_player_out(game, actor, 280.0F, -40.0F, 160.0F);
    turn_to_player(game, rdram, ctx, actor, 3.0F);
    const float distance = player_distance(game, rdram, actor);
    const int32_t frames = MEM_W(kFrames, actor);
    MEM_W(kFrames, actor) = frames + 1;
    if (distance < kFadeDistance && (frames & 1)) {
        sparkle_at_wand(game, rdram, actor);
    }
    switch (actor_state(rdram, actor)) {
    case kListening:
        fade(game, rdram, actor, distance);
        listen(game, rdram, actor, distance);
        break;
    case kTalking:
        if (animation_at(game, actor, 0.999F)) {
            set_actor_state(game, actor, kTalkingOn);
        }
        break;
    case kTalkingOn:
        if (animation_at(game, actor, 0.999F)) {
            set_actor_state(game, actor, kTalking);
        }
        break;
    default: break;
    }
}

} // namespace

void register_brentilda() {
    ActorDef def;
    def.kazooie_id = kBrentildaId;
    def.marker = kMarker;
    def.model = tooie_asset(kModel);
    def.animations = {{},
                      {4.0F, tooie_asset(0x26B)},
                      {4.0F, tooie_asset(0x26C)},
                      {4.0F, tooie_asset(0x26B)}};
    def.init = init;
    def.update = update;
    def.draw = 0x80101870U; // Tooie's, with opacity
    def.draw_distance = 2000;
    def.shadow_scale = 2.0F;
    def.flags_24 = 0x140; // as in lair/lairspawnqueue.c
    register_actor(def);
}

} // namespace tooie::kazooie
