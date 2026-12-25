#ifndef __TOOIE_KAZOOIE_SYNTH_HPP__
#define __TOOIE_KAZOOIE_SYNTH_HPP__

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <vector>

// Plays Banjo-Kazooie's songs and sound effects from the player's own ROM.
//
// Instruments, samples and songs are read from the ROM in memory. Nothing from
// it is stored here. Kazooie gets its own mixer instead of a place in Tooie's
// instrument bank, so Tooie's music and sounds are not touched.
//
// Written for this port from the data formats and from how the game behaves.
// It contains no code from Nintendo's audio library.
namespace tooie::kazooie::audio {

struct Loop {
    uint32_t start = 0;
    uint32_t end = 0;
    bool on = false;
};

struct Sample {
    std::vector<int16_t> pcm;
    Loop loop;
};

// Times are microseconds and volumes 0-127.
struct Sound {
    int32_t attack_time = 0;
    int32_t decay_time = 0; // -1 holds the sound until it is stopped
    int32_t release_time = 0;
    uint8_t attack_volume = 0;
    uint8_t decay_volume = 0;
    uint8_t velocity_min = 0;
    uint8_t velocity_max = 0;
    uint8_t key_min = 0;
    uint8_t key_max = 0;
    uint8_t key_base = 0;
    int8_t detune = 0;
    uint8_t pan = 64;
    uint8_t volume = 127;
    uint32_t sample = 0; // index in Bank::samples
};

struct Instrument {
    uint8_t volume = 127;
    uint8_t pan = 64;
    uint8_t vibrato_type = 0;
    uint8_t vibrato_rate = 0;
    uint8_t vibrato_depth = 0;
    uint8_t vibrato_delay = 0;
    int16_t bend_range = 200;
    std::vector<Sound> sounds;
};

struct Bank {
    std::vector<Instrument> instruments;
    std::vector<Sample> samples;
};

// Reads one ALBankFile. False if anything lies outside the ROM.
bool read_bank(std::span<const uint8_t> rom, uint32_t ctl, uint32_t tbl,
               uint32_t end, Bank& bank);

constexpr int kSongSlots = 6; // as in Kazooie; slot 0 is the room's music
constexpr int kBlock = 184;   // samples; changes take effect on block edges

struct SfxParams {
    float pitch = 1.0f;
    int volume = 22000; // 0-32767
    int pan = 64;       // 0 left, 127 right
    int reverb = 0;     // 0-127, added to the sound's own
};

struct Stats {
    uint64_t notes = 0;
    uint64_t missing_notes = 0; // no sound covers the key: silent, as in Kazooie
    uint64_t dropped_notes = 0; // all voices were busy
    uint64_t clipped = 0;       // samples over full scale before the game's mix
    int peak_voices = 0;
};

// Safe to call from any thread.
class Synth {
public:
    // Null, with `error` filled, if the banks are not where they should be.
    static std::unique_ptr<Synth> create(std::span<const uint8_t> rom,
                                         std::string& error);

    // Adds `frames` of stereo (left, right) in int16 scale.
    void mix(float* out, size_t frames, uint32_t rate);

    // `mask` has a bit for each channel that starts audible.
    void song_start(int slot, std::vector<uint8_t> song, int volume,
                    uint16_t mask = 0xFFFF);
    void song_stop(int slot);
    // A paused song keeps its place.
    void song_pause(int slot, bool paused);
    bool song_playing(int slot) const; // true while paused
    void song_volume(int slot, int volume); // 0-32767
    void song_channel_level(int slot, int channel, float level); // 0-127
    void song_tempo(int slot, float beats_per_minute);
    // Songs raise markers 0x6A-0x77 at chosen beats. Reading one clears it.
    bool song_marker(int slot, int marker);

    // Ids are Kazooie's. The handle is 0 if there is no such sound.
    uint32_t sfx_start(int id, const SfxParams& params);
    void sfx_change(uint32_t handle, const SfxParams& params);
    void sfx_stop(uint32_t handle);
    bool sfx_playing(uint32_t handle) const;
    bool sfx_loops(int id) const;

    void stop_all();
    Stats stats() const;

private:
    struct Track {
        size_t at = 0;
        size_t copy_at = 0;
        uint32_t copy_left = 0;
        uint8_t status = 0;
        uint64_t next = 0; // tick of its next event
        bool done = true;
    };
    struct Channel {
        uint8_t instrument = 0;
        uint8_t volume = 127;
        uint8_t pan = 64;
        uint8_t reverb = 0;
        bool sustain = false;
        bool on = true;
        float level = 127.0f;
        float bend = 1.0f;
        int bend_range = 200;
    };
    struct Song {
        std::vector<uint8_t> data;
        std::array<Track, 16> tracks;
        std::array<Channel, 16> channels;
        std::array<bool, 14> markers{};
        double played_us = 0.0; // for tests
        double us_per_tick = 488.0;
        double ticks = 0.0;
        uint32_t division = 0;
        int volume = 0;
        bool playing = false;
        bool paused = false;
    };
    enum class Phase { Free, Attack, Decay, Held, Release };
    struct Voice {
        Phase phase = Phase::Free;
        const Sample* sample = nullptr;
        const Sound* sound = nullptr;
        const Instrument* instrument = nullptr; // songs only
        int song = -1; // -1 for a sound effect
        int channel = 0;
        int key = 0;
        int velocity = 127;
        uint32_t sfx = 0;
        double at = 0.0;
        double pitch = 1.0;
        double time_scale = 1.0;
        double wait_us = 0.0;  // before it starts
        double phase_us = 0.0; // left in this phase; negative is forever
        double gate_us = 0.0;  // until the key is let go; negative is never
        bool let_go = false;   // key up, held by the pedal
        double age_us = 0.0;
        float env = 0.0f;
        float env_target = 0.0f;
        float left = 0.0f;
        float right = 0.0f;
        float wet = 0.0f;
        uint64_t order = 0;
    };
    struct Sfx {
        uint32_t handle = 0;
        SfxParams params;
        int repeat = -1; // the sound to start again from, once repeat_us is up
        double repeat_us = 0.0;
        bool music_bank = false;
    };

    Synth() = default;
    void find_filter(std::span<const uint8_t> rom);
    void block();
    void run_song(int slot, double us);
    void song_event(int slot, int track);
    void note_on(int slot, int channel, int key, int velocity, double us);
    void silence_song(int slot);
    void stop_song_locked(int slot);
    bool start_sounds(Sfx& sfx, int index);
    void release(Voice& voice);
    void run_voice(Voice& voice, double us);
    Voice* take_voice();
    void reverb(const float* in, float* out);

    mutable std::mutex mutex_;
    Bank music_;
    Bank effects_;
    std::array<Song, kSongSlots> songs_;
    std::array<Voice, 96> voices_;
    std::vector<Sfx> sfx_;
    uint32_t next_handle_ = 1;
    uint64_t next_order_ = 1;
    uint32_t rate_ = 22050;
    Stats stats_;

    std::array<int16_t, 256> filter_{};
    bool have_filter_ = false;

    std::vector<float> delay_;
    size_t delay_at_ = 0;
    std::array<float, 6> lowpass_{};
    double chorus_phase_ = 0.0;
    double chorus_shift_ = 0.0;

    std::array<float, kBlock * 2> ready_{};
    size_t ready_at_ = kBlock;
};

} // namespace tooie::kazooie::audio

#endif
