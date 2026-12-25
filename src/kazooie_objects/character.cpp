#include "character.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kSetState = 0x80101FDC;
constexpr uint32_t kAnimationAt = 0x80101E14;
constexpr uint32_t kYawToPlayer = 0x8010CD28;
constexpr uint32_t kTurnToYaw = 0x80102B2C;
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00;
constexpr uint32_t kCanTalk = 0x800F4B8C; // (player, characters, conditions)
constexpr uint32_t kCanPressToTalk = 0x800F4BB8;
constexpr uint32_t kFaceButtonFrames = 0x80016B30; // (controller, button)
constexpr uint32_t kButtonB = 1;
constexpr uint32_t kKeepPlayerOut = 0x8008FB10; // (position, top, bottom, radius)
constexpr uint32_t kHealth = 0x8008FC00;
constexpr uint32_t kMostHealth = 0x8008FC28;
constexpr uint32_t kAddHealth = 0x8008FB94;

constexpr uint32_t kPlayTune = 0x800FC63C;   // (track, volume)
constexpr uint32_t kFadeTune = 0x800FCAE0;   // (track, volume, milliseconds)
constexpr uint32_t kStopWhenSilent = 0x800FCA90;
constexpr uint32_t kFade = 500;

constexpr uint32_t kAnyCharacter = 0xFFFFFFFF;

gpr bits(float value) { return std::bit_cast<int32_t>(value); }

// Tooie's tune for the same thing, or 0. Tooie's Cheato has a tune of his own.
uint32_t tooie_track(uint32_t kazooie_track) {
    return kazooie_track == 0x79 ? 0x44 : 0;
}

} // namespace

uint32_t layout_number(uint8_t* rdram, gpr actor) {
    return MEM_HU(actor::kRadius, actor) >> 7;
}

uint32_t actor_state(uint8_t* rdram, gpr actor) {
    return MEM_HU(actor::kState, actor) >> 10;
}

void set_actor_state(Game& game, gpr actor, uint32_t state) {
    game.call(kSetState, actor, state);
}

bool animation_at(Game& game, gpr actor, float point) {
    game.call(kAnimationAt, actor, bits(point));
    return game.result() != 0;
}

void turn_to_player(Game& game, uint8_t* rdram, recomp_context* ctx, gpr actor,
                    float degrees) {
    game.call(kYawToPlayer, actor);
    write_float(rdram, actor + actor::kYawTarget, ctx->f0.fl);
    game.call(kTurnToYaw, actor, bits(degrees));
}

Place player_place(Game& game, uint8_t* rdram) {
    game.call(kCurrentPlayer);
    const gpr at = game.vector();
    game.call(kPlayerPosition, game.result(), at);
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

Place actor_place(uint8_t* rdram, gpr actor) {
    const gpr at = actor + actor::kPosition;
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

bool player_can_talk(Game& game) {
    game.call(kCurrentPlayer);
    game.call(kCanTalk, game.result(), kAnyCharacter, 0);
    return game.result() != 0;
}

bool talk_pressed(Game& game) {
    game.call(kFaceButtonFrames, 0, kButtonB);
    if (game.result() != 1) return false;
    game.call(kCurrentPlayer);
    game.call(kCanPressToTalk, game.result(), kAnyCharacter, 0);
    return game.result() != 0;
}

void keep_player_out(Game& game, gpr actor, float top, float bottom,
                     float radius) {
    game.call(kKeepPlayerOut, actor + actor::kPosition, bits(top), bits(bottom),
              bits(radius));
}

int32_t health(Game& game) {
    game.call(kHealth);
    return game.result();
}

int32_t most_health(Game& game) {
    game.call(kMostHealth);
    return game.result();
}

void heal_fully(Game& game) {
    const int32_t missing = most_health(game) - health(game);
    if (missing > 0) game.call(kAddHealth, missing);
}

int32_t opacity(uint8_t* rdram, gpr actor) {
    return MEM_BU(actor::kOpacity, actor);
}

void set_opacity(uint8_t* rdram, gpr actor, int32_t opacity) {
    MEM_B(actor::kOpacity, actor) = static_cast<int8_t>(opacity);
    // None of Tooie's own fades: 3 is a fade to nothing, 7 a frame.
    MEM_B(actor::kFadeMode, actor) = MEM_B(actor::kFadeMode, actor) & ~3;
}

void start_character_tune(Game& game, uint32_t kazooie_track) {
    const uint32_t track = tooie_track(kazooie_track);
    if (track == 0) return;
    game.call(kPlayTune, track, 0);
    game.call(kFadeTune, track, -1, kFade); // -1: the tune's own volume
}

void stop_character_tune(Game& game, uint32_t kazooie_track) {
    const uint32_t track = tooie_track(kazooie_track);
    if (track == 0) return;
    game.call(kFadeTune, track, 0, kFade);
    game.call(kStopWhenSilent, track);
}

void play_jingle(Game& game, uint32_t kazooie_track) {
    const uint32_t track = tooie_track(kazooie_track);
    if (track != 0) play_music(game, track);
}

} // namespace tooie::kazooie
