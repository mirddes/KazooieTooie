#include "kazooie_text.hpp"

#include <iterator>

namespace tooie::kazooie {
namespace {

// Pictures and their places: D_8036C6C0 (src/core2/gc/zoombox.c) in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0). The
// voices are Tooie's nearest, until Kazooie's own are in.
constexpr Portrait kPortraits[] = {
    {0x816, -38, -27, 0x22}, {0x7E6, -14, 10, 0x53}, {0x7E6, -14, 10, 0x53}, {0x7E6, -14, 10, 0x53}, // 0x00
    {0x7EF, -12, 6, 0x0C}, {0x816, -38, -27, 0x22}, {0x80D, -18, 5, 0x01}, {0x815, -24, 5, 0x56}, // 0x04
    {0x81B, -14, 6, 0x53}, {0x80D, -18, 5, 0x01}, {0x81D, -19, 6, 0x53}, {0x827, -18, 8, 0x53}, // 0x08
    {0x7EF, -12, 6, 0x0C}, {0x7F4, -15, 7, 0x0D}, {0x7F4, -15, 7, 0x0E}, {0x7F0, -13, 6, 0x0F}, // 0x0C
    {0x7FC, -30, -15, 0x10}, {0x7F5, -19, 7, 0x53}, {0x7F2, -18, 9, 0x53}, {0x7F1, -17, 8, 0x53}, // 0x10
    {0x7FD, -30, -6, 0x53}, {0x7FE, -30, -5, 0x53}, {0x800, -15, 4, 0x53}, {0x7E6, -16, 10, 0x53}, // 0x14
    {0x7F9, -16, 6, 0x54}, {0x7F8, -16, 6, 0x54}, {0x7F6, -18, 7, 0x53}, {0x801, -19, 6, 0x53}, // 0x18
    {0x7FB, -34, -8, 0x53}, {0x7F7, -18, 6, 0x53}, {0x7FF, -30, -10, 0x53}, {0x7F3, -17, 6, 0x53}, // 0x1C
    {0x802, -14, 6, 0x11}, {0x803, -14, 6, 0x11}, {0x804, -14, 6, 0x11}, {0x805, -14, 6, 0x11}, // 0x20
    {0x806, -14, 6, 0x11}, {0x81B, -14, 6, 0x53}, {0x808, -20, 8, 0x10}, {0x81E, -14, 6, 0x53}, // 0x24
    {0x820, -18, 6, 0x53}, {0x81F, -18, 6, 0x53}, {0x825, -16, 6, 0x53}, {0x80F, -18, 3, 0x53}, // 0x28
    {0x810, -19, 4, 0x53}, {0x81D, -19, 6, 0x53}, {0x80E, -16, 4, 0x01}, {0x80D, -18, 5, 0x01}, // 0x2C
    {0x812, -17, 4, 0x53}, {0x809, -16, 5, 0x53}, {0x80C, -21, 2, 0x53}, {0x813, -18, 7, 0x53}, // 0x30
    {0x834, -16, 8, 0x53}, {0x828, -18, 8, 0x10}, {0x839, -19, 5, 0x53}, {0x832, -17, 3, 0x53}, // 0x34
    {0x82A, -15, 7, 0x53}, {0x836, -19, 7, 0x53}, {0x82F, -17, 7, 0x54}, {0x814, -18, 7, 0x53}, // 0x38
    {0x817, -15, 6, 0x53}, {0x846, -17, 5, 0x53}, {0x838, -15, 10, 0x53}, {0x830, -16, 5, 0x53}, // 0x3C
    {0x83A, -15, 5, 0x53}, {0x816, -38, -27, 0x22}, {0x815, -24, 5, 0x56}, {0x83C, -14, 6, 0x47}, // 0x40
    {0x835, -18, 8, 0x53}, {0x83B, -17, 7, 0x53}, {0x826, -19, 7, 0x53}, {0x82C, -20, 6, 0x53}, // 0x44
    {0x822, -20, 6, 0x53}, {0x840, -18, 5, 0x53}, {0x848, -18, 6, 0x53}, {0x821, -19, 7, 0x53}, // 0x48
    {0x818, -17, 8, 0x53}, {0x837, -17, 8, 0x53}, {0x847, -18, 7, 0x53}, {0x82D, -17, 5, 0x53}, // 0x4C
    {0x831, -16, 5, 0x53}, {0x843, -15, 6, 0x3C}, {0x83F, -16, 8, 0x53}, {0x83F, -16, 8, 0x53}, // 0x50
    {0x83F, -16, 8, 0x53}, {0x83E, -18, 7, 0x53}, {0x7FA, -19, 7, 0xA4}, {0x82E, -19, 5, 0x56}, // 0x54
    {0x815, -24, 5, 0x56}, {0x845, -18, 7, 0x53}, {0x83D, -16, 7, 0x53}, {0x842, -16, 5, 0x57}, // 0x58
    {0x823, -19, 7, 0x53}, {0x824, -19, 7, 0x53}, {0x82B, -16, 5, 0x53}, {0x841, -20, 8, 0x56}, // 0x5C
    {0x844, -24, 5, 0x53}, {0x7EF, -12, 6, 0x0C}, {0x7F4, -15, 7, 0x0D}, {0x815, -24, 5, 0x56}, // 0x60
    {0x833, -17, 6, 0xA4}, {0x7E7, -16, 10, 0x0C}, {0x816, -38, -27, 0x22}, {0x849, -18, 5, 0x53}, // 0x64
    {0x84A, -14, 10, 0x53}, {0x84B, -14, 10, 0x53}, {0x84C, -14, 10, 0x53}, // 0x68
};
static_assert(std::size(kPortraits) == kPortraitCount);

// Each entry is a command, a length and that many characters. A command from
// 0x80 up is a portrait, and its characters are what it says.
constexpr uint8_t kFirstPortrait = 0x80;
constexpr uint32_t kPortraitOffset = 0xC; // command 0x80 is portrait 0xC
constexpr size_t kHeader = 3;

// Kazooie's commands.
enum KazooieCommand : uint8_t {
    kAskThenStay = 1,
    kStayOpen = 2,
    kAskThenClose = 3,
    kClose = 4,
    kShrink = 5,
    kShrinkIfNeeded = 6,
    kTrigger = 7,
    kWordsToFill = 8,
    kNumberToFill = 9,
};

// Tooie's. Its 3 means that the portrait's number is in the next byte.
constexpr uint8_t kTooieAsk = 2; // with which pair of answers to offer
constexpr uint8_t kTooieWidePortrait = 3;
constexpr uint8_t kTooieStayOpen = 4;
constexpr uint8_t kTooieClose = 5;
constexpr uint8_t kTooieShrink = 6;
constexpr uint8_t kTooieShrinkIfNeeded = 7;
constexpr uint8_t kTooieTrigger = 8;
constexpr uint8_t kTooieWordsToFill = 0xA;
constexpr uint8_t kTooieNumberToFill = 0xB;
constexpr uint32_t kWidePortraitOffset = 0x81; // byte 0 is portrait 0x81

} // namespace

const Portrait& portrait(uint32_t index) { return kPortraits[index]; }

std::vector<uint8_t> convert_text(std::span<const uint8_t> in,
                                  bool (*has_picture)(uint32_t)) {
    if (in.size() < kHeader || in[0] != 1 || in[1] != kHeader || in[2] != 0) {
        return {};
    }
    std::vector<uint8_t> out;
    size_t at = kHeader;
    for (int box = 0; box < 2; box++) {
        if (at >= in.size()) return {};
        uint32_t entries = in[at++];
        const size_t count_at = out.size();
        out.push_back(0);
        const uint32_t kazooie_entries = entries;
        const auto add = [&](uint8_t command, std::span<const uint8_t> words) {
            out.push_back(command);
            out.push_back(static_cast<uint8_t>(words.size()));
            out.insert(out.end(), words.begin(), words.end());
        };
        static constexpr uint8_t kNoWords[] = {0};
        static constexpr uint8_t kYesOrNo[] = {0, 0}; // Tooie's first pair
        for (uint32_t i = 0; i < kazooie_entries; i++) {
            if (at + 2 > in.size() || at + 2 + in[at + 1] > in.size()) return {};
            const uint8_t command = in[at];
            const auto words = in.subspan(at + 2, in[at + 1]);
            at += 2 + words.size();
            if (command >= kFirstPortrait) {
                const uint32_t index = command - kFirstPortrait + kPortraitOffset;
                if (index < kPortraitCount && has_picture(index)) {
                    out.push_back(kTooieWidePortrait);
                    add(static_cast<uint8_t>(kPortraitBase + index -
                                             kWidePortraitOffset),
                        words);
                } else {
                    add(kFirstPortrait + kNoPortrait - kPortraitOffset, words);
                }
                continue;
            }
            switch (command) {
            case kAskThenStay:
            case kAskThenClose:
                // Kazooie asks and then does one or the other. Tooie only asks.
                add(kTooieAsk, kYesOrNo);
                add(command == kAskThenStay ? kTooieStayOpen : kTooieClose,
                    kNoWords);
                entries++;
                break;
            case kStayOpen: add(kTooieStayOpen, words); break;
            case kClose: add(kTooieClose, words); break;
            case kShrink: add(kTooieShrink, words); break;
            case kShrinkIfNeeded: add(kTooieShrinkIfNeeded, words); break;
            case kTrigger: add(kTooieTrigger, words); break;
            case kWordsToFill: add(kTooieWordsToFill, words); break;
            case kNumberToFill: add(kTooieNumberToFill, words); break;
            default: return {};
            }
        }
        if (entries > 0xFF) return {};
        out[count_at] = static_cast<uint8_t>(entries);
    }
    return out;
}

} // namespace tooie::kazooie
