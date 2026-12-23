#include "music_synth.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace MusicSynth {
namespace {
    constexpr int SAMPLE_RATE = 22050;
    constexpr float BPM = 150.0f;
    constexpr float STEP_SEC = 60.0f / BPM / 4.0f; // 16th notes
    constexpr int STEPS_PER_BAR = 16;

    // Tense minor-key driving loop: pulsing root/fifth bass, syncopated lead stabs.
    constexpr float kBassFreqs[STEPS_PER_BAR] = {
        110.0f, 0.0f, 110.0f, 0.0f, 130.8f, 0.0f, 110.0f, 0.0f,
        98.0f,  0.0f, 98.0f,  0.0f, 110.0f, 0.0f, 116.5f, 0.0f
    };
    constexpr float kLeadFreqs[STEPS_PER_BAR] = {
        0.0f, 0.0f, 440.0f, 0.0f, 0.0f, 392.0f, 0.0f, 440.0f,
        0.0f, 0.0f, 349.2f, 0.0f, 392.0f, 0.0f,  0.0f, 415.3f
    };

    bool active = false;
    HWAVEOUT device = nullptr;
    WAVEHDR headers[2] = {};
    std::vector<int16_t> buffers[2];
    int nextBuffer = 0;

    float SquareWave(float phase) {
        return phase < 0.5f ? 1.0f : -1.0f;
    }

    void RenderBar(std::vector<int16_t>& out) {
        int samplesPerStep = (int)(SAMPLE_RATE * STEP_SEC);
        out.assign((size_t)(samplesPerStep * STEPS_PER_BAR), 0);
        for (int step = 0; step < STEPS_PER_BAR; ++step) {
            float bassFreq = kBassFreqs[step];
            float leadFreq = kLeadFreqs[step];
            for (int i = 0; i < samplesPerStep; ++i) {
                float t = (float)i / (float)SAMPLE_RATE;
                float sample = 0.0f;
                if (bassFreq > 0.0f) {
                    float phase = std::fmod(t * bassFreq, 1.0f);
                    sample += SquareWave(phase) * 0.26f;
                }
                if (leadFreq > 0.0f) {
                    float phase = std::fmod(t * leadFreq, 1.0f);
                    sample += SquareWave(phase) * 0.18f;
                }
                // Pluck envelope that actually reaches ~0 before the step ends, so
                // adjacent steps (and the bar-loop seam) don't meet mid-amplitude and
                // click on the square wave's discontinuity.
                float stepProgress = (float)i / (float)samplesPerStep;
                float attack = std::min(1.0f, stepProgress * 40.0f);
                float release = std::min(1.0f, (1.0f - stepProgress) * 5.0f);
                float envelope = attack * release;
                sample *= envelope;
                out[(size_t)(step * samplesPerStep + i)] =
                    (int16_t)std::clamp(sample * 32767.0f, -32767.0f, 32767.0f);
            }
        }
    }

    void CALLBACK Callback(HWAVEOUT hwo, UINT message, DWORD_PTR, DWORD_PTR, DWORD_PTR) {
        if (message != WOM_DONE || !active) return;
        int idx = nextBuffer;
        nextBuffer = 1 - nextBuffer;
        waveOutUnprepareHeader(hwo, &headers[idx], sizeof(WAVEHDR));
        headers[idx].lpData = (LPSTR)buffers[idx].data();
        headers[idx].dwBufferLength = (DWORD)(buffers[idx].size() * sizeof(int16_t));
        waveOutPrepareHeader(hwo, &headers[idx], sizeof(WAVEHDR));
        waveOutWrite(hwo, &headers[idx], sizeof(WAVEHDR));
    }
}

void Play() {
    if (active) return;

    RenderBar(buffers[0]);
    buffers[1] = buffers[0];

    WAVEFORMATEX format = {};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = SAMPLE_RATE;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = SAMPLE_RATE * format.nBlockAlign;

    if (waveOutOpen(&device, WAVE_MAPPER, &format,
                    reinterpret_cast<DWORD_PTR>(Callback), 0, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
        device = nullptr;
        return;
    }

    active = true;
    nextBuffer = 0;
    for (int i = 0; i < 2; ++i) {
        headers[i] = {};
        headers[i].lpData = (LPSTR)buffers[i].data();
        headers[i].dwBufferLength = (DWORD)(buffers[i].size() * sizeof(int16_t));
        waveOutPrepareHeader(device, &headers[i], sizeof(WAVEHDR));
        waveOutWrite(device, &headers[i], sizeof(WAVEHDR));
    }
}

void Stop() {
    if (!active) return;
    active = false;
    waveOutReset(device);
    waveOutUnprepareHeader(device, &headers[0], sizeof(WAVEHDR));
    waveOutUnprepareHeader(device, &headers[1], sizeof(WAVEHDR));
    waveOutClose(device);
    device = nullptr;
}

} // namespace MusicSynth
