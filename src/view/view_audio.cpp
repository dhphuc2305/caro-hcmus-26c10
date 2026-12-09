#define _CRT_SECURE_NO_WARNINGS
#include "view/view_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ============================================================================
// Dynamic Music Management (resources/music/ folder)
// ============================================================================
#define MAX_TRACKS 32
static char MusicPaths[MAX_TRACKS][260];
char MusicNames[MAX_TRACKS][64];
int MusicCount = 0;
static Music ActiveMusic = {0};
static bool HasLoadedMusic = false;
static bool CurrentMusicUrgent = false;

static bool IsAudioMutedByFocus() {
    return MuteOnUnfocus && !IsWindowFocused();
}

static void AddMusicCandidate(const char* path) {
    if (MusicCount >= MAX_TRACKS) return;
    if (!FileExists(path)) return;
    for (int i = 0; i < MusicCount; i++) {
        if (strcmp(MusicPaths[i], path) == 0) return;
    }
    strncpy(MusicPaths[MusicCount], path, 259);
    MusicPaths[MusicCount][259] = '\0';
    ExtractFileNameOnly(path, MusicNames[MusicCount], 64);
    StripFileExtension(MusicNames[MusicCount]);
    if (strcmp(MusicNames[MusicCount], "Noi nay co anh") == 0) {
        strcpy(MusicNames[MusicCount], "Nơi Này Có Anh");
    }
    MusicCount++;
}

void ScanMusic() {
    MusicCount = 0;
    if (DirectoryExists("resources/music")) {
        FilePathList allFiles = LoadDirectoryFiles("resources/music");
        for (unsigned int i = 0; i < allFiles.count; i++) {
            char baseCheck[64];
            ExtractFileNameOnly(allFiles.paths[i], baseCheck, sizeof(baseCheck));
            if (strcmp(baseCheck, "bgm.wav") == 0) continue;
            if (HasExtIgnoreCase(allFiles.paths[i], ".wav") ||
                HasExtIgnoreCase(allFiles.paths[i], ".mp3") ||
                HasExtIgnoreCase(allFiles.paths[i], ".ogg")) {
                AddMusicCandidate(allFiles.paths[i]);
            }
        }
        UnloadDirectoryFiles(allFiles);
    }
    if (SelectedMusicIndex < 0 || SelectedMusicIndex >= MusicCount) SelectedMusicIndex = 0;
}

void StopBackgroundMusic() {
    if (HasLoadedMusic) {
        SetMusicPitch(ActiveMusic, 1.0f);
        StopMusicStream(ActiveMusic);
        UnloadMusicStream(ActiveMusic);
        HasLoadedMusic = false;
    }
    CurrentMusicUrgent = false;
}

void StartBackgroundMusic() {
    StopBackgroundMusic();
    if (!MusicEnabled || MusicCount == 0) return;
    if (SelectedMusicIndex < 0 || SelectedMusicIndex >= MusicCount) SelectedMusicIndex = 0;

    ActiveMusic = LoadMusicStream(MusicPaths[SelectedMusicIndex]);
    if (ActiveMusic.ctxData != NULL) {
        ActiveMusic.looping = true;
        SetMusicPitch(ActiveMusic, 1.0f);
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
        PlayMusicStream(ActiveMusic);
        HasLoadedMusic = true;
    }
}

void SetGameplayUrgencyMusic(bool active) {
    if (!HasLoadedMusic || !MusicEnabled) {
        CurrentMusicUrgent = false;
        return;
    }
    if (active != CurrentMusicUrgent) {
        CurrentMusicUrgent = active;
        SetMusicPitch(ActiveMusic, active ? 1.08f : 1.0f);
    }
}

void UpdateMusicLoop() {
    if (HasLoadedMusic && MusicEnabled) {
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
        UpdateMusicStream(ActiveMusic);
    }
}

void SetMusicVol(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    MusicVolume = vol;
    if (HasLoadedMusic) {
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
    }
}

void SetSfxVol(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    SfxVolume = vol;
}

void ToggleMusic() {
    MusicEnabled = !MusicEnabled;
    if (MusicEnabled) StartBackgroundMusic();
    else StopBackgroundMusic();
    SaveSettings();
}

// ============================================================================
// Procedural 16-Bit Retro SFX Synthesizer (Decoupled from Music via SfxEnabled/SfxVolume)
// ============================================================================
static Sound SfxImpactSlash = {0};
static Sound SfxVictoryFanfare = {0};
static Sound SfxDefeatFanfare = {0};
static Sound SfxPlaceX = {0};
static Sound SfxPlaceO = {0};
static Sound SfxUiClick = {0};
static Sound SfxCountdownTick = {0};
static bool HasVictorySfx = false;
static unsigned int SfxPitchRng = 0x2468ACE1u;

static Sound BuildSynthWaveSound(short* samples, unsigned int frameCount, unsigned int sampleRate) {
    Wave w = {0};
    w.frameCount = frameCount;
    w.sampleRate = sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = samples;
    return LoadSoundFromWave(w);
}

void InitVictorySfx() {
    if (HasVictorySfx) return;
    const unsigned int sr = 22050;

    // 1. Impact + Anime Energy Slash SFX (~260ms)
    {
        unsigned int n = (unsigned int)(sr * 0.26f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x13579BDFu;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float punchEnv = (t < 0.09f) ? (1.0f - t / 0.09f) : 0.0f;
            float punchFreq = 165.0f - 105.0f * (t / 0.09f);
            float punch = sinf(2.0f * PI * punchFreq * t) * punchEnv * 0.70f;
            float slashEnv = powf(1.0f - u, 1.4f);
            float slashFreq = 980.0f * powf(0.24f, u);
            float sq = (sinf(2.0f * PI * slashFreq * t) >= 0.0f) ? 1.0f : -1.0f;
            rng = rng * 1664525u + 1013904223u;
            float noise = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f - 1.0f) * slashEnv * 0.28f;
            float val = punch + sq * slashEnv * 0.26f + noise;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 22000.0f);
        }
        SfxImpactSlash = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 2. 16-Bit Victory Fanfare (~740ms)
    {
        const float notes[4] = { 523.25f, 659.25f, 783.99f, 1046.50f };
        const float starts[4] = { 0.00f, 0.11f, 0.22f, 0.34f };
        const float durs[4]   = { 0.12f, 0.12f, 0.13f, 0.38f };
        unsigned int n = (unsigned int)(sr * 0.74f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float mix = 0.0f;
            for (int k = 0; k < 4; k++) {
                float lt = t - starts[k];
                if (lt >= 0.0f && lt < durs[k]) {
                    float env = 1.0f - (lt / durs[k]);
                    if (lt < 0.008f) env *= (lt / 0.008f);
                    float ph = fmodf(notes[k] * lt, 1.0f);
                    float pulse = (ph < 0.25f) ? 1.0f : -0.5f;
                    float harm = sinf(2.0f * PI * notes[k] * 0.5f * lt) * 0.35f;
                    mix += (pulse * 0.45f + harm) * env;
                }
            }
            if (mix > 1.0f) mix = 1.0f;
            if (mix < -1.0f) mix = -1.0f;
            buf[i] = (short)(mix * 18500.0f);
        }
        SfxVictoryFanfare = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 3. 16-Bit Defeat Fanfare (~760ms)
    {
        const float notes[4] = { 329.63f, 311.13f, 293.66f, 220.00f };
        const float starts[4] = { 0.00f, 0.14f, 0.28f, 0.42f };
        const float durs[4]   = { 0.15f, 0.15f, 0.15f, 0.32f };
        unsigned int n = (unsigned int)(sr * 0.76f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float mix = 0.0f;
            for (int k = 0; k < 4; k++) {
                float lt = t - starts[k];
                if (lt >= 0.0f && lt < durs[k]) {
                    float env = 1.0f - (lt / durs[k]);
                    if (lt < 0.01f) env *= (lt / 0.01f);
                    float ph = fmodf(notes[k] * lt, 1.0f);
                    float saw = (2.0f * ph - 1.0f) * 0.45f;
                    float sub = ((sinf(2.0f * PI * notes[k] * 0.5f * lt) >= 0.0f) ? 0.30f : -0.30f);
                    mix += (saw + sub) * env;
                }
            }
            if (mix > 1.0f) mix = 1.0f;
            if (mix < -1.0f) mix = -1.0f;
            buf[i] = (short)(mix * 18000.0f);
        }
        SfxDefeatFanfare = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 4. Piece X Placement SFX (~55ms)
    {
        const float dur = 0.055f;
        const float noiseDur = 0.0135f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x5A17C0DEu;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float fadeOut = (t > dur - 0.003f) ? ((dur - t) / 0.003f) : 1.0f;
            if (fadeOut < 0.0f) fadeOut = 0.0f;
            float freq = 620.0f * powf(340.0f / 620.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float tri = 4.0f * fabsf(phase - 0.5f) - 1.0f;
            float toneEnv = expf(-6.2f * u) * fadeIn * fadeOut;
            rng = rng * 1664525u + 1013904223u;
            float white = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f) - 1.0f;
            float noiseEnv = (t < noiseDur) ? ((1.0f - t / noiseDur) * fadeIn) : 0.0f;
            float val = tri * toneEnv * 0.78f + white * noiseEnv * 0.32f;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 23500.0f);
        }
        SfxPlaceX = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 5. Piece O Placement SFX (~65ms)
    {
        const float dur = 0.065f;
        const float noiseDur = 0.011f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x8B42F193u;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float fadeOut = (t > dur - 0.004f) ? ((dur - t) / 0.004f) : 1.0f;
            if (fadeOut < 0.0f) fadeOut = 0.0f;
            float freq = 420.0f * powf(210.0f / 420.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float sine = sinf(2.0f * PI * phase);
            float tri = 4.0f * fabsf(phase - 0.5f) - 1.0f;
            float tone = 0.65f * sine + 0.35f * tri;
            float toneEnv = expf(-4.6f * u) * fadeIn * fadeOut;
            rng = rng * 1664525u + 1013904223u;
            float white = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f) - 1.0f;
            float noiseEnv = (t < noiseDur) ? ((1.0f - t / noiseDur) * fadeIn) : 0.0f;
            float val = tone * toneEnv * 0.82f + white * noiseEnv * 0.20f;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 23500.0f);
        }
        SfxPlaceO = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 6. UI Button Click SFX (~25ms)
    {
        const float dur = 0.025f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float env = expf(-4.5f * u) * fadeIn * (1.0f - u * 0.6f);
            float freq = 760.0f + 280.0f * u;
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float pulse = (phase < 0.30f) ? 0.55f : -0.35f;
            float sine = sinf(2.0f * PI * phase) * 0.45f;
            float val = (pulse + sine) * env;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 17500.0f);
        }
        SfxUiClick = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 7. Countdown Tick SFX (~30ms)
    {
        const float dur = 0.030f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x31415926u;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.0015f) ? (t / 0.0015f) : 1.0f;
            float freq = 1180.0f * powf(640.0f / 1180.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float tone = 0.60f * sinf(2.0f * PI * phase) + 0.40f * (4.0f * fabsf(phase - 0.5f) - 1.0f);
            float env = expf(-6.8f * u) * fadeIn;
            rng = rng * 1664525u + 1013904223u;
            float click = (t < 0.005f) ? (((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f - 1.0f) * 0.25f) : 0.0f;
            float val = tone * env * 0.80f + click;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 21000.0f);
        }
        SfxCountdownTick = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    HasVictorySfx = true;
}

void UnloadVictorySfx() {
    if (!HasVictorySfx) return;
    StopSound(SfxImpactSlash);
    StopSound(SfxVictoryFanfare);
    StopSound(SfxDefeatFanfare);
    StopSound(SfxPlaceX);
    StopSound(SfxPlaceO);
    StopSound(SfxUiClick);
    StopSound(SfxCountdownTick);
    UnloadSound(SfxImpactSlash);
    UnloadSound(SfxVictoryFanfare);
    UnloadSound(SfxDefeatFanfare);
    UnloadSound(SfxPlaceX);
    UnloadSound(SfxPlaceO);
    UnloadSound(SfxUiClick);
    UnloadSound(SfxCountdownTick);
    HasVictorySfx = false;
}

void StopVictorySfx() {
    if (!HasVictorySfx) return;
    StopSound(SfxImpactSlash);
    StopSound(SfxVictoryFanfare);
    StopSound(SfxDefeatFanfare);
}

static void PlaySfxScaled(Sound sfx, float gain) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    float vol = SfxVolume * gain;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(sfx, 1.0f);
    SetSoundVolume(sfx, vol);
    PlaySound(sfx);
}

void PlayUiClickSfx() {
    PlaySfxScaled(SfxUiClick, 0.45f);
}

void PlayImpactSlashSfx() {
    PlaySfxScaled(SfxImpactSlash, 0.78f);
}

void PlayEndFanfareSfx(bool isDefeat) {
    PlaySfxScaled(isDefeat ? SfxDefeatFanfare : SfxVictoryFanfare, 0.80f);
}

void PlayCountdownTickSfx(int secLeft) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    float pitch = (secLeft <= 1) ? 1.14f : ((secLeft == 2) ? 1.06f : 1.0f);
    float vol = SfxVolume * 0.58f;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(SfxCountdownTick, pitch);
    SetSoundVolume(SfxCountdownTick, vol);
    PlaySound(SfxCountdownTick);
}

void PlayPiecePlaceSfx(bool isX, bool isBotMove, int botMode) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    Sound sfx = isX ? SfxPlaceX : SfxPlaceO;

    SfxPitchRng = SfxPitchRng * 1664525u + 1013904223u;
    float r01 = (float)((SfxPitchRng >> 8) & 0x00FFFFFFu) / 16777216.0f;
    float pitch = 0.96f + r01 * 0.08f;

    float gain = 0.72f;
    if (isBotMove) {
        if (botMode == 1) {
            pitch *= 0.92f;
            gain = 0.72f;
        } else if (botMode == 3) {
            pitch *= 0.78f;
            gain = 0.78f;
        } else {
            pitch *= 0.86f;
            gain = 0.75f;
        }
    }

    float vol = SfxVolume * gain;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(sfx, pitch);
    SetSoundVolume(sfx, vol);
    PlaySound(sfx);
}
