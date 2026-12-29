#include "kazooie_audio.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "kazooie_import.hpp"
#include "kazooie_synth.hpp"
#include "recomp.h"
#include "scene_skip.hpp"
#include "tooie_kazooie_audio.h"

// The tables and rules for room music are from the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0-1.0): code_9B650.c, code_11AC0.c,
// code_CE60.c and musicplayer.c.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kFirstSong = 0x1516; // asset of track 0
constexpr int kTracks = 0xAD;
constexpr int kSounds = 0x430;
constexpr float kFrame = 1.0f / 30.0f; // Kazooie's fades are set per frame

// Tooie (US 1.0).
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kPlayers = 0x80135490;
constexpr uint32_t kPlayerIndex = 0x801354DF;
constexpr uint32_t kPlayerPosition = 0xE4;
constexpr uint32_t kSoundSlots = 0x80128B10; // 16 of {sound, reserved}
constexpr uint32_t kSoundSlotCount = 16;

// What a sound slot holds while it plays one of Kazooie's sounds. Tooie's own
// are pointers, which start with 0x80.
constexpr uint32_t kToken = 0x4B000000;
constexpr uint32_t kTokenMask = 0x00FFFFFF;

struct RoomMusic {
    int16_t map;
    int16_t track;
    int16_t second; // a tune that takes over in part of the map
    bool carries_on; // does not start again if it is already playing
};

constexpr RoomMusic kRooms[] = {
    {0x01, 0x10, 0x56, false}, {0x02, 0x02, -1, true},
    {0x05, 0x05, -1, true}, {0x06, 0x13, -1, false},
    {0x07, 0x05, 0x11, true}, {0x8F, 0x84, -1, true},
    {0x0A, 0x28, -1, false}, {0x0B, 0x1C, 0x07, false},
    {0x0C, 0x1B, -1, false}, {0x0D, 0x06, -1, false},
    {0x0E, 0x41, -1, false}, {0x10, 0x47, -1, false},
    {0x11, 0x47, -1, false}, {0x12, 0x20, -1, false},
    {0x92, 0x83, -1, false}, {0x13, 0x24, -1, false},
    {0x14, 0x24, -1, false}, {0x15, 0x24, -1, false},
    {0x16, 0x24, -1, false}, {0x1A, 0x24, -1, false},
    {0x1B, 0x0F, 0x22, true}, {0x1C, 0x23, -1, false},
    {0x1D, 0x21, 0x86, false}, {0x1E, 0x0E, -1, true},
    {0x1F, 0x0E, -1, true}, {0x20, 0xAA, -1, true},
    {0x21, 0x1F, -1, true}, {0x22, 0x1F, -1, true},
    {0x23, 0x1F, -1, true}, {0x24, 0x6A, -1, false},
    {0x25, 0x0F, -1, true}, {0x26, 0x21, -1, false},
    {0x27, 0x03, -1, false}, {0x7F, 0x6B, 0x85, false},
    {0x28, 0x21, -1, false}, {0x29, 0x21, -1, false},
    {0x2A, 0x21, -1, false}, {0x2B, 0x23, -1, false},
    {0x2C, 0x21, -1, false}, {0x2D, 0x21, -1, false},
    {0x2E, 0x21, -1, false}, {0x2F, 0x0F, -1, true},
    {0x30, 0x41, -1, false}, {0x31, 0x33, -1, true},
    {0x8B, 0x33, -1, true}, {0x34, 0x35, -1, true},
    {0x35, 0x4A, -1, true}, {0x36, 0x4A, -1, true},
    {0x37, 0x4A, -1, true}, {0x38, 0x4A, -1, true},
    {0x39, 0x4C, -1, true}, {0x3A, 0x4C, -1, true},
    {0x3B, 0x4C, -1, true}, {0x3C, 0x4C, -1, true},
    {0x3D, 0x4C, -1, true}, {0x3E, 0x4A, -1, true},
    {0x3F, 0x4C, -1, true}, {0x40, 0x2F, -1, false},
    {0x41, 0x5A, 0x5B, false}, {0x43, 0x5F, -1, false},
    {0x44, 0x29, -1, false}, {0x45, 0x2E, 0x6D, false},
    {0x46, 0x2A, 0x6D, false}, {0x47, 0x41, -1, false},
    {0x48, 0x41, -1, false}, {0x4A, 0x41, -1, false},
    {0x4B, 0x41, -1, false}, {0x4C, 0x41, -1, false},
    {0x4D, 0x41, -1, false}, {0x53, 0x66, -1, false},
    {0x5A, 0x45, -1, false}, {0x5B, 0x45, -1, false},
    {0x5C, 0x45, -1, false}, {0x5E, 0x44, -1, false},
    {0x5F, 0x44, -1, false}, {0x60, 0x44, -1, false},
    {0x61, 0x44, -1, false}, {0x62, 0x60, -1, false},
    {0x63, 0x44, -1, false}, {0x64, 0x44, -1, false},
    {0x65, 0x46, -1, false}, {0x66, 0x46, -1, false},
    {0x67, 0x46, -1, false}, {0x68, 0x46, -1, false},
    {0x69, 0x1E, -1, false}, {0x6A, 0x50, -1, false},
    {0x6B, 0x51, -1, true}, {0x6C, 0x51, -1, true},
    {0x6D, 0x51, -1, true}, {0x70, 0x52, -1, false},
    {0x71, 0x53, -1, true}, {0x72, 0x53, -1, true},
    {0x6E, 0x54, -1, false}, {0x6F, 0x59, -1, true},
    {0x74, 0x5D, -1, true}, {0x75, 0x5D, -1, true},
    {0x7A, 0x5D, -1, true}, {0x76, 0x5E, -1, true},
    {0x77, 0x5E, -1, true}, {0x78, 0x5E, -1, true},
    {0x79, 0x63, -1, true}, {0x80, 0x63, -1, true},
    {0x93, 0x74, -1, false}, {0x90, 0x01, -1, true},
    {0x7B, 0x6C, -1, true}, {0x7C, 0x6C, -1, true},
    {0x7D, 0x6C, -1, true}, {0x7E, 0x6C, -1, true},
    {0x81, 0x6C, -1, true}, {0x82, 0x80, -1, true},
    {0x83, 0x80, -1, true}, {0x84, 0x80, -1, true},
    {0x85, 0x6C, -1, true}, {0x86, 0x6C, -1, true},
    {0x87, 0x91, -1, true}, {0x88, 0x91, -1, true},
    {0x94, -1, -1, true}, {0x95, 0xAA, -1, true},
    {0x89, 0x6C, -1, true}, {0x8A, 0x6C, -1, true},
    {0x8C, 0x6E, -1, false}, {0x91, 0x6E, -1, false},
    {0x8D, 0x70, -1, false}, {0x8E, 0x71, -1, false},
    {0x96, 0xAA, -1, true}, {0x97, 0xAA, -1, true},
    {0x98, 0xA8, -1, true}, {0x99, 0xA8, -1, true},};

constexpr uint16_t kVolumes[] = {
    15000, 15000, 20000, 20000, 21000, 20000, 15000, 20000, 15000, 15000,
    15000, 15000, 15000, 28000, 32767, 21000, 15000, 24000, 15000, 32767,
    15000, 15000, 15000, 15000, 15000, 15000, 20000, 32767, 15000, 15000,
    23000, 18000, 20000, 18000, 24000, 28000, 20000, 28000, 15000, 15000,
    15000, 20000, 27000, 28000, 32000, 32000, 22000, 30000, 15000, 15000,
    15000, 24000, 15000, 24000, 15000, 15000, 18000, 15000, 15000, 15000,
    15000, 15000, 15000, 15000, 15000, 19000, 25000, 15000, 15000, 15000,
    32000, 25000, 15000, 15000, 15000, 15000, 15000, 15000, 15000, 15000,
    23000, 23000, 23000, 23000, 23000, 15000, 22000, 28000, 28000, 23000,
    15000, 15000, 15000, 23000, 23000, 18000, 26000, 15000, 17000, 23000,
    15000, 25000, 15000, 15000, 15000, 15000, 29000, 15000, 20000, 15000,
    15000, 15000, 25000, 15000, 20000, 15000, 15000, 32000, 32000, 32000,
    15000, 15000, 20000, 25000, 25000, 25000, 30000, 25000, 20000, 25000,
    15000, 20000, 20000, 20000, 20000, 20000, 20000, 32000, 28000, 25000,
    32000, 15000, 15000, 20000, 20000, 20000, 20000, 20000, 20000, 28000,
    20000, 20000, 20000, 15000, 20000, 20000, 20000, 20000, 20000, 20000,
    20000, 20000, 20000, 20000, 20000, 20000, 20000, 20000, 20000, 20000,
    20000, 20000, 20000, 15000, 15000,};
static_assert(std::size(kVolumes) >= kTracks);

struct Tune {
    int track = -1;
    float volume = 0;
    float target = 0;
    float step = 0;
    bool ends_at_zero = false;
};

struct Layers {
    int mask = -1; // -1 leaves the instruments as they are
    float seconds = 3.0f;
};

struct State {
    std::unique_ptr<audio::Synth> synth;
    std::vector<std::vector<uint8_t>> songs;

    uint8_t map = 0;
    float outside = 0.0f; // seconds since it was last one of Kazooie's
    Layers asked; // by the room's own code
    bool started = false;
    double waited = 0.0;
    bool under_water = false;
    bool room_replaced = false;
    float quiet = 1.0f; // multiplies everything
    float quiet_target = 1.0f;
    float quiet_step = 0.0f;

    std::array<Tune, audio::kSongSlots> tunes; // 0 is the room's

    int mask = -1;
    std::array<float, 16> level{};
    float level_step = 0.0f; // each second

    std::chrono::steady_clock::time_point last{};
};

State g;
// The rest of the port calls in from the game's thread, except mix_audio.
std::recursive_mutex g_mutex;
std::atomic<audio::Synth*> g_synth{nullptr};
std::array<std::atomic<bool>, static_cast<size_t>(MusicFact::Count)> g_facts{};
std::atomic<bool> g_under_water{false};

bool fact(MusicFact which) { return g_facts[static_cast<size_t>(which)]; }

bool in_rdram(uint32_t address, uint32_t size) {
    return address >= 0x80000000 && address + size <= 0x80800000 && !(address & 3);
}
gpr at(uint32_t address) { return static_cast<gpr>(static_cast<int32_t>(address)); }
uint32_t word(uint8_t* rdram, uint32_t address) {
    return static_cast<uint32_t>(MEM_W(0, at(address)));
}
float real(uint8_t* rdram, uint32_t address) {
    const uint32_t bits = word(rdram, address);
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

struct Spot {
    int x = 0, y = 0, z = 0;
};

bool player_spot(uint8_t* rdram, Spot& spot) {
    const uint32_t index = MEM_BU(0, at(kPlayerIndex)) & 7;
    const uint32_t player = word(rdram, kPlayers + index * 4);
    if (!in_rdram(player, 0x200)) return false;
    const uint32_t position = word(rdram, player + kPlayerPosition);
    if (!in_rdram(position, 12)) return false;
    const float x = real(rdram, position);
    const float y = real(rdram, position + 4);
    const float z = real(rdram, position + 8);
    if (!(std::fabs(x) < 1e6f && std::fabs(y) < 1e6f && std::fabs(z) < 1e6f)) {
        return false;
    }
    spot = {static_cast<int>(x), static_cast<int>(y), static_cast<int>(z)};
    return true;
}

const RoomMusic* room_music_of(int map) {
    // Rooms whose Stop 'n' Swop egg has been taken change their tune.
    if (map == 0x61 && fact(MusicFact::YellowEggTaken)) {
        static constexpr RoomMusic room{0x61, 0x87, -1, false};
        return &room;
    }
    if (map == 0x3F && fact(MusicFact::RedEggTaken)) {
        static constexpr RoomMusic room{0x3F, 0x84, -1, false};
        return &room;
    }
    if (map == 0x2C && fact(MusicFact::GreenEggTaken)) {
        static constexpr RoomMusic room{0x2C, 0x86, -1, false};
        return &room;
    }
    for (const RoomMusic& room : kRooms) {
        if (room.map == map) return &room;
    }
    return nullptr;
}

int volume_of(int track) { return track >= 0 && track < kTracks ? kVolumes[track] : 0; }

// Falls from `most` to 0 between two values, or the other way with them swapped.
int between(float value, float low, float high, float at_low, float at_high) {
    const float part = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    return static_cast<int>(at_low + part * (at_high - at_low));
}

struct Mix {
    int first = 0;
    int second = 0;
};

// How loud a map's two tunes should be where the player stands.
Mix room_mix(int map, const RoomMusic& room, const Spot& p) {
    Mix mix{volume_of(room.track), volume_of(room.second)};
    const auto distance = [&](float x, float z) { return std::hypot(x - p.x, z - p.z); };
    const auto choose = [&](bool second) { (second ? mix.first : mix.second) = 0; };
    switch (map) {
    case 0x07: { // high up in Treasure Trove Cove there are only seagulls
        const float below = 4700.0f - p.y;
        mix.first = between(below, 0, 900, 0, mix.first);
        mix.second = between(below, 0, 900, mix.second, 0);
        break;
    }
    case 0x0B: {
        const float away = distance(13909, -26);
        mix.first = between(away, 1500, 1800, 0, mix.first);
        mix.second = between(away, 1500, 1800, mix.second, 0);
        break;
    }
    case 0x01: // the bridge to the lair
        choose(p.x > -320 && p.x < 320 && p.y > 1500 && p.y < 2400 && p.z > -6000 &&
               p.z < -389);
        break;
    case 0x1B: choose(fact(MusicFact::MadMonsterMansionIndoors)); break;
    case 0x41: choose(fact(MusicFact::BoggysPresentsDone)); break;
    case 0x1D: choose(fact(MusicFact::CyanEggSeen) && p.x >= 570); break;
    case 0x7F: choose(fact(MusicFact::IceKeySeen) && distance(1561, 2426) < 1690); break;
    case 0x45:
    case 0x46: // Gnawty's house
        choose(p.x > -700 && p.x < 1496 && p.y > -700 && p.y < 1730 && p.z > -978 &&
               p.z < 978);
        break;
    default: break;
    }
    return mix;
}

// Which of a tune's 16 channels play where the player stands.
Layers room_layers(int map, const Spot& p, bool wet) {
    const auto near = [&](int64_t x, int64_t z, int64_t distance) {
        return (x - p.x) * (x - p.x) + (z - p.z) * (z - p.z) < distance * distance;
    };
    const auto water = [&](int under, int over) { return Layers{wet ? under : over}; };
    switch (map) {
    case 0x01: return water(0x9000, 0x6FFF);
    case 0x02:
        if (near(-4450, 4550, 1900) || near(-6007, 6176, 620)) return {0x1CC0};
        if (near(4511, -1888, 2000)) return {0xB0C0};
        if (near(300, -858, 2200)) return {0x513F};
        return water(0x200, 0x103F);
    case 0x05: return water(0x600, 0x7800);
    case 0x07:
        if (wet) return {0x600};
        if (near(-300, 1420, 2150) ||
            (near(-300, 1420, 3100) && p.y < 1300 && !near(-73, 11331, 7180) &&
             !near(1736, 3588, 455) && !near(1380, 3994, 400))) {
            return {0x7800};
        }
        return {0x60FF};
    case 0x0A: return water(0xCE, 0x3C);
    case 0x0B:
        if (wet) return {p.y < 651 ? 0x3E00 : 0x8180, 5.0f};
        return {0x407F};
    case 0x0D:
        if (near(1890, -1346, 1400) || near(-133, 2008, 900) || near(-3629, -535, 1400)) {
            return {0x2F4F, 2.0f};
        }
        return {0x6F4F, 2.0f};
    case 0x12:
        if (wet) return {0x8020};
        return {near(-3990, 5670, 3700) ? 0x797F : 0x67FE};
    case 0x13: case 0x14: case 0x15: case 0x16: case 0x1A: return water(0x3FFE, 0x4FFE);
    case 0x1B: return {0xCFFF + (fact(MusicFact::MadMonsterMansionFlag1) ? 0x2000 : 0)};
    case 0x21: case 0x22: case 0x23: return water(0x3C00, 0x61FF);
    case 0x25: case 0x2F: return water(0x1000, 0xCFFF);
    case 0x27:
        if (wet) return {0x400};
        return {fact(MusicFact::FreezeezyTwinkliesDone) ? 0x4BFF : 0x43FF};
    case 0x31:
        if (p.x >= -4200 && p.x < -3700 && p.z >= -900 && p.z < 900) return {0x51FF};
        return water(0x800, 0x71BF);
    case 0x34: return water(0x800, 0x43FE);
    case 0x35: case 0x36: case 0x37: case 0x38: case 0x3E: return water(0x800, 0xFE);
    case 0x40:
        if (near(0, 0, 2050)) return {0x7, 2.0f};
        if (p.z >= 1450) return {0x407, 2.0f};
        if (p.x < -1449) return {0x707, 2.0f};
        if (p.z < -1449) return {0x1067, 2.0f};
        if (p.x >= 1450) return {0x7007, 2.0f};
        return {};
    case 0x43: return water(0x400, 0x7BBF);
    case 0x45: return water(0x600, 0x7BEF);
    case 0x5E: return {0x41FE};
    case 0x5F: return {0x71FE};
    case 0x60: return {0x7FE};
    case 0x61: return {0xBFE};
    case 0x63: return water(0x1, 0x7FE);
    case 0x64: return water(0x1, 0xBFE);
    case 0x65: return {0x107};
    case 0x66: return {0x1C7};
    case 0x67: return {0xC07};
    case 0x68: return {0x1407};
    case 0x69: return {near(3510, -1630, 1250) ? 0x7C00 : 0x41FF};
    case 0x6A:
        if (p.y >= 696 && near(-1557, -905, 477)) return {0x8E40};
        if (near(1500, -890, 550) || near(1876, -1107, 370)) return {0xF040};
        return {0x81FF};
    case 0x6B:
        if (wet) return {0x8800};
        if (near(4331, 1269, 1840)) return {0x8640};
        if (near(-1318, 1911, 293) || near(-1301, 2168, 234)) return {0xF000};
        return {0x81BF};
    case 0x6C: return {0x81BF};
    case 0x6D: return {0xF000};
    case 0x6E: return {near(0, -6550, 3650) ? 0xFE00 : 0x81FF};
    case 0x6F: return {p.z >= 3701 ? 0xE040 : 0x81BF};
    case 0x70:
        if (wet) return {0x8100};
        return {near(-6614, -467, 1822) ? 0xF047 : 0x8E41};
    case 0x71:
        if (wet) return {0x200};
        return {near(-3854, -346, 770) ? 0x9C00 : 0x81BF};
    case 0x72: return {near(2883, -10520, 6480) ? 0xE040 : 0x9C00};
    case 0x74: return {near(-2633, -31, 515) ? 0xE600 : 0x81FF};
    case 0x75: case 0x7A: return {0xD800};
    case 0x76: return water(0x8200, 0x81BF);
    case 0x77: return water(0x8200, 0xF000);
    case 0x78:
        if (wet) return {0x8200};
        if (p.y >= 346 && near(-2202, 538, 872)) return {0x8C00};
        return {near(-54, 20, 2652) ? 0x81BF : 0xF000};
    case 0x79:
        if ((p.y >= 796 && p.y < 1100 && near(28, 4553, 1073)) ||
            (p.y >= -4 && p.y < 360 && near(135, 4979, 2156))) {
            return {0x81BF};
        }
        return {0x9E00};
    case 0x7F: return water(0x20, 0x1F);
    case 0x80: return {p.z < 1250 ? 0xE040 : 0x9E00};
    case 0x8B: return water(0x800, 0x51FF);
    case 0x8C: return {0x1FF, 0.5f};
    default: return {};
    }
}

int loudness(const Tune& tune) { return static_cast<int>(tune.volume * g.quiet); }

void stop_slot(int slot) {
    g.synth->song_stop(slot);
    g.tunes[slot] = Tune{};
}

void start_slot(int slot, int track, float volume, uint16_t mask = 0xFFFF) {
    Tune& tune = g.tunes[slot];
    tune = Tune{};
    tune.track = track;
    tune.volume = tune.target = volume;
    static const bool logged = std::getenv("KT_SCENE_LOG") != nullptr; // for tests
    if (logged) std::fprintf(stderr, "[song] track 0x%02X starts in slot %d\n", track, slot);
    g.synth->song_start(slot, g.songs[track], loudness(tune), mask);
}

bool valid(int track) {
    return track >= 0 && track < static_cast<int>(g.songs.size()) &&
           !g.songs[track].empty();
}

// Kazooie has four places for tunes on top of the room's music.
int slot_of(int track, bool make) {
    int free_slot = -1;
    for (int slot = 1; slot < audio::kSongSlots - 1; slot++) {
        if (g.tunes[slot].track == track) return slot;
        if (free_slot < 0 && g.tunes[slot].track < 0) free_slot = slot;
    }
    return make ? free_slot : -1;
}

void step_volume(int slot, float dt) {
    Tune& tune = g.tunes[slot];
    if (tune.track < 0) return;
    const float move = tune.step * dt / kFrame;
    if (tune.volume < tune.target) {
        tune.volume = std::min(tune.volume + move, tune.target);
    } else if (tune.volume > tune.target) {
        tune.volume = std::max(tune.volume - move, tune.target);
    }
    if (tune.volume <= 0.0f && tune.target <= 0.0f && tune.ends_at_zero) {
        stop_slot(slot);
        return;
    }
    // The room's music waits at its place while it cannot be heard.
    if (slot == 0) g.synth->song_pause(0, tune.volume <= 0.0f);
    g.synth->song_volume(slot, loudness(tune));
}

void set_layers(const Layers& layers, float dt) {
    if (layers.mask < 0) return;
    if (layers.mask != g.mask) {
        g.mask = layers.mask;
        g.level_step = 127.0f / layers.seconds;
    }
    for (int i = 0; i < 16; i++) {
        const float want = (g.mask >> i) & 1 ? 127.0f : 0.0f;
        float& level = g.level[i];
        if (level == want) continue;
        const float move = g.level_step * dt;
        level = level < want ? std::min(level + move, want) : std::max(level - move, want);
        g.synth->song_channel_level(0, i, level);
    }
}

void start_room_track(int track, int volume, const Layers& layers) {
    g.mask = layers.mask;
    const uint16_t mask = layers.mask < 0 ? 0xFFFF : static_cast<uint16_t>(layers.mask);
    for (int i = 0; i < 16; i++) g.level[i] = (mask >> i) & 1 ? 127.0f : 0.0f;
    start_slot(0, track, static_cast<float>(volume), mask);
}

void enter_room(int map, const RoomMusic& room, const Spot& spot) {
    if (!room.carries_on) {
        for (int slot = 0; slot < audio::kSongSlots; slot++) stop_slot(slot);
    }
    const Mix mix = room_mix(map, room, spot);
    if (!valid(room.track)) {
        stop_slot(0);
    } else if (g.tunes[0].track != room.track || !g.synth->song_playing(0)) {
        start_room_track(room.track, mix.first, room_layers(map, spot, g.under_water));
    } else {
        g.tunes[0].volume = g.tunes[0].target = static_cast<float>(mix.first);
        g.mask = -1; // the new room's layers fade in from the old one's
    }
    if (valid(room.second) && mix.second > 0) {
        const int slot = slot_of(room.second, true);
        if (slot > 0 && g.tunes[slot].track < 0) {
            start_slot(slot, room.second, static_cast<float>(mix.second));
        }
    }
}

void fade_to(int slot, int volume, int step) {
    Tune& tune = g.tunes[slot];
    tune.target = static_cast<float>(std::clamp(volume, 0, 32767));
    tune.step = static_cast<float>(std::max(step, 1));
}

uint32_t token_handle(uint32_t sound) {
    return (sound & ~kTokenMask) == kToken ? sound & kTokenMask : 0;
}

struct Playing {
    int id = 0; // Kazooie's
    uint32_t handle = 0;
    audio::SfxParams params;
};
std::vector<Playing> g_playing;

Playing* playing(uint32_t sound) {
    const uint32_t handle = token_handle(sound);
    if (handle == 0) return nullptr;
    for (Playing& p : g_playing) {
        if (p.handle == handle) return &p;
    }
    return nullptr;
}

// Tooie frees a slot when its sound ends by clearing it. So do these.
void clear_finished(uint8_t* rdram) {
    std::erase_if(g_playing, [](const Playing& p) {
        return !g.synth->sfx_playing(p.handle);
    });
    for (uint32_t slot = 0; slot < kSoundSlotCount; slot++) {
        const uint32_t address = kSoundSlots + slot * 8;
        const uint32_t sound = word(rdram, address);
        if (token_handle(sound) != 0 && playing(sound) == nullptr) {
            MEM_W(0, at(address)) = 0;
        }
    }
}

float real_from(gpr value) {
    const uint32_t bits = static_cast<uint32_t>(value);
    float result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

} // namespace

bool start_audio(std::span<const uint8_t> rom) {
    std::lock_guard lock{g_mutex};
    if (g.synth != nullptr) return true;
    std::string error;
    auto synth = audio::Synth::create(rom, error);
    if (synth == nullptr) {
        std::fprintf(stderr, "[kazooie] no music: %s\n", error.c_str());
        return false;
    }
    size_t count = 0;
    for (int track = 0; track < kTracks; track++) {
        g.songs.push_back(read_asset(rom, kFirstSong + track));
        if (!g.songs.back().empty()) count++;
    }
    g.synth = std::move(synth);
    g_facts[static_cast<size_t>(MusicFact::LearnedAllSpiralMountainMoves)] = true;
    g_synth = g.synth.get();
    std::fprintf(stderr, "[kazooie] %zu songs ready\n", count);
    return true;
}

void mix_audio(float* out, size_t frames, uint32_t rate) {
    audio::Synth* synth = g_synth;
    if (synth == nullptr || frames == 0) return;
    static std::vector<float> buffer; // only the audio thread comes here
    buffer.assign(frames * 2, 0.0f);
    synth->mix(buffer.data(), frames, rate);
    for (size_t i = 0; i < frames * 2; i++) out[i] += buffer[i] * (0.5f / 32768.0f);
}

void update_audio(uint8_t* rdram) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr) return;
    const auto now = std::chrono::steady_clock::now();
    const float dt = std::clamp(
        std::chrono::duration<float>(now - g.last).count(), 0.0f, 0.1f);
    g.last = now;
    clear_finished(rdram);

    const uint8_t map = kazooie_map(MEM_HU(0, at(kCurrentMap)));
    // Between two rooms the map can be none of Kazooie's for a moment. The music of
    // his cutscenes goes on through all their rooms, and they wait for its beats.
    g.outside = map == 0 ? g.outside + dt : 0.0f;
    if (map == 0 && g.map != 0 && g.outside < 0.5f) return;
    if (map != g.map) {
        const RoomMusic* next = map ? room_music_of(map) : nullptr;
        const bool same = next != nullptr && next->carries_on && !g.room_replaced &&
                          next->track == g.tunes[0].track;
        if (!same) {
            for (int slot = 0; slot < audio::kSongSlots; slot++) stop_slot(slot);
        }
        g.map = map;
        g.asked = {};
        g.started = false;
        g.waited = 0.0;
        g.room_replaced = false;
        g.quiet = g.quiet_target = 1.0f;
        g_under_water = false;
    }
    if (g.map == 0) return;

    g.under_water = g_under_water;
    Spot spot;
    const bool present = player_spot(rdram, spot);
    const RoomMusic* room = room_music_of(g.map);
    if (!g.started) {
        // Cutscene maps have no player, so they do not wait for one for long.
        g.waited += dt;
        if (!present && g.waited < 1.0) return;
        g.started = true;
        if (room != nullptr) enter_room(g.map, *room, spot);
        std::fprintf(stderr, "[kazooie] map 0x%02X music: track 0x%02X, channels 0x%04X\n",
                     g.map, room ? room->track & 0xFFFF : 0xFFFF, g.mask & 0xFFFF);
    }

    if (g.quiet != g.quiet_target) {
        const float move = g.quiet_step * dt / kFrame;
        g.quiet = g.quiet < g.quiet_target ? std::min(g.quiet + move, g.quiet_target)
                                           : std::max(g.quiet - move, g.quiet_target);
    }
    if (present && room != nullptr && !g.room_replaced) {
        const bool moves_known =
            g.map != 0x01 || fact(MusicFact::LearnedAllSpiralMountainMoves);
        if (room->second >= 0 && moves_known) {
            const Mix mix = room_mix(g.map, *room, spot);
            // The secret rooms' tunes switch at once.
            const bool at_once = (g.map == 0x7F || g.map == 0x1D) && mix.second > 0;
            const int step = at_once ? 0x7FF8 : 500;
            fade_to(0, mix.first, step);
            int slot = slot_of(room->second, mix.second > 0);
            if (slot > 0) {
                if (g.tunes[slot].track < 0) start_slot(slot, room->second, 0.0f);
                fade_to(slot, mix.second, step);
                g.tunes[slot].ends_at_zero = mix.second == 0;
            }
        }
        if (g.asked.mask < 0) set_layers(room_layers(g.map, spot, g.under_water), dt);
    }
    set_layers(g.asked, dt);
    for (int slot = 0; slot < audio::kSongSlots; slot++) {
        step_volume(slot, dt);
        if (slot > 0 && g.tunes[slot].track >= 0 && !g.synth->song_playing(slot)) {
            g.tunes[slot] = Tune{};
        }
    }
}

void play_tune(int track, int volume) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr || !valid(track)) return;
    const int slot = slot_of(track, true);
    if (slot < 0) return;
    start_slot(slot, track, static_cast<float>(volume < 0 ? volume_of(track) : volume));
}

void stop_tune(int track) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr) return;
    const int slot = slot_of(track, false);
    if (slot > 0) stop_slot(slot);
}

void fade_tune(int track, int volume, int step) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr || !valid(track)) return;
    if (volume < 0) volume = volume_of(track);
    const int slot = slot_of(track, volume > 0);
    if (slot < 0) return;
    if (g.tunes[slot].track < 0) start_slot(slot, track, 0.0f);
    fade_to(slot, volume, step);
    g.tunes[slot].ends_at_zero = volume == 0;
}

void stop_sound(int sfx_id) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr) return;
    for (const Playing& p : g_playing) {
        if (p.id == sfx_id) g.synth->sfx_stop(p.handle);
    }
}

bool sound_goes_on(int sfx_id) {
    audio::Synth* synth = g_synth;
    return synth != nullptr && synth->sfx_loops(sfx_id);
}

bool tune_playing(int track) {
    std::lock_guard lock{g_mutex};
    return g.synth != nullptr && track >= 0 && slot_of(track, false) > 0;
}

void room_music(int track) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr || g.map == 0) return;
    if (track >= 0) {
        if (!valid(track)) return;
        g.room_replaced = true;
        if (g.tunes[0].track != track) start_room_track(track, volume_of(track), {});
    } else if (g.room_replaced) {
        g.room_replaced = false;
        g.started = false;
        g.waited = 1.0;
    }
}

void room_channels(int mask, float seconds) {
    std::lock_guard lock{g_mutex};
    g.asked = {mask, std::max(seconds, kFrame)};
}

void quiet_music(bool quiet, int step) {
    std::lock_guard lock{g_mutex};
    g.quiet_target = quiet ? 0.0f : 1.0f;
    g.quiet_step = static_cast<float>(std::max(step, 1)) / 20000.0f;
}

void room_tempo(float beats_per_minute) {
    std::lock_guard lock{g_mutex};
    if (g.synth != nullptr) g.synth->song_tempo(0, beats_per_minute);
}

void tune_tempo(int track, int microseconds_per_beat) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr || track < 0 || microseconds_per_beat <= 0) return;
    const int slot = slot_of(track, false);
    if (slot > 0) {
        g.synth->song_tempo(slot, 60000000.0f / static_cast<float>(microseconds_per_beat));
    }
}

void room_volume(int volume, int step) {
    std::lock_guard lock{g_mutex};
    const int track = g.tunes[0].track;
    if (g.synth == nullptr || !valid(track)) return;
    fade_to(0, volume < 0 ? volume_of(track) : volume, step);
}

bool music_marker(int marker) {
    std::lock_guard lock{g_mutex};
    return g.synth != nullptr && g.synth->song_marker(0, marker);
}

void set_music_fact(MusicFact which, bool value) {
    if (which < MusicFact::Count) g_facts[static_cast<size_t>(which)] = value;
}

} // namespace tooie::kazooie

// --- Hooks on Tooie's own functions (banjotooie.us.toml) ---------------------
//
// Those that return an int take the place of the function when it is 1.
using namespace tooie::kazooie;

// func_800FE740, once it has picked the map's own theme. Kazooie's rooms get
// none, as Tooie does for maps without music.
extern "C" void tooie_kazooie_theme(uint8_t* rdram, recomp_context*) {
    if (g_synth == nullptr || kazooie_map(MEM_HU(0, at(kCurrentMap))) == 0) return;
    constexpr uint32_t kTheme = 0x801359C0;
    MEM_H(0x8, at(kTheme)) = -1;
    MEM_H(0xA, at(kTheme)) = 20000;
    MEM_H(0xC, at(kTheme)) = 0;
}

// func_800FDC58, after it asks where the player is in the water: 2 is under.
extern "C" void tooie_kazooie_water(uint8_t*, recomp_context* ctx) {
    g_under_water = static_cast<int32_t>(ctx->r2) == 2;
}

// func_800C42E0(sound): whether the sound goes on until it is stopped.
extern "C" int tooie_kazooie_sound_loops(uint8_t*, recomp_context* ctx) {
    const int id = static_cast<int32_t>(ctx->r4) - kKazooieSounds;
    if (id < 0 || id >= kSounds) return 0;
    audio::Synth* synth = g_synth;
    ctx->r2 = synth != nullptr && synth->sfx_loops(id) ? 1 : 0;
    return 1;
}

// func_800DC3D4(sound - 0x3E9, pitch, volume, pan, reverb, slot).
extern "C" int tooie_kazooie_sound_start(uint8_t* rdram, recomp_context* ctx) {
    const int id = static_cast<int32_t>(ctx->r4) + 0x3E9 - kKazooieSounds;
    const uint32_t slot = static_cast<uint32_t>(MEM_W(0x14, ctx->r29));
    if (tooie_scene_skip_stepping()) { // as when no voice is free
        if (in_rdram(slot, 8)) MEM_W(0, at(slot)) = 0;
        ctx->r2 = 0;
        return 1;
    }
    if (id < 0 || id >= kSounds) return 0;
    std::lock_guard lock{g_mutex};
    uint32_t sound = 0;
    if (g.synth != nullptr) {
        Playing p;
        p.id = id;
        p.params.pitch = real_from(ctx->r5);
        p.params.volume = std::min<int>(ctx->r6 & 0xFFFF, 0x7FFF);
        p.params.pan = ctx->r7 & 0x7F;
        // The top bit says the sound is behind the camera, for Tooie's surround.
        p.params.reverb = MEM_W(0x10, ctx->r29) & 0x7F;
        p.handle = g.synth->sfx_start(id, p.params) & kTokenMask;
        if (p.handle != 0) {
            g_playing.push_back(p);
            sound = kToken | p.handle;
        }
    }
    if (in_rdram(slot, 8)) MEM_W(0, at(slot)) = static_cast<int32_t>(sound);
    ctx->r2 = static_cast<int32_t>(sound);
    return 1;
}

// func_800DC42C, _800DC454, _800DC48C and _800DC4B0(sound, value): pitch,
// volume, reverb and pan, in that order from 0.
extern "C" int tooie_kazooie_sound_change(uint8_t*, recomp_context* ctx, int what) {
    const uint32_t sound = static_cast<uint32_t>(ctx->r4);
    if (tooie_scene_skip_holds_change(sound, what, static_cast<uint32_t>(ctx->r5))) return 1;
    if (token_handle(sound) == 0) return 0;
    std::lock_guard lock{g_mutex};
    if (Playing* p = playing(sound)) {
        const int value = static_cast<int32_t>(ctx->r5);
        switch (what) {
        case 0: p->params.pitch = real_from(ctx->r5); break;
        case 1: p->params.volume = std::min(value & 0xFFFF, 0x7FFF); break;
        case 2: p->params.reverb = value & 0x7F; break;
        default: p->params.pan = std::clamp(value, 0, 127); break;
        }
        g.synth->sfx_change(p->handle, p->params);
    }
    return 1;
}

// func_800DC4D4(sound): stops it.
extern "C" int tooie_kazooie_sound_stop(uint8_t*, recomp_context* ctx) {
    if (tooie_scene_skip_holds_stop(static_cast<uint32_t>(ctx->r4))) return 1;
    const uint32_t handle = token_handle(static_cast<uint32_t>(ctx->r4));
    if (handle == 0) return 0;
    if (audio::Synth* synth = g_synth) synth->sfx_stop(handle);
    return 1;
}

// func_800DC508(sound): whether it is playing.
extern "C" int tooie_kazooie_sound_state(uint8_t*, recomp_context* ctx) {
    const uint32_t sound = static_cast<uint32_t>(ctx->r4);
    if (token_handle(sound) == 0) return 0;
    std::lock_guard lock{g_mutex};
    ctx->r2 = playing(sound) != nullptr ? 1 : 0;
    return 1;
}

// Tooie is unloading a map and waits until every sound that goes on by itself
// has let go of its slot. No frame passes meanwhile, so clear_finished never
// comes; these have to end here or the game waits for ever.
extern "C" void tooie_kazooie_end_sounds(uint8_t* rdram) {
    std::lock_guard lock{g_mutex};
    if (g.synth == nullptr) return;
    for (const Playing& p : g_playing) g.synth->sfx_stop(p.handle);
    g_playing.clear();
    for (uint32_t slot = 0; slot < kSoundSlotCount; slot++) {
        const uint32_t address = kSoundSlots + slot * 8;
        if (token_handle(word(rdram, address)) != 0) MEM_W(0, at(address)) = 0;
    }
}
