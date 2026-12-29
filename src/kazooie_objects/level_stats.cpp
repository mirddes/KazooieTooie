#include "level_stats.hpp"

#include <bit>

#include "extra_lives.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kHoneycombs = 24;
constexpr uint32_t kTokens = 115;
constexpr uint32_t kJiggyLevels = 10; // the lair's too; Spiral Mountain has none

Tally count(const Save& save, const CollectablePlaces& places, Collectable kind,
            uint32_t flags, uint32_t numbers, uint32_t level) {
    Tally tally;
    for (uint32_t number = 1; number <= numbers; number++) {
        if (places.level(kind, number) != level) continue;
        tally.total++;
        tally.found += save.flag(flags + number);
    }
    return tally;
}

} // namespace

LevelStats& LevelStats::operator+=(const LevelStats& other) {
    jiggies += other.jiggies;
    honeycombs += other.honeycombs;
    tokens += other.tokens;
    notes += other.notes;
    jinjos += other.jinjos;
    lives += other.lives;
    seconds += other.seconds;
    return *this;
}

LevelStats level_stats(const Save& save, const CollectablePlaces& places,
                       uint32_t level) {
    LevelStats stats;
    if (level == 0 || level > save.progress().level_seconds.size()) return stats;
    stats.seconds = save.progress().level_seconds[level - 1];
    if (level <= kJiggyLevels) {
        // Kazooie numbers them ten to a level (src/core2/jiggyscore.c).
        stats.jiggies.total = kJiggiesPerLevel;
        for (uint32_t i = 0; i < kJiggiesPerLevel; i++) {
            stats.jiggies.found += save.flag(kJiggyFlags + jinjo_jiggy(level) + i);
        }
    }
    stats.honeycombs = count(save, places, Collectable::Honeycomb,
                             kHoneycombFlags, kHoneycombs, level);
    stats.tokens =
        count(save, places, Collectable::Token, kTokenFlags, kTokens, level);
    for (uint32_t number = 0; number < kLifeNumbers; number++) {
        if (life_places().level(number) != level) continue;
        stats.lives.total++;
        stats.lives.found += save.life_found(number);
    }
    if (const int found = world_of_level(level); found >= 0) {
        const auto world = static_cast<uint32_t>(found);
        stats.notes = {save.note_score(world), kNotesPerWorld};
        // Saves from before Jinjos were kept show them by the Jiggy they gave.
        const bool all = save.flag(kJiggyFlags + jinjo_jiggy(level));
        stats.jinjos = {all ? kJinjosPerWorld
                            : static_cast<uint32_t>(
                                  std::popcount(save.jinjos_in_world(world))),
                        kJinjosPerWorld};
    }
    return stats;
}

LevelStats total_stats(const Save& save, const CollectablePlaces& places) {
    LevelStats total;
    for (const uint8_t level : kLevelsInOrder) {
        total += level_stats(save, places, level);
    }
    return total;
}

bool level_visited(const LevelStats& stats) {
    return stats.seconds != 0 || stats.jiggies.found != 0 ||
           stats.honeycombs.found != 0 || stats.tokens.found != 0 ||
           stats.notes.found != 0 || stats.jinjos.found != 0 ||
           stats.lives.found != 0;
}

} // namespace tooie::kazooie
