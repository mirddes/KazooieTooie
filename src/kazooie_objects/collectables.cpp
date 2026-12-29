#include "collectables.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "../kazooie_actors.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_notes.hpp"
#include "collectable_places.hpp"
#include "counter_pictures.hpp"
#include "extra_lives.hpp"
#include "object_ids.hpp"
#include "vile_counters.hpp"

namespace tooie::kazooie {
namespace {

constexpr uint32_t kFirstLayout = 0x71C;
constexpr uint32_t kKazooieNoteSprite = 0x6D6;
constexpr uint32_t kKazooieTokenSprite = 0x41A;
constexpr uint8_t kObject = 6; // category, the same in both games

// Notes are not among a layout's objects; see kNoteKeeperId.
constexpr uint16_t kPlaced[] = {
    kTurboTrainersId, kTokenId,      kJiggyId,     kHoneycombId,  kJinjoYellowId,
    kJinjoOrangeId,   kJinjoBlueId,  kJinjoPinkId, kJinjoGreenId, kWadingBootsId,
};

// Tooie's own shoes are Kazooie's, down to the number of seconds they last,
// which is the direction they are placed in.
constexpr uint16_t kTooieTurboTrainers = 0x21A;
constexpr uint16_t kTooieWadingBoots = 0x22E;

SpriteAnimation add_sprite(std::span<const uint8_t> rom, uint32_t kazooie_id,
                           uint16_t tooie_id, std::vector<Asset>& assets) {
    const std::vector<uint8_t> sprite = read_asset(rom, kazooie_id);
    std::string error;
    std::vector<uint8_t> converted = convert_sprite(sprite, error);
    if (converted.empty()) {
        std::fprintf(stderr, "[kazooie] sprite 0x%03X: %s\n", kazooie_id,
                     error.c_str());
        return {};
    }
    assets.push_back({tooie_id, std::move(converted)});
    return sprite_animation(sprite);
}

} // namespace

std::vector<Asset> start_collectables(std::span<const uint8_t> rom) {
    for (uint32_t map = 1; map < kMapCount; map++) {
        const std::vector<uint8_t> layout = read_asset(rom, kFirstLayout + map);
        if (layout.empty()) continue;
        if (!collectable_places().add_map(map, layout)) {
            std::fprintf(stderr, "[kazooie] cannot read the layout of map 0x%02X\n",
                         map);
        }
        life_places().add_map(map, layout);
    }
    std::fprintf(stderr, "[lives] %zu statues placed\n", life_places().placed());
    std::vector<Asset> assets;
    register_notes(add_sprite(rom, kKazooieNoteSprite, kNoteSprite, assets));
    register_token(add_sprite(rom, kKazooieTokenSprite, kTokenSprite, assets));
    start_counter_pictures(rom);
    start_vile_counters(rom);
    register_jiggy();
    register_honeycomb();
    register_extra_life();
    register_jinjos();
    register_loose_items();
    alias_actor(kTurboTrainersId, kTooieTurboTrainers);
    alias_actor(kWadingBootsId, kTooieWadingBoots);
    return assets;
}

std::vector<Record> collectable_records(uint32_t map,
                                        const std::vector<Record>& kazooie) {
    std::vector<Record> out;
    for (Record record : kazooie) {
        if (record.category != kObject) continue;
        if (std::ranges::find(kPlaced, record.id) == std::end(kPlaced)) continue;
        record.id = layout_actor_id(record.id);
        if (record.id == 0) continue;
        out.push_back(record);
    }
    if (world_of_level(level_of_map(map)) >= 0) {
        // The keeper puts out the map's notes; see music_note.cpp.
        Record keeper{};
        keeper.category = kObject;
        keeper.radius = 50;
        keeper.value = 100;
        keeper.id = layout_actor_id(kNoteKeeperId);
        if (keeper.id != 0) out.push_back(keeper);
    }
    return out;
}

} // namespace tooie::kazooie
