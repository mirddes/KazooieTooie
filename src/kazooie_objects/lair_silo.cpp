#include "lair_silo.hpp"

#include <cstdio>
#include <iterator>
#include <string_view>

#include "../kazooie_dialog.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_save.hpp"
#include "../kazooie_start.hpp"
#include "game_call.hpp"
#include "librecomp/addresses.hpp"
#include "tooie_kazooie.h"

// Tooie's silos (its chsilo overlay) know each other by number, from 1 to 7. For
// each there is a file flag, a line in the list of stops with a face beside it,
// and a map and entrance to travel to. The hooks here answer for those after 7.
namespace tooie::kazooie {
namespace {

struct Stop {
    uint8_t map; // Kazooie's number
    int16_t position[3];
    // While Banjo climbs out, the camera is opposite to this, 860 from the silo and 330
    // up. No wall may be nearer on that side. He lands 200 away, to 90 degrees less.
    uint16_t yaw;
    // Whether the player has been there: a file progress flag that was free after
    // Kazooie's last, 0x123, or one of kSiloFlags or kLaterSiloFlags, or
    // kFurnaceFunSiloFlag. Tooie's own for
    // the seven are 0x32D to 0x333, and the next means something else.
    uint32_t flag;
    uint8_t face; // whose face and voice the list has: Kazooie's portrait (ZOOMBOX_SPRITE_*)
    std::string_view name;
};

enum Face : uint8_t {
    kBlubber = 0x13,
    kClanker = 0x15,
    kTanktup = 0x19,
    kGobi = 0x1D,
    kSnorkel = 0x3E,
    kBoggy = 0x43,
    kNabnut = 0x50,
    kBrentilda = 0x57, // who tells the quiz's answers
    kLoggo = 0x5A,
    kCheato = 0x5B, // Mumbo has one of Tooie's, Cliff Top
};

// One in the lobby of each of Kazooie's levels and one before the quiz, in the order of the levels, which is
// also the order of the list. Two that were taken out had kProgressFlags + 0x125 (the
// statue room) and kSiloFlags (the 180 note door): files have those set, so no other
// silo may use them.
constexpr Stop kStops[] = {
    // Before Grunty's portrait. Cheato's page scene (cheato_scene.cpp) shows it too.
    {0x69, {-125, 0, 270}, 285, kProgressFlags + 0x126, kCheato, "MUMBO'S MOUNTAIN"},
    // Treasure Trove Cove: on the high stone floor, beside the cannon.
    {0x6D, {606, 605, 717}, 30, kLaterSiloFlags, kBlubber, "TREASURE TROVE COVE"},
    // Clanker's Cavern: between the pipe that leads there and the beehive.
    {0x70, {367, 0, -2193}, 120, kLaterSiloFlags + 1, kClanker, "CLANKER'S CAVERN"},
    // Bubblegloop Swamp: on the island, in front of the hut's door, to its right. The water
    // around it bites.
    {0x72, {900, 0, 353}, 135, kLaterSiloFlags + 2, kTanktup, "BUBBLEGLOOP SWAMP"},
    // Freezeezy Peak: on the snow of the part that leads there, before its painting.
    {0x6F, {3130, 0, 7798}, 345, kSiloFlags + 1, kBoggy, "FREEZEEZY PEAK"},
    // Gobi's Valley: on the stone around the urn that leads there, not on the sand, which
    // hurts. He lands towards the urn.
    {0x6E, {409, 534, -6313}, 300, kLaterSiloFlags + 3, kGobi, "GOBI'S VALLEY"},
    // Mad Monster Mansion: in the graveyard, beside the steps of the crypt.
    {0x75, {537, 0, 458}, 210, kSiloFlags + 3, kLoggo, "MAD MONSTER MANSION"},
    // Rusty Bucket Bay: on the quay, which no water reaches, at the end where Flotsam
    // doesn't go.
    {0x77, {-1050, 0, 450}, 270, kSiloFlags + 2, kSnorkel, "RUSTY BUCKET BAY"},
    // Click Clock Wood: before the trunk with the way there, up where no Gruntling goes.
    {0x79, {-390, 1000, -3000}, 225, kClockWoodSiloFlag, kNabnut, "CLICK CLOCK WOOD"},
    // Furnace Fun: in the round room before it, clear of the disc that leads there and of its light.
    {0x80, {500, 0, -700}, 135, kFurnaceFunSiloFlag, kBrentilda, "FURNACE FUN"},
};

constexpr uint32_t kFirst = 8;
constexpr uint32_t kEnd = kFirst + std::size(kStops);

constexpr uint16_t kSilo = 0x19D;
constexpr uint16_t kSiloRadius = 50; // and its number is added to it
constexpr uint16_t kEntrance = 0x24; // free in all of the maps, in both games

constexpr uint32_t kGoTo = 0x80087A58; // (map, entrance)
constexpr uint32_t kFaces = 0x1DC;     // of a list: a u16 for each line
constexpr uint32_t kTooieLine = 9;     // and the number, for Tooie's own
constexpr uint8_t kCheatoFace = 0x37;  // Tooie's, for one that has no picture

// The line of the first. No table of the game's strings has these numbers, nor does
// kazooie_start.cpp. They end at 0x7F.
constexpr uint32_t kFirstLine = 0x70;
static_assert(kFirstLine + std::size(kStops) <= 0x80);

// The list has ours first, so the game's loops over the numbers count places in the
// list instead, and this has the number for each.
constexpr uint32_t number_at(uint32_t place) {
    constexpr uint32_t kOurs = kEnd - kFirst;
    return place <= kOurs ? place + kFirst - 1 : place - kOurs;
}
static_assert(number_at(1) == kFirst && number_at(kEnd - kFirst) == kEnd - 1);
static_assert(number_at(kEnd - kFirst + 1) == 1 && number_at(kEnd - 1) == kFirst - 1);

const Stop* stop(uint32_t number) {
    return number >= kFirst && number < kEnd ? &kStops[number - kFirst] : nullptr;
}

const Stop* stop_of(uint8_t* rdram, gpr silo) {
    return stop(MEM_W(0x6C, silo) & 0x1FF);
}

bool found(const Stop& stop) { return save().flag(stop.flag); }

gpr name(uint8_t* rdram, const Stop& stop) {
    static gpr places[std::size(kStops)] = {};
    gpr& at = places[&stop - kStops];
    if (at == 0) {
        const auto* const room =
            static_cast<uint8_t*>(recomp::alloc(rdram, stop.name.size() + 1));
        if (room == nullptr) return 0;
        at = static_cast<int32_t>(static_cast<uint32_t>(room - rdram) + 0x80000000U);
    }
    for (size_t i = 0; i < stop.name.size(); i++) MEM_B(i, at) = stop.name[i];
    MEM_B(stop.name.size(), at) = 0;
    return at;
}

} // namespace

void add_lair_silos(uint32_t kazooie_map, std::vector<Record>& converted) {
    for (uint32_t number = kFirst; number < kEnd; number++) {
        const Stop& at = *stop(number);
        if (at.map != kazooie_map) continue;
        Record record{{at.position[0], at.position[1], at.position[2]},
                      static_cast<uint16_t>(kSiloRadius + number),
                      6, kSilo, at.yaw, 100, 0x100};
        converted.push_back(record);
        record.radius = 50;
        record.id = kEntrance;
        converted.push_back(record);
    }
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

// Jamjars digs them, so they aren't there before Tooie's opening. The layouts are the
// same for every file, so it is the silo itself that goes.
extern "C" int tooie_kz_silo_not_yet(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled() || stop_of(rdram, ctx->r4) == nullptr || tooie_has_opened()) {
        return 0;
    }
    Game game(rdram, ctx);
    remove_actor(game, ctx->r4);
    return 1;
}

extern "C" void tooie_kz_silo_stops(gpr* end) {
    if (save().enabled()) *end = kEnd;
}

extern "C" int tooie_kz_silo_known(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return 0;
    ctx->r5 = number_at(static_cast<uint32_t>(ctx->r5));
    const Stop* const other = stop(static_cast<uint32_t>(ctx->r5));
    if (other == nullptr) return 0; // and Tooie answers
    ctx->r2 = other != stop_of(rdram, ctx->r4) && found(*other);
    return 1;
}

extern "C" void tooie_kz_silo_open(uint8_t* rdram, recomp_context* ctx) {
    const Stop* const here = stop_of(rdram, ctx->r16);
    if (here != nullptr) ctx->r2 = found(*here);
}

extern "C" void tooie_kz_silo_found(uint8_t* rdram, recomp_context* ctx) {
    const Stop* const here = stop_of(rdram, ctx->r16);
    if (here == nullptr || found(*here)) return;
    save().set_flag(here->flag, true);
    std::fprintf(stderr, "[kazooie] the lair's silo in map 0x%02X is open\n", here->map);
}

extern "C" void tooie_kz_silo_line(recomp_context* ctx) {
    if (!save().enabled()) return;
    const uint32_t number = number_at(static_cast<uint32_t>(ctx->r16));
    ctx->r6 = stop(number) != nullptr ? kFirstLine + number - kFirst : kTooieLine + number;
}

extern "C" void tooie_kz_silo_face(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return;
    const auto place = static_cast<uint32_t>(ctx->r16);
    const uint32_t number = number_at(place);
    const Stop* const here = stop(number);
    int16_t face = 0;
    if (here != nullptr) {
        face = menu_portrait(here->face);
        if (face == 0) face = kCheatoFace;
    } else {
        // r18 is where Tooie's table of 8 bytes a stop would have this place's.
        const gpr entry = ctx->r18 + (static_cast<int32_t>(number - place)) * 8;
        face = MEM_H(-2, entry);
    }
    MEM_H(kFaces + ctx->r17 * 2, ctx->r19) = face;
}

extern "C" void tooie_kz_silo_chosen(recomp_context* ctx) {
    if (save().enabled()) ctx->r16 = number_at(static_cast<uint32_t>(ctx->r16));
}

extern "C" int tooie_kz_silo_words(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return 0;
    const int32_t line = static_cast<int16_t>(ctx->r5);
    const Stop* const asked =
        stop(static_cast<uint32_t>(line) - kFirstLine + kFirst);
    if (asked == nullptr) return 0;
    const gpr words = name(rdram, *asked);
    if (words == 0) return 0;
    ctx->r2 = words;
    return 1;
}

extern "C" int tooie_kz_silo_travel(uint8_t* rdram, recomp_context* ctx) {
    const Stop* const chosen =
        stop(static_cast<uint32_t>(read_float(rdram, ctx->r16 + actor::kTimer)));
    if (chosen == nullptr) return 0;
    Game(rdram, ctx).call(kGoTo, tooie_map(chosen->map), kEntrance);
    return 1;
}
