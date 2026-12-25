#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "collectables.hpp"
#include "egg_kinds.hpp"
#include "object_ids.hpp"

// The blue eggs, red feathers and gold feathers that lie about in Kazooie's
// maps. From ba/marker.c, ch/collectible.c and code_A5BC0.c in the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// They are pieces of scenery in both games' sense, over a hundred in some maps,
// so Tooie draws and turns them by itself. Its player takes no notice of
// scenery, so one object in each map, the keeper, watches for a touch. It then
// hides the piece, as Kazooie does, and gives what Tooie's own nests give, one
// at a time. They are all back the next time the map loads, also as in Kazooie.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kKeeperMarker = 0x158; // as for Tooie's unseen objects

struct Kind {
    uint32_t sprite; // Kazooie's
    uint32_t item;   // Tooie's, from the table in chnests
    uint32_t sparkle;
    int tune;         // Kazooie's enum comusic_e
    float touch_size; // how large the picture is, as func_80331D20 has it
    uint32_t first_time; // file progress flag of its text
};
constexpr Kind kKinds[] = {
    {kBlueEggSprite, 0x40, 3, 0x0C, 146.875F, 0x5},
    {0x580, 0x46, 4, 0x0B, 147.65625F, 0x6},
    {0x6D1, 0x47, 5, 0x14, 147.65625F, 0x7},
};

// The player is a line from the feet up, this thick.
constexpr float kPlayerHeight = 90.0F;
constexpr float kPlayerRadius = 32.0F;

constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kMayCollect = 0x800F4B4C; // player number
constexpr uint32_t kGiveItem = 0x800F7664;   // player number, item, how many
constexpr uint32_t kCubeAt = 0x800BDBC4;     // three whole numbers
constexpr uint32_t kFirstProp = 0x800E9E88;  // of a cube
constexpr uint32_t kEndOfProps = 0x800E9EB4;
constexpr uint8_t kShown = 0x10; // flag of a prop
constexpr uint8_t kNotSprite = 3;

struct Item {
    const Kind* kind;
    uint16_t number; // the prop's, as in the converted layout
    std::array<int16_t, 3> position;
    float radius;
    bool taken = false;
};
std::map<uint32_t, std::vector<Item>> g_items; // by Kazooie's map number
std::vector<Item> g_here;                      // in the map being played

uint16_t half(const Prop& prop, size_t at) {
    return static_cast<uint16_t>(prop[at] << 8 | prop[at + 1]);
}

const Kind* kind_of(const Prop& prop) {
    if (prop[11] & kNotSprite) return nullptr;
    const uint32_t sprite = (half(prop, 0) >> 4) - kKazooieProps + kFirstPropSprite;
    const auto kind = std::ranges::find(kKinds, sprite, &Kind::sprite);
    return kind == std::end(kKinds) ? nullptr : kind;
}

void init(uint8_t* rdram, recomp_context*) {
    restart_egg_kinds();
    const auto items = g_items.find(current_kazooie_map(rdram));
    g_here = items == g_items.end() ? std::vector<Item>{} : items->second;
}

// Hides the piece of scenery. False if the game has no such piece.
bool hide(Game& game, uint8_t* rdram, const Item& item) {
    for (int axis = 0; axis < 3; axis++) {
        MEM_W(axis * 4, game.vector()) = item.position[axis];
    }
    game.call(kCubeAt, game.vector());
    const gpr cube = game.result();
    if (cube == 0) return false;
    game.call(kFirstProp, cube);
    const auto first = static_cast<uint32_t>(game.result());
    game.call(kEndOfProps, cube);
    const auto end = static_cast<uint32_t>(game.result());
    for (uint32_t at = first; at < end; at += sizeof(Prop)) {
        const gpr prop = static_cast<int32_t>(at);
        if (MEM_BU(0xB, prop) & kNotSprite) continue;
        if (!(MEM_BU(0xB, prop) & kShown)) continue;
        if (MEM_HU(0, prop) >> 4 != item.number) continue;
        if (MEM_H(4, prop) != item.position[0] || MEM_H(6, prop) != item.position[1] ||
            MEM_H(8, prop) != item.position[2]) {
            continue;
        }
        MEM_B(0xB, prop) = static_cast<int8_t>(MEM_BU(0xB, prop) & ~kShown);
        return true;
    }
    return false;
}

bool touches(const Item& item, const float (&feet)[3]) {
    // The picture stands on its position.
    const float x = item.position[0] - feet[0];
    const float z = item.position[2] - feet[2];
    float y = item.position[1] + item.radius - feet[1];
    y -= std::clamp(y, 0.0F, kPlayerHeight);
    const float reach = item.radius + kPlayerRadius;
    return x * x + y * y + z * z < reach * reach;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    if (g_here.empty()) return;
    Game game(rdram, ctx);
    update_egg_kinds(game);
    game.player_position(game.vector());
    float feet[3];
    for (int axis = 0; axis < 3; axis++) {
        feet[axis] = read_float(rdram, game.vector() + axis * 4);
    }
    for (Item& item : g_here) {
        if (item.taken || !touches(item, feet)) continue;
        game.call(kCurrentPlayer);
        const gpr player = game.result();
        game.call(kMayCollect, player);
        if (game.result() == 0) return;
        item.taken = true;
        if (!hide(game, rdram, item)) continue;
        const Kind& kind = *item.kind;
        game.set_vector(item.position[0], item.position[1] + item.radius,
                        item.position[2]);
        sparkle(game, game.vector(), kind.sparkle);
        play_tune(kind.tune, 32000);
        game.call(kGiveItem, player,
                  kind.sprite == kBlueEggSprite ? egg_item() : kind.item, 1);
        say_first_time(game, rdram, kind.first_time);
        return; // the player can be given one thing in a frame
    }
}

} // namespace

void add_loose_items(uint32_t kazooie_map, std::vector<Prop>& props,
                     std::vector<Record>& records) {
    Record keeper{};
    keeper.category = 6; // an object
    keeper.radius = 50;
    keeper.value = 100;
    keeper.id = layout_actor_id(kLooseItemKeeperId);
    if (keeper.id == 0) {
        std::erase_if(props, [](const Prop& prop) { return kind_of(prop) != nullptr; });
        return;
    }
    std::vector<Item>& items = g_items[kazooie_map];
    items.clear();
    for (const Prop& prop : props) {
        const Kind* const kind = kind_of(prop);
        if (kind == nullptr) continue;
        const uint32_t scale = (half(prop, 2) >> 2) & 0xFF; // percent
        Item item{kind, static_cast<uint16_t>(half(prop, 0) >> 4), {}, 0.0F};
        for (size_t axis = 0; axis < 3; axis++) {
            item.position[axis] = static_cast<int16_t>(half(prop, 4 + axis * 2));
        }
        item.radius = kind->touch_size * 0.5F * static_cast<float>(scale) / 100.0F;
        items.push_back(item);
    }
    if (!items.empty()) records.push_back(keeper);
}

void register_loose_items() {
    ActorDef keeper;
    keeper.kazooie_id = kLooseItemKeeperId;
    keeper.marker = kKeeperMarker;
    keeper.model = 0;
    keeper.init = init;
    keeper.update = update;
    keeper.update_second = {};
    keeper.draw = 0x8010A730U; // draws nothing, as for Tooie's unseen objects
    register_actor(keeper);
}

} // namespace tooie::kazooie
