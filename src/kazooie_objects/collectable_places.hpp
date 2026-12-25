#ifndef __TOOIE_KAZOOIE_COLLECTABLE_PLACES_HPP__
#define __TOOIE_KAZOOIE_COLLECTABLE_PLACES_HPP__

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// Which Jiggy, honeycomb or Mumbo token is which.
//
// Kazooie's maps don't number them. They hold round zones, each with a number,
// and an object takes its number from the zone that it stands in.
namespace tooie::kazooie {

enum class Collectable { Jiggy, Honeycomb, Token };

class CollectablePlaces {
public:
    // Adds the zones of one map from its unpacked layout. False, adding none,
    // if the file isn't understood.
    bool add_map(uint32_t map, std::span<const uint8_t> layout);

    // Kazooie's number for the one standing here, from 1, or 0 if it has none.
    uint32_t number(Collectable kind, uint32_t map, float x, float y,
                    float z) const;

    // Kazooie's level that number `number` belongs to, or 0.
    uint32_t level(Collectable kind, uint32_t number) const;

private:
    struct Zone {
        std::array<int16_t, 3> centre;
        uint16_t radius;
        uint16_t id;
    };
    std::vector<std::vector<Zone>> maps_;
};

CollectablePlaces& collectable_places();

} // namespace tooie::kazooie

#endif
