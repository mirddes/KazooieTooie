#include "shuffle.hpp"

#include <algorithm>
#include <bit>
#include <numeric>
#include <utility>
#include <vector>

namespace tooie::kazooie::randomizer {
namespace {

// Kazooie's moves that Bottles teaches in Spiral Mountain, with eggs, the Beak Buster
// and the Talon Trot: enough for the lair up to Mumbo's Mountain and all of that
// world. The next has flight and the shock spring too.
constexpr uint64_t kMountainPowers = 0xCEFD;
constexpr uint64_t kCovePowers = 0xDFFD;
// The picture of Mumbo's Mountain takes one Jiggy. By the time that of Treasure Trove
// Cove is full the player may have filled the next one instead: 1 + 2 + 5.
constexpr uint32_t kMountainJiggies = 1;
constexpr uint32_t kCoveJiggies = 8;

// SplitMix64: the standard library's distributions differ between compilers.
class Random {
public:
    explicit Random(uint64_t seed) : state_(seed) {}
    uint64_t next() {
        uint64_t z = state_ += 0x9E3779B97F4A7C15U;
        z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9U;
        z = (z ^ z >> 27) * 0x94D049BB133111EBU;
        return z ^ z >> 31;
    }
    size_t below(size_t limit) { return static_cast<size_t>(next() % limit); }
    template <class Range> void shuffle(Range&& range) {
        for (size_t i = range.size(); i > 1; i--) {
            std::swap(range[i - 1], range[below(i)]);
        }
    }

private:
    uint64_t state_;
};

struct Held {
    uint64_t powers = 0;
    uint32_t jiggies = 1; // King Jingaling's
    uint32_t notes = 0;
    uint32_t kazooie_jiggies = 0;
    uint32_t worlds = 0;

    void add(Item item) {
        if (item >= kPower) powers |= uint64_t{1} << (item - kPower);
        else if (item == kJiggy) jiggies++;
        else if (item == kNest) notes += 5;
        else if (item == kTreble) notes += 20;
        else if (item == kKazooieJiggy) kazooie_jiggies++;
    }

    bool meets(Needs needs) const {
        return std::ranges::any_of(needs, [this](const Need& need) {
            return (need.powers & ~powers) == 0 && (need.worlds & ~worlds) == 0 &&
                   need.jiggies <= jiggies && need.notes <= notes;
        });
    }
};

constexpr uint32_t bit(World world) { return 1U << world; }

// The bit of the world behind mixed door `number`.
constexpr uint32_t world_bit(uint8_t number) {
    return number < 8 ? 1U << number : 1U << (kMumbosMountain + number - 8);
}

bool can_open(const Held& held, size_t door) {
    if (door < 8) return held.meets(kTooieDoors[door]);
    if (door == 8) {
        return (kMountainPowers & ~held.powers) == 0 &&
               held.kazooie_jiggies >= kMountainJiggies;
    }
    // The way there has a note door for 50, and Kazooie's notes stay where they are.
    return (kCovePowers & ~held.powers) == 0 && held.kazooie_jiggies >= kCoveJiggies &&
           (held.worlds & bit(kMumbosMountain)) != 0;
}

void open_worlds(Held& held, const Placement& placement) {
    for (bool more = true; more;) {
        const uint32_t before = held.worlds;
        for (size_t door = 0; door < kMixedDoors; door++) {
            if (can_open(held, door)) held.worlds |= world_bit(placement.behind_door[door]);
        }
        if (held.meets(kTooieDoors[kCauldronKeep])) held.worlds |= bit(kCauldronKeep);
        more = held.worlds != before;
    }
}

// Takes everything that can be reached. `reached` gets every location that was.
// Returns the rounds it took until the end could be won, or 0.
uint32_t explore(Held& held, const Placement& placement,
                 std::array<bool, kLocationCount>& reached) {
    uint32_t won = 0;
    for (uint32_t round = 1;; round++) {
        open_worlds(held, placement);
        if (won == 0 && held.meets(kGoal)) won = round;
        Held next = held;
        bool more = false;
        for (size_t i = 0; i < kLocationCount; i++) {
            if (reached[i] || !held.meets(kLocations[i].needs)) continue;
            reached[i] = true;
            next.add(placement.items[i]);
            more = true;
        }
        if (!more) return won;
        held = next;
    }
}

// Kazooie's worlds that the rules don't cover get what does no harm if it cannot be
// reached: Kazooie's own things, and what Tooie can be finished without.
bool harmless(Item item) {
    return item == kHoneycomb || item == kCheatoPage ||
           (item >= kKazooieJiggy && item <= kKazooieToken) ||
           (item >= kKazooieJinjo && item < kPower);
}

bool uncharted(const Location& location) {
    return location.needs.empty() && location.place != Place::kTooieJiggy;
}

struct Pool {
    std::vector<Item> sure; // must all be within reach
    std::vector<Item> spare;
};

Pool make_pool(uint8_t first_power) {
    Pool pool;
    for (uint8_t i = 0; i < kPowerCount; i++) {
        if (i != first_power) pool.sure.push_back(static_cast<Item>(kPower + i));
    }
    uint32_t jiggies = 0;
    uint32_t nests = 0;
    uint32_t kazooie_jiggies = 0;
    for (const Location& location : kLocations) {
        const Item item = location.usual;
        if (item >= kPower || item == kNothing) continue;
        const bool sure = (item == kJiggy && jiggies++ < kSureJiggies) ||
                          (item == kNest && nests++ < kSureNests) || item == kTreble ||
                          (item == kKazooieJiggy &&
                           kazooie_jiggies++ < kSureKazooieJiggies);
        (sure ? pool.sure : pool.spare).push_back(item);
    }
    // There are more powers than there are lessons and glowbos. Mumbo's tokens make
    // room, as there are more of them than his magic costs.
    while (pool.sure.size() + pool.spare.size() > kLocationCount) {
        pool.spare.erase(std::ranges::find(pool.spare, kKazooieToken));
    }
    // One less is wanted when the first power is taken out.
    while (pool.sure.size() + pool.spare.size() < kLocationCount) {
        pool.spare.push_back(kKazooieToken);
    }
    return pool;
}

// The powers that alone open the door nearest to the start.
std::vector<uint8_t> first_powers() {
    std::vector<uint8_t> found;
    for (const Need& need : kTooieDoors[kMayahemTemple]) {
        if (!std::has_single_bit(need.powers) || need.worlds != 0) continue;
        found.push_back(static_cast<uint8_t>(std::countr_zero(need.powers)));
    }
    return found;
}

// Puts each thing somewhere that can be reached with all those not yet put away.
// False if it paints itself into a corner.
bool place_sure(Random& random, Placement& placement, std::vector<Item> items,
                std::array<bool, kLocationCount>& filled) {
    while (!items.empty()) {
        const Item item = items.back();
        items.pop_back();
        Held held;
        held.powers = uint64_t{1} << placement.first_power;
        for (Item other : items) held.add(other);
        std::array<bool, kLocationCount> reached{};
        explore(held, placement, reached);
        std::vector<size_t> open;
        for (size_t i = 0; i < kLocationCount; i++) {
            if (reached[i] && !filled[i]) open.push_back(i);
        }
        if (open.empty()) return false;
        const size_t at = open[random.below(open.size())];
        placement.items[at] = item;
        filled[at] = true;
    }
    return true;
}

std::optional<Placement> attempt(Random& random) {
    Placement placement;
    std::iota(placement.behind_door.begin(), placement.behind_door.end(), uint8_t{0});
    random.shuffle(std::span(placement.behind_door).first(kMixedDoors));
    random.shuffle(std::span(placement.behind_door).subspan(kMixedDoors));
    const std::vector<uint8_t> first = first_powers();
    placement.first_power = first[random.below(first.size())];

    Pool pool = make_pool(placement.first_power);
    // The powers are put away first, as they have the fewest places to go, so they
    // are at the back.
    random.shuffle(pool.sure);
    std::ranges::stable_partition(pool.sure, [](Item item) { return item < kPower; });
    std::array<bool, kLocationCount> filled{};
    if (!place_sure(random, placement, pool.sure, filled)) return std::nullopt;

    random.shuffle(pool.spare);
    std::ranges::stable_partition(pool.spare, harmless);
    auto next = pool.spare.begin();
    std::vector<size_t> rest;
    for (size_t i = 0; i < kLocationCount; i++) {
        if (filled[i]) continue;
        if (uncharted(kLocations[i])) placement.items[i] = *next++;
        else rest.push_back(i);
    }
    random.shuffle(rest);
    for (size_t i : rest) placement.items[i] = *next++;
    return placement;
}

} // namespace

Placement shuffle(uint64_t seed) {
    Random random(seed);
    for (;;) {
        const std::optional<Placement> placement = attempt(random);
        if (placement && finish(*placement)) return *placement;
    }
}

std::optional<uint32_t> finish(const Placement& placement) {
    Held held;
    held.powers = uint64_t{1} << placement.first_power;
    std::array<bool, kLocationCount> reached{};
    const uint32_t won = explore(held, placement, reached);
    if (won == 0) return std::nullopt;
    return won;
}

} // namespace tooie::kazooie::randomizer
