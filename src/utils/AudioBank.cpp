#include "utils/AudioBank.h"

#include <cstdint>
#include <vector>

namespace bro {

namespace {

constexpr int kRate = 22050;

void Mix(std::vector<int16_t>& dst, float startSec, float freq, float dur,
         float volume, float slide, bool noise) {
    int start = static_cast<int>(startSec * kRate);
    int count = static_cast<int>(dur * kRate);
    if (count <= 0) {
        return;
    }
    if (static_cast<int>(dst.size()) < start + count) {
        dst.resize(static_cast<size_t>(start + count), 0);
    }

    float phase = 0.f;
    float lowpass = 0.f;
    uint32_t rng = 0xA341316Cu + static_cast<uint32_t>(start) * 17u;

    for (int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float env = (1.f - t) * (1.f - t);
        float sample;
        if (noise) {
            rng = rng * 1664525u + 1013904223u;
            float white = static_cast<float>((rng >> 8) & 0xFFFFFFu) * (1.f / 16777216.f) * 2.f - 1.f;
            // Cheap lowpass so bursts thud instead of hissing.
            lowpass += (white - lowpass) * 0.28f;
            sample = lowpass;
        } else {
            float f = freq * (1.f + slide * t);
            phase += f / static_cast<float>(kRate);
            float sine = sinf(phase * 6.2831853f);
            float square = sine >= 0.f ? 1.f : -1.f;
            sample = square * 0.55f + sine * 0.45f;
        }

        int mixed = static_cast<int>(dst[static_cast<size_t>(start + i)]) +
                    static_cast<int>(sample * env * volume * 26000.f);
        if (mixed > 32767) mixed = 32767;
        if (mixed < -32767) mixed = -32767;
        dst[static_cast<size_t>(start + i)] = static_cast<int16_t>(mixed);
    }
}

Sound MakeSound(const std::vector<int16_t>& samples) {
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(samples.size());
    wave.sampleRate = kRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = const_cast<int16_t*>(samples.data());
    // LoadSoundFromWave copies the buffer, so the vector can die afterwards.
    // Do not UnloadWave: that would free memory we did not malloc.
    return LoadSoundFromWave(wave);
}

std::vector<int16_t> Build(Sfx sfx) {
    std::vector<int16_t> data;
    switch (sfx) {
        case Sfx::Shoot:
            Mix(data, 0.f, 1600.f, 0.045f, 0.35f, -0.4f, false);
            Mix(data, 0.f, 0.f, 0.04f, 0.55f, 0.f, true);
            break;
        case Sfx::Shotgun:
            Mix(data, 0.f, 180.f, 0.09f, 0.7f, -0.6f, false);
            Mix(data, 0.f, 0.f, 0.14f, 0.9f, 0.f, true);
            break;
        case Sfx::Star:
            Mix(data, 0.f, 980.f, 0.07f, 0.45f, 0.8f, false);
            break;
        case Sfx::Explosion:
            Mix(data, 0.f, 90.f, 0.42f, 0.9f, -0.75f, false);
            Mix(data, 0.f, 0.f, 0.45f, 1.f, 0.f, true);
            break;
        case Sfx::Hit:
            Mix(data, 0.f, 240.f, 0.06f, 0.55f, -0.5f, false);
            Mix(data, 0.f, 0.f, 0.05f, 0.4f, 0.f, true);
            break;
        case Sfx::Jump:
            Mix(data, 0.f, 380.f, 0.09f, 0.4f, 1.1f, false);
            break;
        case Sfx::Death:
            Mix(data, 0.f, 360.f, 0.38f, 0.7f, -0.92f, false);
            Mix(data, 0.05f, 0.f, 0.25f, 0.45f, 0.f, true);
            break;
        case Sfx::Victory:
            Mix(data, 0.00f, 523.f, 0.16f, 0.5f, 0.f, false);
            Mix(data, 0.14f, 659.f, 0.16f, 0.5f, 0.f, false);
            Mix(data, 0.28f, 784.f, 0.16f, 0.55f, 0.f, false);
            Mix(data, 0.42f, 1046.f, 0.28f, 0.6f, 0.f, false);
            break;
        case Sfx::Ui:
            Mix(data, 0.f, 740.f, 0.06f, 0.4f, 0.2f, false);
            break;
        case Sfx::Punch:
            Mix(data, 0.f, 110.f, 0.12f, 0.8f, -0.4f, false);
            Mix(data, 0.f, 0.f, 0.1f, 0.55f, 0.f, true);
            break;
        case Sfx::Dash:
            Mix(data, 0.f, 600.f, 0.12f, 0.35f, 1.4f, false);
            Mix(data, 0.f, 0.f, 0.12f, 0.4f, 0.f, true);
            break;
        case Sfx::Land:
            Mix(data, 0.f, 0.f, 0.05f, 0.35f, 0.f, true);
            break;
        case Sfx::Count:
            break;
    }
    if (data.empty()) {
        data.push_back(0);
    }
    return data;
}

}  // namespace

void AudioBank::Load() {
    if (!IsAudioDeviceReady()) {
        ready = false;
        return;
    }
    for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
        std::vector<int16_t> samples = Build(static_cast<Sfx>(i));
        base[i] = MakeSound(samples);
        for (int v = 0; v < 3; ++v) {
            alias[i][v] = LoadSoundAlias(base[i]);
        }
        cursor[i] = 0;
    }
    SetMasterVolume(0.85f);
    ready = true;
}

void AudioBank::Unload() {
    if (!ready) {
        return;
    }
    for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
        for (int v = 0; v < 3; ++v) {
            UnloadSoundAlias(alias[i][v]);
        }
        UnloadSound(base[i]);
    }
    ready = false;
}

void AudioBank::Play(Sfx sfx) {
    if (!ready) {
        return;
    }
    int index = static_cast<int>(sfx);
    Sound& voice = alias[index][cursor[index]];
    cursor[index] = (cursor[index] + 1) % 3;
    if (sfx == Sfx::Victory) {
        SetSoundPitch(voice, 1.f);
    } else {
        SetSoundPitch(voice, 0.94f + Rand01() * 0.12f);
    }
    PlaySound(voice);
}

}  // namespace bro
