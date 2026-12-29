#include "extra_lives.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <utility>

#include "../kazooie_audio.hpp"
#include "../kazooie_layout.hpp"
#include "../kazooie_notes.hpp"
#include "object_ids.hpp"
#include "pickup_counters.hpp"
#include "tooie_kazooie.h"

namespace tooie::kazooie {
namespace {

constexpr uint8_t kObject = 6; // category
constexpr int kNear = 40;
constexpr uint32_t kMumbosMountain = 1; // levels
constexpr uint32_t kBubblegloopSwamp = 4;

constexpr uint32_t kFileMark = 0x4B5A4C56; // "KZLV"
constexpr uint32_t kFileVersion = 1;
// For each slot: the file's id, how many are held, and a bit for each one found.
constexpr size_t kEntrySize = 4 + 1 + std::tuple_size_v<decltype(Progress::lives_found)>;
constexpr size_t kHeadSize = 8;
constexpr size_t kFileSize = kHeadSize + kSaveSlots * kEntrySize + 4;

constexpr uint32_t kSeconds = 0x800D9004;
constexpr uint32_t kPlayerHealth = 0x800A1718; // (player)
constexpr uint32_t kCheatIsOn = 0x800D3E40;    // (cheat)
constexpr uint32_t kFullEnergy = 9;            // all health changes fill it
constexpr uint32_t kUnhurtable = 0x80127092;   // u8, while the game wants it so
constexpr uint32_t kManyPlayers = 0x158;       // in the player: a multiplayer game's
constexpr int32_t kAllHealth = 0xFF;           // Tooie stops at the most there can be
constexpr int kLifeTune = 0x15; // Kazooie's enum comusic_e
constexpr float kSafeTime = 2.0F; // after coming back

bool g_certain_death = false; // the next loss of health is part of dying anyway
bool g_came_back = false;     // to be shown in the next frame
float g_safe = 0.0F;

void put32(std::vector<uint8_t>& data, size_t at, uint32_t value) {
    for (int i = 0; i < 4; i++) data[at + i] = static_cast<uint8_t>(value >> (24 - i * 8));
}
uint32_t get32(const std::vector<uint8_t>& data, size_t at) {
    return uint32_t{data[at]} << 24 | uint32_t{data[at + 1]} << 16 |
           uint32_t{data[at + 2]} << 8 | data[at + 3];
}

uint32_t sum_of(const std::vector<uint8_t>& data) { // FNV-1a
    uint32_t sum = 0x811C9DC5U;
    for (size_t i = 0; i + 4 < data.size(); i++) sum = (sum ^ data[i]) * 0x01000193U;
    return sum;
}

std::filesystem::path lives_path(std::filesystem::path save_path) {
    save_path += ".lives";
    return save_path;
}

// Empty unless the whole file is there and undamaged.
std::vector<uint8_t> read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),
                              std::istreambuf_iterator<char>()};
    if (data.size() != kFileSize || get32(data, 0) != kFileMark ||
        get32(data, 4) != kFileVersion || get32(data, kFileSize - 4) != sum_of(data)) {
        return {};
    }
    return data;
}

size_t entry_at(uint32_t slot) { return kHeadSize + slot * kEntrySize; }

} // namespace

void LifePlaces::add_map(uint32_t map, std::span<const uint8_t> layout) {
    std::vector<Record> records;
    if (!read_layout(layout, records)) return;
    for (const Record& record : records) {
        if (record.category != kObject || record.id != kExtraLifeId) continue;
        if (places_.size() == kFirstOtherLife) return;
        places_.push_back(
            {map, {record.position[0], record.position[1], record.position[2]}});
    }
}

uint32_t LifePlaces::number(uint32_t map, float x, float y, float z) const {
    const float at[3] = {x, y, z};
    for (uint32_t i = 0; i < places_.size(); i++) {
        if (places_[i].map != map) continue;
        bool here = true;
        for (size_t axis = 0; axis < 3; axis++) {
            here &= std::abs(static_cast<int>(at[axis]) - places_[i].position[axis]) < kNear;
        }
        if (here) return i;
    }
    return kNoLife;
}

uint32_t LifePlaces::level(uint32_t number) const {
    if (number < places_.size()) return level_of_map(places_[number].map);
    if (number == kHutLife) return kMumbosMountain;
    if (number >= kVileScoreLife && number < kFirstVileLife + kVileLives) {
        return kBubblegloopSwamp;
    }
    return 0;
}

LifePlaces& life_places() {
    static LifePlaces places;
    return places;
}

void store_lives(const std::filesystem::path& save_path, uint32_t slot,
                 uint32_t file_id, const Progress& progress) {
    const std::filesystem::path path = lives_path(save_path);
    std::vector<uint8_t> data = read_file(path);
    if (data.empty()) {
        // No need for one before there is something to keep.
        if (progress.lives_held == 0 && progress.lives_found == Progress{}.lives_found) {
            return;
        }
        data.assign(kFileSize, 0);
        put32(data, 0, kFileMark);
        put32(data, 4, kFileVersion);
    }
    const size_t at = entry_at(slot);
    put32(data, at, file_id);
    data[at + 4] = progress.lives_held;
    for (size_t i = 0; i < progress.lives_found.size(); i++) {
        data[at + 5 + i] = progress.lives_found[i];
    }
    put32(data, kFileSize - 4, sum_of(data));
    replace_file(path, data);
}

void load_lives(const std::filesystem::path& save_path, uint32_t slot,
                uint32_t file_id, Progress& progress) {
    progress.lives_held = 0;
    progress.lives_found = {};
    const std::vector<uint8_t> data = read_file(lives_path(save_path));
    if (data.empty()) return; // also every save from before they were kept
    const size_t at = entry_at(slot);
    if (get32(data, at) != file_id) return;
    progress.lives_held = data[at + 4];
    for (size_t i = 0; i < progress.lives_found.size(); i++) {
        progress.lives_found[i] = data[at + 5 + i];
    }
}

void show_lives(Game& game, uint8_t* rdram, uint32_t before) {
    show_lives_counter(game, rdram, save().lives_held(), before);
}

void update_lives(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return;
    Game game(rdram, ctx);
    game.call(kSeconds);
    const float seconds = game.float_result();
    step_lives_picture(rdram, seconds);
    if (g_came_back) {
        g_came_back = false;
        play_tune(kLifeTune, 0x7FFF);
        game.player_position(game.vector());
        sparkle(game, game.vector(), kSparkleHoneycomb);
        show_lives(game, rdram, save().lives_held() + 1);
        return; // the time up to now was before it
    }
    if (g_safe > 0.0F) g_safe -= seconds;
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

// Quicksand, and one more like it, take all health and then kill the player whatever
// is left.
extern "C" void tooie_kz_certain_death(void) { g_certain_death = true; }

// (player, how much): every change to the player's health comes through here.
extern "C" void tooie_kz_change_health(uint8_t* rdram, recomp_context* ctx) {
    const bool certain = std::exchange(g_certain_death, false);
    const auto change = static_cast<int32_t>(ctx->r5);
    const gpr player = ctx->r4;
    if (!save().enabled() || change >= 0 || certain) return;
    if (MEM_W(kManyPlayers, player) != 0 ||
        MEM_BU(0, static_cast<gpr>(static_cast<int32_t>(kUnhurtable))) != 0) {
        return;
    }
    if (g_safe > 0.0F) {
        ctx->r5 = 0;
        return;
    }
    if (save().lives_held() == 0) return;
    int32_t health = 0;
    bool full_energy = false;
    {
        Game game(rdram, ctx);
        game.call(kPlayerHealth, player);
        health = game.result();
        game.call(kCheatIsOn, kFullEnergy);
        full_energy = game.result() != 0;
    }
    if (health <= 0 || health + change > 0 || full_energy) return;
    if (!save().spend_life()) return;
    ctx->r5 = kAllHealth;
    g_safe = kSafeTime;
    g_came_back = true;
    std::fprintf(stderr, "[lives] one spent, %u left\n", save().lives_held());
}
