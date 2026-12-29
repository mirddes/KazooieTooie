#include "lair_game.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

#include "../kazooie_audio.hpp"
#include "../kazooie_import.hpp"
#include "pickup_counters.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kPlayerNumber = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00;
constexpr uint32_t kPlayerIsStable = 0x800F6C5C;
constexpr uint32_t kPushControls = 0x800F4CEC;
constexpr uint32_t kPopControls = 0x800F4CC0;
constexpr uint32_t kPlayers = 0x80135490; // a pointer for each
constexpr uint32_t kPlayerButtons = 0x40;
constexpr uint32_t kSetPlayerVisible = 0x800A3544; // (player record, whether)
constexpr uint32_t kNewlyPressed = 0x800BD030;
constexpr uint32_t kReadStick = 0x800BCF90; // (buttons, two floats)
constexpr uint32_t kShowPart = 0x800DF744;
constexpr uint32_t kFindMeshEffect = 0x8010649C;
constexpr uint32_t kFadeMesh = 0x800EDF2C;
constexpr uint32_t kVectorBegin = 0x800B28C4;
constexpr uint32_t kVectorEnd = 0x800B296C;
constexpr uint32_t kMapMeshEffects = 0x80127EF8;
constexpr uint32_t kTwinkle = 0x80088AA8;
constexpr uint32_t kShowCounter = 0x800D24E8;
// (map, entrance, transition), as Tooie's own doors ask for it. Not 0x800A791C:
// that starts the game again, which forgets everything not yet saved.
constexpr uint32_t kGoToMap = 0x800A7990;
constexpr uint32_t kPlayerIndex = 0x801354DF; // u8
constexpr uint32_t kPlayerPositionPointer = 0xE4;
constexpr uint32_t kTintMesh = 0x800EDD68;
constexpr uint32_t kMoveMesh = 0x800EDC10; // (effect, from, to, seconds, times)

// Each bit allows the player something; 0x40 is moving and pressing buttons.
constexpr uint32_t kAllButControls = 0x3F;

constexpr uint32_t kMeshEffectSize = 0xA8;
constexpr uint8_t kColourEffect = 2;
constexpr uint8_t kWaterEffect = 3;

constexpr float kSoundNear = 1000.0F;
constexpr float kSoundFar = 4000.0F;
constexpr uint32_t kFullVolume = 0x7FFF;

bool g_kazooie_sounds = false;

gpr guest(uint32_t address) { return static_cast<int32_t>(address); }

gpr player_number(Game& game) {
    game.call(kPlayerNumber);
    return game.result();
}

} // namespace

float distance(const Vector& a, const Vector& b) {
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vector turn(const Vector& point, float yaw) {
    const float sine = std::sin(yaw * kDegrees);
    const float cosine = std::cos(yaw * kDegrees);
    return {point.x * cosine + point.z * sine, point.y,
            point.z * cosine - point.x * sine};
}

uint32_t lair_layout_number(uint8_t* rdram, gpr actor) {
    return MEM_HU(actor::kLayoutRadius, actor) >> 7;
}

Vector position(uint8_t* rdram, gpr actor) {
    const gpr at = actor + actor::kPosition;
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

void set_position(uint8_t* rdram, gpr actor, const Vector& to) {
    const gpr at = actor + actor::kPosition;
    write_float(rdram, at, to.x);
    write_float(rdram, at + 4, to.y);
    write_float(rdram, at + 8, to.z);
}

float yaw(uint8_t* rdram, gpr actor) {
    return read_float(rdram, actor + actor::kYaw);
}

void set_yaw(uint8_t* rdram, gpr actor, float degrees) {
    write_float(rdram, actor + actor::kYaw, degrees);
    write_float(rdram, actor + actor::kYawTarget, degrees);
}

float scale(uint8_t* rdram, gpr actor) {
    return read_float(rdram, actor + actor::kScale);
}

void set_opacity(uint8_t* rdram, gpr actor, float opacity) {
    MEM_B(actor::kOpacity, actor) =
        static_cast<int8_t>(std::clamp(opacity, 0.0F, 255.0F));
}

bool is_drawn(uint8_t* rdram, gpr actor) {
    return (MEM_W(0x7C, actor) & 0x1000) != 0;
}

Vector player_position(Game& game, uint8_t* rdram) {
    const gpr player = player_number(game);
    const gpr at = game.vector();
    game.call(kPlayerPosition, player, at);
    return {read_float(rdram, at), read_float(rdram, at + 4),
            read_float(rdram, at + 8)};
}

void move_player(uint8_t* rdram, const Vector& to) {
    const uint32_t index = MEM_BU(0, guest(kPlayerIndex));
    const gpr player = MEM_W(0, guest(kPlayers + index * 4));
    if (player == 0) return;
    const gpr at = MEM_W(kPlayerPositionPointer, player);
    if (at == 0) return;
    // Where the player is and was in the last two frames. With only the first
    // changed, the game can take them back.
    for (gpr copy = at; copy < at + 3 * 12; copy += 12) {
        write_float(rdram, copy, to.x);
        write_float(rdram, copy + 4, to.y);
        write_float(rdram, copy + 8, to.z);
    }
}

void go_to_map(Game& game, uint8_t map, uint32_t entrance) {
    game.call(kGoToMap, tooie_map(map), entrance, 1);
}

bool player_stands(Game& game) {
    game.call(kPlayerIsStable, player_number(game));
    return game.result() != 0;
}

void hold_player(Game& game) {
    game.call(kPushControls, player_number(game), kAllButControls);
}

void release_player(Game& game) {
    game.call(kPopControls, player_number(game));
}

void show_player(Game& game, uint8_t* rdram, bool shown) {
    const gpr player = MEM_W(0, guest(kPlayers) + player_number(game) * 4);
    if (player != 0) game.call(kSetPlayerVisible, player, shown ? 1 : 0);
}

bool pressed(Game& game, uint8_t* rdram, Button button) {
    const gpr player = MEM_W(0, guest(kPlayers) + player_number(game) * 4);
    if (player == 0) return false;
    const gpr buttons = MEM_W(kPlayerButtons, player);
    if (buttons == 0) return false;
    game.call(kNewlyPressed, MEM_W(0, buttons), static_cast<uint32_t>(button));
    return game.result() != 0;
}

float stick(Game& game, uint8_t* rdram) {
    const gpr player = MEM_W(0, guest(kPlayers) + player_number(game) * 4);
    if (player == 0) return 0.0F;
    const gpr buttons = MEM_W(kPlayerButtons, player);
    if (buttons == 0) return 0.0F;
    const gpr at = game.vector();
    game.call(kReadStick, MEM_W(0, buttons), at);
    return std::hypot(read_float(rdram, at), read_float(rdram, at + 4));
}

void show_only_part(Game& game, uint32_t part, uint32_t count) {
    for (uint32_t i = 1; i <= count; i++) game.call(kShowPart, i, i == part);
}

gpr mesh_effect(Game& game, uint8_t* rdram, gpr actor, uint32_t mesh) {
    if (MEM_H(actor::kMeshEffects, actor) == 0) return 0; // not made yet
    game.call(kFindMeshEffect, actor, mesh);
    return game.result();
}

static gpr map_effect(Game& game, uint8_t* rdram, uint32_t mesh, uint8_t kind) {
    const gpr list = MEM_W(0, guest(kMapMeshEffects));
    if (list == 0) return 0;
    game.call(kVectorEnd, list);
    const gpr end = game.result();
    game.call(kVectorBegin, list);
    for (gpr at = game.result(); at != end; at += kMeshEffectSize) {
        if (MEM_BU(6, at) == kind && MEM_HU(4, at) == mesh) {
            return at + 8;
        }
    }
    return 0;
}

gpr map_mesh_effect(Game& game, uint8_t* rdram, uint32_t mesh) {
    return map_effect(game, rdram, mesh, kColourEffect);
}

gpr map_water(Game& game, uint8_t* rdram, uint32_t mesh) {
    return map_effect(game, rdram, mesh, kWaterEffect);
}

void set_water_height(uint8_t* rdram, gpr water, int32_t height) {
    // It moves from one height to the other in kSeconds, of which kPassed are over.
    // With no time left, idwater takes the second height and adds its waves.
    constexpr uint32_t kFrom = 0x0C; // s16
    constexpr uint32_t kTo = 0x0E;   // s16
    constexpr uint32_t kPassed = 0x14;
    constexpr uint32_t kSeconds = 0x1C;
    MEM_H(kFrom, water) = static_cast<int16_t>(height);
    MEM_H(kTo, water) = static_cast<int16_t>(height);
    write_float(rdram, water + kPassed, 0.0F);
    write_float(rdram, water + kSeconds, 0.0F);
}

void fade_mesh(Game& game, gpr effect, uint32_t from, uint32_t to,
               float seconds) {
    if (effect == 0) return;
    game.call(kFadeMesh, effect, from, to, std::bit_cast<int32_t>(seconds));
}

void tint_mesh(Game& game, uint8_t* rdram, StackRoom& room, gpr effect,
               const Vector& from, const Vector& to, float seconds) {
    if (effect == 0) return;
    const auto put = [&](uint32_t slot, const Vector& colour) {
        const gpr at = room.vector(slot);
        write_float(rdram, at, colour.x);
        write_float(rdram, at + 4, colour.y);
        write_float(rdram, at + 8, colour.z);
        write_float(rdram, at + 12, 1.0F);
        return at;
    };
    game.call(kTintMesh, effect, put(0, from), put(1, to),
              std::bit_cast<int32_t>(seconds));
}

void raise_mesh(Game& game, gpr effect, float height) {
    if (effect == 0) return;
    const gpr bits = std::bit_cast<int32_t>(height);
    game.set_argument(4, std::bit_cast<float>(1)); // once
    game.call(kMoveMesh, effect, bits, bits, 0);
}

void use_kazooie_sounds() { g_kazooie_sounds = true; }

void lair_sound(Game& game, uint32_t sound, float pitch, const Vector& at) {
    if (!g_kazooie_sounds) return;
    game.set_vector(at.x, at.y, at.z);
    play_sound_at(game, kazooie_sound(static_cast<int>(sound)), pitch,
                  kFullVolume, game.vector(), kSoundNear, kSoundFar);
}

void lair_sound_everywhere(Game& game, uint8_t* rdram, uint32_t sound,
                           float pitch) {
    lair_sound(game, sound, pitch, player_position(game, rdram));
}

void twinkle(Game& game, const Vector& at) {
    game.set_vector(at.x, at.y, at.z);
    game.call(kTwinkle, game.vector());
}

void show_counter(Game& game, uint8_t* rdram, uint32_t counter, uint32_t value) {
    borrow_counters(rdram);
    game.call(kShowCounter, counter, value, 0);
}

} // namespace tooie::kazooie
