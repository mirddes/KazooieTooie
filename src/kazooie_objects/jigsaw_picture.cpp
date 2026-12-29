#include <algorithm>
#include <cmath>
#include <string>

#include "../kazooie_dialog.hpp"
#include "door_scene.hpp"
#include "jigsaw_game.hpp"
#include "lair.hpp"
#include "lair_game.hpp"
#include "lair_progress.hpp"

// The podiums where the player puts Jiggies into the pictures of the worlds.
// From src/lair/jigsawpicture.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// The podium is this object. The picture is part of the map: each of its
// squares is a numbered mesh that is faded in and out.
//
// Unlike in Kazooie, the player doesn't place Jiggies one by one. With enough of them
// for the whole picture, A begins Tooie's jigsaw (jigsaw_game.cpp), and they go in once
// it is won. Those that an older save has in an unfinished picture count, and can be
// taken out as before. Without the jigsaw, all is as in Kazooie.
//
// Not here yet: looking at the picture with the camera, and the switch that
// brings up Click Clock Wood's podium, which is always up.
namespace tooie::kazooie {
namespace {

// Ours, in the object's own space.
constexpr uint32_t kPushing = 0x1C; // f32 seconds the stick has been pushed
constexpr uint32_t kSteppedOff = 0x24; // since the player last used it
constexpr uint32_t kSquaresShown = 0x28;
constexpr uint32_t kGlow = 0x30;   // f32, 0 to 255
constexpr uint32_t kOpenIn = 0x2C; // f32 seconds until the door may open
constexpr uint32_t kComeBack = 0x34; // a JigsawResult that is still to be shown

enum Step : int32_t { kIdle = 0, kTaught, kWaiting, kMoving, kDone };

constexpr float kNear = 500.0F; // shows the player's Jiggies
constexpr float kGreet = 300.0F;
constexpr float kTop = 48.0F;   // the podium's height
constexpr float kRound = 75.0F; // and a little less than its radius
constexpr float kAway = 95.0F;  // has walked off it
constexpr float kPushed = 0.5F; // of the way the stick goes
constexpr float kPushTime = 0.4F; // to leave without letting go of it first
constexpr float kGlowSpeed = 240.0F; // a second
constexpr float kPieceTime = 1.0F;
constexpr float kOpenTime = 2.0F;
constexpr float kDoneTime = 3.0F;
constexpr float kListenTime = 0.3F; // the A that ends a talk isn't one to begin
constexpr float kLaughAt = 2.0F; // seconds before that ends

constexpr int32_t kFirstLesson = 0xF58; // Bottles' words, to 0xF5A
constexpr int32_t kLastFirstLesson = 0xF5A;
constexpr int32_t kRemoveLesson = 0xF7C; // Bottles' words
constexpr int32_t kPlaceAllLesson = 0xF7D;

constexpr uint32_t kTooFewText = kOwnTexts; // Jiggywiggy's
constexpr uint8_t kJiggywiggy = 0x16;       // Tooie's portrait

constexpr uint32_t kStoodOnPodium = kProgressFlags + 0x16;
constexpr uint32_t kTaughtToPlace = kProgressFlags + 0x17;
constexpr uint32_t kGreeted = 0xA7; // file progress; its words are Bottles'
constexpr uint32_t kRanOut = kProgressFlags + 0xDE;
constexpr uint32_t kTaughtToRemove = kProgressFlags + 0xDF;
constexpr uint32_t kPlaceAllTaught = kProgressFlags + 0xE0;
constexpr uint32_t kSeenFinalPicture = kProgressFlags + 0xF6;
constexpr uint32_t kDoubleHealth = kProgressFlags + 0xB9;

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    if (picture_cost(lair_layout_number(rdram, actor)) == 0) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
    }
}

void fade_squares(Game& game, uint8_t* rdram, uint32_t picture, uint32_t squares,
                  bool in, float seconds) {
    for (uint32_t i = 0; i < picture_cost(picture); i++) {
        if ((squares >> i & 1) == 0) continue;
        fade_mesh(game, map_mesh_effect(game, rdram, square_mesh(picture, i)),
                  in ? 0 : 255, in ? 255 : 0, seconds);
    }
}

// Shows the squares that were already filled when the map was entered.
void show_squares(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    if (MEM_W(kSquaresShown, actor) != 0) return;
    if (map_mesh_effect(game, rdram, square_mesh(picture, 0)) == 0) return;
    const uint32_t filled =
        picture_squares(picture, jiggies_placed(save(), picture));
    for (uint32_t i = 0; i < picture_cost(picture); i++) {
        const uint32_t opacity = (filled >> i & 1) != 0 ? 255 : 0;
        fade_mesh(game, map_mesh_effect(game, rdram, square_mesh(picture, i)),
                  opacity, opacity, 0.0F);
    }
    MEM_W(kSquaresShown, actor) = 1;
}

bool on_podium(Game& game, uint8_t* rdram, gpr actor, const Vector& player) {
    const Vector at = position(rdram, actor);
    const float size = scale(rdram, actor);
    return std::hypot(player.x - at.x, player.z - at.z) < kRound * size &&
           std::abs(player.y - at.y - kTop * size) < 20.0F &&
           player_stands(game);
}

// The Jiggy on the podium is there twice in the model, dull and shining, and one
// fades into the other while the player stands on it.
void light_up(Game& game, uint8_t* rdram, gpr actor, bool lit, float seconds) {
    const uint32_t dull = actor_id(rdram, actor) - kActorBase == 0x3B7 ? 0x190
                                                                       : 0x192;
    const float change = kGlowSpeed * seconds * (lit ? 1.0F : -1.0F);
    const float glow =
        std::clamp(read_float(rdram, actor + kGlow) + change, 0.0F, 255.0F);
    write_float(rdram, actor + kGlow, glow);
    const auto level = static_cast<uint32_t>(glow);
    fade_mesh(game, mesh_effect(game, rdram, actor, dull), 255 - level,
              255 - level, 0.0F);
    fade_mesh(game, mesh_effect(game, rdram, actor, dull + 1), level, level, 0.0F);
}

// Pushing the stick walks off. The push that brought the player here only counts
// if it goes on, or they could never stop on the podium.
bool wants_to_walk(Game& game, uint8_t* rdram, gpr actor) {
    const float before = read_float(rdram, actor + kPushing);
    if (stick(game, rdram) < kPushed) {
        write_float(rdram, actor + kPushing, kPushTime);
        return false;
    }
    write_float(rdram, actor + kPushing, before + game.seconds());
    return before >= kPushTime;
}

void leave(Game& game, uint8_t* rdram, gpr actor) {
    release_player(game);
    MEM_W(kSteppedOff, actor) = 0;
    MEM_W(actor::kStep, actor) = kIdle;
}

// Says it, and remembers it with the flag. False if the screen is busy.
bool say(Game& game, uint8_t* rdram, uint32_t text, uint32_t mask,
         uint32_t flag) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    if (!start_conversation(game, rdram, talk)) return false;
    save().set_flag(flag, true);
    return true;
}

void greet(Game& game, uint8_t* rdram, uint32_t picture) {
    if (picture == 1) {
        say_once(game, rdram, kGreeted);
    } else if (picture == kFinalDoorPicture && !save().flag(kSeenFinalPicture)) {
        const bool enough = jiggies_held(save()) >= picture_cost(picture);
        say(game, rdram, enough ? 0xFC0 : 0xFAB, 0, kSeenFinalPicture);
    }
}

uint32_t jiggies_missing(uint32_t picture) {
    return picture_cost(picture) - jiggies_placed(save(), picture);
}

// Bottles explains how it works the first time.
void start(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    hold_player(game);
    write_float(rdram, actor + kPushing, 0.0F);
    MEM_W(actor::kStep, actor) = kWaiting;
    write_float(rdram, actor + actor::kTimer, 0.0F);
    if (save().flag(kTaughtToPlace)) {
        // Jiggies left in a picture from before may be wanted for another one.
        if (jigsaw_ready(picture) && jiggies_placed(save(), picture) > 0 &&
            jiggies_held(save()) < jiggies_missing(picture) &&
            !save().flag(kTaughtToRemove)) {
            say(game, rdram, kRemoveLesson, 2, kTaughtToRemove);
        }
        return;
    }
    const bool ready = jiggies_held(save()) > 0;
    Conversation talk;
    talk.text = !ready                       ? 0xF58
                : save().flag(kStoodOnPodium) ? 0xF5A
                                              : 0xF59;
    talk.mask = 6;
    talk.speaker = actor;
    talk.on_end = [ready](Talk& t, int32_t) {
        uint8_t* const rdram = t.rdram;
        if (t.speaker == 0 || MEM_W(actor::kStep, t.speaker) != kTaught) return;
        if (ready) {
            MEM_W(actor::kStep, t.speaker) = kWaiting;
            write_float(rdram, t.speaker + actor::kTimer, kListenTime);
        } else {
            leave(t.game, rdram, t.speaker);
        }
    };
    MEM_W(actor::kStep, actor) = kTaught;
    write_float(rdram, actor + actor::kTimer, 0.0F);
    if (!start_conversation(game, rdram, talk)) {
        MEM_W(actor::kStep, actor) = kWaiting;
        return;
    }
    save().set_flag(kStoodOnPodium, true);
    save().set_flag(kProgressFlags + kGreeted, true);
    if (ready) save().set_flag(kTaughtToPlace, true);
}

void teach_more(Game& game, uint8_t* rdram, uint32_t picture) {
    const uint32_t placed = jiggies_placed(save(), picture);
    if (placed == picture_cost(picture)) return;
    if (picture >= 2 && placed > 0 && !save().flag(kTaughtToRemove)) {
        say(game, rdram, kRemoveLesson, 2, kTaughtToRemove);
    } else if (picture >= 3 && placed >= 2 && !save().flag(kPlaceAllTaught)) {
        say(game, rdram, kPlaceAllLesson, 2, kPlaceAllTaught);
    }
}

void laugh(Game& game, uint8_t* rdram, uint32_t picture) {
    if (picture != 1 && picture != kFinalDoorPicture) return;
    Conversation talk;
    talk.text = picture == 1 ? 0xF7E : 0xFAC;
    talk.mask = kTalkQueue;
    start_conversation(game, rdram, talk);
}

void move_jiggies(Game& game, uint8_t* rdram, gpr actor, uint32_t picture,
                  uint32_t count, bool in) {
    const uint32_t before = picture_squares(picture, jiggies_placed(save(), picture));
    const uint32_t moved = in ? place_jiggies(save(), picture, count)
                              : remove_jiggies(save(), picture, count);
    if (moved == 0) return leave(game, rdram, actor);
    const uint32_t after = picture_squares(picture, jiggies_placed(save(), picture));
    fade_squares(game, rdram, picture, before ^ after, in, kPieceTime);
    play_music(game, kMusicJiggyPlaced);
    show_counter(game, rdram, kHudJiggies, jiggies_held(save()));
    write_float(rdram, actor + actor::kTimer, kPieceTime);
    MEM_W(actor::kStep, actor) = kMoving;
    if (in) teach_more(game, rdram, picture);
}

// Bottles' lessons can still be waiting for their turn on the screen.
bool in_a_lesson(Game& game) {
    if (talking(game)) return true;
    const int32_t text = current_conversation(game);
    return text == kRemoveLesson || text == kPlaceAllLesson;
}

void finish(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    // He has nothing left to explain here.
    const int32_t text = current_conversation(game);
    if (text == kRemoveLesson || text == kPlaceAllLesson ||
        (text >= kFirstLesson && text <= kLastFirstLesson)) {
        close_conversation(game, static_cast<uint32_t>(text));
    }
    play_music(game, kMusicPuzzleDone);
    expect_door_scene(rdram, picture);
    write_float(rdram, actor + kOpenIn, kOpenTime);
    write_float(rdram, actor + actor::kTimer, kDoneTime);
    MEM_W(actor::kStep, actor) = kDone;
}

bool count_down(uint8_t* rdram, gpr at, float seconds) {
    const float before = read_float(rdram, at);
    write_float(rdram, at, std::max(before - seconds, 0.0F));
    return before > 0.0F && before <= seconds;
}

void say_too_few(Game& game, uint8_t* rdram, uint32_t picture) {
    const uint32_t missing = jiggies_missing(picture) - jiggies_held(save());
    set_own_text(kTooFewText, kJiggywiggy,
                 {"YOU NEED " + std::to_string(missing) +
                  (missing == 1 ? " MORE JIGGY" : " MORE JIGGIES") +
                  " BEFORE YOU CAN PUT THIS PICTURE TOGETHER."});
    Conversation talk;
    talk.text = kTooFewText;
    start_conversation(game, rdram, talk);
}

// Back from the jigsaw, the player stands on the podium. The picture fills up if it was
// won, and then all goes on as when the last Jiggy was placed.
void come_back(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    const JigsawResult result = jigsaw_result(game, rdram, picture);
    if (result != JigsawResult::None) {
        MEM_W(kComeBack, actor) = static_cast<int32_t>(result);
    }
    if (MEM_W(kComeBack, actor) == 0 || MEM_W(kSquaresShown, actor) == 0 ||
        !player_in_room(rdram)) {
        return;
    }
    const bool won =
        MEM_W(kComeBack, actor) == static_cast<int32_t>(JigsawResult::Won);
    MEM_W(kComeBack, actor) = 0;
    if (picture == kDoubleHealthPicture) { // the only one with no entrance by it
        Vector to = position(rdram, actor);
        to.y += kTop * scale(rdram, actor);
        move_player(rdram, to);
    }
    if (!won) return;
    hold_player(game);
    move_jiggies(game, rdram, actor, picture, picture_cost(picture), true);
}

// Unlike in Kazooie, pieces also go in while Bottles is still explaining.
bool place_while_taught(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    if (jigsaw_ready(picture)) return false;
    if (picture_complete(save(), picture) || jiggies_held(save()) == 0 ||
        !pressed(game, rdram, Button::A)) {
        return false;
    }
    move_jiggies(game, rdram, actor, picture, 1, true);
    return true;
}

void wait_to_begin(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    if (read_float(rdram, actor + actor::kTimer) > 0.0F) {
        count_down(rdram, actor + actor::kTimer, game.seconds());
        return;
    }
    if (pressed(game, rdram, Button::A)) {
        if (jiggies_held(save()) < jiggies_missing(picture)) {
            say_too_few(game, rdram, picture);
            return;
        }
        leave(game, rdram, actor);
        begin_jigsaw(game, rdram, picture);
    } else if (pressed(game, rdram, Button::B)) {
        leave(game, rdram, actor);
    } else if (pressed(game, rdram, Button::CDown)) {
        move_jiggies(game, rdram, actor, picture, 1, false);
    }
}

void wait_for_button(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    // A finished picture stays finished.
    if (picture_complete(save(), picture)) {
        return finish(game, rdram, actor, picture);
    }
    if (in_a_lesson(game)) {
        write_float(rdram, actor + actor::kTimer, kListenTime);
        place_while_taught(game, rdram, actor, picture);
        return;
    }
    if (wants_to_walk(game, rdram, actor)) return leave(game, rdram, actor);
    if (jigsaw_ready(picture)) return wait_to_begin(game, rdram, actor, picture);
    const bool one = pressed(game, rdram, Button::A);
    const bool all = !one && save().flag(kPlaceAllTaught) &&
                     pressed(game, rdram, Button::Z);
    if (one || all) {
        if (jiggies_held(save()) == 0 && !save().flag(kRanOut) &&
            say(game, rdram, 0xFBC, 4, kRanOut)) {
            return;
        }
        move_jiggies(game, rdram, actor, picture,
                     one ? 1 : picture_cost(picture), true);
    } else if (pressed(game, rdram, Button::B)) {
        leave(game, rdram, actor);
    } else if (pressed(game, rdram, Button::CDown)) {
        move_jiggies(game, rdram, actor, picture, 1, false);
    }
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const uint32_t picture = lair_layout_number(rdram, actor);
    const float seconds = game.seconds();
    show_squares(game, rdram, actor, picture);
    if (MEM_W(actor::kStep, actor) == kIdle) come_back(game, rdram, actor, picture);
    const Vector player = player_position(game, rdram);
    const bool stood_on = on_podium(game, rdram, actor, player);
    light_up(game, rdram, actor, stood_on, seconds);

    if (count_down(rdram, actor + kOpenIn, seconds)) {
        save().set_flag(just_completed_flag(picture), true);
        if (picture == kDoubleHealthPicture) save().set_flag(kDoubleHealth, true);
        bool leaves_room = false;
        if (start_door_scene(rdram, picture, leaves_room) && leaves_room) {
            if (MEM_W(actor::kStep, actor) == kDone) leave(game, rdram, actor);
            return;
        }
    }

    switch (MEM_W(actor::kStep, actor)) {
        case kIdle: {
            const float away = distance(player, position(rdram, actor));
            if (away < kNear) {
                show_counter(game, rdram, kHudJiggies, jiggies_held(save()));
            }
            // Only a player who walked right off and came back is held again, not
            // one who hops or slips on the way off.
            if (!stood_on) {
                const Vector at = position(rdram, actor);
                if (std::hypot(player.x - at.x, player.z - at.z) >
                    kAway * scale(rdram, actor)) {
                    MEM_W(kSteppedOff, actor) = 1;
                }
            } else if (MEM_W(kSteppedOff, actor) != 0 && !jigsaw_running(rdram) &&
                       !picture_complete(save(), picture)) {
                start(game, rdram, actor, picture);
                break;
            }
            if (away < kGreet) greet(game, rdram, picture);
            break;
        }
        case kTaught: {
            if (place_while_taught(game, rdram, actor, picture)) break;
            // The conversation ends this. If it was cut short, don't leave the
            // player held.
            float quiet = read_float(rdram, actor + actor::kTimer) + seconds;
            if (talking(game)) quiet = 0.0F;
            write_float(rdram, actor + actor::kTimer, quiet);
            if (quiet > kDoneTime) MEM_W(actor::kStep, actor) = kWaiting;
            break;
        }
        case kWaiting: wait_for_button(game, rdram, actor, picture); break;
        case kMoving:
            if (!count_down(rdram, actor + actor::kTimer, seconds)) break;
            if (picture_complete(save(), picture)) {
                finish(game, rdram, actor, picture);
            } else {
                MEM_W(actor::kStep, actor) = kWaiting;
            }
            break;
        case kDone: {
            const float left = read_float(rdram, actor + actor::kTimer);
            if (count_down(rdram, actor + actor::kTimer, seconds)) {
                leave(game, rdram, actor);
            } else if (left > kLaughAt && left - seconds <= kLaughAt) {
                laugh(game, rdram, picture);
            }
            break;
        }
        default: break;
    }
}

} // namespace

void register_jigsaw_picture(uint16_t kazooie_id, uint16_t model) {
    ActorDef def;
    def.kazooie_id = kazooie_id;
    def.marker = kDoorMarker;
    def.model = model;
    def.init = init;
    def.update = update;
    def.draw = kDrawSolid;
    def.flags_24 = kSolid | kHasMeshEffects;
    def.flags_3c = kDoorFlags3c;
    register_actor(def);
}

} // namespace tooie::kazooie
