#ifndef __TOOIE_KAZOOIE_ROM_HPP__
#define __TOOIE_KAZOOIE_ROM_HPP__

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// Finds the player's own Banjo-Kazooie ROM. What a file is called never
// matters, only what is in it, in any of the three byte orders.
namespace tooie::kazooie {

enum class RomKind {
    Good,         // Banjo-Kazooie (USA) 1.0
    WrongVersion, // Banjo-Kazooie, but another version of it
    Tooie,        // Banjo-Tooie, picked by mistake
    Other,        // anything else
    Unreadable,   // the file can't be opened
};

// Only reads the start of the file.
RomKind check_rom(const std::filesystem::path& path);

// The whole ROM in .z64 order. Empty unless check_rom() says Good.
std::vector<uint8_t> load_rom(const std::filesystem::path& path);

struct FoundRom {
    std::filesystem::path path;         // empty if there is none
    std::filesystem::path wrong_version; // one that can't be used, if there is no other
};

// Looks at KT_KAZOOIE_ROM if that is set, else in `folder` and beside the
// program: `kazooie.z64` first, then the one the player picked, then any file.
FoundRom find_rom(const std::filesystem::path& folder);

// Keeps a copy of a ROM the player picked in `folder`, as the launcher does
// with Tooie's. Never replaces a file of the player's. False if it can't.
bool keep_rom(const std::filesystem::path& picked,
              const std::filesystem::path& folder);

// What to tell the player about a file they picked. Empty for Good.
std::string rom_problem(RomKind kind);

} // namespace tooie::kazooie

#endif
