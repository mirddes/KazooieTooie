#ifndef __TOOIE_KAZOOIE_SAVE_HPP__
#define __TOOIE_KAZOOIE_SAVE_HPP__

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>

#include "kazooie_notes.hpp"

// Kazooie's progress: what it is, and how it is kept with a Tooie save.
//
// Tooie writes each save file as a 448-byte block that ends well short of its
// checksum, and never looks past the end marker. Kazooie's progress goes in
// that unused space, so Tooie's own data is untouched and the unmodified game
// still accepts the save. (If it saves over the file, the Kazooie part is lost.)
//
// Which notes have been collected does not fit there. It goes in a second file
// beside the save, tied to it by a random number that both carry.
namespace tooie::kazooie {

constexpr size_t kSaveBlockSize = 0x1C0;
constexpr uint32_t kSaveSlots = 3;

// Tooie's flag numbers stop at 0xD74. Kazooie's start here, so Tooie's own flag
// functions can carry both, and Tooie's flags can never be overwritten.
constexpr uint32_t kFlagBase = 0x1000;
constexpr uint32_t kProgressFlags = 0x1000; // + Kazooie's file progress flag
constexpr uint32_t kJiggyFlags = 0x1200;    // + Kazooie's jiggy id, from 1
constexpr uint32_t kHoneycombFlags = 0x1280; // + honeycomb id, from 1
constexpr uint32_t kJinjoFlags = 0x12A0;     // + 5 * world + colour, from 0
constexpr uint32_t kLastJinjoFlags = 0x12CD; // the same, for the fifth found
constexpr uint32_t kTokenFlags = 0x1300;     // + Mumbo token id, from 1
constexpr uint32_t kNoteFlags = 0x1400;      // + note number (NoteTable), from 0
constexpr uint32_t kVolatileFlags = 0x1800; // + Kazooie's volatile flag; unsaved
constexpr uint32_t kLevelFlags = 0x1900;    // + level flag; unsaved, per level
constexpr uint32_t kFlagEnd = 0x1A00;

constexpr uint32_t kJinjosPerWorld = 5;
constexpr uint32_t kJiggiesPerLevel = 10;
// The Jiggy that a world's five Jinjos give.
constexpr uint32_t jinjo_jiggy(uint32_t kazooie_level) {
    return kJiggiesPerLevel * (kazooie_level - 1) + 1;
}

// Where a file began. Kept with it.
enum class StartKind : uint8_t {
    Tooie = 0, // also every file from before there was a choice
    Kazooie = 1,     // Tooie opens when Kazooie is finished
    KazooieOpen = 2, // Tooie opens on first going into the lair
    KazooieOpenMoves = 3, // the same, and all of Kazooie's moves come with it
};

struct Progress {
    std::array<uint8_t, 37> flags{};
    std::array<uint8_t, 13> jiggies{};
    std::array<uint8_t, 3> honeycombs{};
    std::array<uint8_t, 16> tokens{};
    std::array<uint8_t, 113> notes{};
    uint8_t tokens_held = 0;
    // Kazooie's own record: the most notes ever held at once in each world.
    std::array<uint8_t, kWorldCount> best_notes{};
    // Seconds in each of Kazooie's levels 1 to 0xB, as Kazooie counts them.
    std::array<uint16_t, 11> level_seconds{};
    // Older builds kept these 18 bytes as they were, always 0 in their own
    // saves, so a save can go to one of them and back.
    // Which Jinjos have been found, then which was each world's last.
    std::array<uint8_t, 12> jinjos{};
    // Given for testing, and never counted as found. See give_test_supply.
    uint8_t supplied_jiggies = 0;
    uint8_t supplies_given = 0; // Supply bits
    uint8_t start = 0; // a StartKind
    uint16_t used_moves = 0; // that have been tried once: Kazooie's enum ability_used_e
    uint8_t reserved = 0;

    StartKind start_kind() const {
        return start <= 3 ? static_cast<StartKind>(start) : StartKind::Tooie;
    }

    bool operator==(const Progress&) const = default;
};

enum Supply : uint8_t { kJiggySupply = 1, kTokenSupply = 2 };

// Kazooie's progress in one of Tooie's save blocks, without its notes. Empty if
// it has none.
Progress progress_in(std::span<const uint8_t, kSaveBlockSize> block);

class Save {
public:
    // Until this is called every function does nothing, no flag is claimed and
    // Tooie's saves are byte for byte its own. `save_path` returns the path of
    // the save file in use at that moment.
    void enable(std::function<std::filesystem::path()> save_path);
    bool enabled() const { return static_cast<bool>(save_path_); }

    // Called by the game's own save code, through the hooks.
    void on_new_game();
    void on_save(std::span<uint8_t, kSaveBlockSize> block);
    void on_load(std::span<const uint8_t, kSaveBlockSize> block);
    void on_enter_level(uint32_t kazooie_level);

    bool owns_flag(uint32_t flag) const {
        return enabled() && flag >= kFlagBase && flag < kFlagEnd;
    }
    bool flag(uint32_t flag) const;
    void set_flag(uint32_t flag, bool value);
    // Least significant bit first, like Tooie's own.
    uint32_t flag_bits(uint32_t first, uint32_t count) const;
    void set_flag_bits(uint32_t first, uint32_t value, uint32_t count);

    // Collecting something twice counts once; returns whether it was new.
    bool collect_jiggy(uint32_t id) { return collect(kJiggyFlags + id); }
    bool collect_honeycomb(uint32_t id) { return collect(kHoneycombFlags + id); }
    bool collect_note(uint32_t number) { return collect(kNoteFlags + number); }
    bool collect_token(uint32_t id);
    // The fifth of a world is remembered as its last.
    bool collect_jinjo(uint32_t world, uint32_t colour);
    bool spend_tokens(uint32_t count); // false, spending none, if too few

    uint32_t jiggies() const;
    uint32_t honeycombs() const;
    uint32_t tokens_held() const;
    // Each supply is given once to a file, and is spent like anything found.
    bool supply_given(Supply supply) const {
        return (progress_.supplies_given & supply) != 0;
    }
    void supply_jiggies(uint32_t count);
    void supply_tokens(uint32_t count);
    uint32_t jinjos_in_world(uint32_t world) const; // a bit for each colour
    uint32_t notes_in_world(uint32_t world) const; // collected and gone
    uint32_t note_score(uint32_t world) const;     // what note doors count
    uint32_t note_score() const;

    StartKind start_kind() const { return progress_.start_kind(); }
    void set_start_kind(StartKind kind) {
        if (enabled()) progress_.start = static_cast<uint8_t>(kind);
    }

    uint16_t used_moves() const { return progress_.used_moves; }
    void set_used_moves(uint16_t moves) {
        if (enabled()) progress_.used_moves = moves;
    }

    void add_level_seconds(uint32_t kazooie_level, uint32_t seconds);
    const Progress& progress() const { return progress_; }

private:
    struct Bit {
        uint8_t* byte = nullptr;
        uint8_t mask = 0;
    };
    Bit locate(uint32_t flag);
    bool collect(uint32_t flag);
    void read_notes(uint32_t slot);
    void write_notes(uint32_t slot) const;
    std::filesystem::path notes_path() const;

    std::function<std::filesystem::path()> save_path_;
    Progress progress_;
    // Tooie also "saves" to memory, to put the player back after a replayed
    // minigame. That copy has no slot, and no room for the notes.
    Progress in_memory_copy_;
    uint32_t file_id_ = 0;
    int slot_ = -1;
    std::array<uint8_t, 32> volatile_flags_{};
    std::array<uint8_t, 32> level_flags_{};
    uint32_t level_ = 0;
};

Save& save();

} // namespace tooie::kazooie

#endif
