#include "counter_pictures.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <vector>

#include "../kazooie_audio.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_save.hpp"
#include "extra_health.hpp"
#include "game_call.hpp"
#include "pickup_counters.hpp"
#include "tooie_kazooie.h"
#include "vile_counters.hpp"

// Follows src/core2/fx/jinjoscore.c, fx/honeycarrierscore.c, code_73640.c,
// code_74290.c and code_74ED0.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// Kazooie moves these once a frame and draws 30 frames a second, so here they
// move in steps of a thirtieth of a second.
namespace tooie::kazooie {
namespace {

constexpr float kStep = 1.0F / 30.0F;

constexpr uint32_t kCursor = 0x80127658;     // where the frame's commands go
constexpr uint32_t kFlatView = 0x800E42F0;   // (cursor, wide): x and y in quarters
constexpr uint32_t kUsualView = 0x800E4640;  // (cursor)
constexpr uint32_t kGameMode = 0x80127760;
constexpr uint32_t kPaused = 4;
constexpr uint32_t kPlaySound = 0x800C3EE4;      // (sound, volume)
constexpr uint32_t kPlaySoundPitch = 0x800C3FF0; // (sound, pitch, volume)

// Kazooie's picture is 292 by 216, and Tooie's flat view 304 by 228.
constexpr float kWidth = 292.0F;
constexpr float kHeight = 216.0F;
constexpr float kAcross = 304.0F / kWidth;
constexpr float kDown = 228.0F / kHeight;

constexpr int kFaceTurns = 0x3EE; // enum sfx_e
constexpr int kRingClicks = 0x90;
constexpr int kRingFull = 0x18;   // enum comusic_e
constexpr int kDing = 0x2B;

struct Picture {
    uint32_t width = 0;
    uint32_t height = 0;
    std::array<uint16_t, 16> palette{};
    std::vector<uint8_t> texels; // 4 bits each with the palette, or 16 without
};
std::vector<Picture> g_faces; // the frames of a Jinjo turning his head
Picture g_comb;
Picture g_full_comb;

uint32_t be16(std::span<const uint8_t> b, size_t at) {
    return uint32_t{b[at]} << 8 | b[at + 1];
}

// The first piece of each frame, which is all that Kazooie draws here.
std::vector<Picture> read_pictures(std::span<const uint8_t> in) {
    constexpr uint32_t kSixteenColours = 1;
    constexpr uint32_t k256Colours = 4;
    std::vector<Picture> pictures;
    if (in.size() < 0x10) return {};
    const uint32_t frames = be16(in, 0);
    const uint32_t type = be16(in, 2);
    if (frames == 0 || frames > 32 || in.size() < 0x10 + frames * size_t{4}) return {};
    if (type != kSixteenColours && type != k256Colours) return {};
    const auto align8 = [](size_t at) { return (at + 7) & ~size_t{7}; };
    const size_t colours = type == kSixteenColours ? 16 : 256;
    for (uint32_t i = 0; i < frames; i++) {
        const size_t start = 0x10 + frames * size_t{4} +
                             (be16(in, 0x10 + i * 4) << 16 | be16(in, 0x12 + i * 4));
        const size_t palette = align8(start + 20);
        const size_t piece = palette + colours * 2;
        if (piece > in.size() || in.size() - piece < 8) return {};
        Picture picture;
        picture.width = be16(in, piece + 4);
        picture.height = be16(in, piece + 6);
        const size_t texels = align8(piece + 8);
        const size_t count = size_t{picture.width} * picture.height;
        // The console loads whole rows of 8 bytes into 4 KB.
        if (picture.width == 0 || picture.width % 16 != 0 || count == 0 || count > 1024) {
            return {};
        }
        if (colours == 16) {
            if (texels + count / 2 > in.size()) return {};
            for (size_t c = 0; c < 16; c++) {
                picture.palette[c] = static_cast<uint16_t>(be16(in, palette + c * 2));
            }
            picture.texels.assign(in.begin() + texels, in.begin() + texels + count / 2);
        } else {
            if (texels + count > in.size()) return {};
            for (size_t t = 0; t < count; t++) {
                const size_t colour = palette + in[texels + t] * size_t{2};
                picture.texels.push_back(in[colour]);
                picture.texels.push_back(in[colour + 1]);
            }
        }
        pictures.push_back(std::move(picture));
    }
    return pictures;
}

// A pink Jinjo's colours for the others: blue, green, orange, pink, yellow. What
// goes past the end of one colour spills into the next, as in Kazooie.
uint16_t face_colour(uint16_t colour, uint32_t jinjo) {
    int32_t red = colour >> 11 & 0x1F;
    int32_t green = colour >> 6 & 0x1F;
    int32_t blue = colour >> 1 & 0x1F;
    const int32_t old_green = green;
    if (red < 0x10 || green < 0x10 || blue < 0x10) {
        switch (jinjo) {
        case 0:
            red = static_cast<int32_t>(red * 0.25);
            green = static_cast<int32_t>(old_green * 1.5);
            break;
        case 1:
            red = static_cast<int32_t>(red * 0.2);
            green = blue;
            blue = static_cast<int32_t>(blue * 0.2);
            break;
        case 2:
            green = static_cast<int32_t>(blue * 0.6);
            blue = static_cast<int32_t>(old_green * 0.4);
            break;
        case 4:
            green = blue;
            blue = static_cast<int32_t>(old_green * 0.4);
            break;
        default: break;
        }
    }
    return static_cast<uint16_t>(red << 11 | green << 6 | blue << 1 | (colour & 1));
}

// How a counter slides in, waits three seconds and slides out.
enum class Slide { Hidden, In, Shown, Out };
constexpr float kWait = 3.0F;

struct Slider {
    std::span<const float> steps; // the last one is 0
    Slide state = Slide::Hidden;
    float offset = 0.0F;
    float wait = 0.0F;
    size_t at = 0;

    void hide() {
        state = Slide::Hidden;
        offset = wait = 0.0F;
        at = 0;
    }
    void show() { state = Slide::In; }
    // Kazooie ends the row of Jinjos a little later than the ring.
    void step(bool paused, bool past_the_edge) {
        switch (state) {
        case Slide::Hidden: break;
        case Slide::In:
            offset += steps[at];
            if (steps[at] == 0.0F) {
                wait = kWait;
                state = Slide::Shown;
            } else {
                at++;
            }
            break;
        case Slide::Shown:
            if (paused) break;
            wait -= kStep;
            if (wait < 0.0F) state = Slide::Out;
            break;
        case Slide::Out:
            if (past_the_edge ? offset < -20.0F : at == 0) {
                hide();
                break;
            }
            if (at > 0) at--;
            offset -= steps[at];
            break;
        }
    }
};

constexpr std::array kFaceSteps = {14.0F, 10.5F, 7.5F, 5.0F, 3.0F, 2.0F, -1.0F, -1.0F, 0.0F};
constexpr std::array kRingSteps = {21.0F, 17.0F, 13.0F, 10.0F, 7.0F, 5.0F,
                                   3.0F, 2.0F, -1.0F, -1.0F, 0.0F};

enum class Face { Missing, Looking, Turning, Settling, Glancing };

struct Faces {
    Slider slide{kFaceSteps};
    bool loaded = false;
    std::array<Face, kJinjosPerWorld> state{};
    std::array<float, kJinjosPerWorld> frame{};
    std::array<float, kJinjosPerWorld> below{};
    float jiggies = 0.0F; // seconds that their counter is still there
} g_jinjos;

struct Ring {
    Slider slide{kRingSteps};
    bool loaded = false;
    bool in_place = false; // turned as far as it should
    bool counted = false;  // the number shown is the real one
    int phase = 0;         // filling, spinning, growing together
    int wanted = 0;
    float number = 0.0F;
    int shown = 0;
    float first_angle = -272.0F;
    float spread = 1.0F;
    float turn = 0.0F;
    float extra_turn = 0.0F;
    float size = 1.0F;
    int full_alpha = 0;
    int new_alpha = 0x50;
    float ding = 0.0F;
    float health = 0.0F; // seconds until Banjo gets his
} g_ring;

uint32_t g_room = 0; // Tooie's number of the map
uint32_t g_map = 0;  // Kazooie's, or 0 in Tooie's own
float g_time = 0.0F;

uint32_t jinjo_bits(uint32_t map) {
    const int world = world_of_level(level_of_map(map));
    return world < 0 ? 0 : save().jinjos_in_world(static_cast<uint32_t>(world));
}

void reset_ring() {
    g_ring.first_angle = -272.0F;
    g_ring.spread = 1.0F;
    g_ring.phase = 0;
    g_ring.turn = 60.0F * static_cast<float>(std::max(g_ring.wanted - 1, 0));
    g_ring.extra_turn = 0.0F;
    g_ring.size = 1.0F;
    g_ring.new_alpha = 0x50;
    g_ring.loaded = false;
}

// Shows what is held, without a move.
void settle_ring() {
    g_ring.slide.hide();
    g_ring.wanted = static_cast<int>(save().honeycombs() % 6);
    g_ring.number = static_cast<float>(g_ring.wanted);
    g_ring.ding = g_ring.health = 0.0F;
    count_honeycombs();
    reset_ring();
}

bool ring_busy() {
    if (g_faces.empty()) return false; // no pictures, so it never moves
    return g_ring.slide.state != Slide::Hidden || g_ring.ding > 0.0F || g_ring.health > 0.0F;
}

void enter_map(uint32_t map) {
    g_map = map;
    g_time = 0.0F;
    g_jinjos.slide.hide();
    g_jinjos.loaded = false;
    g_jinjos.jiggies = 0.0F;
    const uint32_t found = jinjo_bits(map);
    for (uint32_t i = 0; i < kJinjosPerWorld; i++) {
        g_jinjos.state[i] = (found >> i & 1) != 0 ? Face::Settling : Face::Missing;
        g_jinjos.frame[i] = 0.0F;
    }
    settle_ring();
}

void step_faces(Game& game, bool paused) {
    Faces& f = g_jinjos;
    f.slide.step(paused, true);
    f.jiggies = std::max(f.jiggies - kStep, 0.0F);
    if (f.slide.state == Slide::Hidden) {
        f.loaded = false;
        return;
    }
    if (f.slide.state == Slide::In && !f.loaded) {
        f.loaded = true;
        f.below.fill(64.0F);
    }
    const uint32_t found = jinjo_bits(g_map);
    for (uint32_t i = 0; i < kJinjosPerWorld; i++) {
        float& frame = f.frame[i];
        switch (f.state[i]) {
        case Face::Missing:
            if ((found >> i & 1) != 0 && f.slide.state == Slide::Shown && f.below[i] < 1.0F) {
                f.state[i] = Face::Turning;
                game.call(kPlaySound, kazooie_sound(kFaceTurns), 26000);
            }
            break;
        case Face::Turning:
            frame += kStep * 15.0F;
            if (frame >= 9.0F) {
                frame = 9.0F;
                f.state[i] = Face::Settling;
            }
            break;
        case Face::Looking:
            if (game.random(0.0F, 1.0F) > 0.95F) f.state[i] = Face::Glancing;
            break;
        case Face::Glancing:
            frame += kStep * 30.0F;
            if (frame >= 12.0F) {
                frame = 12.0F;
                f.state[i] = Face::Settling;
            }
            break;
        case Face::Settling:
            frame -= kStep * 30.0F;
            if (static_cast<int>(frame) < 10) {
                frame = 9.0F;
                f.state[i] = Face::Looking;
            }
            break;
        }
        if (f.slide.state != Slide::Out && (i == 0 || f.below[i - 1] < 15.0F) &&
            f.below[i] >= 1.0F) {
            f.below[i] *= 0.6F;
        }
    }
}

// The ring turns until its newest comb is at the bottom, and stays exact there.
float exact_turn(float angle) {
    const float wanted = static_cast<float>(g_ring.shown - 1) * 60.0F;
    return std::abs(wanted - angle) < 2.0F ? wanted : angle;
}

void step_ring(Game& game, uint8_t* rdram, bool paused) {
    Ring& r = g_ring;
    if (r.ding > 0.0F && (r.ding -= kStep) <= 0.0F) play_tune(kDing, 28000);
    if (r.health > 0.0F && (r.health -= kStep) <= 0.0F) gain_health(game, rdram);
    grow_health_row(game, rdram, kStep);
    const auto whole = [&] { return static_cast<int>(r.number + 0.01F); };
    if (r.slide.state == Slide::Shown && whole() != r.wanted) {
        const float missing = static_cast<float>(r.wanted) - r.number;
        r.number += std::copysign(std::min(kStep * std::max(missing, 8.0F), 1.0F), missing);
        r.slide.show();
    }
    r.slide.step(paused, false);
    if (r.slide.state == Slide::Hidden) {
        r.loaded = false;
        r.new_alpha = 0x50;
        return;
    }
    r.shown = whole();
    const bool in_place = exact_turn(r.turn) == static_cast<float>(r.shown - 1) * 60.0F;
    if (!r.in_place && in_place && r.shown != 1) {
        game.call(kPlaySoundPitch, kazooie_sound(kRingClicks),
                  std::bit_cast<int32_t>(1.3F), 0x7FF8);
    }
    r.counted = r.shown == r.wanted;
    r.in_place = in_place;
    if (r.counted && r.in_place) r.new_alpha = std::min(r.new_alpha + 0x10, 0xFF);

    if (r.slide.state == Slide::In) r.loaded = true;
    if (r.slide.state != Slide::Shown) return;
    switch (r.phase) {
    case 0:
        if (!r.counted) break;
        if (r.shown >= 6 && r.in_place && r.new_alpha == 0xFF) {
            r.phase = 1;
            r.extra_turn = 20.0F;
            play_tune(kRingFull, 28000);
        } else if (r.shown > 1 && !r.in_place) {
            const float left = static_cast<float>(r.shown - 1) * 60.0F - r.turn;
            r.turn += std::max(left * kStep * 3.0F, 2.0F);
        }
        break;
    case 1:
        r.first_angle += 240.0F * kStep;
        r.spread -= kStep * 0.4F;
        if (r.spread < 0.0F) {
            r.phase = 2;
            r.full_alpha = 0;
            r.size = 0.9999F;
            r.wanted = static_cast<int>(save().honeycombs() % 6);
            r.ding = 0.25F;
            r.health = 1.25F;
            show_health(game); // as it was, to be seen growing
        }
        break;
    default:
        r.size *= std::sqrt(r.size);
        r.extra_turn *= 1.1F;
        r.full_alpha = std::min(static_cast<int>(r.full_alpha + 400.0F * kStep), 255);
        if (r.size < 0.1F) reset_ring();
        break;
    }
    if (r.phase == 1) r.slide.show();
}

// --- Drawing -----------------------------------------------------------------

struct Corner {
    float x, y;
};

// Puts commands at the game's cursor. Pictures and corners go between them and
// are jumped over, so nothing else of the game's memory is used.
class Commands {
public:
    explicit Commands(uint8_t* memory)
        : rdram(memory), at_(static_cast<uint32_t>(MEM_W(0, guest(kCursor)))) {}
    ~Commands() { MEM_W(0, guest(kCursor)) = static_cast<int32_t>(at_); }
    Commands(const Commands&) = delete;
    Commands& operator=(const Commands&) = delete;

    void add(uint32_t high, uint32_t low) {
        MEM_W(0, guest(at_)) = static_cast<int32_t>(high);
        MEM_W(4, guest(at_)) = static_cast<int32_t>(low);
        at_ += 8;
    }

    // Returns where the bytes are.
    uint32_t data(std::span<const uint8_t> bytes) {
        const uint32_t start = at_ + 8;
        const uint32_t end = start + ((static_cast<uint32_t>(bytes.size()) + 7) & ~7U);
        add(0xDE010000, end); // go on from there
        for (uint32_t i = 0; i < bytes.size(); i++) {
            MEM_B(i, guest(start)) = static_cast<int8_t>(bytes[i]);
        }
        at_ = end;
        return start;
    }

    void start() {
        sync();
        add(0xD9000000 | (~0x1F0605U & 0xFFFFFF), 0);
        add(0xD9FFFFFF, 0x280004);
        add(0xD7000002, 0x80008000);
        add(0xE3000A01, 0);          // one cycle
        add(0xE200001C, 0x00504240); // see-through, no depth
    }
    void end() {
        sync();
        add(0xE3001001, 0); // no palette
    }
    void sync() { add(0xE7000000, 0); }

    // The picture's own colours, or all of it in the colour given below.
    void colours(bool own, uint8_t alpha) {
        sync();
        const uint32_t from = own ? 1 : 3; // the texture, or the primitive colour
        add(0xFC000000 | 15U << 20 | 31U << 15 | 1U << 12 | 3U << 9 | 15U << 5 | 31U,
            15U << 28 | 15U << 24 | 1U << 21 | 3U << 18 | from << 15 | 7U << 12 |
                7U << 9 | from << 6 | 7U << 3 | 7U);
        add(0xFA000000, alpha);
    }

    void load(const Picture& picture, uint32_t texels, bool palette) {
        const uint32_t row = palette ? picture.width / 16 : picture.width / 4;
        const uint32_t words = palette ? picture.width * picture.height / 4
                                       : picture.width * picture.height;
        const uint32_t image = palette ? 0x500000 : 0x100000; // 16 bits at a time
        const uint32_t tile = palette ? 0x400000 : 0x100000;
        constexpr uint32_t kClamp = 0x00080200;
        sync();
        add(0xE3001001, palette ? 0x8000 : 0);
        add(0xFD000000 | image, texels);
        add(0xF5000000 | image, 0x07000000 | kClamp);
        add(0xE6000000, 0);
        add(0xF3000000, 0x07000000 | (words - 1) << 12 | (2048 + row - 1) / row);
        sync();
        add(0xF5000000 | tile | row << 9, kClamp);
        add(0xF2000000, (picture.width - 1) << 14 | (picture.height - 1) << 2);
    }

    void load_palette(uint32_t palette) {
        add(0xFD100000, palette);
        add(0xE8000000, 0);
        add(0xF5000100, 0x07000000);
        add(0xE6000000, 0);
        add(0xF0000000, 0x0703C000);
        sync();
    }

    // Corners: top left, top right, bottom left, bottom right, in Kazooie's
    // units from the middle of the screen.
    void draw(const Picture& picture, const std::array<Corner, 4>& corners) {
        std::array<uint8_t, 64> bytes{};
        const auto put = [&](size_t at, int value) {
            bytes[at] = static_cast<uint8_t>(value >> 8);
            bytes[at + 1] = static_cast<uint8_t>(value);
        };
        for (size_t i = 0; i < corners.size(); i++) {
            put(i * 16, static_cast<int>(corners[i].x * kAcross * 4.0F));
            put(i * 16 + 2, static_cast<int>(corners[i].y * kDown * 4.0F));
            put(i * 16 + 4, -20);
            put(i * 16 + 8, i % 2 == 0 ? 0 : static_cast<int>(picture.width - 1) << 6);
            put(i * 16 + 10, i < 2 ? 0 : static_cast<int>(picture.height - 1) << 6);
        }
        const uint32_t at = data(bytes);
        add(0x01000000 | 4 << 12 | 4 << 1, at);
        add(0x06000206, 0x00000604);
    }

private:
    static gpr guest(uint32_t address) {
        return static_cast<gpr>(static_cast<int32_t>(address));
    }
    uint8_t* rdram; // the MEM_ macros need this name
    uint32_t at_;
};

void draw_faces(Commands& out) {
    const Faces& f = g_jinjos;
    // A counter that comes later pushes this one up.
    const float up = f.slide.offset + (f.jiggies > 0.0F ? 40.0F : 0.0F);
    for (uint32_t i = 0; i < kJinjosPerWorld; i++) {
        const auto frame = std::min(static_cast<size_t>(f.frame[i]), g_faces.size() - 1);
        const Picture& picture = g_faces[frame];
        std::array<uint8_t, 32> palette{};
        for (size_t c = 0; c < 16; c++) {
            const uint16_t colour = face_colour(picture.palette[c], i);
            palette[c * 2] = static_cast<uint8_t>(colour >> 8);
            palette[c * 2 + 1] = static_cast<uint8_t>(colour);
        }
        out.load(picture, out.data(picture.texels), true);
        out.load_palette(out.data(palette));
        const bool found = f.state[i] != Face::Missing;
        const float width = static_cast<float>(picture.width) / 2.0F;
        const float height = static_cast<float>(picture.height) / 2.0F;
        float x = 44.0F + 32.0F * static_cast<float>(i) - kWidth / 2.0F;
        float y = kHeight / 2.0F + up - 266.0F + 40.0F - f.below[i];
        // One that has been found has a shadow behind him.
        for (int layer = found ? 1 : 0; layer >= 0; layer--) {
            if (layer != 0) out.colours(false, 0x8C);
            else out.colours(true, found ? 0xFF : 0x6E);
            out.draw(picture, {{{x - width, y + height}, {x + width, y + height},
                                {x - width, y - height}, {x + width, y - height}}});
            x -= 2.0F;
            y += 2.0F;
        }
    }
}

void draw_ring(Commands& out) {
    const Ring& r = g_ring;
    constexpr float kRadians = 0.017453292F;
    constexpr std::array kOrder = {2, 1, 0, 3, 4, 5};
    const bool together = r.phase == 2;
    const Corner middle{244.0F - kWidth / 2.0F, r.slide.offset + kHeight / 2.0F - 246.0F};
    const float turn = exact_turn(r.turn + r.extra_turn) * kRadians;
    const float distance = std::clamp(r.spread, 0.0F, 1.0F) * 24.5F;

    const auto draw = [&](const Picture& picture, int place) {
        const float angle = (r.first_angle - 60.0F * static_cast<float>(place)) * kRadians;
        const float x = std::trunc(std::cos(angle) * distance + middle.x) - middle.x;
        const float y = std::trunc(std::sin(angle) * distance + middle.y) - middle.y;
        const float width = static_cast<float>(picture.width) / 2.0F;
        const float height = static_cast<float>(picture.height) / 2.0F;
        std::array<Corner, 4> corners{{{x - width, y + height}, {x + width, y + height},
                                       {x - width, y - height}, {x + width, y - height}}};
        for (Corner& c : corners) {
            c = {middle.x + r.size * (c.x * std::cos(turn) - c.y * std::sin(turn)),
                 middle.y + r.size * (c.x * std::sin(turn) + c.y * std::cos(turn))};
        }
        out.draw(picture, corners);
    };

    if (together) {
        out.load(g_full_comb, out.data(g_full_comb.texels), false);
        out.colours(true, static_cast<uint8_t>(r.full_alpha));
        draw(g_full_comb, kOrder[0]);
        out.load(g_comb, out.data(g_comb.texels), false);
        out.colours(true, static_cast<uint8_t>(0xFF - r.full_alpha));
        draw(g_comb, kOrder[1]);
        return;
    }
    out.load(g_comb, out.data(g_comb.texels), false);
    for (const int place : kOrder) {
        int alpha = 0xFF;
        if (r.shown <= place) alpha = 0x50;
        else if (r.counted && r.shown - 1 == place) alpha = r.new_alpha;
        out.colours(true, static_cast<uint8_t>(alpha));
        draw(g_comb, place);
    }
}

void update_pictures(uint8_t* rdram, recomp_context* ctx) {
    // There is no map at all while one is loading.
    constexpr uint32_t kCurrentMap = 0x80132DC2;
    const uint32_t room = MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap)));
    if (room == 0) return;
    const uint32_t map = current_kazooie_map(rdram);
    if (room != g_room) {
        g_room = room;
        enter_map(map);
    }
    if (map == 0) {
        // Tooie's own levels get their counters back at once. Only the ring is seen
        // there, for the honeycombs that moved to Tooie's Spiral Mountain.
        return_counters(rdram);
        if (!ring_busy()) {
            settle_ring();
            update_health(rdram);
            return;
        }
    }
    update_health(rdram);
    if (g_faces.empty()) return;
    Game game(rdram, ctx);
    g_time = std::min(g_time + game.seconds(), 0.1F);
    const bool paused =
        MEM_BU(0, static_cast<gpr>(static_cast<int32_t>(kGameMode))) == kPaused;
    while (g_time > kStep - 0.002F) {
        g_time -= kStep;
        if (map != 0) step_faces(game, paused);
        step_ring(game, rdram, paused);
    }
    const bool faces = g_jinjos.slide.state != Slide::Hidden && g_jinjos.loaded;
    const bool ring = g_ring.slide.state != Slide::Hidden && g_ring.loaded;
    if (!faces && !ring) return;
    game.call(kFlatView, static_cast<int32_t>(kCursor), 0);
    {
        Commands out(rdram);
        out.start();
        if (faces) draw_faces(out);
        if (ring) draw_ring(out);
        out.end();
    }
    game.call(kUsualView, static_cast<int32_t>(kCursor));
}

} // namespace

void start_counter_pictures(std::span<const uint8_t> rom) {
    constexpr uint32_t kFaceSprite = 0x7DF;
    constexpr uint32_t kCombSprite = 0x7DC;
    constexpr uint32_t kFullCombSprite = 0x7DD;
    std::vector<Picture> faces = read_pictures(read_asset(rom, kFaceSprite));
    std::vector<Picture> comb = read_pictures(read_asset(rom, kCombSprite));
    std::vector<Picture> full = read_pictures(read_asset(rom, kFullCombSprite));
    if (faces.size() != 13 || comb.empty() || full.empty()) {
        std::fprintf(stderr, "[kazooie] no pictures for the Jinjo and honeycomb counters\n");
        return;
    }
    g_comb = std::move(comb.front());
    g_full_comb = std::move(full.front());
    g_faces = std::move(faces);
}

void show_jinjo_faces() { g_jinjos.slide.show(); }

void show_honeycomb_ring() {
    if (g_ring.phase == 0 && save().honeycombs() != 0) {
        g_ring.wanted = static_cast<int>((save().honeycombs() - 1) % 6 + 1);
    }
    g_ring.slide.show();
}

void jiggies_shown() { g_jinjos.jiggies = kWait + 0.5F; }

} // namespace tooie::kazooie

// After Tooie has drawn its own counters, and before what covers the screen
// between maps.
extern "C" void tooie_kz_counters(uint8_t* rdram, recomp_context* ctx) {
    tooie::kazooie::update_pictures(rdram, ctx);
    tooie::kazooie::draw_vile_counters(rdram, ctx);
}
