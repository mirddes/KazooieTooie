#include "game_call.hpp"

#include <cstdio>

#include "tooie_recomp.h"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kKazooieMaps = 0x2900; // kKazooieMapBase in kazooie_import.hpp
constexpr uint32_t kLastKazooieMap = 0x99;
constexpr uint32_t kTooieLair = 0xAD; // becomes the lobby of Kazooie's
constexpr uint32_t kKazooieLobby = 0x69;

constexpr uint32_t kDespawn = 0x800FFAB0;
constexpr uint32_t kMayCollect = 0x800F4B4C;
constexpr uint32_t kSparkle = 0x800888C8;
constexpr uint32_t kPlayMusic = 0x800FC660;
constexpr uint32_t kFrameSeconds = 0x800D8FF8;
constexpr uint32_t kCallLater = 0x800C9E20; // (seconds, function, two arguments)
constexpr uint32_t kRandomRange = 0x800DC178;
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00;
constexpr uint32_t kSoundAt = 0x800C4244;

} // namespace

Game::Game(uint8_t* rdram, recomp_context* ctx)
    : rdram_(rdram), ctx_(ctx), saved_(*ctx) {
    // Room for the arguments a called function may store, then our own vector.
    stack_ = static_cast<int32_t>(static_cast<uint32_t>(ctx->r29) - 0x60);
}

void Game::call(uint32_t address, gpr a0, gpr a1, gpr a2, gpr a3) {
    ctx_->r4 = a0;
    ctx_->r5 = a1;
    ctx_->r6 = a2;
    ctx_->r7 = a3;
    ctx_->r29 = stack_;
    LOOKUP_FUNC(address)(rdram_, ctx_);
}

void Game::set_vector(float x, float y, float z) {
    write_float(rdram_, vector(), x);
    write_float(rdram_, vector() + 4, y);
    write_float(rdram_, vector() + 8, z);
}

bool Game::chance(float odds) { return random(0.0F, 1.0F) < odds; }

float Game::random(float low, float high) {
    ctx_->f12.fl = low;
    ctx_->f14.fl = high;
    call(kRandomRange);
    return ctx_->f0.fl;
}

float Game::seconds() {
    call(kFrameSeconds);
    return ctx_->f0.fl;
}

void Game::call_later(float seconds, uint32_t function, gpr argument) {
    ctx_->f12.fl = seconds;
    // The float takes the place of the first argument.
    call(kCallLater, 0, static_cast<int32_t>(function), argument);
}

void Game::player_position(gpr out) {
    call(kCurrentPlayer);
    call(kPlayerPosition, result(), out);
}

void Game::set_argument(uint32_t index, float value) {
    write_float(rdram_, stack_ + index * 4, value);
}

void remove_actor(Game& game, gpr actor) { game.call(kDespawn, actor); }

bool may_collect(Game& game, uint8_t* rdram, gpr player_marker) {
    game.call(kMayCollect, MEM_HU(0x1A, player_marker) >> 5);
    return game.result() != 0;
}

void show_frame(uint8_t* rdram, gpr actor, uint32_t frame, bool mirrored) {
    const gpr marker = MEM_W(actor::kMarker, actor);
    const gpr prop = MEM_W(0, marker);
    const uint32_t rest = MEM_HU(0xA, prop) & 0x07DF;
    MEM_H(0xA, prop) =
        static_cast<int16_t>(frame << 11 | (mirrored ? 0x20 : 0) | rest);
}

uint32_t current_kazooie_map(uint8_t* rdram) {
    const uint32_t map =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (map == kTooieLair) return kKazooieLobby;
    if (map > kKazooieMaps && map <= kKazooieMaps + kLastKazooieMap) {
        return map - kKazooieMaps;
    }
    return 0;
}

void sparkle(Game& game, gpr position, uint32_t kind) {
    game.call(kSparkle, position, kind);
}

void play_music(Game& game, uint32_t track) { game.call(kPlayMusic, track); }

void play_sound_at(Game& game, uint32_t sound, float pitch, uint32_t volume,
                   gpr position, float near, float far) {
    // The first few, to tell a sound never asked for from one not heard.
    static int logged = 0;
    if (logged < 40) {
        logged++;
        std::fprintf(stderr, "[kazooie] object sound 0x%X, volume %u\n", sound, volume);
    }
    game.set_argument(4, near);
    game.set_argument(5, far);
    game.call(kSoundAt, sound, std::bit_cast<int32_t>(pitch), volume, position);
}

bool player_in_room(uint8_t* rdram) {
    constexpr uint32_t kPlayers = 0x80135490; // a pointer for each
    constexpr uint32_t kMovement = 0x120;
    constexpr uint32_t kState = 4; // walking, swimming and so on; 0 is none
    const gpr player = MEM_W(0, static_cast<gpr>(static_cast<int32_t>(kPlayers)));
    if (player == 0) return false;
    const gpr movement = MEM_W(kMovement, player);
    return movement != 0 && MEM_W(kState, movement) != 0;
}

} // namespace tooie::kazooie
