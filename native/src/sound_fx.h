// sound_fx.h — Sintetizador PCM nativo via SDL2 Audio (zero arquivos externos).
// Gera sons curtos e leves em memoria (AUDIO_S16SYS 44100Hz mono) e envia via
// SDL_QueueAudio. Falha em silencio se o dispositivo de audio nao abrir.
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
};

struct SoundEngine {
    SDL_AudioDeviceID dev = 0;
    bool ready = false;
    static constexpr int kRate = 44100;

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
        if (!ready || dev == 0) return;
        // Evita fila gigante se o jogador apertar muito rapido
        if (SDL_GetQueuedAudioSize(dev) > kRate * 2 * 2) SDL_ClearQueuedAudio(dev);
        std::vector<int16_t> buf;
        switch (sfx) {
            case Sfx::Move:
                addTone(buf, 540.0, 620.0, 0.045, 0.22);
                break;
            case Sfx::Confirm:
                addTone(buf, 520.0, 780.0, 0.085, 0.28);
                break;
            case Sfx::Back:
                addTone(buf, 360.0, 220.0, 0.085, 0.24);
                break;
            case Sfx::Convoke:
                addTone(buf, 440.0, 554.0, 0.075, 0.28);
                addTone(buf, 659.0, 880.0, 0.11, 0.30);
                break;
            case Sfx::Shuffle:
                addNoiseBurst(buf, 0.055, 0.22);
                addSilence(buf, 0.04);
                addNoiseBurst(buf, 0.055, 0.22);
                break;
            case Sfx::RevealCard:
                addTone(buf, 300.0, 520.0, 0.12, 0.26);
                break;
            case Sfx::Success:
                addTone(buf, 523.25, 523.25, 0.09, 0.30);
                addTone(buf, 659.25, 659.25, 0.09, 0.30);
                addTone(buf, 783.99, 1046.5, 0.22, 0.34);
                break;
            case Sfx::Sabotage:
                addTone(buf, 220.0, 145.0, 0.18, 0.38);
                addSilence(buf, 0.03);
                addTone(buf, 165.0, 98.0, 0.28, 0.42);
                break;
            case Sfx::Victory:
                addTone(buf, 523.25, 523.25, 0.10, 0.32);
                addTone(buf, 659.25, 659.25, 0.10, 0.32);
                addTone(buf, 783.99, 783.99, 0.10, 0.32);
                addTone(buf, 1046.5, 1046.5, 0.32, 0.36);
                break;
            case Sfx::Defeat:
                addTone(buf, 311.13, 293.66, 0.16, 0.32);
                addTone(buf, 261.63, 220.0, 0.18, 0.34);
                addTone(buf, 196.0, 130.81, 0.34, 0.38);
                break;
            case Sfx::Tick:
                addTone(buf, 880.0, 880.0, 0.04, 0.24);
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
            int v = int(s * 30000.0);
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
            int v = int(rnd * env * amp * 26000.0);
            out.push_back(int16_t(v));
        }
    }
};
