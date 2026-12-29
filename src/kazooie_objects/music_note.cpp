#include <algorithm>
#include <bit>
#include <cmath>
#include <vector>

#include "tooie_kazooie_lair.h"
#include "../kazooie_actors.hpp"
#include "../kazooie_audio.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_progress.hpp"
#include "collectables.hpp"
#include "object_ids.hpp"
#include "tooies_mountain.hpp"
#include "pickup_counters.hpp"

// Kazooie's musical notes. From ch/musicnote.c and ba/marker.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Kazooie doesn't make an object of each note; they are part of the scenery.
// Tooie has room for 200 objects in a map, and Kazooie's biggest maps have up to
// 85 notes besides everything else. So one object, the keeper, watches the
// player and keeps the nearest notes out, as many as there is room for.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kNoteMarker = 0x5F; // as in Kazooie; Tooie doesn't use it
constexpr uint16_t kKeeperMarker = 0x158; // as for Tooie's unseen objects
constexpr float kPlacedScale = 0.45F;       // from Kazooie's maps
constexpr float kDroppedScale = 0.42857143F; // from ch/musicnote.c
constexpr int kNoteTune = 9; // Kazooie's enum comusic_e

constexpr uint32_t kSpawnObject = 0x80108474;

// One bit for each object in the map. All set once it is full.
constexpr uint32_t kObjectBits = 0x80135450;
constexpr uint32_t kObjectBytes = 25;
constexpr uint32_t kLeftForOthers = 24;
constexpr uint32_t kLeftByShadows = 8;
constexpr size_t kMostNotes = 90;

SpriteAnimation g_animation;

struct Note {
    uint32_t number;
    float position[3];
    float distance = 0.0F;
    bool out = false;    // it has an object
    bool wanted = false; // it should have one
};
std::vector<Note> g_map_notes;

Note* find(uint32_t number) {
    for (Note& note : g_map_notes) {
        if (note.number == number) return &note;
    }
    return nullptr;
}

uint32_t free_objects(uint8_t* rdram) {
    uint32_t used = 0;
    for (uint32_t i = 0; i < kObjectBytes; i++) {
        used += static_cast<uint32_t>(std::popcount(static_cast<uint32_t>(
            MEM_BU(i, static_cast<gpr>(static_cast<int32_t>(kObjectBits))))));
    }
    return kObjectBytes * 8 - used;
}

void keeper_init(uint8_t* rdram, recomp_context*) {
    g_map_notes.clear();
    if (!notes().ready()) return;
    const uint32_t map = current_kazooie_map(rdram);
    if (map == 0) return;
    for (uint32_t number = 0; number < kNoteCount; number++) {
        const NotePlace& place = notes().place(number);
        if (place.map != map || save().flag(kNoteFlags + number)) continue;
        Note note{number, {}};
        for (int axis = 0; axis < 3; axis++) {
            note.position[axis] = place.position[axis];
        }
        g_map_notes.push_back(note);
    }
}

void keeper_update(uint8_t* rdram, recomp_context* ctx) {
    if (g_map_notes.empty()) return;
    Game game(rdram, ctx);
    game.player_position(game.vector());
    float player[3];
    for (int axis = 0; axis < 3; axis++) {
        player[axis] = read_float(rdram, game.vector() + axis * 4);
    }
    size_t out = 0;
    for (Note& note : g_map_notes) {
        note.distance = std::hypot(note.position[0] - player[0],
                                   note.position[1] - player[1],
                                   note.position[2] - player[2]);
        // One that is already out counts as a little nearer, so two at the same
        // distance don't keep changing places.
        if (note.out) {
            note.distance *= 0.9F;
            out++;
        }
    }
    std::ranges::sort(g_map_notes, {}, &Note::distance);

    const uint32_t free = free_objects(rdram);
    size_t room = out;
    if (free > kLeftForOthers) {
        room += free - kLeftForOthers;
    } else {
        room -= std::min<size_t>(room, kLeftForOthers - free);
    }
    room = std::min(room, kMostNotes);
    for (size_t i = 0; i < g_map_notes.size(); i++) {
        Note& note = g_map_notes[i];
        note.wanted = i < room;
        if (!note.wanted || note.out || out >= room) continue;
        game.set_vector(note.position[0], note.position[1], note.position[2]);
        const gpr actor = spawn_note(game, rdram, note.number, game.vector());
        if (actor == 0) break;
        write_float(rdram, actor + actor::kScale, kPlacedScale);
        note.out = true;
        out++;
    }
}

void note_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto number = static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
    Game game(rdram, ctx);
    Note* const note = find(number);
    if (note != nullptr && !note->wanted) {
        note->out = false;
        remove_actor(game, actor);
        return;
    }
    const float timer =
        read_float(rdram, actor + actor::kTimer) + game.seconds();
    write_float(rdram, actor + actor::kTimer, timer);
    const SpriteFrame shown = sprite_frame(
        g_animation, static_cast<uint32_t>(timer * 30.0F), number * 7 % 32);
    show_frame(rdram, actor, shown.frame, shown.mirrored);
}

void note_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const auto message = static_cast<uint32_t>(ctx->r5);
    if (message == kTouched) {
        Game game(rdram, ctx);
        if (may_collect(game, rdram, ctx->r6)) {
            const auto number =
                static_cast<uint32_t>(MEM_W(actor::kNumber, actor));
            save().collect_note(number);
            std::erase_if(g_map_notes,
                          [&](const Note& n) { return n.number == number; });
            sparkle(game, actor + actor::kPosition, kSparkleNote);
            play_tune(kNoteTune, 16000);
            say_first_time(game, rdram, 0x3);
            remove_actor(game, actor);
            show_found(game, rdram, Found::Note);
        }
    }
    ctx->r2 = message == kTouched;
}

} // namespace

gpr spawn_note(Game& game, uint8_t* rdram, uint32_t number, gpr position) {
    if (save().flag(kNoteFlags + number) || free_objects(rdram) == 0) return 0;
    game.call(kSpawnObject, layout_actor_id(kNoteId), position, 0);
    const gpr actor = game.result();
    if (actor == 0) return 0;
    MEM_W(actor::kNumber, actor) = static_cast<int32_t>(number);
    write_float(rdram, actor + actor::kScale, kDroppedScale);
    return actor;
}

void register_notes(const SpriteAnimation& animation) {
    g_animation = animation;
    ActorDef note;
    note.kazooie_id = kNoteId;
    note.marker = kNoteMarker;
    note.model = kNoteSprite;
    note.update = note_update;
    note.draw = 0x80089C10U; // Tooie's for sprites
    note.shadow_scale = 0.6F;
    note.flags_24 = 4; // these three as for Tooie's empty honeycomb
    note.function_2c = 0x80108ED0U; // makes a touch send a message
    note.flags_3c = 0x88003000;
    note.on_message = note_message;
    register_actor(note);

    ActorDef keeper;
    keeper.kazooie_id = kNoteKeeperId;
    keeper.marker = kKeeperMarker;
    keeper.model = 0;
    keeper.init = keeper_init;
    keeper.update = keeper_update;
    keeper.update_second = {};
    keeper.draw = 0x8010A730U; // draws nothing, as for Tooie's unseen objects
    register_actor(keeper);
}

} // namespace tooie::kazooie

// The game makes its list of objects with room for 30 and lets it grow by 5, which
// can move it. While it goes through the list, one object's update must not move
// it more than a little: the notes' keeper makes dozens at once, and then the game
// went on with memory that was no longer the list's (func_800FF62C). With room for
// all 200 from the start it never moves.
extern "C" void tooie_kz_object_room(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kObjectSize = 0x9C;
    constexpr uint32_t kTooieRoom = 30;
    constexpr int32_t kRoom = 200;
    if (static_cast<uint32_t>(ctx->r4) != kObjectSize ||
        static_cast<uint32_t>(ctx->r5) != kTooieRoom) {
        return;
    }
    const uint32_t map = tooie::kazooie::current_kazooie_map(rdram);
    if (map != 0 || tooie::kazooie::in_joined_mountain(rdram)) ctx->r5 = kRoom;
    std::fprintf(stderr, "[kazooie] object list for map 0x%X: room for %d\n", map,
                 static_cast<int32_t>(ctx->r5));
}

// Tooie gives each object a shadow as it comes into view, which takes the place of
// another object, and crashes when there is no place left. The notes would fill
// Treasure Trove Cove with theirs.
extern "C" int tooie_kz_no_shadow(uint8_t* rdram, recomp_context* ctx) {
    using namespace tooie::kazooie;
    constexpr uint32_t kMarkerNumber = 0x24; // << 6
    // Tooie's levels keep all theirs.
    if (current_kazooie_map(rdram) == 0 && !in_joined_mountain(rdram)) return 0;
    const gpr marker = ctx->r4;
    const uint32_t free = free_objects(rdram);
    const bool note = MEM_HU(kMarkerNumber, marker) >> 6 == kNoteMarker;
    return free <= (note ? kLeftForOthers : kLeftByShadows) ? 1 : 0;
}
