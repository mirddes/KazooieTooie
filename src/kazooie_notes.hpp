#ifndef __TOOIE_KAZOOIE_NOTES_HPP__
#define __TOOIE_KAZOOIE_NOTES_HPP__

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Gives each of Kazooie's 900 musical notes a permanent number.
//
// Kazooie never told its notes apart: it stored only the best count for each
// world. Here a note is known by the map and position it has in the player's
// Kazooie ROM. Notes are numbered world by world, then by map number, then in
// the order the map file lists them, so the numbers are the same for everyone.
// Ten notes are dropped by huts instead of placed: five in Mumbo's Mountain and
// five in Bubblegloop Swamp. Those take the last five numbers of their world.
// Save files depend on this order: never change it.
namespace tooie::kazooie {

constexpr uint32_t kWorldCount = 9;
constexpr uint32_t kNotesPerWorld = 100;
constexpr uint32_t kNoteCount = kWorldCount * kNotesPerWorld;
constexpr uint32_t kMapCount = 0x9A;

struct NotePlace {
    uint8_t map = 0;
    std::array<int16_t, 3> position{};
};

// Kazooie's own level number for a map (1 to 0xD), or 0.
uint8_t level_of_map(uint32_t map);

// 0 to 8 for the nine worlds, in Kazooie's level order; -1 for anything else.
int world_of_level(uint32_t level);

class NoteTable {
public:
    // `read_layout` returns a map's unpacked layout file, or nothing.
    // Fails, leaving the table empty, unless every world has all its notes.
    bool build(
        const std::function<std::vector<uint8_t>(uint32_t map)>& read_layout,
        std::string& error);

    bool ready() const { return notes_.size() == kNoteCount; }

    // The number (0 to 899) of the note placed here, or -1.
    int find(uint32_t map, int x, int y, int z) const;

    // The number of a world's `index`th (0 to 4) note dropped by a hut, or -1.
    static int dropped(uint32_t world, uint32_t index);

    // Map 0 for a dropped note. `number` must be below kNoteCount and the table ready.
    const NotePlace& place(uint32_t number) const { return notes_[number]; }

    static uint32_t world_of(uint32_t number) { return number / kNotesPerWorld; }

private:
    std::vector<NotePlace> notes_;
};

} // namespace tooie::kazooie

#endif
