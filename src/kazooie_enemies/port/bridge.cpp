// Tooie's side of Kazooie's enemies: see bridge.h. Every enemy is one of Tooie's
// objects, which is drawn, touched and hit, and an object of Kazooie's, whose own
// code decides what it does (shim.c).
#include "bridge.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#include "../../kazooie_actors.hpp"
#include "../../kazooie_audio.hpp"
#include "../../kazooie_dialog.hpp"
#include "../../kazooie_forms/forms.hpp"
#include "../../kazooie_models.hpp"
#include "../../kazooie_notes.hpp"
#include "../../kazooie_objects/collectables.hpp"
#include "../../kazooie_objects/extra_health.hpp"
#include "../../kazooie_objects/extra_lives.hpp"
#include "../../kazooie_objects/game_call.hpp"
#include "../../kazooie_objects/lair_game.hpp"
#include "../../kazooie_objects/object_tools.hpp"
#include "../../kazooie_objects/tooies_mountain.hpp"
#include "../../kazooie_pieces.hpp"
#include "../../kazooie_randomizer/randomizer.hpp"
#include "../../kazooie_save.hpp"
#include "../../kazooie_scenes.hpp"
#include "../enemies.hpp"
#include "tooie_recomp.h"

namespace tooie::kazooie {
namespace {

// Kinds that are left out unless KT_ENEMIES_ON names them: see README.md.
constexpr std::array<std::string_view, 1> kOffByDefault = {""};

// Tooie's functions.
constexpr uint32_t kActorOfMarker = 0x80106790;
constexpr uint32_t kFirstActor = 0x801067C4;
constexpr uint32_t kNextActor = 0x8010682C;
constexpr uint32_t kSpawnObject = 0x80108474;
constexpr uint32_t kRemoveObject = 0x800FFAB0;
constexpr uint32_t kAnimationOf = 0x80104248;
constexpr uint32_t kAnimationSmooth = 0x8008B1A0;
constexpr uint32_t kAnimationBlend = 0x8008B1C8;
constexpr uint32_t kAnimationAsset = 0x8008AED4;
constexpr uint32_t kAnimationPlayback = 0x8008B134;
constexpr uint32_t kAnimationSeconds = 0x8008B1BC;
constexpr uint32_t kAnimationStart = 0x8008B064;
constexpr uint32_t kAnimationTimer = 0x8008B10C;
constexpr uint32_t kLoadModel = 0x800D674C;
constexpr uint32_t kReleaseModel = 0x800D62E4;
constexpr uint32_t kDrawModel = 0x800DE448;
constexpr uint32_t kModelPoints = 0x10; // of a model, where its list of points is
constexpr uint32_t kPointsMiddle = 0xC;
constexpr uint32_t kPointsSize = 0x12;
constexpr uint32_t kModelBones = 0x18; // of a model, 0 for none
constexpr uint32_t kReferencePoint = 0x800DBEFC;
constexpr uint32_t kFrameSeconds = 0x800D8FF8;
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kPlayerPosition = 0x800F5A00;
constexpr uint32_t kPlayerHitbox = 0x800F52B8; // (player, marker)
constexpr uint32_t kPlayerSwims = 0x8008E35C;
constexpr uint32_t kPlayerStands = 0x8008E078;
constexpr uint32_t kPlayerFloor = 0x80096628;
constexpr uint32_t kPlayerState = 0x8009E6F8;
constexpr uint32_t kStateGroup = 0x8009CBDC; // (player, state)
constexpr uint32_t kPlayerHealth = 0x800A1718;
constexpr uint32_t kHurtPlayer = 0x80090494; // (kind of hurt, where from)
constexpr uint32_t kUsualHurt = 5;
constexpr uint32_t kChangeHealth = 0x800A17A8; // (player, how much)
constexpr uint32_t kPlayerPoint = 0x80092C90; // (player, out, which point of its model)
constexpr uint32_t kCrocodileMouth = 5;
constexpr uint32_t kGiveItem = 0x800F7664; // (player, item, how many)
constexpr uint32_t kHeldFrames = 0x800799E0; // of each button, 38 bytes a controller
constexpr uint32_t kDropPrize = 0x800858F8; // (which, position): it bounces out
constexpr uint32_t kOneHoneycomb = 3;
constexpr uint32_t kTurnPitch = 0x8009BF5C; // (player, degrees) to turn to
constexpr uint32_t kTurnYaw = 0x8009C914;
constexpr uint32_t kTurnRoll = 0x8009C4CC;
constexpr uint32_t kPlayerShoes = 0x80084FE0;
constexpr uint32_t kPlayerTimer = 0x800917A8;   // (player, which, seconds)
constexpr uint32_t kSetCameraArea = 0x800CBB70; // (which, whether it counts)
// Its data.
constexpr uint32_t kCameraAreas = 0x8012AE98; // a byte for each
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kCurrentEntrance = 0x80132DC8;
constexpr uint32_t kPlayers = 0x80135490;
constexpr uint32_t kPlayerYaw = 0xF8; // of a player, a pointer to it
constexpr uint32_t kCameraPointer = 0x8012D500;
constexpr uint32_t kCameraAngles = 0x18; // from there: pitch, yaw, roll
constexpr uint32_t kCameraFront = 0xEC;
constexpr uint32_t kCameraZoom = 0xF4; // the cotangent of half its angle, upright
constexpr uint32_t kTextBoxes = 0x801289D0; // of the conversation, two pointers
constexpr uint32_t kTextBoxSpeed = 0x80087B80;
// Of an object.
constexpr uint32_t kPitch = 0x44;
constexpr uint32_t kRoll = 0x4C;
constexpr uint32_t kRemovedByte = 0x65;
constexpr uint8_t kRemovedBit = 0x2;
constexpr uint32_t kDrawnWord = 0x7C;
constexpr int32_t kDrawnBit = 0x1000;
constexpr uint32_t kAlpha = 0x9B;
constexpr uint32_t kPropSolidByte = 0xB;
constexpr uint8_t kPropSolidBit = 0x8;
constexpr uint32_t kMarkerKind = 0x24;

constexpr uint16_t kHurtingMarker = 0x15A; // a land enemy of Tooie's
// The hand in Tooie's lava. It hurts whoever touches it, attacking or not, and only
// Wonderwing stops that. Eggs do nothing to it. (Tooie's table: glhittableDll, row 130.)
constexpr uint16_t kAlwaysHurtingMarker = 0x109;
constexpr uint16_t kFragileMarker = 0x2A;  // anything beats it at once
constexpr uint16_t kNoModel = 0xFFFF;
constexpr uint32_t kKazooieHoneycomb = 0x50;
// Tooie's honeycombs: the usual one, the one that gives a random amount and the
// one that fills up as you press.
constexpr int32_t kHoneycomb = 0x229;
constexpr int32_t kRandomHoneycomb = 0x196;
constexpr int32_t kSkillHoneycomb = 0x197;
constexpr uint32_t kMostObjects = 190; // Tooie has room for 200. Notes stop at 176, or no enemy could make another
constexpr std::ptrdiff_t kMostPlaced = 150;
constexpr float kStep = 1.0F / 30.0F;
constexpr int kMostSteps = 3;

// The stack of Tooie's that calls from here use, from the top.
constexpr uint32_t kVectorsBelow = 0x80;
constexpr uint32_t kArgumentsBelow = 0x100;

// The game's threads take turns, so one of each is enough.
uint8_t* g_rdram = nullptr;
recomp_context* g_ctx = nullptr;

struct Kind {
    KzKind kz{};
    uint16_t model = kNoModel;
    bool on = false;
    bool seen = false;
};
std::vector<Kind> g_kinds;
std::map<uint32_t, std::vector<Record>> g_records;
std::map<uint32_t, std::vector<RawRecord>> g_places;
std::map<const Record*, int> g_taken; // how often, in this map
bool g_ready = false;

uint32_t g_map = 0; // Tooie's number
bool g_new_objects = false; // since the last frame began
bool g_ran = false;         // an enemy was updated in this frame
float g_time = 0.0F;
uint32_t g_objects = 0;
gpr g_draw_list = 0;
gpr g_drawn = 0;
std::set<int> g_jiggies; // made in this map

// Whether an object was on screen, and where the points of its model are, is only
// known while Tooie updates it, and our enemies are updated after that.
struct Seen {
    bool drawn = false;
    std::map<int, std::array<float, 3>> points; // those that were asked for
};
std::map<uint32_t, Seen> g_seen; // by marker

struct Ended {
    int token;
    int text;
    int answer; // or the number of a point in the middle
    bool over;
};
std::vector<Ended> g_ended;
bool g_talking = false; // one of these objects says what is on the screen

bool logged() { // for tests
    static const bool on = std::getenv("KT_SCENE_LOG") != nullptr;
    return on;
}

gpr guest(uint32_t address) { return static_cast<int32_t>(address); }
uint32_t word_of(gpr value) { return static_cast<uint32_t>(value); }

// Lets the functions of bridge.h find the game while one of its functions runs.
class Scope {
public:
    Scope(uint8_t* rdram, recomp_context* ctx)
        : rdram_(g_rdram), ctx_(g_ctx), saved_(*ctx), now_(ctx) {
        g_rdram = rdram;
        g_ctx = ctx;
    }
    ~Scope() {
        *now_ = saved_;
        g_rdram = rdram_;
        g_ctx = ctx_;
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    uint8_t* rdram_;
    recomp_context* ctx_;
    recomp_context saved_;
    recomp_context* now_;
};

struct Result {
    uint32_t word;
    float number;
};

// With KT_ENEMIES_TEST: whether the chain of Tooie's memory blocks still holds
// together, to find which call spoils it.
void check_heap(const char* where, uint32_t address) {
    static const bool testing = std::getenv("KT_ENEMIES_TEST") != nullptr;
    static bool broken = false;
    if (!testing || broken) return;
    uint8_t* const rdram = g_rdram;
    uint32_t before = 0;
    uint32_t block = static_cast<uint32_t>(MEM_W(0, guest(0x8007E990)));
    for (int count = 0; block >= 0x80000000U && block < 0x803FFFE0U; count++) {
        const auto back = static_cast<uint32_t>(MEM_W(0, guest(block)));
        const auto next = static_cast<uint32_t>(MEM_W(4, guest(block)));
        if (count != 0 && back != before) {
            broken = true;
            std::fprintf(stderr, "[enemies] HEAP broken %s 0x%X: 0x%X after 0x%X\n", where,
                         address, block, before);
            return;
        }
        if (next <= block) return;
        before = block;
        block = next;
    }
}

Result run(uint32_t address, const uint32_t* arguments, int count) {
    uint8_t* const rdram = g_rdram;
    recomp_context* const ctx = g_ctx;
    const recomp_context saved = *ctx;
    const gpr stack = guest(word_of(ctx->r29) - kArgumentsBelow);
    const auto argument = [&](int i) {
        return i < count ? guest(arguments[i]) : guest(0);
    };
    ctx->r4 = argument(0);
    ctx->r5 = argument(1);
    ctx->r6 = argument(2);
    ctx->r7 = argument(3);
    // A function that takes only floats has the first two here.
    ctx->f12.u32l = word_of(argument(0));
    ctx->f14.u32l = word_of(argument(1));
    for (int i = 4; i < count; i++) {
        MEM_W(i * 4, stack) = static_cast<int32_t>(arguments[i]);
    }
    ctx->r29 = stack;
    check_heap("before", address);
    LOOKUP_FUNC(address)(rdram, ctx);
    check_heap("after", address);
    const Result result{word_of(ctx->r2), ctx->f0.fl};
    *ctx = saved;
    return result;
}

template <typename... Values> uint32_t call(uint32_t address, Values... values) {
    const std::array<uint32_t, sizeof...(values) + 1> list{word_of(values)..., 0};
    return run(address, list.data(), sizeof...(values)).word;
}

gpr bits(float value) { return std::bit_cast<int32_t>(value); }

gpr actor_of(uint32_t marker) { return guest(call(kActorOfMarker, guest(marker))); }

bool is_enemy(uint8_t* rdram, gpr actor) {
    const uint32_t id = actor_id(rdram, actor);
    return id >= kActorBase &&
           std::ranges::any_of(g_kinds, [&](const Kind& kind) {
               return kind.on && kind.kz.id == id - kActorBase;
           });
}

bool removed(uint8_t* rdram, gpr actor) {
    return (MEM_BU(kRemovedByte, actor) & kRemovedBit) != 0;
}

void each_object(const std::function<void(gpr actor)>& see) {
    const uint32_t nothing[3] = {};
    const gpr place = guest(kt_put(0, nothing));
    for (gpr actor = guest(call(kFirstActor, place)); actor != 0;
         actor = guest(call(kNextActor, place))) {
        see(actor);
    }
}

std::set<int> living_enemies() {
    std::set<int> found;
    g_objects = 0;
    uint8_t* const rdram = g_rdram;
    each_object([&](gpr actor) {
        g_objects++;
        if (!removed(rdram, actor) && is_enemy(rdram, actor)) {
            found.insert(MEM_W(actor::kNumber, actor));
        }
    });
    found.erase(0);
    return found;
}

uint32_t map_now() {
    uint8_t* const rdram = g_rdram;
    return MEM_HU(0, guest(kCurrentMap));
}

// Whose records the enemies here have: Kazooie's number for the map, or
// kMountainGuests in Tooie's Spiral Mountain, or 0 where there are none.
uint32_t enemy_room(uint8_t* rdram) {
    const uint32_t map = current_kazooie_map(rdram);
    if (map == 0 && MEM_HU(0, guest(kCurrentMap)) == kTooiesMountain &&
        g_records.contains(kMountainGuests)) {
        return kMountainGuests;
    }
    return map;
}

constexpr uint32_t kAttackLesson = 0x167;

void enter_map() {
    g_map = map_now();
    g_time = 0.0F;
    g_ended.clear();
    g_jiggies.clear();
    g_seen.clear();
    g_taken.clear();
    kz_new_map();
    kz_forget_areas();
    kz_forget_nodes();
    const uint32_t room = enemy_room(g_rdram);
    const auto places = g_places.find(room);
    if (places != g_places.end()) {
        for (const RawRecord& place : places->second) kz_node(place.data());
    }
    kz_nodes_done();
    const auto records = g_records.find(room);
    if (records == g_records.end()) return;
    for (const Record& record : records->second) {
        if (record.category != 7 && record.category != 9 && record.category != 10) {
            continue;
        }
        const int at[3] = {record.position[0], record.position[1], record.position[2]};
        // Without the wall bit an enemy walks through everything in the area.
        const int flag = static_cast<int>(
            record.category == 7 ? record.last_word >> 7 & 1 : record.last_word & 3);
        kz_area(record.category, record.id, at, record.radius,
                static_cast<int>(record.last_word >> 20), flag);
    }
    kz_areas_done();
    if (room == kMountainGuests) kz_guests_arrive(layout_actor_id(kAttackLesson) != 0);
}

// Several objects of one kind may begin at one place, each with its own path and
// number: a cutscene's cameras, for example. So each takes the record that was taken
// least often in this map.
const Record* record_of(uint32_t kazooie_id, const float at[3]) {
    const auto records = g_records.find(enemy_room(g_rdram));
    if (records == g_records.end()) return nullptr;
    const Record* best = nullptr;
    for (const Record& record : records->second) {
        if (record.category == 6 && record.id == kazooie_id &&
            std::abs(record.position[0] - at[0]) < 1.5F &&
            std::abs(record.position[1] - at[1]) < 1.5F &&
            std::abs(record.position[2] - at[2]) < 1.5F &&
            (best == nullptr || g_taken[&record] < g_taken[best])) {
            best = &record;
        }
    }
    if (best != nullptr && ++g_taken[best] == 1 && logged()) {
        std::fprintf(stderr, "[place] object 0x%X at %.0f, %.0f, %.0f: number %d, path %d\n",
                     kazooie_id, at[0], at[1], at[2], best->radius,
                     static_cast<int>(best->last_word >> 20));
    }
    return best;
}

// At a molehill (0x37A), or in Spiral Mountain (0x12B).
bool is_bottles(uint32_t kazooie_id) { return kazooie_id == 0x37A || kazooie_id == 0x12B; }
// Click Clock Wood's eagle at every age: without him there is no Jiggy.
bool is_eagle(uint32_t kazooie_id) {
    return kazooie_id == 0x2A0 || kazooie_id == 0x2A1 || kazooie_id == 0x2A3 ||
           kazooie_id == 0x30E;
}

Kind* kind_of(uint32_t kazooie_id) {
    const auto it = std::ranges::find_if(
        g_kinds, [&](const Kind& kind) { return kind.kz.id == kazooie_id; });
    return it == g_kinds.end() ? nullptr : &*it;
}

// --- what Tooie calls for each enemy

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const Scope scope(rdram, ctx);
    if (map_now() != g_map) {
        enter_map();
    } else if (!g_new_objects && kz_next(0) != 0 && living_enemies().empty()) {
        enter_map(); // the same map again
    }
    g_new_objects = true;
    MEM_W(actor::kNumber, actor) = 0;
    g_seen.erase(static_cast<uint32_t>(MEM_W(actor::kMarker, actor)));

    const uint32_t id = actor_id(rdram, actor) - kActorBase;
    Kind* const kind = kind_of(id);
    if (kind == nullptr) return;
    float at[3];
    for (int i = 0; i < 3; i++) {
        at[i] = read_float(rdram, actor + actor::kPosition + i * 4);
    }
    const Record* const record = record_of(id, at);
    const float scale =
        record != nullptr && record->value != 0 ? record->value * 0.01F : 1.0F;
    const uint32_t marker = static_cast<uint32_t>(MEM_W(actor::kMarker, actor));
    const int yaw = static_cast<int>(read_float(rdram, actor + actor::kYaw));
    if (!kind->seen) {
        kind->seen = true;
        std::fprintf(stderr, "[enemies] first %s (0x%X) at %.0f, %.0f, %.0f\n",
                     kind->kz.name, id, at[0], at[1], at[2]);
    }
    const int number = kz_attach(id, marker, at, yaw,
                                 record != nullptr ? record->radius : 0, scale,
                                 record != nullptr ? static_cast<int>(record->last_word >> 20) : 0);
    MEM_W(actor::kNumber, actor) = number;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    g_ran = true;
    const gpr actor = ctx->r4;
    const auto marker = static_cast<uint32_t>(MEM_W(actor::kMarker, actor));
    Seen& seen = g_seen[marker];
    seen.drawn = (MEM_W(kDrawnWord, actor) & kDrawnBit) != 0;
    if (!seen.drawn || seen.points.empty()) return;
    const Scope scope(rdram, ctx);
    const uint32_t table = kt_word(marker + 4);
    if (table < 0x80000000U) return;
    for (auto& [index, point] : seen.points) {
        const float nowhere[3] = {};
        call(kReferencePoint, guest(table), gpr{static_cast<uint32_t>(index)},
             guest(kt_put(0, nowhere)));
        kt_take(0, point.data());
    }
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const Scope scope(rdram, ctx);
    g_drawn = ctx->r4;
    g_draw_list = ctx->r5;
    kz_draw(MEM_W(actor::kNumber, g_drawn));
    g_drawn = 0;
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    const bool ours = message == kTouched || message == kHurt || message == kKilled;
    if (ours) {
        const Scope scope(rdram, ctx);
        const gpr actor = ctx->r4;
        const int number = MEM_W(actor::kNumber, actor);
        for (uint32_t i = 0; i < 3; i++) MEM_B(actor::kHealth + i, actor) = 99;
        int hitbox = kt_player_hitbox(static_cast<uint32_t>(MEM_W(actor::kMarker, actor)));
        // What did it. The player's own marker has no kind; everything else that
        // hits is an egg or what comes out of one.
        const auto by = static_cast<uint32_t>(ctx->r6);
        const bool egg = by >= 0x80000000U && MEM_HU(kMarkerKind, guest(by)) >> 6 != 0;
        if (message != kTouched && (egg || hitbox == 0)) hitbox = -1;
        kz_contact(number, message == kTouched ? KZ_TOUCHED : KZ_HIT, hitbox);
    }
    ctx->r2 = ours;
}

// --- settings

bool listed(const char* setting, std::string_view name) {
    const char* const list = std::getenv(setting);
    std::string_view rest = list == nullptr ? "" : list;
    while (!rest.empty()) {
        const size_t comma = rest.find(',');
        if (rest.substr(0, comma) == name) return true;
        if (comma == std::string_view::npos) break;
        rest.remove_prefix(comma + 1);
    }
    return false;
}

// For trying the enemies without Kazooie's ROM: a model and an animation of
// Tooie's, as hexadecimal numbers with a colon between them, for all of them.
uint32_t stand_in(int which) {
    static const std::array<uint32_t, 2> numbers = [] {
        std::array<uint32_t, 2> found{};
        const char* const text = std::getenv("KT_ENEMIES_STANDIN");
        if (text == nullptr) return found;
        char* end = nullptr;
        found[0] = std::strtoul(text, &end, 16);
        if (*end == ':') found[1] = std::strtoul(end + 1, nullptr, 16);
        return found;
    }();
    return numbers[which];
}

constexpr uint16_t kStandInPiece = 0x682; // a model without bones

uint16_t model_asset(uint32_t kazooie_model) {
    if (kazooie_model == 0) return kNoModel;
    // Sprites, which Tooie would read as a model.
    if (kazooie_model >= 0x572 || kazooie_model == 0x34D) return kNoModel;
    if (stand_in(0) != 0) return static_cast<uint16_t>(stand_in(0));
    const uint16_t asset = tooie_asset(static_cast<uint16_t>(kazooie_model));
    return asset == 0 ? kNoModel : asset;
}

uint16_t animation_asset(uint32_t kazooie_animation) {
    if (kazooie_animation == 0) return 0;
    if (stand_in(1) != 0) return static_cast<uint16_t>(stand_in(1));
    return tooie_asset(static_cast<uint16_t>(kazooie_animation));
}

void register_kind(Kind& kind) {
    const KzKind& kz = kind.kz;
    if (listed("KT_ENEMIES_OFF", kz.name) ||
        (std::ranges::find(kOffByDefault, kz.name) != kOffByDefault.end() &&
         !listed("KT_ENEMIES_ON", kz.name))) {
        std::fprintf(stderr, "[enemies] %s (0x%X) is switched off\n", kz.name, kz.id);
        return;
    }
    if (layout_actor_id(kz.id) != 0) {
        std::fprintf(stderr, "[enemies] %s (0x%X) is another part's\n", kz.name, kz.id);
        return;
    }
    kind.model = model_asset(kz.model);
    ActorDef def;
    def.kazooie_id = kz.id;
    def.marker = kz.hurts ? kHurtingMarker : kPlainMarker;
    def.model = kind.model;
    if (kind.model != kNoModel) {
        if (const uint16_t animation = animation_asset(kz.first_animation)) {
            def.animations = {{}, {1.0F, animation, kLoop}};
        }
        def.shadow_scale = kz.shadow;
    }
    def.unknown_18 = kz.draw_distance;
    def.flags_24 = kind.model == kNoModel ? 0 : kReferencePoints;
    def.flags_24 |= kind.kz.flags & (kDrawnLast | kReachesFar);
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.init = init;
    def.update = update;
    def.draw = draw;
    def.on_message = on_message;
    kind.on = register_actor(def);
}

// KT_ENEMIES_TEST=seconds puts one of each kind beside the player in Kazooie's maps
// and Tooie's lair, a few at a time for so long, to see whether any of them stops the game. With
// KT_ENEMIES_TEST_HIT=1 each is hit now and then as well.
void test_enemies(float seconds) {
    static const char* const setting = std::getenv("KT_ENEMIES_TEST");
    if (setting == nullptr || g_kinds.empty()) return;
    static const bool hits = std::getenv("KT_ENEMIES_TEST_HIT") != nullptr;
    static const float each = std::max(1.0F, static_cast<float>(std::atof(setting)));
    static size_t next = 0;
    static float wait = 5.0F;
    static float hit = 1.0F;
    static std::vector<uint32_t> made;

    if (hits && (hit -= seconds) < 0.0F) {
        hit = 1.0F;
        for (int number = kz_next(0); number != 0; number = kz_next(number)) {
            static int turn = 0;
            const std::array<int, 4> kinds = {0, 1, 6, -1};
            const int hitbox = kinds[turn++ % 4];
            kz_contact(number, hitbox == 0 ? KZ_TOUCHED : KZ_HIT, hitbox);
        }
    }
    if ((wait -= seconds) > 0.0F) return;
    wait = each;
    if (static bool once = hits; std::exchange(once, false)) { // the player's side
        float at[3];
        float yaw = 0.0F;
        kt_player(at, &yaw);
        const int health = kt_player_health();
        kt_hurt_player();
        std::fprintf(stderr, "[enemies] test: health %d, hurt, %d\n", health,
                     kt_player_health());
        at[1] += 100.0F;
        for (int i = 0; i < 6; i++) kt_spawn(kKazooieHoneycomb, at, 0);
    }
    for (const uint32_t marker : made) {
        const gpr actor = actor_of(marker);
        if (actor != 0 && is_enemy(g_rdram, actor)) call(kRemoveObject, actor);
    }
    made.clear();
    float at[3];
    float yaw;
    kt_player(at, &yaw);
    for (int i = 0; i < 6 && next < g_kinds.size(); next++) {
        if (!g_kinds[next].on) continue;
        const float turn = static_cast<float>(i++) * 1.05F;
        const float place[3] = {at[0] + std::sin(turn) * 300.0F, at[1] + 20.0F,
                                at[2] + std::cos(turn) * 300.0F};
        const uint32_t marker = kt_spawn(g_kinds[next].kz.id, place, 0);
        std::fprintf(stderr, "[enemies] test: %s (0x%X) %s\n", g_kinds[next].kz.name,
                     g_kinds[next].kz.id, marker != 0 ? "made" : "not made");
        if (marker != 0) made.push_back(marker);
    }
    if (next == g_kinds.size()) {
        std::fprintf(stderr, "[enemies] test: every kind made\n");
        next++;
    }
}

} // namespace

void register_enemies() {
    if (!piece_on("enemies")) return;
    if (kz_start() == 0) {
        std::fprintf(stderr, "[enemies] no memory below 2 GB: they are all off\n");
        return;
    }
    g_kinds.resize(kz_kind_count());
    int count = 0;
    for (size_t i = 0; i < g_kinds.size(); i++) {
        kz_kind(static_cast<int>(i), &g_kinds[i].kz);
        register_kind(g_kinds[i]);
        count += g_kinds[i].on;
    }
    g_ready = true;
    std::fprintf(stderr, "[enemies] %d of %zu kinds ready\n", count, g_kinds.size());
}

void enemy_records(uint32_t kazooie_map, const std::vector<Record>& records,
                   std::vector<RawRecord> places) {
    static const bool listed = std::getenv("KT_LIST_BOTTLES") != nullptr; // for tests
    for (const Record& record : records) {
        if (!listed || record.category != 6 || !is_bottles(record.id)) continue;
        std::fprintf(stderr, "[bottles] map 0x%02X: 0x%X, lesson 0x%X, at %d,%d,%d\n",
                     kazooie_map, record.id, record.radius, record.position[0],
                     record.position[1], record.position[2]);
    }
    g_places[kazooie_map] = std::move(places);
    std::vector<Record>& kept = g_records[kazooie_map];
    kept.clear();
    std::ranges::copy_if(records, std::back_inserter(kept), [](const Record& record) {
        return record.category == 6 || record.category == 7 || record.category == 9 ||
               record.category == 10;
    });
}

int fit_enemies(std::vector<Record>& converted) {
    // The race makes its flags itself: see race.c.
    std::erase_if(converted, [](const Record& record) {
        if (record.category != 6) return false;
        for (const uint32_t flag : {0x161U, 0x162U}) {
            const Kind* const kind = kind_of(flag);
            if (record.id == kActorBase + flag && kind != nullptr && kind->on) return true;
        }
        return false;
    });
    const auto objects = std::ranges::count_if(converted, [](const Record& record) {
        return record.category == 6;
    });
    int out = 0;
    // Bottles is only left out when there is nobody else to leave out.
    for (const bool bottles_too : {false, true}) {
        for (size_t i = converted.size(); i-- > 0 && objects - out > kMostPlaced;) {
            const uint32_t id = converted[i].id;
            const Kind* const kind = id < kActorBase ? nullptr : kind_of(id - kActorBase);
            if (converted[i].category != 6 || kind == nullptr || !kind->on) continue;
            if (!bottles_too && (is_bottles(id - kActorBase) || is_eagle(id - kActorBase))) continue;
            converted.erase(converted.begin() + static_cast<std::ptrdiff_t>(i));
            out++;
        }
    }
    if (out != 0) std::fprintf(stderr, "[enemies] no room for %d in a layout\n", out);
    return out;
}

void update_enemies(uint8_t* rdram, recomp_context* ctx) {
    static const bool testing = std::getenv("KT_ENEMIES_TEST") != nullptr;
    if (testing && !g_ready) register_enemies(); // no ROM of Kazooie's
    if (!g_ready) return;
    const Scope scope(rdram, ctx);
    const uint32_t map = map_now();
    if (map != g_map) enter_map();
    g_new_objects = false;
    const bool in_kazooie = enemy_room(rdram) != 0; // or with its enemies
    if (!in_kazooie && !testing) return;
    // Kazooie's cutscenes have rooms of their own, with nobody to play in them.
    const bool empty_scene = !player_in_room(rdram);
    if (empty_scene && !cutscene_map(rdram)) return;

    const std::set<int> alive = living_enemies();
    for (int number = kz_next(0); number != 0; number = kz_next(number)) {
        if (!alive.contains(number)) kz_detach(number);
    }
    const float seconds = run(kFrameSeconds, nullptr, 0).number;
    if (testing && (in_kazooie || map == 0xAD)) test_enemies(seconds);
    // Objects stand still in menus and conversations, and then so do these.
    // Tooie's objects wait for a conversation, but not whoever is having it. The
    // words of a cutscene go on by themselves, and the cutscene with them.
    const bool talking = kt_text_shown() >= 0;
    g_talking = g_talking && talking;
    const bool stopped = !g_ran && !empty_scene && !(talking && (g_talking || cutscene_map(rdram)));
    if (stopped && !alive.empty()) return;
    g_ran = false;
    for (const Ended& ended : std::exchange(g_ended, {})) {
        if (logged()) {
            std::fprintf(stderr, "[talk] 0x%X %s %d\n", ended.text,
                         ended.over ? "ended, answer" : "point", ended.answer);
        }
        if (ended.over) kz_talk_ended(ended.token, ended.text, ended.answer);
        else kz_talk_trigger(ended.token, ended.text, ended.answer);
    }
    g_time = std::min(g_time + seconds, kStep * kMostSteps);
    while (g_time >= kStep) {
        g_time -= kStep;
        kz_step();
    }
    kz_show_all();
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

// --- bridge.h

extern "C" {

uint32_t kt_call(uint32_t address, int count, const uint32_t* arguments) {
    return run(address, arguments, count).word;
}
float kt_callf(uint32_t address, int count, const uint32_t* arguments) {
    return run(address, arguments, count).number;
}

uint32_t kt_word(uint32_t address) {
    uint8_t* const rdram = g_rdram;
    if (address < 0x80000000U || address >= 0x80800000U) return 0;
    return static_cast<uint32_t>(MEM_W(0, guest(address)));
}

uint32_t kt_put(int slot, const void* three_words) {
    uint8_t* const rdram = g_rdram;
    const auto* words = static_cast<const int32_t*>(three_words);
    const gpr at = guest(word_of(g_ctx->r29) - kVectorsBelow + slot * 0x10);
    for (int i = 0; i < 3; i++) MEM_W(i * 4, at) = words[i];
    return word_of(at);
}
void kt_take(int slot, void* three_words) {
    uint8_t* const rdram = g_rdram;
    auto* words = static_cast<int32_t*>(three_words);
    const gpr at = guest(word_of(g_ctx->r29) - kVectorsBelow + slot * 0x10);
    for (int i = 0; i < 3; i++) words[i] = MEM_W(i * 4, at);
}

void* kt_low_memory(uint32_t size) {
    constexpr uintptr_t kStart = 0x10000000;
    constexpr uintptr_t kEnd = 0x7F000000;
    constexpr uintptr_t kNext = 0x100000;
    for (uintptr_t at = kStart; at + size < kEnd; at += kNext) {
        void* const hint = reinterpret_cast<void*>(at); // NOLINT
#ifdef _WIN32
        void* const got =
            VirtualAlloc(hint, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (got != nullptr) return got;
#else
        void* const got = mmap(hint, size, PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (got == MAP_FAILED) return nullptr;
        if (reinterpret_cast<uintptr_t>(got) + size < 0x80000000U) return got;
        munmap(got, size);
#endif
    }
    return nullptr;
}

uint32_t kt_asset(uint32_t kazooie_asset) {
    return tooie_asset(static_cast<uint16_t>(kazooie_asset));
}
int kt_sound(int id) { return kazooie_sound(id); }
void kt_tune(int track, int volume) {
    if (volume == -2) stop_tune(track);
    else play_tune(track, volume);
}
void kt_fade_tune(int track, int volume, int step) { fade_tune(track, volume, step); }
int kt_tune_playing(int track) { return tune_playing(track); }
int kt_flag(uint32_t flag) { return save().flag(flag); }
void kt_set_flag(uint32_t flag, int value) { save().set_flag(flag, value != 0); }
uint32_t kt_map(void) { return current_kazooie_map(g_rdram); }
int kt_level(void) { return level_of_map(kt_map()); }

void kt_broken(uint32_t kazooie_id) {
    const Kind* const kind = kind_of(kazooie_id);
    std::fprintf(stderr, "[enemies] %s (0x%X) FAILED and only stands there until the next start\n",
                 kind != nullptr ? kind->kz.name : "?", kazooie_id);
}

// There is no player in a cutscene's room.
static bool player_here() { return player_in_room(g_rdram); }
static uint32_t player_now() {
    return player_here() ? kt_word(kPlayers + call(kCurrentPlayer) * 4) : 0;
}

uint32_t kt_player_form(void) {
    return player_here() ? player_form(g_rdram, call(kCurrentPlayer)) : 0;
}

void kt_player(float position[3], float* yaw) {
    uint8_t* const rdram = g_rdram;
    const float nowhere[3] = {};
    std::ranges::copy(nowhere, position);
    *yaw = 0.0F;
    if (!player_here()) return;
    const uint32_t player = call(kCurrentPlayer);
    call(kPlayerPosition, guest(player), guest(kt_put(0, nowhere)));
    kt_take(0, position);
    const uint32_t at = kt_word(kPlayers + player * 4);
    const uint32_t angles = at == 0 ? 0 : kt_word(at + kPlayerYaw);
    *yaw = std::bit_cast<float>(kt_word(angles));
    (void)rdram;
}

void kt_camera(float position[3]) {
    const uint32_t camera = kt_word(kCameraPointer);
    for (uint32_t i = 0; i < 3; i++) {
        position[i] = camera == 0 ? 0.0F : std::bit_cast<float>(kt_word(camera + i * 4));
    }
}

void kt_camera_angles(float angles[3]) {
    const uint32_t camera = kt_word(kCameraPointer);
    for (uint32_t i = 0; i < 3; i++) {
        const uint32_t at = camera + kCameraAngles + i * 4;
        angles[i] = camera == 0 ? 0.0F : std::bit_cast<float>(kt_word(at));
    }
}
int kt_camera_lens(float* half_height, float* front) {
    const uint32_t camera = kt_word(kCameraPointer);
    if (camera == 0) return 0;
    const float zoom = std::bit_cast<float>(kt_word(camera + kCameraZoom));
    *front = std::bit_cast<float>(kt_word(camera + kCameraFront));
    if (!(zoom > 0.1F) || !(*front >= 0.0F && *front < 1000.0F)) return 0;
    *half_height = 1.0F / zoom;
    return 1;
}
int kt_entrance(void) {
    uint8_t* const rdram = g_rdram;
    return static_cast<int>(MEM_HU(0, guest(kCurrentEntrance)));
}

int kt_player_hitbox(uint32_t marker) {
    if (marker == 0 || !player_here()) return 0;
    return static_cast<int>(
        call(kPlayerHitbox, guest(call(kCurrentPlayer)), guest(marker)));
}

int kt_player_in_water(void) {
    const uint32_t player = player_now();
    return player != 0 && call(kPlayerSwims, guest(player)) != 0;
}
int kt_player_stands(void) {
    const uint32_t player = player_now();
    return player != 0 && call(kPlayerStands, guest(player)) != 0;
}

uint32_t kt_player_floor(void) {
    const uint32_t player = player_now();
    return player == 0 ? 0 : call(kPlayerFloor, guest(player));
}
int kt_player_state(void) {
    const uint32_t player = player_now();
    return player == 0 ? 0 : static_cast<int>(call(kPlayerState, guest(player)));
}
int kt_player_state_group(void) {
    const uint32_t player = player_now();
    if (player == 0) return 0;
    return static_cast<int>(
        call(kStateGroup, guest(player), guest(call(kPlayerState, guest(player)))));
}
int kt_player_health(void) {
    const uint32_t player = player_now();
    return player == 0 ? 0 : static_cast<int>(call(kPlayerHealth, guest(player)));
}
void kt_hurt_player(void) {
    if (!player_here()) return;
    float at[3];
    float yaw = 0.0F;
    kt_player(at, &yaw);
    call(kHurtPlayer, gpr{kUsualHurt}, guest(kt_put(5, at)));
}
void kt_beat_player(void) {
    const uint32_t player = player_now();
    if (player == 0) return;
    const int health = kt_player_health();
    if (health > 1) call(kChangeHealth, guest(player), guest(1 - health));
    kt_hurt_player();
}
int kt_player_mouth(float position[3]) {
    const uint32_t player = player_now();
    if (player == 0) return 0;
    const float nowhere[3] = {};
    call(kPlayerPoint, guest(player), guest(kt_put(0, nowhere)), gpr{kCrocodileMouth});
    kt_take(0, position);
    return 1;
}
int kt_croc_bites(void) {
    return player_here() && crocodile_is_biting(g_rdram, call(kCurrentPlayer));
}
int kt_croc_chews(void) {
    return player_here() && crocodile_is_chewing(g_rdram, call(kCurrentPlayer));
}
void kt_croc_eat(int wrong) {
    if (!player_here()) return;
    Game game(g_rdram, g_ctx);
    crocodile_eats(game, g_rdram, call(kCurrentPlayer), wrong != 0);
}
void kt_say_once(int progress_flag) {
    Game game(g_rdram, g_ctx);
    if (progress_flag != 0) say_once(game, g_rdram, static_cast<uint32_t>(progress_flag));
}

int kt_say(int text, int mask, const float* position, uint32_t marker, int token) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    if (marker != 0) talk.speaker = actor_of(marker);
    if (position != nullptr) talk.look_at = guest(kt_put(5, position));
    const uint32_t map = g_map;
    talk.on_end = [=](Talk&, int32_t answer) {
        if (map == g_map) g_ended.push_back({token, text, answer, true});
    };
    talk.on_trigger = [=](Talk&, int32_t number) {
        if (map == g_map) g_ended.push_back({token, text, number, false});
    };
    Game game(g_rdram, g_ctx);
    const bool started = start_conversation(game, g_rdram, talk);
    if (logged()) std::fprintf(stderr, "[talk] 0x%X %s\n", text, started ? "starts" : "refused");
    g_talking |= started && marker != 0;
    return started;
}
int kt_text_shown(void) {
    Game game(g_rdram, g_ctx);
    return current_conversation(game);
}

void kt_text_speed(int letters, int pause, int end_pause) {
    for (uint32_t i = 0; i < 2; i++) {
        const uint32_t box = kt_word(kTextBoxes + i * 4);
        if (box == 0) continue;
        call(kTextBoxSpeed, guest(box), bits(static_cast<float>(letters)), gpr{0} + pause,
             gpr{0} + end_pause, bits(0.4F), gpr{0}, gpr{0});
    }
}

int kt_sound_goes_on(int kazooie_sound) { return sound_goes_on(kazooie_sound); }
int kt_music_marker(int marker) { return music_marker(marker); }
void kt_log_wait(uint32_t kazooie_id, int marker, int begins, float seconds) {
    if (!logged()) return;
    std::fprintf(stderr, "[wait] object 0x%X, music marker 0x%X, %s %.1f s\n", kazooie_id,
                 marker, begins != 0 ? "asked for" : "given up", seconds);
}
void kt_music_channels(int mask, float seconds) { room_channels(mask, seconds); }
void kt_quiet_music(int quiet, int step) { quiet_music(quiet != 0, step); }

void kt_hold_player(int held) {
    if (!player_here()) return;
    Game game(g_rdram, g_ctx);
    if (logged()) std::fprintf(stderr, "[talk] player %s\n", held != 0 ? "held" : "free");
    if (held != 0) hold_player(game);
    else release_player(game);
}
void kt_face_player(const float at[3]) {
    uint8_t* const rdram = g_rdram;
    float from[3];
    float yaw = 0.0F;
    kt_player(from, &yaw);
    const uint32_t player = player_now();
    const uint32_t turned = player == 0 ? 0 : kt_word(player + kPlayerYaw);
    if (turned == 0) return;
    const float to = std::atan2(at[0] - from[0], at[2] - from[2]) * 180.0F /
                     std::numbers::pi_v<float>;
    write_float(rdram, guest(turned + 4), to < 0.0F ? to + 360.0F : to); // it turns to it
}
void kt_move_player(const float at[3]) { move_player(g_rdram, {at[0], at[1], at[2]}); }
int kt_button_held(int button) {
    return kt_word(kHeldFrames + static_cast<uint32_t>(button) * 4) != 0;
}
void kt_give_item(uint32_t item, int count) {
    // Eggs, red feathers and gold feathers.
    const uint32_t ours = item == 0xD ? 0x40 : item == 0xF ? 0x46 : item == 0x10 ? 0x47 : 0;
    if (ours == 0 || !player_here()) return;
    call(kGiveItem, guest(call(kCurrentPlayer)), guest(ours), guest(count));
}
void kt_fill_health(void) { fill_health(g_rdram); }
int kt_most_health(void) { return most_health(g_rdram); }
uint32_t kt_lesson(uint32_t move) { return randomizer::lesson_for(move); }
int kt_lesson_used(uint32_t move) {
    if (!randomizer::shuffled().on() ||
        randomizer::shuffled().find(randomizer::Place::kLesson, move) < 0) {
        return 0;
    }
    randomizer::shuffled().empty(randomizer::Place::kLesson, move);
    return 1;
}
uint32_t kt_used_moves(void) { return save().used_moves(); }
int kt_bottles_dead(void) { return bottles_is_dead(g_rdram, g_ctx); }
void kt_set_used_moves(uint32_t moves) {
    save().set_used_moves(static_cast<uint16_t>(moves));
}
void kt_vile_life(void) {
    const uint32_t before = save().lives_held();
    if (!save().collect_life(kVileScoreLife)) return;
    Game game(g_rdram, g_ctx);
    show_lives(game, g_rdram, before);
}
int kt_begun_in_kazooie(void) { return !save().begun_in_tooie(); }

int kt_give_jiggy(int number, const float position[3]) {
    const gpr at = guest(kt_put(5, position));
    Game game(g_rdram, g_ctx);
    const bool given = spawn_jiggy(game, g_rdram, number, at) != 0;
    if (given) g_jiggies.insert(number);
    return given;
}
int kt_jiggy_there(int number) { return g_jiggies.contains(number); }

int kt_ride(void) {
    const uint32_t player = player_now();
    return player == 0 ? 0 : static_cast<int>(player_ride(g_rdram, guest(player)));
}
void kt_start_ride(int ride) {
    const uint32_t player = player_now();
    if (player == 0) return;
    Game game(g_rdram, g_ctx);
    start_ride(game, g_rdram, guest(player), static_cast<Ride>(ride));
}
void kt_turn_player(const float angles[3]) {
    const uint32_t player = player_now();
    if (player == 0) return;
    call(kTurnPitch, guest(player), bits(angles[0]));
    call(kTurnYaw, guest(player), bits(angles[1]));
    call(kTurnRoll, guest(player), bits(angles[2]));
}
int kt_player_shoes(void) {
    const uint32_t player = player_now();
    return player == 0 ? 0 : static_cast<int>(call(kPlayerShoes, guest(player)));
}
void kt_player_timer(int timer, float seconds) {
    const uint32_t player = player_now();
    if (player != 0) call(kPlayerTimer, guest(player), gpr{0} + timer, bits(seconds));
}
int kt_camera_area(int number) {
    uint8_t* const rdram = g_rdram;
    return MEM_BU(number, guest(kCameraAreas));
}
void kt_set_camera_area(int number, int on) {
    call(kSetCameraArea, gpr{0} + number, gpr{on != 0});
}
void kt_tune_tempo(int track, int beat) { tune_tempo(track, beat); }
void kt_room_volume(int volume, int step) { room_volume(volume, step); }
void kt_go_to_map(int map, int entrance) {
    Game game(g_rdram, g_ctx);
    go_to_map(game, static_cast<uint8_t>(map), static_cast<uint32_t>(entrance));
}

void kt_raise_map_mesh(uint32_t mesh, float height) {
    Game game(g_rdram, g_ctx);
    raise_mesh(game, map_mesh_effect(game, g_rdram, mesh), height);
}

void kt_next_honeycomb(int number) {
    set_next_honeycomb(static_cast<uint32_t>(number));
}

uint32_t kt_spawn(uint32_t kazooie_id, const float position[3], int yaw) {
    uint8_t* const rdram = g_rdram;
    if (kazooie_id == kKazooieHoneycomb && g_objects < kMostObjects) {
        call(kDropPrize, gpr{kOneHoneycomb}, guest(kt_put(0, position)));
        g_objects++;
        return 0; // Tooie looks after it from here
    }
    const uint16_t id = layout_actor_id(kazooie_id);
    if (id == 0 || g_objects >= kMostObjects) {
        return 0;
    }
    const gpr actor =
        guest(call(kSpawnObject, id, guest(kt_put(0, position)), guest(yaw)));
    if (actor == 0) return 0;
    g_objects++;
    return static_cast<uint32_t>(MEM_W(actor::kMarker, actor));
}

void kt_number(uint32_t marker, int number) {
    uint8_t* const rdram = g_rdram;
    const gpr actor = actor_of(marker);
    if (actor != 0) MEM_W(actor::kNumber, actor) = number;
}

void kt_remove(uint32_t marker) {
    const gpr actor = marker == 0 ? 0 : actor_of(marker);
    if (actor != 0 && !removed(g_rdram, actor)) call(kRemoveObject, actor);
}

void kt_show(uint32_t marker, const KtObject* object) {
    uint8_t* const rdram = g_rdram;
    const gpr actor = marker == 0 ? 0 : actor_of(marker);
    if (actor == 0 || removed(rdram, actor)) return;
    const gpr at = guest(marker);
    for (int i = 0; i < 3; i++) {
        if (!std::isfinite(object->position[i])) return;
        write_float(rdram, actor + actor::kPosition + i * 4, object->position[i]);
    }
    write_float(rdram, actor + kPitch, object->pitch);
    write_float(rdram, actor + actor::kYaw, object->yaw);
    write_float(rdram, actor + actor::kYawTarget, object->yaw);
    write_float(rdram, actor + kRoll, object->roll);
    write_float(rdram, actor + actor::kScale, object->scale);
    MEM_B(kAlpha, actor) = static_cast<int8_t>(object->alpha);
    for (uint32_t i = 0; i < 3; i++) MEM_B(actor::kHealth + i, actor) = 99;
    const gpr prop = MEM_W(0, at);
    const uint8_t others = MEM_BU(kPropSolidByte, prop) & ~kPropSolidBit;
    MEM_B(kPropSolidByte, prop) =
        static_cast<int8_t>(others | (object->solid ? kPropSolidBit : 0));
    const uint32_t kind = object->touches == KT_TOUCH_ALWAYS_HURTS ? kAlwaysHurtingMarker
                          : object->touches == KT_TOUCH_HURTS      ? kHurtingMarker
                                                                   : kPlainMarker;
    MEM_H(kMarkerKind, at) =
        static_cast<int16_t>(kind << 6 | (MEM_HU(kMarkerKind, at) & 0x3F));

    const uint16_t asset = animation_asset(object->animation);
    if (asset == 0) return;
    const gpr animation = guest(call(kAnimationOf, actor));
    if (animation == 0) return;
    if (object->new_animation) {
        call(kAnimationSmooth, animation, gpr{object->blend_seconds > 0.0F});
        call(kAnimationBlend, animation, bits(object->blend_seconds));
        call(kAnimationAsset, animation, gpr{asset});
        call(kAnimationPlayback, animation, gpr{2}); // over and over
        call(kAnimationSeconds, animation, bits(100000.0F)); // only we move it
        call(kAnimationStart, animation);
    }
    const float progress =
        std::isfinite(object->progress) ? std::clamp(object->progress, 0.0F, 0.9999F) : 0.0F;
    call(kAnimationTimer, animation, bits(progress));
}

int kt_move(uint32_t marker, uint32_t kazooie_id, const float position[3], float yaw) {
    uint8_t* const rdram = g_rdram;
    const gpr actor = marker == 0 ? 0 : actor_of(marker);
    if (actor == 0 || removed(rdram, actor) ||
        actor_id(rdram, actor) != layout_actor_id(kazooie_id)) {
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        if (!std::isfinite(position[i])) return 0;
        write_float(rdram, actor + actor::kPosition + i * 4, position[i]);
    }
    write_float(rdram, actor + actor::kYaw, yaw);
    return 1;
}

int kt_is_drawn(uint32_t marker) {
    const auto seen = g_seen.find(marker);
    return seen != g_seen.end() && seen->second.drawn;
}

int kt_reference_point(uint32_t marker, int index, float at[3]) {
    const std::array<float, 3>& point = g_seen[marker].points[index];
    if (kt_is_drawn(marker) == 0) return 0;
    std::ranges::copy(point, at);
    return at[0] != 0.0F || at[1] != 0.0F || at[2] != 0.0F;
}

void kt_draw_self(const float position[3], const float rotation[3], float scale,
                  int alpha) {
    uint8_t* const rdram = g_rdram;
    const Kind* const kind =
        g_drawn == 0 ? nullptr : kind_of(actor_id(rdram, g_drawn) - kActorBase);
    if (kind == nullptr || kind->model == kNoModel) return;
    const std::array<uint32_t, 7> places = {0x04, 0x08, 0x0C, kPitch,
                                            actor::kYaw, kRoll, actor::kScale};
    const std::array<float, 7> values = {position[0], position[1], position[2],
                                         rotation[0], rotation[1], rotation[2], scale};
    std::array<int32_t, 7> before{};
    for (size_t i = 0; i < places.size(); i++) {
        before[i] = MEM_W(places[i], g_drawn);
        write_float(rdram, g_drawn + places[i], values[i]);
    }
    const uint8_t own_alpha = MEM_BU(kAlpha, g_drawn);
    if (alpha >= 0 && own_alpha == 0xFF) MEM_B(kAlpha, g_drawn) = static_cast<int8_t>(alpha);
    // Also while it fades: kDrawSeeThrough is for things without bones, and sets
    // neither the pose, the parts nor the alpha.
    call(kDrawSolid, g_drawn, g_draw_list);
    MEM_B(kAlpha, g_drawn) = static_cast<int8_t>(own_alpha);
    for (size_t i = 0; i < places.size(); i++) MEM_W(places[i], g_drawn) = before[i];
}

int kt_set_solid(uint32_t marker, int solid) {
    uint8_t* const rdram = g_rdram;
    const gpr actor = marker == 0 ? 0 : actor_of(marker);
    if (actor == 0 || removed(rdram, actor)) return 0;
    const gpr prop = MEM_W(0, guest(marker));
    const uint8_t before = MEM_BU(kPropSolidByte, prop);
    MEM_B(kPropSolidByte, prop) = static_cast<int8_t>(
        solid != 0 ? before | kPropSolidBit : before & ~kPropSolidBit);
    return (before & kPropSolidBit) != 0;
}

int kt_model_size(uint32_t kazooie_asset, float middle[3]) {
    uint8_t* const rdram = g_rdram;
    const uint16_t asset = model_asset(kazooie_asset);
    if (asset == kNoModel) return 0;
    const uint32_t model = call(kLoadModel, gpr{asset});
    if (model == 0) return 0;
    const gpr points = guest(model + kt_word(model + kModelPoints));
    for (int i = 0; i < 3; i++) middle[i] = MEM_H(kPointsMiddle + i * 2, points);
    const int size = MEM_H(kPointsSize, points);
    call(kReleaseModel, gpr{asset});
    return size;
}

int kt_draw_model(uint32_t kazooie_asset, const float position[3],
                  const float rotation[3], float scale) {
    const uint16_t asset =
        stand_in(0) != 0 ? kStandInPiece : model_asset(kazooie_asset);
    if (g_drawn == 0 || asset == kNoModel) return 0;
    const uint32_t model = call(kLoadModel, gpr{asset});
    if (model == 0) return 0;
    if (kt_word(model + kModelBones) != 0) {
        // Tooie poses these through an object, and spoils its memory without one.
        call(kReleaseModel, gpr{asset});
        return 0;
    }
    call(kDrawModel, guest(kt_put(1, position)), guest(kt_put(2, rotation)), bits(scale),
         gpr{0}, guest(model));
    call(kReleaseModel, gpr{asset});
    return 1;
}

} // extern "C"

// Where Tooie has chosen which honeycomb comes out of a beehive or an enemy (in
// r2). It keeps the two special ones for some of its own worlds. Kazooie has only
// the plain one.
extern "C" void tooie_kz_honeycomb(uint8_t* rdram, recomp_context* ctx) {
    if (current_kazooie_map(rdram) == 0) return;
    const auto chosen = static_cast<int32_t>(ctx->r2);
    if (chosen == kRandomHoneycomb || chosen == kSkillHoneycomb) ctx->r2 = kHoneycomb;
}

// At the entry of glhittableDll_entrypoint_1, where an egg or an explosion (its
// marker is in a0) has met something (a1). Tooie looks up how much that hurts by
// the other's kind. A blue egg takes a third of a land enemy's health, which our
// enemies get back every frame, and nothing at all from a plain object. Kazooie's
// code counts the hits itself and has to hear of each one, so until kt_show gives
// it its own kind back, the enemy is one that every hit beats.
extern "C" void tooie_kz_egg_hit(uint8_t* rdram, recomp_context* ctx) {
    const auto target = static_cast<uint32_t>(ctx->r5);
    if (kz_takes_eggs(target) == 0) return;
    const gpr at = guest(target);
    MEM_H(kMarkerKind, at) =
        static_cast<int16_t>(kFragileMarker << 6 | (MEM_HU(kMarkerKind, at) & 0x3F));
}

// In Tooie's code for something hit, where it has looked up what the hit does to
// this kind of thing: 0x9C of its stack has the object, 0x98 what to drop and 0x94
// how far to throw it (and whether to sound). Our enemies' own code does all that.
// Their marker is that of an enemy of Tooie's that one hit beats, so each hit gave
// a honeycomb and threw them over any edge.
extern "C" void tooie_kz_own_hit(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kObject = 0x9C;
    constexpr uint32_t kDrop = 0x98;
    constexpr uint32_t kThrow = 0x94;
    const auto actor = static_cast<uint32_t>(MEM_W(kObject, ctx->r29));
    if (actor < 0x80000000U || !is_enemy(rdram, guest(actor))) return;
    MEM_W(kDrop, ctx->r29) = 0;
    MEM_W(kThrow, ctx->r29) = 0;
}

// Tooie's molehills in Spiral Mountain (chmole_training). Each has its number at 0x54.
extern "C" int tooie_kz_hill_waits(uint8_t* rdram, recomp_context* ctx) {
    constexpr int kLessons[] = {2, 6, 7, 5, 4, 3, 0, 8}; // Kazooie's number for it
    const uint32_t word = static_cast<uint32_t>(MEM_W(0x54, ctx->r4));
    const float number = std::bit_cast<float>(word);
    if (!(number >= 0.0F && number < 8.0F)) return 0;
    return kz_hill_waits(kLessons[static_cast<int>(number)]);
}
