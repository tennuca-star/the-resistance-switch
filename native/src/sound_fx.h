// sound_fx.h — Sintetizador PCM nativo via SDL2 Audio (zero arquivos externos).
// v0.7.0: Sons táticos de Sala de Guerra (clique mecânico, rádio, batimento cardíaco,
// banner de rodada, choque cinematográfico) + controle de volume (Silenciar/Normal/Alto).
#pragma once
#include <SDL2/SDL.h>
#include <cmath>
#include <cstdint>
#include <vector>

enum class Sfx {
    Move,
    Confirm,
    Back,
    Convoke,
    Shuffle,
    RevealCard,
    Success,
    Sabotage,
    Victory,
    Defeat,
    Tick,
    Heartbeat,
    RoundBanner,
    Intro,
};

struct SoundEngine {
    SDL_AudioDeviceID dev = 0;
    bool ready = false;
    int volumeLevel = 1; // 0 = Silenciar, 1 = Normal, 2 = Alto
    static constexpr int kRate = 44100;

    void setVolumeLevel(int lv) {
        if (lv < 0) lv = 0;
        if (lv > 2) lv = 2;
        volumeLevel = lv;
        if (lv == 0 && dev > 0) SDL_ClearQueuedAudio(dev);
    }

    void init() {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
        SDL_AudioSpec want{}, have{};
        want.freq = kRate;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 1024;
        dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (dev > 0) {
            SDL_PauseAudioDevice(dev, 0);
            ready = true;
        }
    }

    void shutdown() {
        if (dev > 0) {
            SDL_ClearQueuedAudio(dev);
            SDL_CloseAudioDevice(dev);
            dev = 0;
        }
        ready = false;
    }

    void play(Sfx sfx) {
        if (!ready || dev == 0 || volumeLevel == 0) return;
        if (SDL_GetQueuedAudioSize(dev) > kRate * 2 * 2) SDL_ClearQueuedAudio(dev);
        double gain = (volumeLevel == 2) ? 1.42 : 1.0;
        std::vector<int16_t> buf;
        switch (sfx) {
            case Sfx::Move:
                // Clique tático mecânico curto
                addNoiseBurst(buf, 0.012, 0.14 * gain);
                addTone(buf, 620.0, 740.0, 0.032, 0.20 * gain);
                break;
            case Sfx::Confirm:
                // Confirmação limpa de rádio militar
                addTone(buf, 540.0, 820.0, 0.075, 0.26 * gain);
                addTone(buf, 820.0, 960.0, 0.045, 0.18 * gain);
                break;
            case Sfx::Back:
                addTone(buf, 340.0, 195.0, 0.085, 0.24 * gain);
                break;
            case Sfx::Convoke:
                // Carimbo metálico + confirmação
                addNoiseBurst(buf, 0.024, 0.24 * gain);
                addTone(buf, 392.0, 523.25, 0.075, 0.28 * gain);
                addTone(buf, 659.25, 880.0, 0.10, 0.30 * gain);
                break;
            case Sfx::Shuffle:
                addNoiseBurst(buf, 0.050, 0.22 * gain);
                addSilence(buf, 0.035);
                addNoiseBurst(buf, 0.050, 0.22 * gain);
                break;
            case Sfx::RevealCard:
                addNoiseBurst(buf, 0.022, 0.18 * gain);
                addTone(buf, 280.0, 560.0, 0.12, 0.28 * gain);
                break;
            case Sfx::Success:
                addTone(buf, 523.25, 523.25, 0.085, 0.30 * gain);
                addTone(buf, 659.25, 659.25, 0.085, 0.30 * gain);
                addTone(buf, 783.99, 1046.5, 0.24, 0.34 * gain);
                break;
            case Sfx::Sabotage:
                addNoiseBurst(buf, 0.06, 0.34 * gain);
                addTone(buf, 210.0, 125.0, 0.19, 0.40 * gain);
                addSilence(buf, 0.025);
                addTone(buf, 150.0, 84.0, 0.30, 0.42 * gain);
                break;
            case Sfx::Victory:
                addTone(buf, 523.25, 523.25, 0.10, 0.32 * gain);
                addTone(buf, 659.25, 659.25, 0.10, 0.32 * gain);
                addTone(buf, 783.99, 783.99, 0.10, 0.32 * gain);
                addTone(buf, 1046.5, 1046.5, 0.36, 0.38 * gain);
                break;
            case Sfx::Defeat:
                addTone(buf, 311.13, 293.66, 0.16, 0.32 * gain);
                addTone(buf, 261.63, 220.0, 0.18, 0.34 * gain);
                addTone(buf, 196.0, 123.47, 0.38, 0.38 * gain);
                break;
            case Sfx::Tick:
                addTone(buf, 920.0, 860.0, 0.038, 0.24 * gain);
                break;
            case Sfx::Heartbeat:
                addTone(buf, 92.0, 54.0, 0.10, 0.42 * gain);
                addSilence(buf, 0.09);
                addTone(buf, 82.0, 48.0, 0.12, 0.34 * gain);
                break;
            case Sfx::RoundBanner:
                addNoiseBurst(buf, 0.035, 0.22 * gain);
                addTone(buf, 220.0, 440.0, 0.14, 0.28 * gain);
                addTone(buf, 440.0, 659.25, 0.16, 0.26 * gain);
                break;
            case Sfx::Intro:
                addNoiseBurst(buf, 0.055, 0.28 * gain);
                addTone(buf, 130.81, 196.0, 0.24, 0.38 * gain);
                addTone(buf, 261.63, 392.0, 0.30, 0.34 * gain);
                break;
        }
        if (!buf.empty()) {
            SDL_QueueAudio(dev, buf.data(), Uint32(buf.size() * sizeof(int16_t)));
        }
    }

private:
    static void addSilence(std::vector<int16_t>& out, double sec) {
        size_t n = size_t(sec * kRate);
        out.insert(out.end(), n, 0);
    }
    static void addTone(std::vector<int16_t>& out, double f0, double f1, double sec, double amp) {
        size_t n = size_t(sec * kRate);
        double phase = 0.0;
        for (size_t i = 0; i < n; i++) {
            double t = double(i) / double(n);
            double freq = f0 + (f1 - f0) * t;
            phase += (2.0 * 3.14159265358979323846 * freq) / kRate;
            double env = (t < 0.08 ? t / 0.08 : 1.0) * (1.0 - t * t);
            double s = (sin(phase) * 0.78 + sin(phase * 2.0) * 0.22) * env * amp;
            int v = int(s * 28000.0);
            if (v > 32767) v = 32767;
            if (v < -32768) v = -32768;
            out.push_back(int16_t(v));
        }
    }
    static void addNoiseBurst(std::vector<int16_t>& out, double sec, double amp) {
        size_t n = size_t(sec * kRate);
        uint32_t seed = 0x12345678u;
        for (size_t i = 0; i < n; i++) {
            double t = double(i) / double(n);
            seed = seed * 1664525u + 1013904223u;
            double rnd = (double(int32_t(seed)) / 2147483648.0);
            double env = sin(t * 3.14159265358979323846);
            int v = int(rnd * env * amp * 24000.0);
            if (v > 32767) v = 32767;
            if (v < -32768) v = -32768;
            out.push_back(int16_t(v));
        }
    }
};
