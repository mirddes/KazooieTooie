#ifndef __TOOIE_KAZOOIE_AUDIO_HPP__
#define __TOOIE_KAZOOIE_AUDIO_HPP__

#include <cstddef>
#include <cstdint>
#include <span>

// Kazooie's music and sounds in Kazooie's rooms.
//
// Room music needs nothing from the rooms: it follows the map, the player's
// position and whether they are under water, by Kazooie's own rules.
//
// Sound effects go through Tooie's own sound functions. Give them
// kazooie_sound(id) as the sound number, with id from Kazooie's enum sfx_e, and
// they play Kazooie's. Distance, panning, pitch, stopping and the muffling under
// water are then Tooie's, which work as Kazooie's do.
namespace tooie::kazooie {

constexpr int kKazooieSounds = 0x5000; // far above Tooie's own numbers

constexpr int16_t kazooie_sound(int sfx_id) {
    return static_cast<int16_t>(kKazooieSounds + sfx_id);
}

// Stops this one wherever it plays, for those that go on until they are stopped.
void stop_sound(int sfx_id);
bool sound_goes_on(int sfx_id);

// `track` is Kazooie's enum comusic_e.
//
// Jingles and other tunes on top of the room's music. `volume` is 0-32767, or
// -1 for the tune's own. Like coMusicPlayer_playMusic.
void play_tune(int track, int volume = -1);
void stop_tune(int track); // at once
// Moves a tune's volume, starting it if needed; at 0 it stops. `step` is how
// far it moves in one of Kazooie's frames (1/30 s). Like func_8025ABB8.
void fade_tune(int track, int volume, int step);
bool tune_playing(int track);
// The speed of such a tune. Like func_8025AEA0.
void tune_tempo(int track, int microseconds_per_beat);

// Replaces the room's music until the map changes or room_music(-1). Like
// func_8025A1A8. Used for bosses and minigames.
void room_music(int track);
// Which of the 16 instruments of the room's music play, until the map changes, and
// how long the change takes. Like musicSlot_stepToChannelMask.
void room_channels(int mask, float seconds);
// Fades the room's music and tunes down, and back with full = true.
void quiet_music(bool quiet, int step = 4000);
// Only the room's own music: -1 for its usual volume. Like func_8025A58C.
void room_volume(int volume, int step);
// The speed of the room's music in beats a minute, such as for a timer.
void room_tempo(float beats_per_minute);
// Whether the room's music has passed a marker (0x6A-0x77) since last asked.
bool music_marker(int marker);

// Things that change the music and that only a level's own code knows.
enum class MusicFact {
    LearnedAllSpiralMountainMoves, // starts true
    MadMonsterMansionIndoors,      // func_80309D58
    MadMonsterMansionFlag1,        // mapSpecificFlags 1: the clock is running
    BoggysPresentsDone,
    FreezeezyTwinkliesDone, // the tree is lit and its jiggy not yet taken
    IceKeySeen,             // the Stop 'n' Swop items that open secret rooms
    CyanEggSeen,
    YellowEggTaken,
    RedEggTaken,
    GreenEggTaken,
    Count
};
void set_music_fact(MusicFact fact, bool value);

// --- Called by the port ------------------------------------------------------

// Reads the banks and songs. False if they are not understood. Without this
// call, nothing below does anything.
bool start_audio(std::span<const uint8_t> kazooie_rom);

// Once each game frame, on the game's thread.
void update_audio(uint8_t* rdram);

// Adds `frames` of (left, right) pairs to `out`, in which 0.5 is full scale.
void mix_audio(float* out, size_t frames, uint32_t rate);

} // namespace tooie::kazooie

#endif
