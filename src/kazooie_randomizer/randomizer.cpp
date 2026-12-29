#include "randomizer.hpp"

#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "../kazooie_import.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_save.hpp"

namespace tooie::kazooie::randomizer {
namespace {

static_assert(kEmptiedBytes == std::tuple_size_v<decltype(Progress::emptied)>);

// The file beside the save. Only bytes, so it is the same on every computer.
struct Entry {
    std::array<uint8_t, 4> file_id{};
    std::array<uint8_t, 8> seed{};
    uint8_t first_power = 0;
    std::array<uint8_t, kDoorCount> behind_door{};
    std::array<Item, kLocationCount> items{};
    std::array<uint8_t, kEmptiedBytes> emptied{};
};
struct File {
    // The last two digits change with the order of kLocations or the meaning of Item.
    std::array<char, 8> mark = {'K', 'T', 'R', 'A', 'N', 'D', '0', '1'};
    std::array<Entry, kSaveSlots> slots{};
    std::array<uint8_t, 4> sum{};
};
static_assert(sizeof(File) == 12 + kSaveSlots * sizeof(Entry));

template <size_t N> std::array<uint8_t, N> bytes_of(uint64_t value) {
    std::array<uint8_t, N> bytes;
    for (size_t i = 0; i < N; i++) bytes[i] = static_cast<uint8_t>(value >> 8 * i);
    return bytes;
}

template <size_t N> uint64_t value_of(const std::array<uint8_t, N>& bytes) {
    uint64_t value = 0;
    for (size_t i = 0; i < N; i++) value |= uint64_t{bytes[i]} << 8 * i;
    return value;
}

// FNV-1a over all but the sum itself.
std::array<uint8_t, 4> sum_of(const File& file) {
    uint32_t hash = 0x811C9DC5U;
    const auto* const bytes = reinterpret_cast<const uint8_t*>(&file);
    for (size_t i = 0; i < offsetof(File, sum); i++) {
        hash = (hash ^ bytes[i]) * 0x01000193U;
    }
    return bytes_of<4>(hash);
}

std::filesystem::path beside(std::filesystem::path save, const std::string& ending) {
    save += ending;
    return save;
}

bool read_file(const std::filesystem::path& save, File& file) {
    std::ifstream in(beside(save, ".randomizer"), std::ios::binary);
    const std::vector<char> data{std::istreambuf_iterator<char>(in),
                                 std::istreambuf_iterator<char>()};
    if (data.size() != sizeof(File)) return false;
    File found;
    std::memcpy(&found, data.data(), sizeof(File));
    if (found.mark != File{}.mark || found.sum != sum_of(found)) return false;
    file = found;
    return true;
}

bool is_item(Item item) {
    return item <= kKazooieToken ||
           (item >= kTooieJinjo && item < kTooieJinjo + kFamilies) ||
           (item >= kKazooieJinjo && item < kKazooieJinjo + kKazooieWorlds) ||
           (item >= kPower && item < kPower + kPowerCount);
}

// The way into a world and the way out of it. Kazooie's maps are written as Kazooie
// numbers them, with kKazooie added.
struct Door {
    const char* name;
    uint16_t outside;  // where the door is
    uint16_t back;     // the entrance there, coming out of the world
    uint16_t inside;   // the world's first map
    uint16_t entrance; // the entrance there, going in
};
constexpr uint16_t kKazooie = 0x4000;
// Tooie's were read from its maps' own ways out. Kazooie's are from the list in
// kazooie_objects/world_exit.cpp and from core2/code_956B0.c in the decompilation.
constexpr std::array<Door, kDoorCount> kDoors = {{
    {"Mayahem Temple", 0x14F, 2, 0xB8, 10},
    {"Glitter Gulch Mine", 0x152, 2, 0xC7, 17},
    {"Witchyworld", 0x154, 2, 0xD6, 18},
    {"Jolly Roger's Lagoon", 0x155, 5, 0x1A7, 3},
    {"Terrydactyland", 0x15A, 2, 0x112, 23},
    {"Grunty Industries", 0x15C, 2, 0x100, 9},
    {"Hailfire Peaks", 0x155, 6, 0x127, 21},
    {"Cloud Cuckooland", 0x15A, 5, 0x136, 20},
    {"Mumbo's Mountain", kKazooie | 0x69, 0x2, kKazooie | 0x02, 0x5},
    {"Treasure Trove Cove", kKazooie | 0x6D, 0x4, kKazooie | 0x07, 0x4},
    {"Clanker's Cavern", kKazooie | 0x70, 0x2, kKazooie | 0x0B, 0x5},
    {"Bubblegloop Swamp", kKazooie | 0x72, 0x2, kKazooie | 0x0D, 0x2},
    {"Freezeezy Peak", kKazooie | 0x6F, 0x6, kKazooie | 0x27, 0x1},
    {"Gobi's Valley", kKazooie | 0x6E, 0x3, kKazooie | 0x12, 0x8},
    {"Click Clock Wood", kKazooie | 0x79, 0x6, kKazooie | 0x40, 0x7},
    {"Rusty Bucket Bay", kKazooie | 0x77, 0x2, kKazooie | 0x31, 0x10},
    {"Mad Monster Mansion", kKazooie | 0x75, 0x2, kKazooie | 0x1B, 0x14},
}};

uint32_t map_number(uint16_t written) {
    if ((written & kKazooie) == 0) return written;
    return tooie_map(static_cast<uint8_t>(written & 0xFF));
}

// Whether somebody in map `from` is in this world. Kazooie's pause menu leaves a
// world from any of its rooms.
bool in_world(size_t world, uint32_t from) {
    const Door& door = kDoors[world];
    if ((door.inside & kKazooie) == 0) return from == door.inside;
    const uint8_t map = kazooie_map(from);
    return map != 0 && world_of_level(level_of_map(map)) == static_cast<int>(world) - 8;
}

// Set from the options menu, read by the game.
std::mutex g_wanted_mutex;
std::optional<uint64_t> g_wanted_seed;

// Spaces around it and capitals make no difference.
std::optional<uint64_t> seed_of(std::string_view text) {
    constexpr std::string_view kSpaces = " \t\r\n";
    const size_t first = text.find_first_not_of(kSpaces);
    if (first == std::string_view::npos) return std::nullopt;
    text = text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
    uint64_t number = 0;
    const char* const end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, number);
    if (error == std::errc{} && stop == end) return number;
    uint64_t hash = 0xCBF29CE484222325U; // FNV-1a
    for (const char letter : text) {
        const bool capital = letter >= 'A' && letter <= 'Z';
        hash ^= static_cast<uint8_t>(capital ? letter - 'A' + 'a' : letter);
        hash *= 0x100000001B3U;
    }
    return hash;
}

} // namespace

bool Randomizer::on() const {
    return ready_ && save().start_kind() == StartKind::Randomizer;
}

void Randomizer::begin(uint64_t seed) {
    new_.clear();
    opened_ = true;
    if (ready_ && seed == seed_) return;
    placement_ = shuffle(seed);
    seed_ = seed;
    ready_ = true;
}

bool Randomizer::load(const std::filesystem::path& save_file, uint32_t slot,
                      uint32_t file_id) {
    new_.clear();
    ready_ = false;
    File file;
    if (!read_file(save_file, file)) return false;
    const Entry& entry = file.slots[slot];
    if (value_of(entry.file_id) != file_id || entry.first_power >= kPowerCount) return false;
    for (const Item item : entry.items) {
        if (!is_item(item)) return false;
    }
    for (const uint8_t world : entry.behind_door) {
        if (world >= kDoorCount) return false;
    }
    placement_ = {entry.items, entry.behind_door, entry.first_power};
    seed_ = value_of(entry.seed);
    save().set_emptied(entry.emptied);
    ready_ = true;
    opened_ = true;
    return true;
}

void Randomizer::store(const std::filesystem::path& save_file, uint32_t slot,
                       uint32_t file_id) const {
    File file;
    read_file(save_file, file);
    Entry& entry = file.slots[slot];
    const bool same = value_of(entry.file_id) == file_id;
    entry.file_id = bytes_of<4>(file_id);
    entry.seed = bytes_of<8>(seed_);
    entry.first_power = placement_.first_power;
    entry.behind_door = placement_.behind_door;
    entry.items = placement_.items;
    entry.emptied = save().progress().emptied;
    file.sum = sum_of(file);
    replace_file(beside(save_file, ".randomizer"),
                 std::span(reinterpret_cast<const uint8_t*>(&file), sizeof(File)));
    if (!same) write_list(save_file, slot);
}

// For a player who is stuck or curious.
void Randomizer::write_list(const std::filesystem::path& save_file, uint32_t slot) const {
    std::string text = "Where everything is in file ";
    text += static_cast<char>('A' + slot);
    text += "\nSeed " + std::to_string(seed_) + "\n\nThe first power: ";
    text += kPowers[placement_.first_power].name;
    text += "\n\nWhat is behind the door of each world\n";
    for (size_t i = 0; i < kDoorCount; i++) {
        text += std::string("  ") + kDoors[i].name + ": " +
                kDoors[placement_.behind_door[i]].name + "\n";
    }
    text += "\nWhat is in each place\n";
    for (size_t i = 0; i < kLocationCount; i++) {
        text += std::string("  ") + kLocations[i].name + ": " +
                name_of(placement_.items[i]) + "\n";
    }
    replace_file(beside(save_file, std::string(".randomizer-") +
                                       static_cast<char>('A' + slot) + ".txt"),
                 std::span(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
}

int Randomizer::find(Place place, uint32_t number) const {
    // Kinds and numbers are small: a table for each kind, made once.
    static const auto kIndex = [] {
        std::array<std::array<int16_t, 160>, 12> index;
        for (auto& row : index) row.fill(-1);
        for (size_t i = 0; i < kLocationCount; i++) {
            index[static_cast<size_t>(kLocations[i].place)][kLocations[i].number] =
                static_cast<int16_t>(i);
        }
        return index;
    }();
    const auto& row = kIndex[static_cast<size_t>(place)];
    return number < row.size() ? row[number] : -1;
}

bool Randomizer::emptied(size_t location) const {
    return (save().progress().emptied[location / 8] >> location % 8 & 1) != 0;
}

void Randomizer::empty(Place place, uint32_t number) {
    if (!on()) return;
    const int location = find(place, number);
    if (location < 0 || emptied(static_cast<size_t>(location))) return;
    save().set_emptied(static_cast<size_t>(location));
    new_.push_back(static_cast<uint16_t>(location));
    std::fprintf(stderr, "[random] %s: %s\n", kLocations[location].name,
                 name_of(placement_.items[location]));
}

uint32_t Randomizer::found(Item item) const {
    uint32_t count = 0;
    for (size_t i = 0; i < kLocationCount; i++) {
        count += placement_.items[i] == item && emptied(i);
    }
    return count;
}

std::vector<uint16_t> Randomizer::take_new() { return std::exchange(new_, {}); }
bool Randomizer::take_opened() { return std::exchange(opened_, false); }

Randomizer& shuffled() {
    static Randomizer instance;
    return instance;
}

const char* name_of(Item item) {
    static constexpr const char* kPlain[] = {
        "nothing", "a Jiggy (Tooie)", "an empty honeycomb (Tooie)", "a Cheato page",
        "5 notes (Tooie)", "a treble clef (20 notes, Tooie)", "a Jiggy (Kazooie)",
        "an empty honeycomb (Kazooie)", "a Mumbo token"};
    if (item < std::size(kPlain)) return kPlain[item];
    if (item >= kPower) return kPowers[item - kPower].name;
    static constexpr const char* kTooieJinjos[kFamilies] = {
        "a white Jinjo (Tooie)", "an orange Jinjo (Tooie)", "a yellow Jinjo (Tooie)",
        "a brown Jinjo (Tooie)", "a green Jinjo (Tooie)", "a red Jinjo (Tooie)",
        "a blue Jinjo (Tooie)", "a purple Jinjo (Tooie)", "a black Jinjo (Tooie)"};
    if (item < kKazooieJinjo) return kTooieJinjos[item - kTooieJinjo];
    static constexpr const char* kKazooieJinjos[kKazooieWorlds] = {
        "a Mumbo's Mountain Jinjo", "a Treasure Trove Cove Jinjo",
        "a Clanker's Cavern Jinjo", "a Bubblegloop Swamp Jinjo",
        "a Freezeezy Peak Jinjo", "a Gobi's Valley Jinjo",
        "a Click Clock Wood Jinjo", "a Rusty Bucket Bay Jinjo",
        "a Mad Monster Mansion Jinjo"};
    return kKazooieJinjos[item - kKazooieJinjo];
}

uint32_t lesson_for(uint32_t move) {
    if (!shuffled().on() || shuffled().find(Place::kLesson, move) < 0) return move;
    return kLessonFlags + move - kFirstMoveFlag;
}

void set_wanted_seed(std::string_view text) {
    const std::optional<uint64_t> seed = seed_of(text);
    std::lock_guard lock(g_wanted_mutex);
    g_wanted_seed = seed;
}

uint64_t new_seed() {
    if (const char* const wanted = std::getenv("KT_SEED")) {
        return std::strtoull(wanted, nullptr, 0);
    }
    {
        std::lock_guard lock(g_wanted_mutex);
        if (g_wanted_seed) return *g_wanted_seed;
    }
    std::random_device source;
    return uint64_t{source()} << 32 | source();
}

void redirect(uint32_t from, gpr& map, gpr& entrance) {
    if (!shuffled().on()) return;
    const auto& behind = shuffled().placement().behind_door;
    for (size_t i = 0; i < kDoorCount; i++) {
        const Door& door = kDoors[i];
        // Nothing but its door joins a world's first map to the map outside.
        if (map == map_number(door.inside) && from == map_number(door.outside)) {
            const Door& world = kDoors[behind[i]];
            std::fprintf(stderr, "[random] the door of %s leads to %s\n", door.name,
                         world.name);
            map = map_number(world.inside);
            entrance = world.entrance;
            return;
        }
        // Out of world i: to the door that it is behind.
        if (map == map_number(door.outside) && in_world(i, from)) {
            for (size_t at = 0; at < kDoorCount; at++) {
                if (behind[at] != i) continue;
                map = map_number(kDoors[at].outside);
                entrance = kDoors[at].back;
                return;
            }
        }
    }
}

} // namespace tooie::kazooie::randomizer
