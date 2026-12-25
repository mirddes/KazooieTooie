#include "lair_characters.hpp"

#include <random>

#include "../kazooie_save.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kPatternSet = kProgressFlags + 0x5C;
constexpr uint32_t kPattern = kProgressFlags + 0xD3; // eight bits
constexpr uint32_t kAnswersSettled = kVolatileFlags + 0x62;
constexpr uint32_t kAnswers = kVolatileFlags + 0x26;
constexpr uint32_t kQuestions = 30;

} // namespace

void start_lair_characters() {
    register_brentilda();
    register_lair_cheato();
    register_grunty_taunts();
}

// From gzquiz_initGruntyQuestions in lair/ch/brentilda.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0). The flags mean the
// same as Kazooie's, but its random numbers are not reproduced.
void settle_quiz_answers() {
    if (!save().flag(kPatternSet)) {
        save().set_flag_bits(kPattern, std::random_device{}() & 0xFF, 8);
        save().set_flag(kPatternSet, true);
        save().set_flag(kAnswersSettled, false);
    }
    if (save().flag(kAnswersSettled)) return;
    std::mt19937 numbers(save().flag_bits(kPattern, 8)); // the same everywhere
    for (uint32_t question = 0; question < kQuestions; question++) {
        save().set_flag_bits(kAnswers + 2 * question, numbers() % 3, 2);
    }
    save().set_flag(kAnswersSettled, true);
}

} // namespace tooie::kazooie
