#include <array>
#include <cmath>
#include <cstdio>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "character.hpp"
#include "lair_characters.hpp"
#include "tooie_kazooie.h"

// Kazooie's Cheato, who gives a code in each of his three hiding places. From
// lair/ch/cheato.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

constexpr uint16_t kFirstCheatoId = 0x1D5;
constexpr uint32_t kCheatos = 3;
constexpr uint16_t kMarker = 0x186; // Tooie's Cheato
constexpr uint16_t kModel = 0x54F;

constexpr uint32_t kCodeTexts = 0xFA5;     // by how many he has given before
constexpr uint32_t kReminderTexts = 0xF83; // one for each place
constexpr uint32_t kMask = 0xE;
constexpr uint32_t kGivenFlags = kProgressFlags + 0xAD;
constexpr uint32_t kInParade = kVolatileFlags + 0x1F;

constexpr uint32_t kTune = 0x79;
constexpr uint32_t kCodeJingle = 0x2B;
constexpr float kTuneDistance = 1750.0F;
constexpr float kTalkDistance = 400.0F;

constexpr uint32_t kChoosePart = 0x800DF744; // (part, which)
constexpr uint32_t kDraw = 0x80101870;

// His own part of the object record.
constexpr uint32_t kPlace = actor::kOwn; // 0 to 2
constexpr uint32_t kTunePlaying = actor::kOwn + 4;
constexpr uint32_t kSpoken = actor::kOwn + 8; // since the player came near

uint32_t place_of(uint8_t* rdram, gpr actor) {
    return static_cast<uint32_t>(MEM_W(kPlace, actor));
}

uint32_t codes_given() {
    uint32_t given = 0;
    for (uint32_t i = 0; i < kCheatos; i++) given += save().flag(kGivenFlags + i);
    return given;
}

void on_end(Talk& talk, int32_t) {
    if (talk.speaker == 0) return;
    const uint32_t flag = kGivenFlags + place_of(talk.rdram, talk.speaker);
    if (save().flag(flag)) return;
    save().set_flag(flag, true);
    play_jingle(talk.game, kCodeJingle);
}

// The text says which code it is; each place has its own.
int32_t on_gap(Talk& talk, int32_t) {
    if (talk.speaker == 0) return 0;
    return static_cast<int32_t>(place_of(talk.rdram, talk.speaker));
}

void speak(Game& game, uint8_t* rdram, gpr actor) {
    const uint32_t place = place_of(rdram, actor);
    Conversation talk;
    talk.text = save().flag(kGivenFlags + place) ? kReminderTexts + place
                                                 : kCodeTexts + codes_given();
    talk.mask = kMask;
    talk.speaker = actor;
    talk.look_at = actor + actor::kPosition;
    talk.on_end = on_end;
    talk.on_gap = on_gap;
    start_conversation(game, rdram, talk);
}

template <uint32_t place>
void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    MEM_W(kPlace, actor) = place;
    MEM_W(kTunePlaying, actor) = 0;
    MEM_W(kSpoken, actor) = 0;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const Place player = player_place(game, rdram);
    const Place here = actor_place(rdram, actor);
    const float distance = std::hypot(player.x - here.x, player.y - here.y,
                                      player.z - here.z);

    const bool heard = distance < kTuneDistance && !save().flag(kInParade);
    if (heard != (MEM_W(kTunePlaying, actor) != 0)) {
        if (heard) {
            start_character_tune(game, kTune);
        } else {
            stop_character_tune(game, kTune);
        }
        MEM_W(kTunePlaying, actor) = heard;
    }

    // He speaks first until he has given his code, then only when asked.
    bool wanted = distance < kTalkDistance;
    if (wanted && save().flag(kGivenFlags + place_of(rdram, actor))) {
        wanted = talk_pressed(game);
    }
    if (wanted && MEM_W(kSpoken, actor) == 0) speak(game, rdram, actor);
    MEM_W(kSpoken, actor) = wanted;
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr a0 = ctx->r4;
    const gpr a1 = ctx->r5;
    const gpr a2 = ctx->r6;
    const gpr a3 = ctx->r7;
    Game game(rdram, ctx);
    game.call(kChoosePart, 3, 1);
    game.call(kChoosePart, 4, 1);
    game.call(kDraw, a0, a1, a2, a3);
}

} // namespace

void register_lair_cheato() {
    static constexpr std::array<recomp_func_t*, kCheatos> kInits = {
        init<0>, init<1>, init<2>};
    for (uint32_t place = 0; place < kCheatos; place++) {
        ActorDef def;
        def.kazooie_id = static_cast<uint16_t>(kFirstCheatoId + place);
        def.marker = kMarker;
        def.model = tooie_asset(kModel);
        def.animations = {{}, {0.8F, tooie_asset(0x272)}};
        def.init = kInits[place];
        def.update = update;
        def.draw = draw;
        def.draw_distance = 2500;
        def.shadow_scale = 1.2F;
        def.flags_24 = 0x1A0; // as in lair/lairspawnqueue.c
        register_actor(def);
    }
}

// Tooie's own Cheato, who stands in the lobby, shows the number of pages for as
// long as he is there. In Tooie his chamber is small. Here it showed across the
// whole lobby, so it needs the player within three times his distance from
// the walls, which is 358.
bool far_from_cheato(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kCurrentMap = 0x80132DC2;
    constexpr float kPagesShownWithin = 3 * 358.0F;
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (kazooie_map(map) == 0) return false;
    const gpr actor = ctx->r16;
    Game game(rdram, ctx);
    const Place player = player_place(game, rdram);
    const Place here = actor_place(rdram, actor);
    const float distance = std::hypot(player.x - here.x, player.y - here.y,
                                      player.z - here.z);
    const bool far = distance > kPagesShownWithin;
    static bool was_far = true;
    if (far != was_far) {
        std::fprintf(stderr, "[kazooie] Cheato's page count %s, player %.0f away\n",
                     far ? "hidden" : "shown", distance);
        was_far = far;
    }
    return far;
}

} // namespace tooie::kazooie

extern "C" int tooie_kz_far_from_cheato(uint8_t* rdram, recomp_context* ctx) {
    return tooie::kazooie::far_from_cheato(rdram, ctx);
}
