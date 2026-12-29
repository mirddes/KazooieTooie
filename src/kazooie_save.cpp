#include "kazooie_save.hpp"

#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <system_error>
#include <vector>

#include "kazooie_objects/extra_lives.hpp"
#include "kazooie_randomizer/randomizer.hpp"
#include "kazooie_start.hpp"

namespace tooie::kazooie {
namespace {

// Tooie's block: a 4-byte signature, then sections of {id, size, bytes} up to
// id 0, and a checksum in the last 8 bytes. Section 2 holds the slot, from 1;
// 0 means a copy kept in memory.
constexpr size_t kSignatureSize = 4;
constexpr uint8_t kSlotSection = 2;
constexpr size_t kChecksumAt = 0x1B8;

// Kazooie's part. Version 1 fills the space exactly. All values big-endian.
constexpr size_t kTailAt = 0x13C;
constexpr uint8_t kTailMark = 0x4B;
constexpr uint8_t kTailVersion = 1;
// In the byte of supplies_given: written by a build that has the lair's silos of kSiloFlags.
constexpr uint8_t kKnowsSilos = 0x80;
constexpr uint32_t kFirstSiloFlag = kProgressFlags + 0x126;
// In the last byte of the tokens, which no token has: the same for kLaterSiloFlags.
constexpr uint8_t kKnowsLaterSilos = 0x80;
constexpr uint8_t kKnowsAllSilos = 0x40; // and the same for kFurnaceFunSiloFlag

// The notes file: mark, version, one entry for each slot, checksum.
constexpr uint32_t kNotesMark = 0x4B5A4E54; // "KZNT"
constexpr uint32_t kNotesVersion = 1;
constexpr size_t kNotesEntrySize = 4 + std::tuple_size_v<decltype(Progress::notes)>;
constexpr size_t kNotesFileSize = 8 + kSaveSlots * kNotesEntrySize + 4;

class Writer {
public:
    explicit Writer(std::span<uint8_t> out) : out_(out) {}
    void u8(uint32_t v) { out_[at_++] = static_cast<uint8_t>(v); }
    void u16(uint32_t v) { u8(v >> 8); u8(v); }
    void u32(uint32_t v) { u16(v >> 16); u16(v); }
    template <size_t N> void bytes(const std::array<uint8_t, N>& v) {
        for (uint8_t b : v) u8(b);
    }
    size_t at() const { return at_; }

private:
    std::span<uint8_t> out_;
    size_t at_ = 0;
};

class Reader {
public:
    explicit Reader(std::span<const uint8_t> in) : in_(in) {}
    uint8_t u8() { return in_[at_++]; }
    uint16_t u16() { const uint32_t h = u8(); return static_cast<uint16_t>(h << 8 | u8()); }
    uint32_t u32() { const uint32_t h = u16(); return h << 16 | u16(); }
    template <size_t N> void bytes(std::array<uint8_t, N>& v) {
        for (uint8_t& b : v) b = u8();
    }

private:
    std::span<const uint8_t> in_;
    size_t at_ = 0;
};

// Seven bits a world: 0 to 100 needs no more, and nine of them fit in 8 bytes.
uint64_t pack_scores(const std::array<uint8_t, kWorldCount>& scores) {
    uint64_t packed = 0;
    for (uint8_t score : scores) packed = packed << 7 | (score & 0x7F);
    return packed;
}

std::array<uint8_t, kWorldCount> unpack_scores(uint64_t packed) {
    std::array<uint8_t, kWorldCount> scores{};
    for (size_t i = scores.size(); i-- > 0; packed >>= 7) {
        scores[i] = static_cast<uint8_t>(
            std::min<uint64_t>(packed & 0x7F, kNotesPerWorld));
    }
    return scores;
}

struct BlockLayout {
    bool valid = false;
    int slot = -1;
    size_t end = 0; // first byte after the end marker
};

BlockLayout walk(std::span<const uint8_t, kSaveBlockSize> block) {
    BlockLayout found;
    bool has_slot = false;
    size_t at = kSignatureSize;
    while (at + 2 <= kChecksumAt) {
        const uint8_t id = block[at];
        const size_t size = block[at + 1];
        if (id == 0) {
            found.end = at + 2;
            found.valid = has_slot;
            return found;
        }
        if (id == kSlotSection && size != 0) {
            found.slot = block[at + 2] - 1;
            has_slot = true;
        }
        at += 2 + size;
    }
    return found;
}

uint32_t checksum(std::span<const uint8_t> data) {
    uint32_t crc = 0xFFFFFFFFU;
    for (uint8_t b : data) {
        crc ^= b;
        for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (0xEDB88320U & (0U - (crc & 1)));
    }
    return ~crc;
}

uint32_t new_file_id() {
    std::random_device source;
    uint32_t id = 0;
    while (id == 0) id = source();
    return id;
}

template <size_t N> uint32_t count_bits(const std::array<uint8_t, N>& bits) {
    uint32_t count = 0;
    for (uint8_t b : bits) count += static_cast<uint32_t>(std::popcount(b));
    return count;
}

// Empty unless the whole file is there and undamaged.
std::vector<uint8_t> read_notes_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),
                              std::istreambuf_iterator<char>()};
    if (data.size() != kNotesFileSize) return {};
    const std::span<const uint8_t> all(data);
    Reader head(all);
    if (head.u32() != kNotesMark || head.u32() != kNotesVersion) return {};
    Reader tail(all.last(4));
    if (tail.u32() != checksum(all.first(all.size() - 4))) return {};
    return data;
}

std::span<uint8_t> notes_entry(std::vector<uint8_t>& data, uint32_t slot) {
    return std::span(data).subspan(8 + slot * kNotesEntrySize, kNotesEntrySize);
}

struct Tail {
    uint32_t file_id = 0; // 0 if there is none
    Progress progress;
};

Tail read_tail(std::span<const uint8_t, kSaveBlockSize> block) {
    Reader in(block.subspan(kTailAt, kChecksumAt - kTailAt));
    if (in.u8() != kTailMark) return {};
    if (in.u8() != kTailVersion) {
        std::fprintf(stderr, "[kazooie] this save is from a newer version\n");
        return {};
    }
    Tail tail;
    Progress& progress = tail.progress;
    tail.file_id = in.u32();
    progress.tokens_held = in.u8();
    in.bytes(progress.flags);
    in.bytes(progress.jiggies);
    in.bytes(progress.honeycombs);
    in.bytes(progress.tokens);
    const uint64_t high = in.u32();
    progress.best_notes = unpack_scores(high << 32 | in.u32());
    for (uint16_t& seconds : progress.level_seconds) seconds = in.u16();
    in.bytes(progress.jinjos);
    progress.supplied_jiggies = in.u8();
    progress.supplies_given = in.u8();
    progress.start = in.u8();
    progress.used_moves = in.u16();
    progress.hill_talks = in.u8();
    return tail;
}

} // namespace

Progress progress_in(std::span<const uint8_t, kSaveBlockSize> block) {
    return read_tail(block).progress;
}

void Save::enable(std::function<std::filesystem::path()> save_path) {
    save_path_ = std::move(save_path);
}

void Save::on_new_game() {
    if (!enabled()) return;
    if (progress_ != Progress{}) {
        std::fprintf(stderr, "[kazooie] the game starts again: progress cleared, "
                             "%u Jiggies\n", jiggies());
    }
    progress_ = {};
    volatile_flags_ = {};
    level_flags_ = {};
    level_ = 0;
    file_id_ = 0;
    slot_ = -1;
}

void Save::on_save(std::span<uint8_t, kSaveBlockSize> block) {
    if (!enabled()) return;
    const BlockLayout layout = walk(block);
    if (!layout.valid || layout.end > kTailAt ||
        layout.slot >= static_cast<int>(kSaveSlots)) {
        std::fprintf(stderr, "[kazooie] unexpected save layout, progress not saved\n");
        return;
    }
    if (layout.slot < 0) {
        in_memory_copy_ = {progress_, volatile_flags_, level_flags_,
                           level_,    file_id_,        slot_};
        return;
    }
    // Nothing of Kazooie's to keep: leave Tooie's save exactly as it wrote it.
    if (file_id_ == 0 && progress_ == Progress{}) return;
    // A file copied to another slot becomes a file of its own.
    if (file_id_ == 0 || layout.slot != slot_) file_id_ = new_file_id();
    slot_ = layout.slot;

    Writer out(block.subspan(kTailAt, kChecksumAt - kTailAt));
    out.u8(kTailMark);
    out.u8(kTailVersion);
    out.u32(file_id_);
    out.u8(progress_.tokens_held);
    out.bytes(progress_.flags);
    out.bytes(progress_.jiggies);
    out.bytes(progress_.honeycombs);
    std::array<uint8_t, 16> tokens = progress_.tokens;
    tokens.back() |= kKnowsLaterSilos | kKnowsAllSilos;
    out.bytes(tokens);
    const uint64_t scores = pack_scores(progress_.best_notes);
    out.u32(static_cast<uint32_t>(scores >> 32));
    out.u32(static_cast<uint32_t>(scores));
    for (uint16_t seconds : progress_.level_seconds) out.u16(seconds);
    out.bytes(progress_.jinjos);
    out.u8(progress_.supplied_jiggies);
    out.u8(progress_.supplies_given | kKnowsSilos);
    out.u8(progress_.start);
    out.u16(progress_.used_moves);
    out.u8(progress_.hill_talks);

    write_notes(static_cast<uint32_t>(slot_));
    store_lives(save_path_(), static_cast<uint32_t>(slot_), file_id_, progress_);
    if (randomizer::shuffled().on()) {
        randomizer::shuffled().store(save_path_(), static_cast<uint32_t>(slot_), file_id_);
    }
}

void Save::on_load(std::span<const uint8_t, kSaveBlockSize> block) {
    if (!enabled()) return;
    const BlockLayout layout = walk(block);
    if (layout.valid && layout.slot < 0) {
        progress_ = in_memory_copy_.progress;
        volatile_flags_ = in_memory_copy_.volatile_flags;
        level_flags_ = in_memory_copy_.level_flags;
        level_ = in_memory_copy_.level;
        file_id_ = in_memory_copy_.file_id;
        slot_ = in_memory_copy_.slot;
        return;
    }
    on_new_game();
    if (!layout.valid || layout.slot >= static_cast<int>(kSaveSlots)) return;
    slot_ = layout.slot;

    const Tail tail = read_tail(block);
    if (tail.file_id == 0) return;
    file_id_ = tail.file_id;
    progress_ = tail.progress;
    // Before Tooie's opening the lair has no silos, so none are found for the player.
    const bool silos_there = tooie_has_opened();
    // The user asked for the last four silos to be found already in the file that was
    // being played when they came. It had found the first, which no other file had.
    const bool knew_silos = (progress_.supplies_given & kKnowsSilos) != 0;
    progress_.supplies_given &= static_cast<uint8_t>(~kKnowsSilos);
    if (silos_there && !knew_silos && flag(kFirstSiloFlag)) {
        set_flag_bits(kSiloFlags, (1U << kSiloFlagCount) - 1, kSiloFlagCount);
        std::fprintf(stderr, "[kazooie] the lair's four new silos are open in this file\n");
    }
    // Then the same for the four after them, in a file that had found any.
    const bool knew_later_silos = (progress_.tokens.back() & kKnowsLaterSilos) != 0;
    progress_.tokens.back() &= static_cast<uint8_t>(~kKnowsLaterSilos);
    if (silos_there && !knew_later_silos &&
        (flag_bits(kFirstSiloFlag - 2, 3) != 0 ||
         flag_bits(kSiloFlags, kSiloFlagCount) != 0)) {
        set_flag_bits(kLaterSiloFlags, (1U << kLaterSiloFlagCount) - 1,
                      kLaterSiloFlagCount);
        std::fprintf(stderr, "[kazooie] the silos at four more of the lair's levels are "
                             "open in this file\n");
    }
    // And for the last, with Click Clock Wood's, which such a file may not have found.
    const bool knew_all_silos = (progress_.tokens.back() & kKnowsAllSilos) != 0;
    progress_.tokens.back() &= static_cast<uint8_t>(~kKnowsAllSilos);
    if (silos_there && !knew_all_silos &&
        (flag_bits(kFirstSiloFlag - 2, 3) != 0 ||
         flag_bits(kSiloFlags, kSiloFlagCount) != 0 ||
         flag_bits(kLaterSiloFlags, kLaterSiloFlagCount) != 0)) {
        set_flag(kFurnaceFunSiloFlag, true);
        set_flag(kClockWoodSiloFlag, true);
        std::fprintf(stderr, "[kazooie] the silos at Furnace Fun and Click Clock Wood are "
                             "open in this file\n");
    }
    read_notes(static_cast<uint32_t>(slot_));
    load_lives(save_path_(), static_cast<uint32_t>(slot_), file_id_, progress_);
    if (start_kind() == StartKind::Randomizer &&
        !randomizer::shuffled().load(save_path_(), static_cast<uint32_t>(slot_),
                                       file_id_)) {
        std::fprintf(stderr, "[random] no record of what is where for this save\n");
    }
}

void Save::on_enter_level(uint32_t kazooie_level) {
    if (!enabled() || kazooie_level == level_) return;
    level_ = kazooie_level;
    level_flags_ = {};
}

std::filesystem::path Save::notes_path() const {
    std::filesystem::path path = save_path_();
    path += ".kazooie";
    return path;
}

void Save::read_notes(uint32_t slot) {
    std::vector<uint8_t> data = read_notes_file(notes_path());
    if (!data.empty()) {
        Reader in(notes_entry(data, slot));
        if (in.u32() == file_id_) {
            in.bytes(progress_.notes);
            return;
        }
    }
    std::fprintf(stderr, "[kazooie] no note record for this save: the best "
                         "scores are kept, the notes are back\n");
}

void Save::write_notes(uint32_t slot) const {
    const std::filesystem::path path = notes_path();
    std::vector<uint8_t> data = read_notes_file(path);
    if (data.empty()) {
        data.assign(kNotesFileSize, 0);
        Writer head{std::span(data)};
        head.u32(kNotesMark);
        head.u32(kNotesVersion);
    }
    Writer entry(notes_entry(data, slot));
    entry.u32(file_id_);
    entry.bytes(progress_.notes);
    const std::span<uint8_t> all(data);
    Writer(all.last(4)).u32(checksum(all.first(all.size() - 4)));

    replace_file(path, all);
}

void replace_file(const std::filesystem::path& path, std::span<const uint8_t> data) {
    std::filesystem::path temporary = path;
    temporary += ".temp";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char*>(data.data()),
                   static_cast<std::streamsize>(data.size()));
        file.close();
        if (!file) error = std::make_error_code(std::errc::io_error);
        else error.clear();
    }
    if (!error) std::filesystem::rename(temporary, path, error);
    if (error) {
        std::fprintf(stderr, "[kazooie] could not write %s: %s\n",
                     path.filename().string().c_str(), error.message().c_str());
    }
}

Save::Bit Save::locate(uint32_t flag) {
    const auto in = [](auto& bits, uint32_t index) -> Bit {
        if (index >= bits.size() * 8) return {};
        return {&bits[index / 8], static_cast<uint8_t>(1U << (index % 8))};
    };
    // Ids that start at 1: index 0 wraps to a number no array holds.
    if (flag < kProgressFlags) return {};
    if (flag < kJiggyFlags) return in(progress_.flags, flag - kProgressFlags);
    if (flag < kHoneycombFlags) return in(progress_.jiggies, flag - kJiggyFlags - 1);
    if (flag < kJinjoFlags) return in(progress_.honeycombs, flag - kHoneycombFlags - 1);
    if (flag < kTokenFlags) return in(progress_.jinjos, flag - kJinjoFlags);
    if (flag >= kHillFlags && flag < kHillFlags + kHillFlagCount) {
        constexpr uint32_t kFirstFree = 90; // two lists of 45 Jinjos
        const uint32_t index = flag - kHillFlags;
        if (index >= 8) return in(progress_.jinjos, kFirstFree + index - 8);
        return {&progress_.hill_talks, static_cast<uint8_t>(1U << index)};
    }
    if (flag == kJigsawRulesFlag) return {&progress_.supplies_given, 4};
    if (flag >= kSiloFlags && flag < kSiloFlags + kSiloFlagCount) {
        return {&progress_.supplies_given, static_cast<uint8_t>(8U << (flag - kSiloFlags))};
    }
    if (flag >= kLessonFlags && flag < kLessonFlags + kLessonFlagCount) {
        const int place = randomizer::shuffled().find(randomizer::Place::kLesson,
                                                        flag - kLessonFlags);
        if (place < 0) return {};
        return in(progress_.emptied, static_cast<uint32_t>(place));
    }
    if (flag < kNoteFlags) return in(progress_.tokens, flag - kTokenFlags - 1);
    if (flag < kVolatileFlags) {
        if (flag - kNoteFlags >= kNoteCount) return {};
        return in(progress_.notes, flag - kNoteFlags);
    }
    if (flag < kLevelFlags) return in(volatile_flags_, flag - kVolatileFlags);
    if (flag < kFlagEnd) return in(level_flags_, flag - kLevelFlags);
    return {};
}

bool Save::flag(uint32_t flag) const {
    const Bit bit = const_cast<Save*>(this)->locate(flag);
    return bit.byte != nullptr && (*bit.byte & bit.mask) != 0;
}

void Save::set_flag(uint32_t flag, bool value) {
    if (!enabled()) return;
    const Bit bit = locate(flag);
    if (bit.byte == nullptr) {
        std::fprintf(stderr, "[kazooie] no such flag: 0x%X\n", flag);
        return;
    }
    if (value) *bit.byte |= bit.mask;
    else *bit.byte &= static_cast<uint8_t>(~bit.mask);
    if (value && flag >= kNoteFlags && flag < kNoteFlags + kNoteCount) {
        const uint32_t world = NoteTable::world_of(flag - kNoteFlags);
        progress_.best_notes[world] = static_cast<uint8_t>(note_score(world));
    }
}

uint32_t Save::flag_bits(uint32_t first, uint32_t count) const {
    uint32_t value = 0;
    for (uint32_t i = 0; i < count && i < 32; i++) {
        value |= static_cast<uint32_t>(flag(first + i)) << i;
    }
    return value;
}

void Save::set_flag_bits(uint32_t first, uint32_t value, uint32_t count) {
    for (uint32_t i = 0; i < count && i < 32; i++) {
        set_flag(first + i, (value >> i & 1) != 0);
    }
}

bool Save::collect(uint32_t flag_number) {
    if (!enabled() || locate(flag_number).byte == nullptr || flag(flag_number)) {
        return false;
    }
    set_flag(flag_number, true);
    return true;
}

bool Save::collect_jiggy(uint32_t id) {
    if (!collect(kJiggyFlags + id)) return false;
    randomizer::shuffled().empty(randomizer::Place::kKazooieJiggy, id);
    return true;
}

bool Save::collect_honeycomb(uint32_t id) {
    if (!collect(kHoneycombFlags + id)) return false;
    randomizer::shuffled().empty(randomizer::Place::kKazooieHoneycomb, id);
    return true;
}

bool Save::collect_token(uint32_t id) {
    if (!collect(kTokenFlags + id)) return false;
    if (randomizer::shuffled().on()) {
        randomizer::shuffled().empty(randomizer::Place::kKazooieToken, id);
    } else {
        add_token();
    }
    return true;
}

void Save::add_token() {
    if (enabled() && progress_.tokens_held < 0xFF) progress_.tokens_held++;
}

bool Save::collect_life(uint32_t number) {
    if (!enabled() || number >= progress_.lives_found.size() * 8 || life_found(number)) {
        return false;
    }
    progress_.lives_found[number / 8] |= static_cast<uint8_t>(1U << number % 8);
    if (progress_.lives_held < 0xFF) progress_.lives_held++;
    return true;
}

bool Save::spend_life() {
    if (!enabled() || progress_.lives_held == 0) return false;
    progress_.lives_held--;
    return true;
}

bool Save::collect_jinjo(uint32_t world, uint32_t colour) {
    if (world >= kWorldCount || colour >= kJinjosPerWorld) return false;
    const uint32_t index = world * kJinjosPerWorld + colour;
    if (!collect(kJinjoFlags + index)) return false;
    if (randomizer::shuffled().on()) {
        // Nothing is left where it stood: the world's own Jiggy comes with the fifth
        // of its Jinjos, wherever that is.
        randomizer::shuffled().empty(randomizer::Place::kKazooieJinjo, index);
        return true;
    }
    if (jinjos_in_world(world) == (1U << kJinjosPerWorld) - 1) {
        set_flag(kLastJinjoFlags + index, true);
    }
    return true;
}

uint32_t Save::jinjos_in_world(uint32_t world) const {
    if (world >= kWorldCount) return 0;
    return flag_bits(kJinjoFlags + world * kJinjosPerWorld, kJinjosPerWorld);
}

uint32_t Save::tokens_held() const { return progress_.tokens_held; }

bool Save::spend_tokens(uint32_t count) {
    if (progress_.tokens_held < count) return false;
    progress_.tokens_held = static_cast<uint8_t>(progress_.tokens_held - count);
    return true;
}

void Save::supply_jiggies(uint32_t count) {
    if (!enabled() || supply_given(kJiggySupply)) return;
    progress_.supplied_jiggies = static_cast<uint8_t>(std::min(count, 0xFFU));
    progress_.supplies_given |= kJiggySupply;
}

void Save::supply_tokens(uint32_t count) {
    if (!enabled() || supply_given(kTokenSupply)) return;
    progress_.tokens_held =
        static_cast<uint8_t>(std::min(progress_.tokens_held + count, 0xFFU));
    progress_.supplies_given |= kTokenSupply;
}

uint32_t Save::jiggies() const {
    if (!randomizer::shuffled().on()) return count_bits(progress_.jiggies);
    uint32_t count = randomizer::shuffled().found(randomizer::kKazooieJiggy);
    for (uint32_t world = 0; world < kWorldCount; world++) {
        count += flag(kJiggyFlags + randomizer::world_jiggy(world));
    }
    return count;
}

uint32_t Save::honeycombs() const {
    if (!randomizer::shuffled().on()) return count_bits(progress_.honeycombs);
    return randomizer::shuffled().found(randomizer::kKazooieHoneycomb);
}

uint32_t Save::notes_in_world(uint32_t world) const {
    uint32_t count = 0;
    for (uint32_t i = 0; i < kNotesPerWorld; i++) {
        count += flag(kNoteFlags + world * kNotesPerWorld + i);
    }
    return count;
}

uint32_t Save::note_score(uint32_t world) const {
    if (world >= kWorldCount) return 0;
    return std::max<uint32_t>(progress_.best_notes[world], notes_in_world(world));
}

uint32_t Save::note_score() const {
    uint32_t total = 0;
    for (uint32_t world = 0; world < kWorldCount; world++) total += note_score(world);
    return total;
}

void Save::add_level_seconds(uint32_t kazooie_level, uint32_t seconds) {
    if (!enabled() || kazooie_level == 0 ||
        kazooie_level > progress_.level_seconds.size()) {
        return;
    }
    uint16_t& total = progress_.level_seconds[kazooie_level - 1];
    total = static_cast<uint16_t>(std::min<uint32_t>(total + seconds, 0xFFFF));
}

Save& save() {
    static Save instance;
    return instance;
}

} // namespace tooie::kazooie
