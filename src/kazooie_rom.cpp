#include "kazooie_rom.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <span>
#include <system_error>

namespace tooie::kazooie {
namespace {

namespace fs = std::filesystem;

constexpr size_t kRomSize = 0x1000000;
constexpr size_t kHeaderSize = 0x40;
constexpr uint32_t kCrc1 = 0xA4BF9306;
constexpr uint32_t kCrc2 = 0xBF0CDFD1;
// Beside Tooie's own copy, bt.n64.us.1.0.z64.
constexpr const char* kKeptName = "bk.n64.us.1.0.z64";

uint32_t be32(std::span<const uint8_t> b, size_t off) {
    return (uint32_t{b[off]} << 24) | (uint32_t{b[off + 1]} << 16) |
           (uint32_t{b[off + 2]} << 8) | b[off + 3];
}

// Puts a ROM, or the start of one, in .z64 order. False if it is not a ROM.
bool to_z64(std::span<uint8_t> data) {
    size_t unit = 0;
    switch (be32(data, 0)) {
        case 0x80371240: unit = 1; break; // .z64
        case 0x37804012: unit = 2; break; // .v64
        case 0x40123780: unit = 4; break; // .n64
        default: return false;
    }
    if (unit > 1) {
        for (size_t i = 0; i + unit <= data.size(); i += unit) {
            std::reverse(data.begin() + i, data.begin() + i + unit);
        }
    }
    return true;
}

RomKind kind_of(std::span<const uint8_t> header, uintmax_t size) {
    char name[21] = {};
    std::memcpy(name, header.data() + 0x20, 20);
    for (char& c : name) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (c == '-') c = ' ';
    }
    const bool good = size == kRomSize && be32(header, 0x10) == kCrc1 &&
                      be32(header, 0x14) == kCrc2;
    if (good) return RomKind::Good;
    if (std::strncmp(name, "BANJO KAZOOIE", 13) == 0) return RomKind::WrongVersion;
    if (std::strncmp(name, "BANJO TOOIE", 11) == 0) return RomKind::Tooie;
    return RomKind::Other;
}

} // namespace

RomKind check_rom(const fs::path& path) {
    std::error_code error;
    const uintmax_t size = fs::file_size(path, error);
    std::ifstream file(path, std::ios::binary);
    if (error || !file) return RomKind::Unreadable;
    if (size < kHeaderSize) return RomKind::Other;
    std::array<uint8_t, kHeaderSize> header{};
    if (!file.read(reinterpret_cast<char*>(header.data()), header.size())) {
        return RomKind::Unreadable;
    }
    return to_z64(header) ? kind_of(header, size) : RomKind::Other;
}

std::vector<uint8_t> load_rom(const fs::path& path) {
    if (check_rom(path) != RomKind::Good) return {};
    std::vector<uint8_t> rom(kRomSize);
    std::ifstream file(path, std::ios::binary);
    if (!file.read(reinterpret_cast<char*>(rom.data()), rom.size())) return {};
    return to_z64(rom) ? rom : std::vector<uint8_t>{};
}

FoundRom find_rom(const fs::path& folder) {
    FoundRom found;
    // True once a good one is found. Remembers the first wrong version.
    const auto look_at = [&found](const fs::path& path) {
        const RomKind kind = check_rom(path);
        if (kind == RomKind::Good) {
            found = {path, {}};
            return true;
        }
        if (kind == RomKind::WrongVersion && found.wrong_version.empty()) {
            found.wrong_version = path;
        }
        return false;
    };

    if (const char* chosen = std::getenv("KT_KAZOOIE_ROM")) {
        look_at(chosen);
        return found;
    }

    std::error_code error;
    std::vector<fs::path> folders{folder};
    const fs::path beside = fs::current_path(error);
    if (!error && !fs::equivalent(folder, beside, error)) folders.push_back(beside);
    for (const char* name : {"kazooie.z64", kKeptName}) {
        for (const fs::path& place : folders) {
            if (look_at(place / name)) return found;
        }
    }
    for (const fs::path& place : folders) {
        std::vector<fs::path> files;
        fs::directory_iterator entry(place, fs::directory_options::skip_permission_denied, error);
        for (; !error && entry != fs::directory_iterator(); entry.increment(error)) {
            std::error_code ignored;
            // Every version of Kazooie has this size.
            if (entry->is_regular_file(ignored) && entry->file_size(ignored) == kRomSize) {
                files.push_back(entry->path());
            }
        }
        std::sort(files.begin(), files.end());
        for (const fs::path& path : files) {
            if (look_at(path)) return found;
        }
    }
    return found;
}

bool keep_rom(const fs::path& picked, const fs::path& folder) {
    const std::vector<uint8_t> rom = load_rom(picked);
    if (rom.empty()) return false;
    const fs::path kept = folder / kKeptName;
    if (check_rom(kept) == RomKind::Good) return true;
    // Under another name first, so that a full disk never leaves half a ROM.
    fs::path unfinished = kept;
    unfinished += ".part";
    std::error_code error;
    {
        std::ofstream file(unfinished, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char*>(rom.data()),
                   static_cast<std::streamsize>(rom.size()));
        file.close();
        if (!file) {
            fs::remove(unfinished, error);
            return false;
        }
    }
    fs::rename(unfinished, kept, error);
    if (error) {
        std::error_code ignored;
        fs::remove(unfinished, ignored);
        return false;
    }
    return true;
}

std::string rom_problem(RomKind kind) {
    switch (kind) {
        case RomKind::Good:
            return {};
        case RomKind::WrongVersion:
            return "This is Banjo-Kazooie, but the wrong version.\n"
                   "You need the USA version, 1.0. European, Japanese and 1.1 ROMs don't work.";
        case RomKind::Tooie:
            return "This is Banjo-Tooie. Pick your Banjo-Kazooie ROM here.";
        case RomKind::Unreadable:
            return "This file can't be opened.";
        case RomKind::Other:
            break;
    }
    return "This isn't a Banjo-Kazooie ROM.\n"
           "If it is a zip, unzip it first and pick the file inside.";
}

} // namespace tooie::kazooie
