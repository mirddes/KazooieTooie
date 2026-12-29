#ifndef __TOOIE_KAZOOIE_DIALOG_HPP__
#define __TOOIE_KAZOOIE_DIALOG_HPP__

#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <vector>

#include "kazooie_objects/game_call.hpp"

// Kazooie's conversations in Tooie's text boxes, with Kazooie's own words,
// portraits and yes-or-no questions.
//
//     Conversation talk;
//     talk.text = 0xB42; // the number in Kazooie's code
//     talk.mask = kTalkQueue | kTalkHoldPlayer;
//     talk.speaker = actor;
//     talk.on_end = [](Talk& t, int32_t answer) { ... };
//     start_conversation(game, rdram, talk);
namespace tooie::kazooie {

// The same numbers as the second argument of Kazooie's gcdialog_showDialog.
constexpr uint32_t kTalkSkip = 0x1;        // B skips it
constexpr uint32_t kTalkQueue = 0x4;       // wait for one that is on screen
constexpr uint32_t kTalkHoldPlayer = 0x8;  // the player stands still
constexpr uint32_t kTalkReplace = 0x20;    // close one that is on screen

struct Talk {
    Game& game;
    uint8_t* rdram;
    // The object given as `speaker`, found again: objects move in memory, so a
    // pointer kept from when the conversation started may be wrong. 0 if none.
    gpr speaker;
    uint32_t text; // Kazooie's number
};

struct Conversation {
    uint32_t text = 0; // Kazooie's asset number, such as 0xB42
    uint32_t mask = 0;
    // The object that talks, as its update function gets it. If it goes away
    // before the end, the functions below are not called.
    gpr speaker = 0;
    // Three floats in the game's memory for the player to turn to, such as
    // speaker + actor::kPosition. 0 to leave the player as they are.
    gpr look_at = 0;
    // What Kazooie's Bottles says is said by his ghost in Tooie, with the ghost's
    // picture and voice.
    bool ghost_of_bottles = false;

    // When the last box has closed. `answer` is 1 for yes, 0 for no, and -1 if
    // nothing was asked or it was skipped.
    std::function<void(Talk&, int32_t answer)> on_end;
    // Kazooie's numbered points in the middle of a conversation.
    std::function<void(Talk&, int32_t number)> on_trigger;
    // For words with a gap in them: which of the choices goes there, or the
    // number to write. -1 - choice does the same without the wavy letters.
    // `entry` is where the words are in their box's list, from 0.
    std::function<int32_t(Talk&, int32_t entry)> on_gap;
};

// Shows a conversation. False if it was refused because another one is on
// screen, or if there is no such text. Same rules as gcdialog_showDialog.
bool start_conversation(Game& game, uint8_t* rdram, const Conversation& talk);

// Whether Bottles is dead where the player is now: his face and his body follow this.
bool bottles_is_dead(uint8_t* rdram, recomp_context* ctx);

// A text that Kazooie doesn't have, said by one of Tooie's characters in capital
// letters, a box for each of `boxes`. Its number is from kOwnTexts up. It may be
// given new words, but not while it is on screen.
// `tooie_portrait` is as Tooie's texts have it: its number less 0x81, or from 0x80 up
// its number and 0x74 for the ones numbered from 0xC.
constexpr uint32_t kOwnTexts = 0x1200;
void set_own_text(uint32_t text, uint8_t tooie_portrait,
                  const std::vector<std::string>& boxes);

// The number of a Kazooie portrait (the decompilation's ZOOMBOX_SPRITE_*) for a Tooie
// menu, which keeps only a byte of it. 0 if it has no picture, or if none are left.
uint8_t menu_portrait(uint32_t kazooie_portrait);

// Whether any conversation is on screen, Kazooie's or Tooie's.
bool talking(Game& game);
// Kazooie's number for the one on screen, or -1.
int32_t current_conversation(Game& game);
void close_conversation(Game& game, uint32_t text);

// Kazooie's first-time messages ("a Mumbo token!"). `flag` is Kazooie's file
// progress flag. Says it if the flag is not set, and sets it. False if it has
// been said before or the screen is busy.
bool say_once(Game& game, uint8_t* rdram, uint32_t flag, uint32_t mask = 0);
// The same with one of Kazooie's volatile flags: once each time the game runs.
bool say_once_this_session(Game& game, uint8_t* rdram, uint32_t flag,
                           uint32_t mask = 0);

// The same as say_once, but only in a file that began in Kazooie: Tooie's have
// heard it all from Tooie. For whatever is picked up (kazooie_first_times.cpp).
void say_first_time(Game& game, uint8_t* rdram, uint32_t flag);

// For the sounds: the sounds a portrait makes as it talks, up to five.
// `pitch` is Kazooie's; `sound` is a Tooie sound number. Without this, each
// uses the voice of a Tooie character like it.
struct Voice {
    uint16_t sound;
    int16_t volume;
    float pitch;
};
void set_portrait_voices(uint32_t kazooie_portrait, std::vector<Voice> voices);

// Call once the Kazooie ROM is loaded and add_objects (kazooie_models.hpp) has
// put its sprites in place, which hold the portraits. `portraits` is whether it
// did; without them the boxes have no picture. Nothing works until this is
// called, and Tooie's own conversations are never changed.
void start_dialog(std::span<const uint8_t> kazooie_rom, bool portraits);

} // namespace tooie::kazooie

#endif
