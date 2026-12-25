#include "kazooie_synth.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <utility>

#include "miniz.h"

namespace tooie::kazooie::audio {
namespace {

// Where the US 1.0 ROM keeps its two instrument banks.
constexpr uint32_t kEffectsCtl = 0x00D846C0;
constexpr uint32_t kEffectsTbl = 0x00D954B0;
constexpr uint32_t kMusicCtl = 0x00EA3EB0;
constexpr uint32_t kMusicTbl = 0x00EADE60;
constexpr uint32_t kMusicEnd = 0x00F19250;

constexpr int kMusicEffects = 0x3E9; // ids from here are in the music bank
constexpr double kNoteTail = 32000.0;      // a note is let go this late, in us
constexpr double kLfoStep = 16000.0;       // us between vibrato steps
constexpr double kEffectStep = 33333.0;    // us in the effects' time unit
constexpr double kStopTime = 5000.0;       // us to fade a stopped voice
constexpr double kPi = 3.14159265358979323846;

uint16_t be16(std::span<const uint8_t> b, size_t at) {
    return static_cast<uint16_t>((b[at] << 8) | b[at + 1]);
}
uint32_t be32(std::span<const uint8_t> b, size_t at) {
    return (static_cast<uint32_t>(be16(b, at)) << 16) | be16(b, at + 2);
}
int16_t clamp16(int32_t v) {
    return static_cast<int16_t>(std::clamp(v, -32768, 32767));
}
double cents(double value) { return std::exp2(value / 1200.0); }

// The mixer's constant-power curve, 1 at 0 and 0 at 127.
float power(int at) {
    static const std::array<float, 128> table = [] {
        std::array<float, 128> t{};
        for (int i = 0; i < 128; i++) {
            t[i] = static_cast<float>(std::cos(i / 127.0 * kPi / 2.0));
        }
        return t;
    }();
    return table[std::clamp(at, 0, 127)];
}

// 4-bit ADPCM: 9 bytes hold 16 samples, predicted from the two before.
std::vector<int16_t> decode(std::span<const uint8_t> in,
                            const std::vector<std::array<int16_t, 16>>& book) {
    std::vector<int16_t> out(in.size() / 9 * 16);
    int32_t older = 0;
    int32_t newer = 0;
    for (size_t frame = 0; frame < in.size() / 9; frame++) {
        const uint8_t* data = &in[frame * 9];
        const int shift = data[0] >> 4;
        const auto& row = book[std::min<size_t>(data[0] & 15, book.size() - 1)];
        for (int half = 0; half < 2; half++) {
            int32_t residual[8];
            int16_t* to = &out[frame * 16 + half * 8];
            for (int i = 0; i < 8; i++) {
                const uint8_t pair = data[1 + half * 4 + i / 2];
                const int nibble = (i & 1) ? pair & 15 : pair >> 4;
                residual[i] = static_cast<int32_t>(nibble < 8 ? nibble : nibble - 16)
                              * (1 << shift);
                int64_t sum = static_cast<int64_t>(row[i]) * older +
                              static_cast<int64_t>(row[8 + i]) * newer +
                              static_cast<int64_t>(residual[i]) * 2048;
                for (int k = 0; k < i; k++) {
                    sum += static_cast<int64_t>(row[8 + i - 1 - k]) * residual[k];
                }
                to[i] = clamp16(static_cast<int32_t>(
                    std::clamp<int64_t>(sum >> 11, INT32_MIN, INT32_MAX)));
            }
            older = to[6];
            newer = to[7];
        }
    }
    return out;
}

} // namespace

bool read_bank(std::span<const uint8_t> rom, uint32_t ctl, uint32_t tbl,
               uint32_t end, Bank& bank) {
    if (rom.size() < end || ctl >= tbl || tbl >= end) return false;
    const auto c = rom.subspan(ctl, tbl - ctl);
    const auto t = rom.subspan(tbl, end - tbl);
    const auto has = [&](uint64_t at, uint64_t size) { return at + size <= c.size(); };

    if (!has(0, 8) || be16(c, 0) != 0x4231) return false; // "B1"
    const uint32_t root = be32(c, 4);
    if (!has(root, 12)) return false;
    const uint32_t count = be16(c, root);
    if (count == 0 || !has(root, 12 + count * 4ull)) return false;

    std::map<uint32_t, uint32_t> seen; // wavetable offset -> sample index
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t at = be32(c, root + 12 + i * 4);
        Instrument inst;
        if (at != 0) {
            if (!has(at, 16)) return false;
            inst.volume = c[at];
            inst.pan = c[at + 1];
            inst.vibrato_type = c[at + 8];
            inst.vibrato_rate = c[at + 9];
            inst.vibrato_depth = c[at + 10];
            inst.vibrato_delay = c[at + 11];
            inst.bend_range = static_cast<int16_t>(be16(c, at + 12));
            const uint32_t sounds = be16(c, at + 14);
            if (!has(at, 16 + sounds * 4ull)) return false;
            for (uint32_t s = 0; s < sounds; s++) {
                const uint32_t from = be32(c, at + 16 + s * 4);
                if (!has(from, 16)) return false;
                const uint32_t env = be32(c, from);
                const uint32_t keys = be32(c, from + 4);
                const uint32_t wave = be32(c, from + 8);
                if (!has(env, 14) || !has(keys, 6) || !has(wave, 20)) return false;
                Sound sound;
                sound.attack_time = static_cast<int32_t>(be32(c, env));
                sound.decay_time = static_cast<int32_t>(be32(c, env + 4));
                sound.release_time = static_cast<int32_t>(be32(c, env + 8));
                sound.attack_volume = c[env + 12];
                sound.decay_volume = c[env + 13];
                sound.velocity_min = c[keys];
                sound.velocity_max = c[keys + 1];
                sound.key_min = c[keys + 2];
                sound.key_max = c[keys + 3];
                sound.key_base = c[keys + 4];
                sound.detune = static_cast<int8_t>(c[keys + 5]);
                sound.pan = c[from + 12];
                sound.volume = c[from + 13];

                const auto known = seen.find(wave);
                if (known != seen.end()) {
                    sound.sample = known->second;
                    inst.sounds.push_back(sound);
                    continue;
                }
                const uint32_t base = be32(c, wave);
                const uint32_t size = be32(c, wave + 4);
                const uint32_t loop = be32(c, wave + 12);
                const uint32_t book_at = be32(c, wave + 16);
                if (c[wave + 8] != 0 || !has(book_at, 8) ||
                    static_cast<uint64_t>(base) + size > t.size()) {
                    return false;
                }
                const uint32_t order = be32(c, book_at);
                const uint32_t predictors = be32(c, book_at + 4);
                if (order != 2 || predictors == 0 || predictors > 16 ||
                    !has(book_at + 8, predictors * 32ull)) {
                    return false;
                }
                std::vector<std::array<int16_t, 16>> book(predictors);
                for (uint32_t k = 0; k < predictors * 16; k++) {
                    book[k / 16][k % 16] =
                        static_cast<int16_t>(be16(c, book_at + 8 + k * 2));
                }
                Sample sample;
                sample.pcm = decode(t.subspan(base, size), book);
                if (loop != 0) {
                    if (!has(loop, 12)) return false;
                    sample.loop = {be32(c, loop), be32(c, loop + 4),
                                   be32(c, loop + 8) != 0};
                    if (sample.loop.end > sample.pcm.size() ||
                        sample.loop.start >= sample.loop.end) {
                        sample.loop.on = false;
                    }
                }
                sound.sample = static_cast<uint32_t>(bank.samples.size());
                seen[wave] = sound.sample;
                bank.samples.push_back(std::move(sample));
                inst.sounds.push_back(sound);
            }
        }
        bank.instruments.push_back(std::move(inst));
    }
    return true;
}

std::unique_ptr<Synth> Synth::create(std::span<const uint8_t> rom,
                                     std::string& error) {
    std::unique_ptr<Synth> synth{new Synth};
    if (!read_bank(rom, kEffectsCtl, kEffectsTbl, kMusicCtl, synth->effects_) ||
        !read_bank(rom, kMusicCtl, kMusicTbl, kMusicEnd, synth->music_)) {
        error = "instrument banks not understood";
        return nullptr;
    }
    synth->delay_.assign(0x1900, 0.0f);
    synth->find_filter(rom);
    return synth;
}

// The console's own resampling filter: 64 rows of 4 weights, in the data of the
// game's audio microcode. Read from the player's ROM so that pitch-shifted
// notes sound as they did. Without it, a cubic curve stands in.
void Synth::find_filter(std::span<const uint8_t> rom) {
    static constexpr uint8_t kStart[] = {0x0C, 0x39, 0x66, 0xAD,
                                         0x0D, 0x46, 0xFF, 0xDF};
    size_t at = kMusicEnd;
    for (int blob = 0; blob < 8 && at + 6 < rom.size(); blob++) {
        while (at + 6 < rom.size() && be16(rom, at) != 0x1172) at++;
        if (at + 6 >= rom.size()) return;
        const uint32_t size = be32(rom, at + 2);
        if (size == 0 || size > 0x400000) { at++; continue; }
        std::vector<uint8_t> out(size);
        mz_stream stream{};
        stream.next_in = rom.data() + at + 6;
        stream.avail_in = static_cast<unsigned>(rom.size() - at - 6);
        stream.next_out = out.data();
        stream.avail_out = size;
        if (mz_inflateInit2(&stream, -MZ_DEFAULT_WINDOW_BITS) != MZ_OK) return;
        const int status = mz_inflate(&stream, MZ_FINISH);
        const size_t used = stream.total_in;
        const size_t made = stream.total_out;
        mz_inflateEnd(&stream);
        if (status != MZ_STREAM_END || made != size) { at++; continue; }
        const auto found = std::search(out.begin(), out.end(),
                                       std::begin(kStart), std::end(kStart));
        if (out.end() - found >= 512) {
            const size_t from = static_cast<size_t>(found - out.begin());
            for (size_t i = 0; i < 256; i++) {
                filter_[i] = static_cast<int16_t>(be16(out, from + i * 2));
            }
            have_filter_ = true;
            return;
        }
        at += 6 + used; // the next one can start on an odd address
    }
}

// --- Songs -------------------------------------------------------------------

void Synth::song_start(int slot, std::vector<uint8_t> song, int volume,
                       uint16_t mask) {
    if (slot < 0 || slot >= kSongSlots) return;
    std::lock_guard lock{mutex_};
    stop_song_locked(slot);
    if (song.size() < 68) return;
    Song next;
    next.data = std::move(song);
    next.volume = std::clamp(volume, 0, 32767);
    next.division = be32(next.data, 64);
    if (next.division == 0) return;
    for (int i = 0; i < 16; i++) {
        next.channels[i].on = (mask >> i) & 1;
        next.channels[i].level = next.channels[i].on ? 127.0f : 0.0f;
        Track& track = next.tracks[i];
        track.at = be32(next.data, i * 4);
        track.done = track.at == 0 || track.at >= next.data.size();
    }
    next.playing = true;
    songs_[slot] = std::move(next);
    // A negative event only reads the time of the track's first event.
    for (int i = 0; i < 16; i++) {
        if (!songs_[slot].tracks[i].done) song_event(slot, ~i);
    }
}

void Synth::silence_song(int slot) {
    for (Voice& voice : voices_) {
        if (voice.phase == Phase::Free || voice.song != slot) continue;
        voice.phase = Phase::Release;
        voice.phase_us = kStopTime;
        voice.env_target = 0.0f;
        voice.song = kSongSlots; // no longer follows the song's controls
    }
}

void Synth::stop_song_locked(int slot) {
    silence_song(slot);
    songs_[slot].playing = false;
}

void Synth::song_stop(int slot) {
    if (slot < 0 || slot >= kSongSlots) return;
    std::lock_guard lock{mutex_};
    stop_song_locked(slot);
}

void Synth::song_pause(int slot, bool paused) {
    if (slot < 0 || slot >= kSongSlots) return;
    std::lock_guard lock{mutex_};
    if (paused && !songs_[slot].paused) silence_song(slot);
    songs_[slot].paused = paused;
}

bool Synth::song_playing(int slot) const {
    std::lock_guard lock{mutex_};
    return slot >= 0 && slot < kSongSlots && songs_[slot].playing;
}

void Synth::song_volume(int slot, int volume) {
    if (slot < 0 || slot >= kSongSlots) return;
    std::lock_guard lock{mutex_};
    songs_[slot].volume = std::clamp(volume, 0, 32767);
}

void Synth::song_channel_level(int slot, int channel, float level) {
    if (slot < 0 || slot >= kSongSlots || channel < 0 || channel > 15) return;
    std::lock_guard lock{mutex_};
    Channel& ch = songs_[slot].channels[channel];
    ch.level = std::clamp(level, 0.0f, 127.0f);
    ch.on = ch.level > 0.0f;
}

void Synth::song_tempo(int slot, float beats_per_minute) {
    if (slot < 0 || slot >= kSongSlots || beats_per_minute <= 0.0f) return;
    std::lock_guard lock{mutex_};
    Song& song = songs_[slot];
    if (song.division != 0) {
        song.us_per_tick = 60000000.0 / beats_per_minute / song.division;
    }
}

bool Synth::song_marker(int slot, int marker) {
    if (slot < 0 || slot >= kSongSlots || marker < 0x6A || marker > 0x77) return false;
    std::lock_guard lock{mutex_};
    bool& raised = songs_[slot].markers[marker - 0x6A];
    const bool was = raised;
    raised = false;
    return was;
}

// Reads and acts on one event, then the time of the one after it.
void Synth::song_event(int slot, int which) {
    Song& song = songs_[slot];
    const bool first = which < 0;
    const int index = first ? ~which : which;
    Track& track = song.tracks[index];
    const std::vector<uint8_t>& data = song.data;

    const auto raw = [&]() -> uint8_t {
        if (track.at >= data.size()) {
            track.done = true;
            return 0;
        }
        return data[track.at++];
    };
    // Repeated passages are stored once and copied: FE, distance, length.
    const auto next = [&]() -> uint8_t {
        if (track.copy_left != 0) {
            track.copy_left--;
            if (track.copy_at >= data.size()) {
                track.done = true;
                return 0;
            }
            return data[track.copy_at++];
        }
        const uint8_t value = raw();
        if (value != 0xFE) return value;
        const uint8_t high = raw();
        if (high == 0xFE) return 0xFE;
        const uint8_t low = raw();
        const uint32_t length = raw();
        const size_t back = ((high << 8) | low) + 4u;
        if (track.done || back > track.at || length == 0) {
            track.done = true;
            return 0;
        }
        track.copy_at = track.at - back;
        track.copy_left = length - 1;
        return data[track.copy_at++];
    };
    const auto length = [&]() -> uint32_t {
        uint32_t value = 0;
        for (int i = 0; i < 5; i++) {
            const uint8_t part = next();
            value = (value << 7) | (part & 0x7F);
            if (!(part & 0x80)) break;
        }
        return value;
    };

    if (!first) {
        uint8_t status = next();
        if (track.done) return;
        if (status == 0xFF) {
            const uint8_t type = next();
            track.status = 0;
            if (type == 0x51) {
                uint32_t tempo = next() << 16;
                tempo |= next() << 8;
                tempo |= next();
                if (tempo != 0) {
                    song.us_per_tick = static_cast<double>(tempo) / song.division;
                }
            } else if (type == 0x2E) { // start of a loop
                track.at += 2;
            } else if (type == 0x2D) { // end of a loop: total, left, distance
                if (track.at + 6 > data.size()) {
                    track.done = true;
                    return;
                }
                const uint8_t total = data[track.at];
                uint8_t& left = song.data[track.at + 1];
                const uint32_t back = be32(data, track.at + 2);
                if (left == 0) {
                    left = total;
                    track.at += 6;
                } else {
                    if (left != 0xFF) left--;
                    track.at += 6;
                    if (back > track.at) {
                        track.done = true;
                        return;
                    }
                    track.at -= back;
                }
            } else { // the end of the track, or nothing a song contains
                track.done = true;
                return;
            }
        } else {
            uint8_t one = status;
            if (status & 0x80) {
                track.status = status;
                one = next();
            } else {
                status = track.status;
            }
            const int channel = status & 15;
            Channel& ch = song.channels[channel];
            const uint8_t kind = status & 0xF0;
            const uint8_t two = kind == 0xC0 || kind == 0xD0 ? 0 : next();
            if (kind == 0x90) {
                const double us = length() * song.us_per_tick;
                if (!track.done && two != 0) note_on(slot, channel, one, two, us);
            } else if (kind == 0xB0) {
                switch (one) {
                case 7: ch.volume = two; break;
                case 10: ch.pan = two; break;
                case 64:
                    ch.sustain = two >= 64;
                    if (ch.sustain) break;
                    for (Voice& voice : voices_) {
                        if (voice.phase != Phase::Free && voice.song == slot &&
                            voice.channel == channel && voice.let_go) {
                            release(voice);
                        }
                    }
                    break;
                case 91: ch.reverb = two; break;
                case 0x7D:
                    ch.level = two;
                    break;
                case 0x7E: song.channels[two & 15].on = false; break;
                case 0x7F: song.channels[two & 15].on = true; break;
                default:
                    if (one >= 0x6A && one <= 0x77) {
                        song.markers[one - 0x6A] = true;
                        static const bool logged =
                            std::getenv("KT_SCENE_LOG") != nullptr; // for tests
                        if (logged) {
                            std::fprintf(stderr, "[song] slot %d marker 0x%X at %.1f s\n",
                                         slot, one, song.played_us / 1e6);
                        }
                    }
                }
            } else if (kind == 0xC0) {
                if (one < music_.instruments.size()) {
                    const Instrument& inst = music_.instruments[one];
                    ch.instrument = one;
                    ch.volume = inst.volume;
                    ch.pan = inst.pan;
                    ch.bend_range = inst.bend_range;
                }
            } else if (kind == 0xE0) {
                const int bend = ((two << 7) | one) - 8192;
                ch.bend = static_cast<float>(cents(bend * ch.bend_range / 8192.0));
            }
        }
        if (track.done) return;
    }
    track.next += length();
}

void Synth::run_song(int slot, double us) {
    Song& song = songs_[slot];
    if (!song.playing || song.paused) return;
    // A block can hold a tempo change, so each stretch uses its own tempo. The
    // guard stops a broken song whose events take no time from never ending.
    for (int guard = 0; guard < 20000; guard++) {
        int soonest = -1;
        for (int i = 0; i < 16; i++) {
            if (song.tracks[i].done) continue;
            if (soonest < 0 || song.tracks[i].next < song.tracks[soonest].next) {
                soonest = i;
            }
        }
        if (soonest < 0) {
            const bool sounding = std::any_of(
                voices_.begin(), voices_.end(), [&](const Voice& v) {
                    return v.phase != Phase::Free && v.song == slot;
                });
            if (!sounding) song.playing = false;
            return;
        }
        const double wait =
            (static_cast<double>(song.tracks[soonest].next) - song.ticks) *
            song.us_per_tick;
        if (wait > us) {
            song.played_us += us;
            song.ticks += us / song.us_per_tick;
            return;
        }
        if (wait > 0.0) {
            song.ticks = static_cast<double>(song.tracks[soonest].next);
            us -= wait;
            song.played_us += wait;
        }
        song_event(slot, soonest);
    }
    stop_song_locked(slot);
}

void Synth::note_on(int slot, int channel, int key, int velocity, double us) {
    const Channel& ch = songs_[slot].channels[channel];
    if (!ch.on) return;
    const Instrument& inst = music_.instruments[ch.instrument];
    const auto sound = std::find_if(
        inst.sounds.begin(), inst.sounds.end(), [&](const Sound& s) {
            return key >= s.key_min && key <= s.key_max &&
                   velocity >= s.velocity_min && velocity <= s.velocity_max;
        });
    if (sound == inst.sounds.end()) {
        stats_.missing_notes++;
        return;
    }
    Voice* voice = take_voice();
    if (voice == nullptr) {
        stats_.dropped_notes++;
        return;
    }
    stats_.notes++;
    voice->sound = &*sound;
    voice->instrument = &inst;
    voice->sample = &music_.samples[sound->sample];
    voice->song = slot;
    voice->channel = channel;
    voice->key = key;
    voice->velocity = velocity;
    voice->pitch = cents((key - sound->key_base) * 100.0 + sound->detune);
    voice->gate_us = us + kNoteTail;
}

// --- Sound effects -----------------------------------------------------------

namespace {
// The effects bank keeps other things in the fields that hold key ranges.
int chained(const Sound& s) { return s.velocity_min + (s.key_min & 0xC0) * 4; }
double chain_delay(const Sound& s) { return s.velocity_max * kEffectStep; }
int own_reverb(const Sound& s) { return (s.key_max & 15) * 8; }
bool repeats(const Sound& s) { return s.key_max & 0x10; }
bool sweeps(const Sound& s) { return s.key_max & 0x20; }
} // namespace

bool Synth::start_sounds(Sfx& sfx, int index) {
    const Bank& bank = sfx.music_bank ? music_ : effects_;
    const std::vector<Sound>& sounds = bank.instruments[0].sounds;
    double total = 0.0;
    bool started = false;
    // One effect can be several sounds, each with its own delay. One of them can
    // be marked to start the chain again from itself, over and over.
    for (int link = 0; link < 32; link++) {
        if (index < 0 || index >= static_cast<int>(sounds.size())) break;
        const Sound& sound = sounds[index];
        const double delay = chain_delay(sound);
        if (repeats(sound)) {
            sfx.repeat = index;
            sfx.repeat_us = delay;
        }
        Voice* voice = take_voice();
        if (voice == nullptr) {
            stats_.dropped_notes++;
            break;
        }
        voice->sound = &sound;
        voice->sample = &bank.samples[sound.sample];
        voice->song = -1;
        voice->sfx = sfx.handle;
        const int fine = sweeps(sound) ? 0 : sound.detune;
        voice->pitch = cents(sound.key_base * 100.0 + fine - 6000.0);
        // An effect played higher is also shorter.
        voice->time_scale =
            std::max(0.01, voice->pitch * static_cast<double>(sfx.params.pitch));
        voice->wait_us = repeats(sound) ? total : delay;
        total += delay;
        voice->gate_us = -1.0;
        started = true;
        index = chained(sound) - 1;
    }
    return started;
}

uint32_t Synth::sfx_start(int id, const SfxParams& params) {
    std::lock_guard lock{mutex_};
    Sfx sfx;
    sfx.music_bank = id >= kMusicEffects;
    const int index = sfx.music_bank ? id - kMusicEffects : id;
    const Bank& bank = sfx.music_bank ? music_ : effects_;
    if (index < 0 || bank.instruments.empty() ||
        index >= static_cast<int>(bank.instruments[0].sounds.size())) {
        return 0;
    }
    sfx.handle = next_handle_++;
    if (next_handle_ == 0) next_handle_ = 1;
    sfx.params = params;
    if (!start_sounds(sfx, index)) return 0;
    sfx_.push_back(sfx);
    return sfx.handle;
}

void Synth::sfx_change(uint32_t handle, const SfxParams& params) {
    std::lock_guard lock{mutex_};
    for (Sfx& sfx : sfx_) {
        if (sfx.handle == handle) sfx.params = params;
    }
}

void Synth::sfx_stop(uint32_t handle) {
    if (handle == 0) return;
    std::lock_guard lock{mutex_};
    for (Sfx& sfx : sfx_) {
        if (sfx.handle == handle) sfx.repeat = -1;
    }
    for (Voice& voice : voices_) {
        if (voice.phase == Phase::Free || voice.sfx != handle) continue;
        if (voice.wait_us > 0.0) {
            voice.phase = Phase::Free;
        } else {
            release(voice);
        }
    }
}

bool Synth::sfx_playing(uint32_t handle) const {
    std::lock_guard lock{mutex_};
    return handle != 0 && std::any_of(sfx_.begin(), sfx_.end(), [&](const Sfx& s) {
        return s.handle == handle;
    });
}

bool Synth::sfx_loops(int id) const {
    const bool music = id >= kMusicEffects;
    const int index = music ? id - kMusicEffects : id;
    const std::vector<Sound>& sounds =
        (music ? music_ : effects_).instruments[0].sounds;
    return index >= 0 && index < static_cast<int>(sounds.size()) &&
           sounds[index].decay_time == -1;
}

// --- Voices ------------------------------------------------------------------

// Kazooie has 24 voices and cuts off notes when they run out. There is room for
// more here, so a note is only refused when all of these are busy.
Synth::Voice* Synth::take_voice() {
    Voice* best = nullptr;
    for (Voice& voice : voices_) {
        if (voice.phase == Phase::Free) {
            best = &voice;
            break;
        }
        if (voice.phase == Phase::Release && (!best || voice.order < best->order)) {
            best = &voice;
        }
    }
    if (best != nullptr) {
        *best = Voice{};
        best->phase = Phase::Attack;
        best->phase_us = -2.0; // the envelope starts with the first block
        best->order = next_order_++;
    }
    return best;
}

void Synth::release(Voice& voice) {
    if (voice.phase == Phase::Release || voice.phase == Phase::Free) return;
    voice.phase = Phase::Release;
    voice.phase_us = std::max(1.0, voice.sound->release_time / voice.time_scale);
    voice.env_target = 0.0f;
}

// Moves the envelope on by one block.
void Synth::run_voice(Voice& voice, double us) {
    if (voice.phase_us == -2.0) {
        voice.phase_us = std::max(0, voice.sound->attack_time) / voice.time_scale;
        voice.env_target = voice.sound->attack_volume;
    }
    voice.age_us += us;
    if (voice.gate_us >= 0.0 && voice.phase != Phase::Release) {
        voice.gate_us -= us;
        if (voice.gate_us < 0.0) {
            const bool held = voice.song >= 0 && voice.song < kSongSlots &&
                              songs_[voice.song].channels[voice.channel].sustain;
            if (held) {
                voice.let_go = true;
            } else {
                release(voice);
            }
        }
    }
    double left = us;
    while (voice.phase_us >= 0.0 && voice.phase != Phase::Free) {
        if (voice.phase_us > left) {
            voice.env += static_cast<float>((voice.env_target - voice.env) *
                                            (left / voice.phase_us));
            voice.phase_us -= left;
            return;
        }
        left -= voice.phase_us;
        voice.env = voice.env_target;
        const Sound& sound = *voice.sound;
        switch (voice.phase) {
        case Phase::Attack:
            voice.phase = Phase::Decay;
            voice.env_target = sound.decay_volume;
            voice.phase_us = sound.decay_time < 0 ? -1.0 : sound.decay_time / voice.time_scale;
            if (sound.decay_time < 0) voice.phase = Phase::Held;
            break;
        case Phase::Decay:
            // A note is held at this level. An effect's sound is over.
            voice.phase = Phase::Held;
            voice.phase_us = -1.0;
            if (voice.song == -1) release(voice);
            break;
        default:
            voice.phase = Phase::Free;
        }
    }
}

void Synth::block() {
    const double us = kBlock * 1000000.0 / rate_;
    for (int slot = 0; slot < kSongSlots; slot++) run_song(slot, us);

    for (size_t i = 0; i < sfx_.size(); i++) {
        Sfx& sfx = sfx_[i];
        if (sfx.repeat >= 0 && (sfx.repeat_us -= us) <= 0.0) {
            start_sounds(sfx, std::exchange(sfx.repeat, -1));
        }
    }

    std::array<float, kBlock> dry_left{};
    std::array<float, kBlock> dry_right{};
    std::array<float, kBlock> send{};
    int busy = 0;
    for (Voice& voice : voices_) {
        if (voice.phase == Phase::Free) continue;
        busy++;
        if (voice.wait_us > 0.0) {
            voice.wait_us -= us;
            if (voice.wait_us > 0.0) continue;
        }
        const bool fresh = voice.phase_us == -2.0;
        run_voice(voice, us);

        const Sound& sound = *voice.sound;
        double pitch = voice.pitch;
        float gain = 0.0f;
        int pan = 64;
        int reverb = 0;
        if (voice.song == -1) {
            const auto sfx = std::find_if(sfx_.begin(), sfx_.end(), [&](const Sfx& s) {
                return s.handle == voice.sfx;
            });
            if (sfx == sfx_.end()) {
                voice.phase = Phase::Free;
                continue;
            }
            const SfxParams& params = sfx->params;
            gain = voice.env / 127.0f * (sound.volume / 127.0f) *
                   (std::clamp(params.volume, 0, 32767) / 32768.0f);
            pan = params.pan - 64 + sound.pan;
            reverb = own_reverb(sound) + (own_reverb(sound) < 0x70 ? params.reverb : 0);
            pitch *= params.pitch;
            if (sweeps(sound)) {
                pitch *= cents(sound.detune * std::floor(voice.age_us / kEffectStep));
            }
        } else if (voice.song < kSongSlots) {
            const Song& song = songs_[voice.song];
            const Channel& ch = song.channels[voice.channel];
            const Instrument& inst = *voice.instrument;
            gain = voice.velocity / 127.0f * (voice.env / 127.0f) *
                   (ch.level / 127.0f) * (sound.volume / 127.0f) *
                   (ch.volume / 127.0f) * (song.volume / 32768.0f);
            pan = ch.pan - 64 + sound.pan;
            reverb = ch.reverb;
            pitch *= ch.bend;
            const double delay = inst.vibrato_delay * 16384.0;
            if (inst.vibrato_type == 0x80 && voice.age_us > delay) {
                const double step = std::floor((voice.age_us - delay) / kLfoStep);
                pitch *= cents(std::pow(1.03099298, inst.vibrato_depth) *
                               std::sin(step * 2.0 * kPi / (259 - inst.vibrato_rate)));
            }
        } else {
            // Its song has been stopped: fade from where it was.
            const float fade = voice.phase == Phase::Free ? 0.0f : 0.5f;
            const float left = voice.left * fade;
            const float right = voice.right * fade;
            const float wet = voice.wet * fade;
            voice.left = left;
            voice.right = right;
            voice.wet = wet;
        }

        float left = voice.left;
        float right = voice.right;
        float wet = voice.wet;
        if (voice.song < kSongSlots) {
            pan = std::clamp(pan, 0, 127);
            reverb = std::clamp(reverb, 0, 127);
            // The echo is mono, fed from both sides at 0.707.
            const float sides = gain * (power(pan) + power(127 - pan)) * 0.7071f;
            left = gain * power(pan) * power(reverb);
            right = gain * power(127 - pan) * power(reverb);
            wet = sides * power(127 - reverb);
        }
        float at_left = fresh && voice.sound->attack_time <= 0 ? left : voice.left;
        float at_right = fresh && voice.sound->attack_time <= 0 ? right : voice.right;
        float at_wet = fresh && voice.sound->attack_time <= 0 ? wet : voice.wet;
        const float step_left = (left - at_left) / kBlock;
        const float step_right = (right - at_right) / kBlock;
        const float step_wet = (wet - at_wet) / kBlock;
        voice.left = left;
        voice.right = right;
        voice.wet = wet;

        // Kazooie runs at the samples' own rate, and its resampler cannot go
        // up by an octave or more.
        pitch = std::min(pitch, 1.99996) * 22050.0 / rate_;
        const Sample& sample = *voice.sample;
        const std::vector<int16_t>& pcm = sample.pcm;
        const double end = sample.loop.on ? sample.loop.end
                                          : static_cast<double>(pcm.size());
        const auto tap = [&](int64_t at) -> float {
            if (at < 0) return 0.0f;
            if (sample.loop.on && at >= sample.loop.end) {
                at = sample.loop.start +
                     (at - sample.loop.start) % (sample.loop.end - sample.loop.start);
            }
            return at < static_cast<int64_t>(pcm.size()) ? pcm[at] : 0.0f;
        };
        for (int i = 0; i < kBlock; i++) {
            if (voice.at >= end) {
                if (!sample.loop.on) {
                    voice.phase = Phase::Free;
                    break;
                }
                voice.at -= sample.loop.end - sample.loop.start;
            }
            const int64_t whole = static_cast<int64_t>(voice.at);
            const double part = voice.at - static_cast<double>(whole);
            const float a = tap(whole - 1);
            const float b = tap(whole);
            const float c = tap(whole + 1);
            const float d = tap(whole + 2);
            float value;
            if (have_filter_) {
                const int16_t* w = &filter_[static_cast<size_t>(part * 64.0) * 4];
                value = (a * w[0] + b * w[1] + c * w[2] + d * w[3]) / 32768.0f;
            } else {
                const float x = static_cast<float>(part);
                value = b + 0.5f * x * (c - a + x * (2 * a - 5 * b + 4 * c - d +
                                                     x * (3 * (b - c) + d - a)));
            }
            at_left += step_left;
            at_right += step_right;
            at_wet += step_wet;
            dry_left[i] += value * at_left;
            dry_right[i] += value * at_right;
            send[i] += value * at_wet;
            voice.at += pitch;
        }
    }
    stats_.peak_voices = std::max(stats_.peak_voices, busy);

    std::erase_if(sfx_, [&](const Sfx& sfx) {
        return sfx.repeat < 0 &&
               std::none_of(voices_.begin(), voices_.end(), [&](const Voice& v) {
                   return v.phase != Phase::Free && v.song == -1 && v.sfx == sfx.handle;
               });
    });

    std::array<float, kBlock> echo{};
    reverb(send.data(), echo.data());
    for (int i = 0; i < kBlock; i++) {
        for (int side = 0; side < 2; side++) {
            float value = (side ? dry_right[i] : dry_left[i]) + echo[i];
            if (value > 32767.0f || value < -32768.0f) stats_.clipped++;
            ready_[i * 2 + side] = std::clamp(value, -32768.0f, 32767.0f);
        }
    }
}

// Kazooie's echo: one delay line shared by six feedback sections. The numbers
// are the game's settings (code_1D00.c in the decompilation, CC0).
void Synth::reverb(const float* in, float* out) {
    struct Section {
        int from, to;
        float feedback, forward, gain, lowpass;
        bool chorus;
    };
    constexpr float k = 1.0f / 32768.0f;
    static constexpr Section kSections[6] = {
        {0x000, 0x00A0, 900 * k, -900 * k, 500 * k, 0, false},
        {0x0A0, 0x0140, 900 * k, -900 * k, 500 * k, 0x2500 * k, false},
        {0x320, 0x0A00, 13000 * k, -13000 * k, 0xE03 * k, 0x3000 * k, false},
        {0xC80, 0x15E0, 13000 * k, -13000 * k, 0xE03 * k, 0x3500 * k, false},
        {0xD20, 0x12C0, 0x2000 * k, -0x2000 * k, 0, 0x4000 * k, false},
        {0x000, 0x1720, 11000 * k, -11000 * k, 0, 0x4500 * k, true},
    };
    const size_t size = delay_.size();
    const auto cell = [&](int back, int i) -> float& {
        return delay_[(delay_at_ + size + i - back) % size];
    };
    for (int i = 0; i < kBlock; i++) cell(0, i) = in[i];

    for (int s = 0; s < 6; s++) {
        const Section& section = kSections[s];
        std::array<float, kBlock> early;
        std::array<float, kBlock> late;
        for (int i = 0; i < kBlock; i++) early[i] = cell(section.from, i);
        if (section.chorus) {
            // The last section's tap drifts slowly, by up to 10 cents.
            chorus_phase_ += 0.38 * 2.0 * kBlock / rate_;
            chorus_phase_ -= std::floor(chorus_phase_ / 4.0) * 4.0;
            const double wave = chorus_phase_ < 2.0 ? chorus_phase_ - 1.0
                                                    : 3.0 - chorus_phase_;
            const double step = 0.00579 * wave;
            for (int i = 0; i < kBlock; i++) {
                chorus_shift_ = std::clamp(chorus_shift_ + step, -120.0, 120.0);
                const double at = i + chorus_shift_;
                const int whole = static_cast<int>(std::floor(at));
                const float part = static_cast<float>(at - whole);
                late[i] = cell(section.to, whole) * (1.0f - part) +
                          cell(section.to, whole + 1) * part;
            }
        } else {
            for (int i = 0; i < kBlock; i++) late[i] = cell(section.to, i);
        }
        for (int i = 0; i < kBlock; i++) late[i] += section.forward * early[i];
        for (int i = 0; i < kBlock; i++) {
            cell(section.from, i) = early[i] + section.feedback * late[i];
        }
        if (section.lowpass != 0.0f) {
            for (int i = 0; i < kBlock; i++) {
                lowpass_[s] = late[i] * (1.0f - section.lowpass) +
                              lowpass_[s] * section.lowpass;
                late[i] = lowpass_[s];
            }
        }
        if (!section.chorus) {
            for (int i = 0; i < kBlock; i++) cell(section.to, i) = late[i];
        }
        for (int i = 0; i < kBlock; i++) out[i] += section.gain * late[i];
    }
    delay_at_ = (delay_at_ + kBlock) % size;
}

void Synth::mix(float* out, size_t frames, uint32_t rate) {
    std::lock_guard lock{mutex_};
    if (rate >= 8000) rate_ = rate;
    for (size_t i = 0; i < frames; i++) {
        if (ready_at_ >= kBlock) {
            block();
            ready_at_ = 0;
        }
        out[i * 2] += ready_[ready_at_ * 2];
        out[i * 2 + 1] += ready_[ready_at_ * 2 + 1];
        ready_at_++;
    }
}

void Synth::stop_all() {
    std::lock_guard lock{mutex_};
    for (int i = 0; i < kSongSlots; i++) stop_song_locked(i);
    for (Sfx& sfx : sfx_) sfx.repeat = -1;
    for (Voice& voice : voices_) {
        if (voice.phase == Phase::Free) continue;
        voice.phase = voice.wait_us > 0.0 ? Phase::Free : Phase::Release;
        voice.phase_us = kStopTime;
        voice.env_target = 0.0f;
    }
}

Stats Synth::stats() const {
    std::lock_guard lock{mutex_};
    return stats_;
}

} // namespace tooie::kazooie::audio
