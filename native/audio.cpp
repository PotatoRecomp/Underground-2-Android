// mixer output through an SDL audio stream (AAudio underneath): the 5.1 mix folded to the stereo pair Android plays
#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include "audio/output.h"
#include "common/music.h"
#include "core/log.h"

namespace audio {

namespace {

constexpr float kCentreFold = 0.707f;
constexpr uint32_t kBlock = kRate / 100;  // frames the mixer renders a call: 10 ms

std::atomic<uint32_t> g_mode{kOutputAuto};
std::atomic<bool> g_paused{false};
SDL_AudioStream* g_stream = nullptr;

// The mix is rendered ahead on a thread of its own into a ring the device's callback only copies from. Rendered in the
// callback, it waited there for g_lock whenever the game's DirectSound calls held it, and AAudio's few milliseconds of
// buffer ran dry: the crackle. kAhead is what the ring keeps rendered beyond what the device has taken
constexpr uint32_t kAhead = kBlock * 4;  // 40 ms
constexpr uint32_t kRing = kBlock * 32;  // stereo frames the ring holds

struct Pump {
    std::function<void(float*, uint32_t)> render;
    std::vector<float> mix = std::vector<float>(kBlock * kChannels);
    std::vector<float> folded;
    std::vector<float> ring = std::vector<float>(kRing * 2);
    uint64_t written = 0, read = 0;  // stereo frames, under lock
    uint32_t short_frames = 0;       // silence the device got since the last report
    std::mutex lock;
    std::condition_variable room;
};

// past the knee a sample bends towards full scale rather than being cut at it (the stream clips at 1): the fold sums the
// speakers, and My Music over a race's engines went past full scale and cracked. Under the knee nothing changes
constexpr float kKnee = 0.9f, kOver = 1.0f - kKnee;
float Limit(float x) {
    float a = std::fabs(x);
    if (a <= kKnee) return x;
    return std::copysign(kKnee + kOver * std::tanh((a - kKnee) / kOver), x);
}

// L = FL + kCentreFold C + BL and R = FR + kCentreFold C + BR without the sub; mono hears the average of the two
void Fold(const float* in, uint32_t frames, bool mono, std::vector<float>& out) {
    for (uint32_t i = 0; i < frames; i++) {
        const float* f = in + size_t(i) * kChannels;
        float c = f[Centre] * kCentreFold;
        float l = f[FrontLeft] + c + f[BackLeft];
        float r = f[FrontRight] + c + f[BackRight];
        if (mono) l = r = (l + r) * 0.5f;
        out.push_back(Limit(l));
        out.push_back(Limit(r));
    }
}

// the mixer's thread: a block whenever the ring holds less than kAhead past the device, none while paused
void Mixer(Pump* p) {
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    for (;;) {
        {
            std::unique_lock<std::mutex> lock(p->lock);
            p->room.wait(lock, [&] { return !g_paused && p->written - p->read < kAhead; });
        }
        p->render(p->mix.data(), kBlock);
        music::Mix(p->mix.data(), kBlock);
        p->folded.clear();
        Fold(p->mix.data(), kBlock, g_mode == kOutputMono, p->folded);
        std::lock_guard<std::mutex> lock(p->lock);
        for (uint32_t i = 0; i < kBlock; i++) {
            size_t at = size_t((p->written + i) % kRing) * 2;
            p->ring[at] = p->folded[i * 2];
            p->ring[at + 1] = p->folded[i * 2 + 1];
        }
        p->written += kBlock;
        // the device's silence, a line every 5 s at most: what crackle is left shows here
        static uint64_t reported = 0;
        if (p->short_frames && SDL_GetTicks() - reported >= 5000) {
            reported = SDL_GetTicks();
            LOGR("audio: device ran dry, %u frames of silence", p->short_frames);
            p->short_frames = 0;
        }
    }
}

// the device's thread: what the ring has, silence for the rest (the mixer fell behind)
void SDLCALL Feed(void* user, SDL_AudioStream* stream, int additional, int) {
    auto& p = *static_cast<Pump*>(user);
    constexpr int kFrameBytes = 2 * sizeof(float);
    uint32_t want = uint32_t(std::max(additional, 0) / kFrameBytes);
    if (!want) return;
    static thread_local std::vector<float> out;
    out.assign(size_t(want) * 2, 0.0f);
    uint32_t have;
    {
        std::lock_guard<std::mutex> lock(p.lock);
        have = uint32_t(std::min<uint64_t>(want, p.written - p.read));
        for (uint32_t i = 0; i < have; i++) {
            size_t at = size_t((p.read + i) % kRing) * 2;
            out[i * 2] = p.ring[at];
            out[i * 2 + 1] = p.ring[at + 1];
        }
        p.read += have;
        if (have < want) p.short_frames += want - have;
    }
    p.room.notify_one();
    SDL_PutAudioStreamData(stream, out.data(), int(out.size() * sizeof(float)));
}

Pump* g_pump = nullptr;

}  // namespace

// a 5.1 mix only when the player asks for it: phones and tablets play stereo
bool IsSurround() { return g_mode == kOutputSurround; }

bool IsMono() { return g_mode == kOutputMono; }

void SetOutputMode(uint32_t mode) {
    if (g_mode.exchange(mode) != mode) LOGI("audio: output %u", mode);
}

void SetPaused(bool paused) {
    if (g_paused.exchange(paused) == paused || !g_stream) return;
    if (g_pump) {
        std::lock_guard<std::mutex> lock(g_pump->lock);  // the mixer's wait sees the change
        g_pump->room.notify_all();
    }
    if (paused) SDL_PauseAudioStreamDevice(g_stream);
    else SDL_ResumeAudioStreamDevice(g_stream);
}

void StartOutput(std::function<void(float*, uint32_t)> render) {
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        LOGE("audio: SDL audio unavailable, no sound: %s", SDL_GetError());
        return;
    }
    SDL_AudioSpec spec{SDL_AUDIO_F32, 2, int(kRate)};
    auto* pump = new Pump{std::move(render)};
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Feed, pump);
    if (!g_stream) {
        LOGE("audio: no output device, no sound: %s", SDL_GetError());
        delete pump;
        return;
    }
    g_pump = pump;
    std::thread(Mixer, pump).detach();
    LOGI("audio: %s output through %s", IsSurround() ? "5.1 folded to stereo" : "stereo", SDL_GetCurrentAudioDriver());
    if (!g_paused) SDL_ResumeAudioStreamDevice(g_stream);
}

}  // namespace audio
