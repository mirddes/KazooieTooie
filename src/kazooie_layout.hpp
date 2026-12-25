#ifndef __TOOIE_KAZOOIE_LAYOUT_HPP__
#define __TOOIE_KAZOOIE_LAYOUT_HPP__

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// Turns a Kazooie map's layout (its entrances, doors and objects) into the
// format of Tooie's. The format is written up in tooie-layout-format.md.
namespace tooie::kazooie {

struct Record {
    int16_t position[3];
    uint16_t radius;
    uint8_t category;
    uint16_t id;
    uint16_t yaw;   // degrees
    uint32_t value; // a scale in percent, or a door's entrance number
    uint16_t flags = 0x100;
    // Kazooie's last word. In an enemy's area, bit 7 says that there are walls in it.
    uint32_t last_word = 0;
};

// A camera that a region (a record of category 9) switches to by its number.
struct Camera {
    uint16_t id;
    uint8_t type; // the same numbers in both games, see kFixedCamera and on
    std::vector<uint8_t> fields; // already as Tooie keeps them
};

// A tree, a tuft of grass or another piece of scenery that never does anything.
// Both games keep these in the same way: a u16 with the number in its top 12
// bits, then how it is turned or coloured, s16[3] position at 4, scale at 0xA
// and flags at 0xB. Only the numbers mean something else.
using Prop = std::array<uint8_t, 12>;

// A prop's number in a converted layout is Kazooie's plus this. Tooie's own
// numbers end long before it. tooie_kz_prop turns it into an asset.
constexpr uint16_t kKazooieProps = 0x800;
constexpr uint32_t kFirstPropModel = 0x2D1; // Kazooie's assets for number 0
constexpr uint32_t kFirstPropSprite = 0x572;

// Tooie's asset for one of Kazooie's prop numbers, or 0 if there is none.
uint16_t prop_asset(uint32_t number, bool is_model);

// A record as it is in Kazooie's file, by words. Those with bit 0 of the fourth
// halfword set are the points of the paths that objects and cameras follow.
using RawRecord = std::array<uint32_t, 5>;

// Reads the records of a Kazooie layout. False if the file isn't understood.
// Pads that Kazooie keeps among its scenery are records too.
// Its cameras go in `cameras`, which stays empty if they aren't understood.
// Its scenery goes in `props`, already as Tooie keeps it.
// Every record, with those that `records` leaves out, goes in `places`.
bool read_layout(std::span<const uint8_t> file, std::vector<Record>& records,
                 std::vector<Camera>* cameras = nullptr,
                 std::vector<Prop>* props = nullptr,
                 std::vector<RawRecord>* places = nullptr);

// The number that Tooie knows a Kazooie map by, or 0 if it isn't there.
using MapNumber = uint32_t (*)(uint8_t kazooie_map);

// Keeps the entrances, the doors and the objects that have been ported, renumbered
// for Tooie. Leaves out the rest. Regions stay if their camera is in `cameras`.
std::vector<Record> convert_records(const std::vector<Record>& kazooie,
                                    MapNumber map_number,
                                    const std::vector<Camera>& cameras = {});

// The same for the lobby at the start of the lair. It replaces the layout of
// Tooie's own lair, and keeps that map's way in and out, and Cheato.
std::vector<Record> convert_lobby(const std::vector<Record>& kazooie,
                                  MapNumber map_number,
                                  const std::vector<Camera>& cameras = {});

// The lights that Kazooie brightens a few of its darker rooms with, as they are
// in its layout: 36 bytes each. Tooie keeps a light in the same way.
std::vector<uint8_t> read_lights(std::span<const uint8_t> file);

std::vector<uint8_t> write_layout(const std::vector<Record>& records,
                                  const std::vector<uint8_t>& lights = {},
                                  const std::vector<Camera>& cameras = {},
                                  const std::vector<Prop>& props = {});

} // namespace tooie::kazooie

#endif
