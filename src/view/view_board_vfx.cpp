#define _CRT_SECURE_NO_WARNINGS
#include "view/view_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ============================================================================
// Victory Sequence Configuration & Particles
// ============================================================================
static const float HIT_STOP_MS         = 90.0f;
static const float IMPACT_FLASH_MS     = 28.0f;
static const float SHAKE_DURATION_MS   = 280.0f;
static const float SHAKE_INTENSITY     = 8.0f;
static const float SLASH_START_MS      = 125.0f;
static const float SLASH_SWEEP_MS      = 250.0f;
static const float DOMINO_START_MS     = 160.0f;
static const float DOMINO_STAGGER_MS   = 75.0f;
static const float DOMINO_PULSE_MS     = 230.0f;
static const float MODAL_DELAY_MS      = 1400.0f;
static const float DRAW_MODAL_DELAY_MS = 320.0f;
static const float MODAL_POPIN_MS      = 300.0f;

#define MAX_VICTORY_PARTICLES 180

struct PixelParticle {
    bool active;
    bool modalLayer;
    float x, y;
    float vx, vy;
    float gravity;
    float life, maxLife;
    int size;
    Color color;
    float flutterPhase;
    float flutterAmp;
};

struct VictorySeqState {
    bool active;
    int winner;
    bool hasLine;
    bool matchOver;
    int winCells[5][2];
    int fifthR, fifthC;
    float elapsedMs;
    float modalDelayMs;
    bool impactSfxPlayed;
    bool fanfareSfxPlayed;
    bool cellBurstDone[5];
    float slashSparkAccum;
    float modalParticleAccum;
    Vector2 shakeOffset;
    unsigned int rngState;
    int pressedModalBtn;
};

static VictorySeqState VictorySeq = {0};
static PixelParticle VictoryParticles[MAX_VICTORY_PARTICLES] = {{0}};

// Piece placement pop & High-tier shockwave/dust state
static int PlacedFxR = -1;
static int PlacedFxC = -1;
static bool PlacedFxIsX = true;
static float PlacedFxElapsedMs = 9999.0f;

static float VSeqRand01() {
    VictorySeq.rngState = VictorySeq.rngState * 1664525u + 1013904223u;
    return (float)((VictorySeq.rngState >> 8) & 0x00FFFFFFu) / 16777216.0f;
}

static bool IsPvEDefeat() {
    return (GameMode == 2 && VictorySeq.winner == 1);
}

static Color GetVictoryPaletteColor(int idx) {
    if (IsPvEDefeat()) {
        static const Color bossPal[5] = {
            { 244, 63, 94, 255 },
            { 192, 38, 211, 255 },
            { 250, 204, 21, 255 },
            { 251, 113, 133, 255 },
            { 248, 250, 252, 255 }
        };
        return bossPal[((idx % 5) + 5) % 5];
    }
    const ThemeDef* th = CurTheme();
    Color pal[5] = {
        th->titleCol, th->borderCol, th->xCol, th->oCol, (Color){ 255, 252, 235, 255 }
    };
    return pal[((idx % 5) + 5) % 5];
}

static void SpawnVictoryParticle(bool modalLayer, float x, float y, float vx, float vy, float gravity, float maxLife, int size, Color col, float flutterAmp) {
    int maxPool = (GraphicsQuality <= 0) ? 27 : ((GraphicsQuality == 1) ? 90 : MAX_VICTORY_PARTICLES);
    int slot = -1;
    float lowestRatio = 2.0f;
    for (int i = 0; i < maxPool; i++) {
        if (!VictoryParticles[i].active) { slot = i; break; }
        float ratio = VictoryParticles[i].life / fmaxf(0.01f, VictoryParticles[i].maxLife);
        if (ratio < lowestRatio) { lowestRatio = ratio; slot = i; }
    }
    if (slot < 0) return;
    PixelParticle* p = &VictoryParticles[slot];
    p->active = true;
    p->modalLayer = modalLayer;
    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->gravity = gravity;
    p->life = maxLife;
    p->maxLife = maxLife;
    p->size = size;
    p->color = col;
    p->flutterPhase = VSeqRand01() * 6.28318f;
    p->flutterAmp = flutterAmp;
}

static void SpawnModalAmbientParticle(bool initialBurst) {
    const ThemeDef* th = CurTheme();
    bool bossLoss = IsPvEDefeat();
    bool emberStyle = bossLoss || (th->styleId == 9);
    int edge = (int)(VSeqRand01() * 4.0f);
    float px = 640.0f, py = 380.0f;
    float vx = 0.0f, vy = 0.0f, grav = 0.0f, flutter = 0.0f;

    if (initialBurst) {
        float ang = VSeqRand01() * 6.28318f;
        float distX = 250.0f + VSeqRand01() * 90.0f;
        float distY = 185.0f + VSeqRand01() * 75.0f;
        px = 640.0f + cosf(ang) * distX;
        py = 385.0f + sinf(ang) * distY;
        float spd = 55.0f + VSeqRand01() * 110.0f;
        vx = cosf(ang) * spd;
        vy = sinf(ang) * spd - (emberStyle ? 55.0f : 35.0f);
        grav = emberStyle ? -30.0f : 95.0f;
        flutter = emberStyle ? 18.0f : 26.0f;
    } else if (emberStyle) {
        if (edge == 0) { px = 270.0f + VSeqRand01() * 95.0f; py = 540.0f + VSeqRand01() * 130.0f; }
        else if (edge == 1) { px = 915.0f + VSeqRand01() * 95.0f; py = 540.0f + VSeqRand01() * 130.0f; }
        else { px = 310.0f + VSeqRand01() * 660.0f; py = 620.0f + VSeqRand01() * 60.0f; }
        vx = (VSeqRand01() - 0.5f) * 34.0f;
        vy = -(55.0f + VSeqRand01() * 85.0f);
        grav = -18.0f;
        flutter = 24.0f;
    } else {
        if (edge == 0) { px = 260.0f + VSeqRand01() * 100.0f; py = 110.0f + VSeqRand01() * 240.0f; }
        else if (edge == 1) { px = 920.0f + VSeqRand01() * 100.0f; py = 110.0f + VSeqRand01() * 240.0f; }
        else { px = 290.0f + VSeqRand01() * 700.0f; py = 65.0f + VSeqRand01() * 75.0f; }
        vx = (VSeqRand01() - 0.5f) * 44.0f;
        vy = 28.0f + VSeqRand01() * 58.0f;
        grav = 22.0f;
        flutter = 36.0f;
    }

    int sz = (VSeqRand01() < 0.55f) ? 4 : 2;
    int colIdx = (int)(VSeqRand01() * 5.0f);
    float life = 1.15f + VSeqRand01() * 1.15f;
    SpawnVictoryParticle(true, px, py, vx, vy, grav, life, sz, GetVictoryPaletteColor(colIdx), flutter);
}

void NotifyPiecePlaced(int r, int c, bool isX) {
    PlacedFxR = r;
    PlacedFxC = c;
    PlacedFxIsX = isX;
    PlacedFxElapsedMs = 0.0f;
}

void ResetVictorySequence() {
    StopVictorySfx();
    PlacedFxR = -1;
    PlacedFxC = -1;
    PlacedFxElapsedMs = 9999.0f;
    memset(&VictorySeq, 0, sizeof(VictorySeq));
    memset(VictoryParticles, 0, sizeof(VictoryParticles));
}

void StartVictorySequence(int winner, bool hasWinLine, int winCoords[5][2], int fifthR, int fifthC, bool matchOver) {
    ResetVictorySequence();
    VictorySeq.active = true;
    VictorySeq.winner = winner;
    VictorySeq.hasLine = (winner != 0 && hasWinLine);
    VictorySeq.matchOver = matchOver;
    VictorySeq.fifthR = fifthR;
    VictorySeq.fifthC = fifthC;
    if (VictorySeq.hasLine && winCoords != NULL) {
        for (int k = 0; k < 5; k++) {
            VictorySeq.winCells[k][0] = winCoords[k][0];
            VictorySeq.winCells[k][1] = winCoords[k][1];
        }
    }
    VictorySeq.elapsedMs = 0.0f;
    VictorySeq.modalDelayMs = VictorySeq.hasLine ? MODAL_DELAY_MS : DRAW_MODAL_DELAY_MS;
    VictorySeq.rngState = 0x9E3779B9u ^ ((unsigned int)(GetTime() * 1000.0) * 2654435761u) ^ (unsigned int)(fifthR * 31 + fifthC * 17);
    if (VictorySeq.rngState == 0u) VictorySeq.rngState = 0xCAFEBABEu;
}

void UpdateVictorySequence(float dt) {
    if (!VictorySeq.active) return;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;

    VictorySeq.elapsedMs += dt * 1000.0f;
    float ms = VictorySeq.elapsedMs;

    if (VictorySeq.hasLine && ms >= HIT_STOP_MS) {
        if (!VictorySeq.impactSfxPlayed) {
            VictorySeq.impactSfxPlayed = true;
            PlayImpactSlashSfx();
        }
        float shakeElapsed = ms - HIT_STOP_MS;
        if (shakeElapsed < SHAKE_DURATION_MS) {
            float u = shakeElapsed / SHAKE_DURATION_MS;
            float amp = SHAKE_INTENSITY * expf(-4.2f * u);
            float sx = (VSeqRand01() * 2.0f - 1.0f) * amp;
            float sy = (VSeqRand01() * 2.0f - 1.0f) * amp;
            if (u < 0.15f && fabsf(sx) < amp * 0.5f) sx = (sx >= 0.0f ? 1.0f : -1.0f) * amp * 0.85f;
            if (u < 0.15f && fabsf(sy) < amp * 0.5f) sy = (sy >= 0.0f ? 1.0f : -1.0f) * amp * 0.70f;
            VictorySeq.shakeOffset.x = roundf(sx);
            VictorySeq.shakeOffset.y = roundf(sy);
        } else {
            VictorySeq.shakeOffset = (Vector2){ 0.0f, 0.0f };
        }
    } else {
        VictorySeq.shakeOffset = (Vector2){ 0.0f, 0.0f };
    }

    float pScale = (GraphicsQuality <= 0) ? 0.15f : ((GraphicsQuality == 1) ? 0.50f : 1.0f);
    if (VictorySeq.hasLine && ms >= SLASH_START_MS && ms <= SLASH_START_MS + SLASH_SWEEP_MS) {
        float t = (ms - SLASH_START_MS) / SLASH_SWEEP_MS;
        float eased = 1.0f - (1.0f - t) * (1.0f - t);
        float x1 = BOARD_ORIGIN_X + VictorySeq.winCells[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + VictorySeq.winCells[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + VictorySeq.winCells[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + VictorySeq.winCells[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float hx = x1 + (x2 - x1) * eased;
        float hy = y1 + (y2 - y1) * eased;

        VictorySeq.slashSparkAccum += dt * (110.0f * pScale);
        while (VictorySeq.slashSparkAccum >= 1.0f) {
            VictorySeq.slashSparkAccum -= 1.0f;
            float ang = VSeqRand01() * 6.28318f;
            float spd = 45.0f + VSeqRand01() * 110.0f;
            int sz = (VSeqRand01() < 0.5f) ? 4 : 2;
            Color c = (VSeqRand01() < 0.35f) ? WHITE : GetVictoryPaletteColor((int)(VSeqRand01() * 4.0f));
            SpawnVictoryParticle(false, hx, hy, cosf(ang) * spd, sinf(ang) * spd, 140.0f, 0.28f + VSeqRand01() * 0.22f, sz, c, 0.0f);
        }
    }

    if (VictorySeq.hasLine) {
        int burstPerCell = (GraphicsQuality <= 0) ? 2 : ((GraphicsQuality == 1) ? 7 : 14);
        for (int k = 0; k < 5; k++) {
            float triggerMs = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (!VictorySeq.cellBurstDone[k] && ms >= triggerMs) {
                VictorySeq.cellBurstDone[k] = true;
                float cx = BOARD_ORIGIN_X + VictorySeq.winCells[k][1] * CELL_SIZE + CELL_SIZE * 0.5f;
                float cy = BOARD_ORIGIN_Y + VictorySeq.winCells[k][0] * CELL_SIZE + CELL_SIZE * 0.5f;
                for (int p = 0; p < burstPerCell; p++) {
                    float ang = ((float)p / (float)burstPerCell) * 6.28318f + (VSeqRand01() - 0.5f) * 0.35f;
                    float spd = 65.0f + VSeqRand01() * 145.0f;
                    int sz = (p % 3 == 0) ? 4 : 2;
                    Color c = (p % 4 == 0) ? WHITE : GetVictoryPaletteColor(p + k);
                    SpawnVictoryParticle(false, cx, cy, cosf(ang) * spd, sinf(ang) * spd - 25.0f, 220.0f, 0.38f + VSeqRand01() * 0.32f, sz, c, 0.0f);
                }
            }
        }
    }

    if (ms >= VictorySeq.modalDelayMs) {
        if (!VictorySeq.fanfareSfxPlayed) {
            VictorySeq.fanfareSfxPlayed = true;
            if (VictorySeq.winner != 0) {
                PlayEndFanfareSfx(IsPvEDefeat());
                int burstN = (GraphicsQuality <= 0) ? 4 : ((GraphicsQuality == 1) ? 14 : 28);
                for (int i = 0; i < burstN; i++) SpawnModalAmbientParticle(true);
            }
        }
        if (VictorySeq.winner != 0) {
            VictorySeq.modalParticleAccum += dt * (18.0f * pScale);
            while (VictorySeq.modalParticleAccum >= 1.0f) {
                VictorySeq.modalParticleAccum -= 1.0f;
                SpawnModalAmbientParticle(false);
            }
        }
    }

    for (int i = 0; i < MAX_VICTORY_PARTICLES; i++) {
        PixelParticle* p = &VictoryParticles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0f) { p->active = false; continue; }
        p->vy += p->gravity * dt;
        p->flutterPhase += dt * 5.2f;
        p->x += (p->vx + sinf(p->flutterPhase) * p->flutterAmp) * dt;
        p->y += p->vy * dt;
    }
}

bool IsVictoryModalVisible() {
    return VictorySeq.active && (VictorySeq.elapsedMs >= VictorySeq.modalDelayMs);
}

Vector2 GetVictoryShakeOffset() {
    if (GraphicsQuality <= 0) return (Vector2){ 0.0f, 0.0f };
    return VictorySeq.active ? VictorySeq.shakeOffset : (Vector2){ 0.0f, 0.0f };
}

void DrawHighTierGameplayVignette() {
    if (GraphicsQuality < 2) return;
    static const int steps = 6;
    for (int s = 0; s < steps; s++) {
        int band = (steps - s) * 14;
        unsigned char a = 10;
        DrawRectangle(0, 0, band * 3, band / 2, (Color){ 4, 6, 14, a });
        DrawRectangle(SCREEN_W - band * 3, 0, band * 3, band / 2, (Color){ 4, 6, 14, a });
        DrawRectangle(0, SCREEN_H - band / 2, band * 3, band / 2, (Color){ 4, 6, 14, a });
        DrawRectangle(SCREEN_W - band * 3, SCREEN_H - band / 2, band * 3, band / 2, (Color){ 4, 6, 14, a });
        DrawRectangle(0, 0, band / 2, band * 2, (Color){ 4, 6, 14, a });
        DrawRectangle(SCREEN_W - band / 2, 0, band / 2, band * 2, (Color){ 4, 6, 14, a });
        DrawRectangle(0, SCREEN_H - band * 2, band / 2, band * 2, (Color){ 4, 6, 14, a });
        DrawRectangle(SCREEN_W - band / 2, SCREEN_H - band * 2, band / 2, band * 2, (Color){ 4, 6, 14, a });
    }
}

void DrawUrgencyBorderFx(float turnTimeLeft) {
    if (GraphicsQuality < 2 || !HighUrgencyFx || turnTimeLeft > 5.0f || turnTimeLeft <= 0.0f) return;
    float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 14.0f);
    unsigned char outerA = (unsigned char)(85 + (int)(105.0f * pulse));
    unsigned char innerA = (unsigned char)(35 + (int)(55.0f * pulse));
    Color cOuter = (Color){ 239, 68, 68, outerA };
    Color cInner = (Color){ 185, 28, 28, innerA };

    DrawRectangle(0, 0, SCREEN_W, 6, cOuter);
    DrawRectangle(0, SCREEN_H - 6, SCREEN_W, 6, cOuter);
    DrawRectangle(0, 6, 6, SCREEN_H - 12, cOuter);
    DrawRectangle(SCREEN_W - 6, 6, 6, SCREEN_H - 12, cOuter);

    DrawRectangle(6, 6, SCREEN_W - 12, 4, cInner);
    DrawRectangle(6, SCREEN_H - 10, SCREEN_W - 12, 4, cInner);
    DrawRectangle(6, 10, 4, SCREEN_H - 20, cInner);
    DrawRectangle(SCREEN_W - 10, 10, 4, SCREEN_H - 20, cInner);
}

static void DrawVictoryParticlesLayer(bool modalLayer) {
    for (int i = 0; i < MAX_VICTORY_PARTICLES; i++) {
        const PixelParticle* p = &VictoryParticles[i];
        if (!p->active || p->modalLayer != modalLayer) continue;
        float ratio = p->life / fmaxf(0.01f, p->maxLife);
        unsigned char a = (ratio > 0.5f) ? 255 : ((ratio > 0.22f) ? 185 : 105);
        Color c = { p->color.r, p->color.g, p->color.b, a };
        int px = ((int)roundf(p->x) / 2) * 2;
        int py = ((int)roundf(p->y) / 2) * 2;
        DrawRectangle(px, py, p->size, p->size, c);
    }
}

void DrawVictoryBoardParticles() {
    if (!VictorySeq.active) return;
    DrawVictoryParticlesLayer(false);
}

static void DrawPixelEnergySlash(float x1, float y1, float x2, float y2, float progress, float pulseSec, bool bossStyle) {
    const ThemeDef* th = CurTheme();
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float ux = dx / len;
    float uy = dy / len;

    float sx1 = x1 - ux * 12.0f;
    float sy1 = y1 - uy * 12.0f;
    float totalLen = len + 24.0f;

    float eased = (progress < 1.0f) ? (1.0f - (1.0f - progress) * (1.0f - progress)) : 1.0f;
    float curLen = totalLen * eased;
    float hx = sx1 + ux * curLen;
    float hy = sy1 + uy * curLen;

    Color outerCol = bossStyle ? (Color){ 168, 34, 212, 165 } : Fade(th->borderCol, 0.72f);
    Color midCol   = bossStyle ? (Color){ 244, 63, 94, 255 }  : th->titleCol;
    Color coreCol  = (Color){ 255, 255, 255, 255 };

    bool shimmerHigh = (progress < 1.0f) || (((int)(pulseSec * 10.0f) & 1) == 0);
    int stepPx = 4;
    int steps = (int)(curLen / (float)stepPx) + 1;

    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        DrawRectangle(gx - 6, gy - 6, 12, 12, outerCol);
    }
    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        DrawRectangle(gx - 4, gy - 4, 8, 8, midCol);
    }
    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        if (shimmerHigh || (s % 2 == 0)) {
            DrawRectangle(gx - 2, gy - 2, 4, 4, coreCol);
        }
    }

    if (progress < 1.0f) {
        int tx = (((int)roundf(hx)) / 2) * 2;
        int ty = (((int)roundf(hy)) / 2) * 2;
        DrawRectangle(tx - 16, ty - 2, 32, 4, midCol);
        DrawRectangle(tx - 2, ty - 16, 4, 32, midCol);
        DrawRectangle(tx - 10, ty - 2, 20, 4, WHITE);
        DrawRectangle(tx - 2, ty - 10, 4, 20, WHITE);
        DrawRectangle(tx - 4, ty - 4, 8, 8, WHITE);
    }
}

// ============================================================================
// Centered Board Rendering (Live Gameplay + Replay Viewer)
// ============================================================================
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]) {
    const ThemeDef* th = CurTheme();
    const ThemeDef* pth = CurPieceTheme();
    bool isXmasPieces = (pth->styleId == 99);
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };

    float boardAlpha = (BoardOpacityMode == 0) ? 0.80f : ((BoardOpacityMode == 1) ? 0.90f : 1.00f);
    if (GraphicsQuality > 0 && boardAlpha >= 0.99f) {
        DrawRectangleRounded((Rectangle){ boardBg.x + 3, boardBg.y + 4, boardBg.width, boardBg.height }, 0.02f, 8, (Color){ 0, 0, 0, 90 });
    }
    DrawRectangleRounded(boardBg, 0.02f, 8, Fade(th->boardBg, boardAlpha));
    DrawRectangleRoundedLinesEx(boardBg, 0.02f, 8, 2.5f, th->borderCol);

    if (PlacedFxElapsedMs < 1000.0f) {
        float dt = GetFrameTime();
        if (dt > 0.0f && dt < 0.1f) PlacedFxElapsedMs += dt * 1000.0f;
    }

    bool seqWinActive = (VictorySeq.active && VictorySeq.hasLine);
    bool pastHitStop = seqWinActive && (VictorySeq.elapsedMs >= HIT_STOP_MS);
    bool inImpactFlash = seqWinActive && (VictorySeq.elapsedMs <= IMPACT_FLASH_MS);
    bool bossStyle = IsPvEDefeat();

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float x = (float)(BOARD_ORIGIN_X + j * CELL_SIZE);
            float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
            Rectangle cell = { x, y, (float)CELL_SIZE, (float)CELL_SIZE };

            if (seqWinActive) {
                if (inImpactFlash && i == VictorySeq.fifthR && j == VictorySeq.fifthC) {
                    DrawRectangle((int)x, (int)y, CELL_SIZE, CELL_SIZE, (Color){ 255, 255, 255, 225 });
                }
            } else {
                if (i == LastMoveR && j == LastMoveC) {
                    DrawRectangleRec(cell, Fade(th->titleCol, 0.42f));
                }
                if (i == hoverR && j == hoverC && _A[i][j].c == 0) {
                    DrawRectangleRec(cell, Fade(th->borderCol, 0.28f));
                }
                if (i == cursorR && j == cursorC) {
                    DrawRectangleLinesEx((Rectangle){ x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4 }, 2.5f, pth->xCol);
                }
            }
        }
    }

    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, th->gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, th->gridCol);
    }

    if (!seqWinActive && GraphicsQuality >= 1 && hoverR >= 0 && hoverR < BOARD_SIZE &&
        hoverC >= 0 && hoverC < BOARD_SIZE && _A[hoverR][hoverC].c == 0 && !(GameMode == 2 && !_TURN)) {
        float gcx = BOARD_ORIGIN_X + hoverC * CELL_SIZE + CELL_SIZE * 0.5f;
        float gcy = BOARD_ORIGIN_Y + hoverR * CELL_SIZE + CELL_SIZE * 0.5f;
        bool ghostIsX = _TURN;
        float ghostSz = isXmasPieces ? (CELL_SIZE * 0.40f)
                      : (HasCustomPieceTex(ghostIsX) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));
        DrawPieceIconTint(ghostIsX, gcx, gcy, ghostSz, true, (Color){ 255, 255, 255, 90 });
    }

    if (pastHitStop) {
        DrawRectangle(BOARD_ORIGIN_X, BOARD_ORIGIN_Y, BOARD_PX, BOARD_PX, (Color){ 8, 12, 24, 96 });
        for (int k = 0; k < 5; k++) {
            int r = VictorySeq.winCells[k][0];
            int c = VictorySeq.winCells[k][1];
            int cx = BOARD_ORIGIN_X + c * CELL_SIZE;
            int cy = BOARD_ORIGIN_Y + r * CELL_SIZE;
            DrawRectangle(cx + 1, cy + 1, CELL_SIZE - 2, CELL_SIZE - 2, Fade(th->boardBg, boardAlpha));
            float pulseStart = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (VictorySeq.elapsedMs >= pulseStart) {
                Color hiBg = bossStyle ? (Color){ 190, 24, 93, 90 } : Fade(th->titleCol, 0.34f);
                Color hiEdge = bossStyle ? (Color){ 244, 63, 94, 245 } : th->titleCol;
                DrawRectangle(cx + 1, cy + 1, CELL_SIZE - 2, CELL_SIZE - 2, hiBg);
                DrawRectangleLinesEx((Rectangle){ (float)cx + 1, (float)cy + 1, CELL_SIZE - 2, CELL_SIZE - 2 }, 2.0f, hiEdge);
            }
        }
    }

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c == 0) continue;
            if (seqWinActive) {
                bool isWinCell = false;
                for (int k = 0; k < 5; k++) {
                    if (VictorySeq.winCells[k][0] == i && VictorySeq.winCells[k][1] == j) { isWinCell = true; break; }
                }
                if (isWinCell) continue;
            }
            float cx = BOARD_ORIGIN_X + j * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f;
            bool isXPiece = (_A[i][j].c == -1);
            float pieceSz = isXmasPieces ? (CELL_SIZE * 0.40f)
                          : (HasCustomPieceTex(isXPiece) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));

            float popScale = 1.0f;
            if (!seqWinActive && GraphicsQuality >= 1 && i == PlacedFxR && j == PlacedFxC && PlacedFxElapsedMs < 120.0f) {
                float u = PlacedFxElapsedMs / 120.0f;
                float eased = 1.0f - (1.0f - u) * (1.0f - u);
                popScale = 1.28f - 0.28f * eased;
            }
            Color pieceTint = pastHitStop ? (Color){ 104, 104, 118, 108 } : WHITE;
            DrawPieceIconTint(isXPiece, cx, cy, pieceSz * popScale, true, pieceTint);
        }
    }

    if (!seqWinActive && GraphicsQuality >= 2 && PlacedFxR >= 0 && PlacedFxR < BOARD_SIZE &&
        PlacedFxC >= 0 && PlacedFxC < BOARD_SIZE && PlacedFxElapsedMs < 240.0f) {
        float pcx = BOARD_ORIGIN_X + PlacedFxC * CELL_SIZE + CELL_SIZE * 0.5f;
        float pcy = BOARD_ORIGIN_Y + PlacedFxR * CELL_SIZE + CELL_SIZE * 0.5f;
        Color fxCol = PlacedFxIsX ? pth->xCol : pth->oCol;

        if (PlacedFxElapsedMs < 210.0f) {
            float u = PlacedFxElapsedMs / 210.0f;
            int half = ((int)roundf((CELL_SIZE * 0.42f) + (CELL_SIZE * 0.46f) * u) / 2) * 2;
            unsigned char swA = (u < 0.4f) ? 215 : ((u < 0.75f) ? 135 : 65);
            Color ringCol = { fxCol.r, fxCol.g, fxCol.b, swA };
            int rx = (int)roundf(pcx) - half;
            int ry = (int)roundf(pcy) - half;
            int rw = half * 2;
            DrawRectangle(rx, ry, rw, 2, ringCol);
            DrawRectangle(rx, ry + rw - 2, rw, 2, ringCol);
            DrawRectangle(rx, ry, 2, rw, ringCol);
            DrawRectangle(rx + rw - 2, ry, 2, rw, ringCol);
        }
        for (int k = 0; k < 6; k++) {
            float ang = (float)k * 1.047197f + 0.35f;
            float u = PlacedFxElapsedMs / 240.0f;
            float dist = 10.0f + 24.0f * (1.0f - (1.0f - u) * (1.0f - u));
            int sx = (((int)roundf(pcx + cosf(ang) * dist)) / 2) * 2;
            int sy = (((int)roundf(pcy + sinf(ang) * dist)) / 2) * 2;
            unsigned char da = (u < 0.5f) ? 225 : 110;
            Color dc = (k % 2 == 0) ? (Color){ fxCol.r, fxCol.g, fxCol.b, da } : (Color){ 254, 240, 138, da };
            DrawRectangle(sx, sy, (k % 2 == 0) ? 4 : 2, (k % 2 == 0) ? 4 : 2, dc);
        }
    }

    if (seqWinActive) {
        if (VictorySeq.elapsedMs >= SLASH_START_MS) {
            float x1 = BOARD_ORIGIN_X + VictorySeq.winCells[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
            float y1 = BOARD_ORIGIN_Y + VictorySeq.winCells[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
            float x2 = BOARD_ORIGIN_X + VictorySeq.winCells[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
            float y2 = BOARD_ORIGIN_Y + VictorySeq.winCells[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
            float slashT = (VictorySeq.elapsedMs - SLASH_START_MS) / SLASH_SWEEP_MS;
            if (slashT > 1.0f) slashT = 1.0f;
            DrawPixelEnergySlash(x1, y1, x2, y2, slashT, VictorySeq.elapsedMs * 0.001f, bossStyle);
        }

        for (int k = 0; k < 5; k++) {
            int r = VictorySeq.winCells[k][0];
            int c = VictorySeq.winCells[k][1];
            if (_A[r][c].c == 0) continue;
            float cx = BOARD_ORIGIN_X + c * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + r * CELL_SIZE + CELL_SIZE * 0.5f;
            bool isXPiece = (_A[r][c].c == -1);
            float baseSz = isXmasPieces ? (CELL_SIZE * 0.40f)
                         : (HasCustomPieceTex(isXPiece) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));

            float scale = 1.0f;
            float pulseStart = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (VictorySeq.elapsedMs >= pulseStart) {
                float localMs = VictorySeq.elapsedMs - pulseStart;
                if (localMs < DOMINO_PULSE_MS) {
                    float u = localMs / DOMINO_PULSE_MS;
                    if (u < 0.45f) scale = 1.0f + 0.22f * (u / 0.45f);
                    else scale = 1.22f - 0.22f * ((u - 0.45f) / 0.55f);
                } else {
                    scale = 1.0f + 0.04f * sinf((localMs - DOMINO_PULSE_MS) * 0.007f + k * 0.6f);
                }
            }
            DrawPieceIconTint(isXPiece, cx, cy, baseSz * scale, true, WHITE);
        }

        if (inImpactFlash && VictorySeq.fifthR >= 0 && VictorySeq.fifthR < BOARD_SIZE &&
            VictorySeq.fifthC >= 0 && VictorySeq.fifthC < BOARD_SIZE) {
            int ix = BOARD_ORIGIN_X + VictorySeq.fifthC * CELL_SIZE + CELL_SIZE / 2;
            int iy = BOARD_ORIGIN_Y + VictorySeq.fifthR * CELL_SIZE + CELL_SIZE / 2;
            DrawRectangle(ix - 16, iy - 16, 32, 32, (Color){ 255, 255, 255, 215 });
            DrawRectangle(ix - 24, iy - 2, 48, 4, WHITE);
            DrawRectangle(ix - 2, iy - 24, 4, 48, WHITE);
        }
    } else if (showWinLine) {
        float x1 = BOARD_ORIGIN_X + winCoords[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + winCoords[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + winCoords[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + winCoords[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        DrawPixelEnergySlash(x1, y1, x2, y2, 1.0f, (float)GetTime(), false);
    }
}

void DrawReplayBoardRaylib(const int board[BOARD_SIZE][BOARD_SIZE], int lastR, int lastC, bool showWinLine, const int winCoords[5][2]) {
    const ThemeDef* th = CurTheme();
    const ThemeDef* pth = CurPieceTheme();
    bool isXmasPieces = (pth->styleId == 99);
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };

    float boardAlpha = (BoardOpacityMode == 0) ? 0.80f : ((BoardOpacityMode == 1) ? 0.90f : 1.00f);
    DrawRectangleRounded(boardBg, 0.02f, 8, Fade(th->boardBg, boardAlpha));
    DrawRectangleRoundedLinesEx(boardBg, 0.02f, 8, 2.5f, th->borderCol);

    if (lastR >= 0 && lastR < BOARD_SIZE && lastC >= 0 && lastC < BOARD_SIZE) {
        Rectangle lastCell = { (float)(BOARD_ORIGIN_X + lastC * CELL_SIZE), (float)(BOARD_ORIGIN_Y + lastR * CELL_SIZE), (float)CELL_SIZE, (float)CELL_SIZE };
        DrawRectangleRec(lastCell, Fade(th->titleCol, 0.45f));
    }

    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, th->gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, th->gridCol);
    }

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (board[i][j] == 0) continue;
            float cx = BOARD_ORIGIN_X + j * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f;
            bool isXPiece = (board[i][j] == -1);
            float pieceSz = isXmasPieces ? (CELL_SIZE * 0.40f)
                          : (HasCustomPieceTex(isXPiece) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));
            DrawPieceIconTint(isXPiece, cx, cy, pieceSz, true, WHITE);
        }
    }

    if (showWinLine && winCoords != NULL) {
        float x1 = BOARD_ORIGIN_X + winCoords[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + winCoords[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + winCoords[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + winCoords[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        DrawPixelEnergySlash(x1, y1, x2, y2, 1.0f, (float)GetTime(), false);
    }
}

// ============================================================================
// Left / Right Player Side Card (Enlarged W/L, Steps, Streak — No Score/Win%)
// ============================================================================
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int wins, int losses, int steps, int streak, int targetStreak, bool isX, bool isActiveTurn, bool isBotSide, int botDifficulty) {
    const ThemeDef* th = CurTheme();
    const ThemeDef* pth = CurPieceTheme();
    Color accent = isX ? pth->xCol : pth->oCol;
    Color borderCol = isActiveTurn ? th->titleCol : th->borderCol;

    DrawCard(r, th->panelBg, borderCol, 0.06f);
    if (isActiveTurn) {
        float pulseAlpha = (GraphicsQuality >= 1) ? (0.72f + 0.28f * (0.5f + 0.5f * sinf((float)GetTime() * 5.2f))) : 1.0f;
        DrawRectangleRoundedLinesEx(r, 0.06f, 8, 3.5f, Fade(th->titleCol, pulseAlpha));
    }

    // Top name plaque
    Rectangle plaque = { r.x + 24, r.y - 18, r.width - 48, 38 };
    DrawRectangleRounded(plaque, 0.2f, 6, th->btnBg);
    DrawRectangleRoundedLinesEx(plaque, 0.2f, 6, 2.0f, th->borderCol);
    DrawTextCentered(name, plaque, 19, th->btnText);

    // Avatar Portrait Box
    Rectangle avBox = { r.x + 24, r.y + 32, r.width - 48, 178 };
    DrawRectangleRounded(avBox, 0.06f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(avBox, 0.06f, 6, 2.0f, th->borderCol);
    if (isBotSide) {
        float avRadius = HasCustomBotTex(botDifficulty) ? 82.0f : 68.0f;
        DrawBotAvatar(botDifficulty, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, avRadius, accent);
    } else {
        DrawAvatar(avatarId, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, 82.0f, accent);
    }
    DrawPortraitFrameGlint(avBox, isX ? 0.0f : 1.7f);

    // Piece icon + Turn badge
    bool hasCustomOrXmas = (pth->styleId == 99) || HasCustomPieceTex(isX);
    float badgeSz = hasCustomOrXmas ? 14.0f : 11.0f;
    DrawPieceIcon(isX, r.x + 48, r.y + 234, badgeSz, true);
    const char* turnLbl = isActiveTurn ? Tr("ĐẾN LƯỢT", "YOUR TURN") : Tr("CHỜ LƯỢT", "WAITING");
    DrawTextFit(turnLbl, r.x + 74, r.y + 225, r.width - 92, 18, isActiveTurn ? th->titleCol : (Color){ 203, 213, 225, 220 });

    // Enlarged 3-Row Individual Stats Box (W:../L:.., Steps, Streak ONLY)
    Rectangle statBox = { r.x + 16, r.y + 260, r.width - 32, r.height - 276 };
    DrawRectangleRounded(statBox, 0.08f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(statBox, 0.08f, 6, 1.5f, Fade(th->borderCol, 0.78f));

    char rowWL[64], rowSteps[64], rowStreak[64];
    sprintf(rowWL, "%s: %d / %s: %d", Tr("T", "W"), wins, Tr("B", "L"), losses);
    sprintf(rowSteps, "%s: %d", Tr("BƯỚC", "STEPS"), steps);
    if (targetStreak > 0) sprintf(rowStreak, "%s: %d / %d", Tr("CHUỖI", "STREAK"), streak, targetStreak);
    else sprintf(rowStreak, "%s: %d", Tr("CHUỖI", "STREAK"), streak);

    float padX = 12.0f;
    float padY = 12.0f;
    float gapY = 10.0f;
    float rowH = (statBox.height - padY * 2.0f - gapY * 2.0f) / 3.0f;
    if (rowH < 36.0f) rowH = 36.0f;

    const char* rows[3] = { rowWL, rowSteps, rowStreak };
    Color rowCols[3] = {
        (Color){ 248, 250, 252, 255 },
        (Color){ 147, 197, 253, 255 },
        (Color){ 253, 224, 71, 255 }
    };

    for (int k = 0; k < 3; k++) {
        Rectangle rowRec = { statBox.x + padX, statBox.y + padY + k * (rowH + gapY), statBox.width - padX * 2.0f, rowH };
        DrawRectangleRounded(rowRec, 0.16f, 6, (Color){ 10, 14, 24, 165 });
        DrawRectangleRoundedLinesEx(rowRec, 0.16f, 6, 1.2f, Fade(th->borderCol, 0.35f));
        DrawTextCentered(rows[k], rowRec, 23.0f, rowCols[k]);
    }
}

// ============================================================================
// 16-Bit Pixel-Art Victory / Defeat / Match-Over Modal
// ============================================================================
static void DrawTextPixelShadow(const char* text, float x, float y, float fontSize, Color color, Color shadowCol, int shX, int shY) {
    float ix = roundf(x);
    float iy = roundf(y);
    DrawTextU(text, ix + (float)shX, iy + (float)shY, fontSize, shadowCol);
    DrawTextU(text, ix, iy, fontSize, color);
}

static void DrawTextCenteredPixelShadow(const char* text, Rectangle rect, float fontSize, Color color, Color shadowCol, int shX, int shY) {
    float useSize = fontSize;
    float maxW = rect.width - 16.0f;
    float tw = MeasureTextU(text, useSize);
    if (maxW > 20.0f && tw > maxW) {
        useSize = fmaxf(12.0f, floorf(useSize * (maxW / tw)));
        tw = MeasureTextU(text, useSize);
    }
    float tx = roundf(rect.x + (rect.width - tw) * 0.5f);
    float ty = roundf(rect.y + (rect.height - useSize) * 0.5f);
    DrawTextPixelShadow(text, tx, ty, useSize, color, shadowCol, shX, shY);
}

static void DrawPixelStar(int cx, int cy, int px, Color fill, Color highlight, Color outline) {
    static const unsigned char starMap[7][7] = {
        {0,0,0,1,0,0,0},{0,0,1,2,1,0,0},{1,1,2,2,1,1,1},{0,1,2,1,1,1,0},
        {0,0,1,1,1,0,0},{0,1,1,0,1,1,0},{1,1,0,0,0,1,1}
    };
    int ox = cx - (7 * px) / 2;
    int oy = cy - (7 * px) / 2;
    for (int r = 0; r < 7; r++)
        for (int c = 0; c < 7; c++)
            if (starMap[r][c] != 0) DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
    for (int r = 0; r < 7; r++)
        for (int c = 0; c < 7; c++)
            if (starMap[r][c] != 0) DrawRectangle(ox + c * px, oy + r * px, px, px, (starMap[r][c] == 2) ? highlight : fill);
}

static void DrawPixelBossCrest(int cx, int cy, int px, Color fill, Color highlight, Color outline) {
    static const unsigned char crestMap[7][7] = {
        {0,0,0,1,0,0,0},{0,0,1,2,1,0,0},{0,1,2,2,1,1,0},{1,2,1,2,1,1,1},
        {0,1,1,1,1,1,0},{0,0,1,1,1,0,0},{0,0,0,1,0,0,0}
    };
    int ox = cx - (7 * px) / 2;
    int oy = cy - (7 * px) / 2;
    for (int r = 0; r < 7; r++)
        for (int c = 0; c < 7; c++)
            if (crestMap[r][c] != 0) DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
    for (int r = 0; r < 7; r++)
        for (int c = 0; c < 7; c++)
            if (crestMap[r][c] != 0) DrawRectangle(ox + c * px, oy + r * px, px, px, (crestMap[r][c] == 2) ? highlight : fill);
}

static void DrawChamferFill(int x, int y, int w, int h, int cut, Color col) {
    if (w <= cut * 2 || h <= cut * 2) return;
    DrawRectangle(x + cut, y, w - cut * 2, h, col);
    DrawRectangle(x, y + cut, w, h - cut * 2, col);
}

static void DrawPixelChamferFrame(int x, int y, int w, int h, int p,
                                  Color outline, Color outerLight, Color outerMid,
                                  Color innerDark, Color innerWarm,
                                  Color panelOuter, Color panelInner, Color rivetCol,
                                  bool drawShadow) {
    if (drawShadow) DrawChamferFill(x + p * 2, y + p * 2, w, h, p * 2, (Color){ 4, 6, 14, 215 });
    DrawChamferFill(x, y, w, h, p * 2, outline);
    DrawChamferFill(x + p, y + p, w - p * 2, h - p * 2, p * 2, outerMid);
    DrawRectangle(x + p * 3, y + p, w - p * 6, p, outerLight);
    DrawRectangle(x + p, y + p * 3, p, h - p * 6, outerLight);
    DrawRectangle(x + p * 2, y + p * 2, p, p, outerLight);
    DrawChamferFill(x + p * 2, y + p * 2, w - p * 4, h - p * 4, p, innerDark);
    DrawRectangle(x + p * 3, y + h - p * 3, w - p * 6, p, innerWarm);
    DrawRectangle(x + w - p * 3, y + p * 3, p, h - p * 6, innerWarm);
    DrawRectangle(x + p * 3, y + p * 3, w - p * 6, h - p * 6, panelOuter);
    DrawRectangle(x + p * 4, y + p * 4, w - p * 8, h - p * 8, panelInner);
    DrawRectangle(x + p * 4, y + p * 4, w - p * 8, 2, (Color){ 255, 255, 255, 22 });
    DrawRectangle(x + p * 4, y + h - p * 4 - 2, w - p * 8, 2, (Color){ 0, 0, 0, 80 });
    DrawRectangle(x + p * 3, y + p * 3, p, p, rivetCol);
    DrawRectangle(x + w - p * 4, y + p * 3, p, p, rivetCol);
    DrawRectangle(x + p * 3, y + h - p * 4, p, p, rivetCol);
    DrawRectangle(x + w - p * 4, y + h - p * 4, p, p, rivetCol);
}

static void DrawPixelRibbon(int cx, int y, int w, int h, const char* label,
                            bool isDefeat, bool isDraw,
                            Color ribMain, Color ribLight, Color ribDark,
                            Color borderCol, Color starCol, Color textCol) {
    int p = 4;
    int rx = cx - w / 2;
    int tailW = 36;
    int tailH = h - 8;
    int tailY = y + 10;
    Color outline = (Color){ 6, 10, 20, 255 };
    Color foldShadow = (Color){ (unsigned char)(ribDark.r / 2), (unsigned char)(ribDark.g / 2), (unsigned char)(ribDark.b / 2), 255 };

    int lx = rx - tailW + 8;
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = ((tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1) / p) * p;
        DrawRectangle(lx + notch - p, tailY + row - p, tailW - notch + p, p + p * 2, outline);
    }
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = ((tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1) / p) * p;
        Color stripCol = (row < p) ? borderCol : ribDark;
        if (row >= p && row < tailH - p) stripCol = (Color){ (unsigned char)((ribMain.r * 3) / 4), (unsigned char)((ribMain.g * 3) / 4), (unsigned char)((ribMain.b * 3) / 4), 255 };
        DrawRectangle(lx + notch, tailY + row, tailW - notch, p, stripCol);
    }
    DrawRectangle(rx, y + h, 14, 6, outline);
    DrawRectangle(rx + 4, y + h, 10, 4, foldShadow);

    int rtx = rx + w - 8;
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = ((tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1) / p) * p;
        DrawRectangle(rtx, tailY + row - p, tailW - notch + p, p + p * 2, outline);
    }
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = ((tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1) / p) * p;
        Color stripCol = (row < p) ? borderCol : ribDark;
        if (row >= p && row < tailH - p) stripCol = (Color){ (unsigned char)((ribMain.r * 3) / 4), (unsigned char)((ribMain.g * 3) / 4), (unsigned char)((ribMain.b * 3) / 4), 255 };
        DrawRectangle(rtx, tailY + row, tailW - notch, p, stripCol);
    }
    DrawRectangle(rx + w - 14, y + h, 14, 6, outline);
    DrawRectangle(rx + w - 14, y + h, 10, 4, foldShadow);

    DrawRectangle(rx + p, y + p, w, h, (Color){ 4, 6, 14, 190 });
    DrawChamferFill(rx - p, y - p, w + p * 2, h + p * 2, p, outline);
    DrawChamferFill(rx, y, w, h, p, borderCol);
    DrawRectangle(rx + p, y + p, w - p * 2, h - p * 2, ribMain);
    DrawRectangle(rx + p, y + p, w - p * 2, p, ribLight);
    DrawRectangle(rx + p, y + h - p * 2, w - p * 2, p, ribDark);

    float fontSize = 22.0f;
    float tw = MeasureTextU(label, fontSize);
    float maxTxtW = (float)(w - 84);
    if (tw > maxTxtW && maxTxtW > 40.0f) {
        fontSize = fmaxf(14.0f, floorf(fontSize * (maxTxtW / tw)));
        tw = MeasureTextU(label, fontSize);
    }
    float tx = roundf((float)cx - tw * 0.5f);
    float ty = roundf((float)y + ((float)h - fontSize) * 0.5f);
    DrawTextPixelShadow(label, tx, ty, fontSize, textCol, outline, 2, 2);

    int iconOffset = (int)(tw * 0.5f) + 22;
    if (iconOffset > w / 2 - 22) iconOffset = w / 2 - 22;
    int iconY = y + h / 2;
    if (isDefeat || isDraw) {
        DrawPixelBossCrest(cx - iconOffset, iconY, 2, starCol, WHITE, outline);
        DrawPixelBossCrest(cx + iconOffset, iconY, 2, starCol, WHITE, outline);
    } else {
        DrawPixelStar(cx - iconOffset, iconY, 2, starCol, (Color){ 255, 253, 224, 255 }, outline);
        DrawPixelStar(cx + iconOffset, iconY, 2, starCol, (Color){ 255, 253, 224, 255 }, outline);
    }
}

static void DrawPixelSunburst(int cx, int cy, float innerR, float outerR, float angleRad, Color rayA, Color rayB, Color sparkCol) {
    const int rayCount = 12;
    for (int i = 0; i < rayCount; i++) {
        float a = angleRad + (float)i * (6.283185f / (float)rayCount);
        float ca = cosf(a), sa = sinf(a);
        bool longRay = (i % 2 == 0);
        float rMax = longRay ? outerR : (outerR - 14.0f);
        Color baseCol = longRay ? rayA : rayB;
        for (float r = innerR; r <= rMax; r += 4.0f) {
            float u = (r - innerR) / fmaxf(1.0f, rMax - innerR);
            int blk = (u < 0.45f) ? 6 : 4;
            unsigned char alpha = (u < 0.50f) ? baseCol.a : ((u < 0.80f) ? (unsigned char)(baseCol.a * 2 / 3) : (unsigned char)(baseCol.a / 3));
            Color c = { baseCol.r, baseCol.g, baseCol.b, alpha };
            int px = (((int)roundf((float)cx + ca * r)) / 4) * 4;
            int py = (((int)roundf((float)cy + sa * r)) / 4) * 4;
            DrawRectangle(px - blk / 2, py - blk / 2, blk, blk, c);
        }
    }
    for (int k = 0; k < 4; k++) {
        float a = -angleRad * 1.4f + (float)k * 1.570796f + 0.4f;
        float dist = outerR - 8.0f + ((k % 2 == 0) ? 4.0f : -6.0f);
        int sx = (((int)roundf((float)cx + cosf(a) * dist)) / 4) * 4;
        int sy = (((int)roundf((float)cy + sinf(a) * dist)) / 4) * 4;
        DrawRectangle(sx - 2, sy - 6, 4, 12, sparkCol);
        DrawRectangle(sx - 6, sy - 2, 12, 4, sparkCol);
        DrawRectangle(sx - 2, sy - 2, 4, 4, WHITE);
    }
}

static void DrawPixelStreakSlot(int cx, int cy, bool lit, bool isDefeat, float pulseSec) {
    Color outline = (Color){ 6, 10, 20, 255 };
    int r = 12;
    DrawChamferFill(cx - r, cy - r, r * 2, r * 2, 4, outline);
    if (lit) {
        bool pulseBright = (((int)(pulseSec * 5.0f) & 1) == 0);
        Color rimCol  = isDefeat ? (Color){ 159, 18, 57, 255 }  : (Color){ 202, 118, 8, 255 };
        Color bodyCol = isDefeat ? (Color){ 244, 63, 94, 255 }  : (Color){ 250, 204, 21, 255 };
        Color coreCol = isDefeat ? (Color){ 253, 164, 175, 255 } : (pulseBright ? (Color){ 255, 252, 220, 255 } : (Color){ 254, 240, 138, 255 });
        DrawChamferFill(cx - r + 2, cy - r + 2, r * 2 - 4, r * 2 - 4, 3, rimCol);
        DrawChamferFill(cx - r + 4, cy - r + 4, r * 2 - 8, r * 2 - 8, 2, bodyCol);
        DrawRectangle(cx - 2, cy - 6, 4, 12, coreCol);
        DrawRectangle(cx - 6, cy - 2, 12, 4, coreCol);
        DrawRectangle(cx - 4, cy - 4, 4, 4, WHITE);
    } else {
        DrawChamferFill(cx - r + 2, cy - r + 2, r * 2 - 4, r * 2 - 4, 3, (Color){ 36, 49, 76, 255 });
        DrawChamferFill(cx - r + 4, cy - r + 4, r * 2 - 8, r * 2 - 8, 2, (Color){ 16, 24, 42, 255 });
        DrawRectangle(cx - 2, cy - 2, 4, 4, (Color){ 38, 52, 82, 255 });
    }
}

static bool DrawPixel3DButton(Rectangle r, const char* label, bool isPrimary, bool isDefeat, bool allowClick, int btnId) {
    Vector2 mp = GetVirtualMouse();
    bool hovered = CheckCollisionPointRec(mp, r);
    if (allowClick && hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        VictorySeq.pressedModalBtn = btnId;
    }
    bool isThisPressed = (VictorySeq.pressedModalBtn == btnId);
    bool pressed = allowClick && hovered && isThisPressed && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = false;
    if (isThisPressed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        VictorySeq.pressedModalBtn = 0;
        if (allowClick && hovered) clicked = true;
    } else if (isThisPressed && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        VictorySeq.pressedModalBtn = 0;
    }

    int bx = (int)roundf(r.x), by = (int)roundf(r.y), bw = (int)roundf(r.width), bh = (int)roundf(r.height);
    int bevelFull = 5;
    int pressShift = pressed ? 3 : 0;
    int bevelH = bevelFull - pressShift;
    int faceH = bh - bevelFull;
    int fy = by + pressShift;

    Color outline = (Color){ 6, 10, 20, 255 };
    Color faceCol, topHi, borderTrim, bevelCol, textCol, textShadow;
    if (isPrimary) {
        if (isDefeat) {
            faceCol    = hovered ? (Color){ 239, 68, 68, 255 }  : (Color){ 220, 38, 38, 255 };
            topHi      = hovered ? (Color){ 254, 226, 226, 255 } : (Color){ 252, 165, 165, 255 };
            borderTrim = hovered ? (Color){ 254, 240, 138, 255 } : (Color){ 249, 115, 22, 255 };
            bevelCol   = (Color){ 127, 29, 29, 255 };
            textCol    = (Color){ 255, 252, 240, 255 };
            textShadow = (Color){ 69, 10, 10, 255 };
        } else {
            faceCol    = hovered ? (Color){ 251, 146, 60, 255 } : (Color){ 234, 106, 18, 255 };
            topHi      = hovered ? (Color){ 254, 243, 199, 255 } : (Color){ 253, 214, 146, 255 };
            borderTrim = hovered ? (Color){ 254, 240, 138, 255 } : (Color){ 251, 191, 36, 255 };
            bevelCol   = (Color){ 154, 52, 18, 255 };
            textCol    = (Color){ 255, 253, 245, 255 };
            textShadow = (Color){ 67, 20, 7, 255 };
        }
    } else {
        faceCol    = hovered ? (Color){ 32, 50, 96, 255 }   : (Color){ 20, 32, 62, 255 };
        topHi      = hovered ? (Color){ 96, 130, 204, 255 } : (Color){ 54, 78, 134, 255 };
        borderTrim = hovered ? (Color){ 253, 224, 71, 255 } : (Color){ 245, 158, 11, 255 };
        bevelCol   = (Color){ 10, 16, 36, 255 };
        textCol    = hovered ? (Color){ 254, 240, 138, 255 } : (Color){ 241, 245, 249, 255 };
        textShadow = (Color){ 6, 10, 20, 255 };
    }

    DrawChamferFill(bx + 3, by + 4, bw, bh, 4, (Color){ 4, 6, 14, 185 });
    DrawChamferFill(bx - 2, fy - 2, bw + 4, faceH + bevelH + 4, 4, outline);
    if (bevelH > 0) {
        DrawRectangle(bx + 2, fy + faceH - 2, bw - 4, bevelH + 2, bevelCol);
        if (!isPrimary) DrawRectangle(bx + 2, fy + faceH + bevelH - 2, bw - 4, 2, (Color){ 146, 82, 12, 255 });
    }
    DrawChamferFill(bx, fy, bw, faceH, 3, borderTrim);
    DrawRectangle(bx + 3, fy + 3, bw - 6, faceH - 6, faceCol);
    DrawRectangle(bx + 4, fy + 3, bw - 8, 3, topHi);
    DrawRectangle(bx + 4, fy + faceH - 5, bw - 8, 2, (Color){ 0, 0, 0, 55 });
    if (hovered) DrawRectangle(bx + 4, fy + 4, 4, 4, WHITE);

    DrawTextCenteredPixelShadow(label, (Rectangle){ (float)(bx + 6), (float)(fy + 3), (float)(bw - 12), (float)(faceH - 6) }, 19.0f, textCol, textShadow, 2, 2);
    if (clicked) PlayUiClickSfx();
    return clicked;
}

int DrawVictoryModal() {
    if (!IsVictoryModalVisible()) return 0;

    float modalElapsedMs = VictorySeq.elapsedMs - VictorySeq.modalDelayMs;
    if (modalElapsedMs < 0.0f) modalElapsedMs = 0.0f;
    float modalSec = modalElapsedMs * 0.001f;

    int winner = VictorySeq.winner;
    bool isDraw = (winner == 0);
    bool isDefeat = IsPvEDefeat();
    bool matchOver = VictorySeq.matchOver;

    float bgFade = fminf(1.0f, modalElapsedMs / 180.0f);
    Color backdrop = isDefeat ? (Color){ 14, 4, 16, (unsigned char)(195.0f * bgFade) }
                              : (Color){ 4, 8, 18, (unsigned char)(185.0f * bgFade) };
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, backdrop);

    float scale = 1.0f;
    if (modalElapsedMs < MODAL_POPIN_MS) {
        float u = modalElapsedMs / MODAL_POPIN_MS;
        if (u < 0.65f) {
            float k = u / 0.65f;
            float ease = 1.0f - (1.0f - k) * (1.0f - k);
            scale = 0.80f + 0.25f * ease;
        } else {
            float k = (u - 0.65f) / 0.35f;
            scale = 1.05f - 0.05f * k;
        }
    }

    int mw = 584, mh = 456;
    int mx = (SCREEN_W - mw) / 2;
    int my = (SCREEN_H - mh) / 2 + 12;
    int mcx = mx + mw / 2;
    int mcy = my + mh / 2;

    Camera2D popCam = {0};
    popCam.target = (Vector2){ (float)mcx, (float)mcy };
    popCam.offset = (Vector2){ (float)mcx, (float)mcy };
    popCam.rotation = 0.0f;
    popCam.zoom = scale;
    BeginMode2D(popCam);

    Color outline    = (Color){ 6, 10, 20, 255 };
    Color outerLight = isDefeat ? (Color){ 251, 113, 133, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 254, 240, 138, 255 });
    Color outerMid   = isDefeat ? (Color){ 225, 29, 72, 255 }   : (isDraw ? (Color){ 148, 163, 184, 255 } : (Color){ 245, 184, 26, 255 });
    Color innerDark  = isDefeat ? (Color){ 109, 20, 74, 255 }   : (isDraw ? (Color){ 51, 65, 85, 255 }    : (Color){ 133, 77, 14, 255 });
    Color innerWarm  = isDefeat ? (Color){ 168, 34, 142, 255 }  : (isDraw ? (Color){ 100, 116, 139, 255 } : (Color){ 180, 106, 18, 255 });
    Color panelOuter = isDefeat ? (Color){ 28, 12, 34, 255 }    : (Color){ 17, 26, 48, 255 };
    Color panelInner = isDefeat ? (Color){ 20, 9, 28, 255 }     : (Color){ 13, 21, 40, 255 };
    Color rivetCol   = isDefeat ? (Color){ 232, 121, 249, 255 } : (isDraw ? (Color){ 241, 245, 249, 255 } : (Color){ 255, 251, 204, 255 });

    DrawPixelChamferFrame(mx, my, mw, mh, 4, outline, outerLight, outerMid, innerDark, innerWarm, panelOuter, panelInner, rivetCol, true);
    DrawPortraitFrameGlint((Rectangle){ (float)mx, (float)my, (float)mw, (float)mh }, 1.1f);

    int avCx = mcx, avCy = my + 100;
    if (!isDraw) {
        Color rayA = isDefeat ? (Color){ 225, 29, 72, 120 }  : (Color){ 250, 204, 21, 115 };
        Color rayB = isDefeat ? (Color){ 168, 85, 247, 95 }  : (Color){ 249, 115, 22, 90 };
        Color spk  = isDefeat ? (Color){ 244, 114, 182, 220 } : (Color){ 254, 240, 138, 225 };
        DrawPixelSunburst(avCx, avCy, 44.0f, 88.0f, modalSec * 0.65f, rayA, rayB, spk);
    }

    if (!isDraw) {
        int pfSize = 116;
        int pfX = avCx - pfSize / 2;
        int pfY = avCy - pfSize / 2;
        DrawChamferFill(pfX + 4, pfY + 4, pfSize, pfSize, 6, (Color){ 4, 6, 14, 190 });
        DrawChamferFill(pfX, pfY, pfSize, pfSize, 6, outline);
        DrawRectangle(pfX + 10, pfY + 10, pfSize - 20, pfSize - 20, (Color){ 10, 15, 30, 255 });

        Color avAccent = outerMid;
        if (winner == 1 && GameMode == 2) DrawBotAvatar(BotMode, (float)avCx, (float)avCy, 48.0f, avAccent);
        else if (winner == -1) DrawAvatar(Player1_avatar, (float)avCx, (float)avCy, 48.0f, avAccent);
        else DrawAvatar(Player2_avatar, (float)avCx, (float)avCy, 48.0f, avAccent);

        int b = 4;
        DrawRectangle(pfX + b, pfY, pfSize - b * 2, b, outline);
        DrawRectangle(pfX + b, pfY + pfSize - b, pfSize - b * 2, b, outline);
        DrawRectangle(pfX, pfY + b, b, pfSize - b * 2, outline);
        DrawRectangle(pfX + pfSize - b, pfY + b, b, pfSize - b * 2, outline);
        DrawRectangle(pfX + b, pfY + b, pfSize - b * 2, b, outerLight);
        DrawRectangle(pfX + b, pfY + b, b, pfSize - b * 2, outerLight);
        DrawRectangle(pfX + b, pfY + pfSize - b * 2, pfSize - b * 2, b, outerMid);
        DrawRectangle(pfX + pfSize - b * 2, pfY + b, b, pfSize - b * 2, outerMid);
        DrawRectangle(pfX + b * 2, pfY + b * 2, pfSize - b * 4, b, innerDark);
        DrawRectangle(pfX + b * 2, pfY + b * 2, b, pfSize - b * 4, innerDark);
        DrawRectangle(pfX + b * 2, pfY + pfSize - b * 3, pfSize - b * 4, b, innerWarm);
        DrawRectangle(pfX + pfSize - b * 3, pfY + b * 2, b, pfSize - b * 4, innerWarm);
        DrawRectangle(pfX + b, pfY + b, b, b, WHITE);
        DrawRectangle(pfX + pfSize - b * 2, pfY + b, b, b, rivetCol);
        DrawRectangle(pfX + b, pfY + pfSize - b * 2, b, b, rivetCol);
        DrawRectangle(pfX + pfSize - b * 2, pfY + pfSize - b * 2, b, b, rivetCol);
        DrawPortraitFrameGlint((Rectangle){ (float)pfX, (float)pfY, (float)pfSize, (float)pfSize }, 0.6f);
    } else {
        int pSize = 84;
        int leftCx = avCx - 76, rightCx = avCx + 76, py = avCy - pSize / 2;
        DrawChamferFill(leftCx - pSize / 2, py, pSize, pSize, 4, outline);
        DrawRectangle(leftCx - pSize / 2 + 4, py + 4, pSize - 8, pSize - 8, outerMid);
        DrawAvatar(Player1_avatar, (float)leftCx, (float)avCy, 34.0f, outerLight);
        DrawRectangleLinesEx((Rectangle){ (float)(leftCx - 36), (float)(avCy - 36), 72, 72 }, 3.0f, outerLight);

        DrawChamferFill(rightCx - pSize / 2, py, pSize, pSize, 4, outline);
        DrawRectangle(rightCx - pSize / 2 + 4, py + 4, pSize - 8, pSize - 8, outerMid);
        if (GameMode == 2) DrawBotAvatar(BotMode, (float)rightCx, (float)avCy, 34.0f, outerLight);
        else DrawAvatar(Player2_avatar, (float)rightCx, (float)avCy, 34.0f, outerLight);
        DrawRectangleLinesEx((Rectangle){ (float)(rightCx - 36), (float)(avCy - 36), 72, 72 }, 3.0f, outerLight);
        DrawTextCenteredPixelShadow("VS", (Rectangle){ (float)(avCx - 30), (float)(avCy - 14), 60, 28 }, 22.0f, outerLight, outline, 2, 2);
    }

    const char* ribbonTxt = isDraw ? Tr("HÒA NHAU!", "DRAW!")
                          : (matchOver
                              ? (isDefeat ? Tr("THUA CHUNG CUỘC!", "MATCH DEFEAT!") : Tr("VÔ ĐỊCH CHUNG CUỘC!", "MATCH CHAMPION!"))
                              : (isDefeat ? Tr("THẤT BẠI!", "DEFEAT!") : Tr("CHIẾN THẮNG!", "VICTORY!")));
    Color ribMain  = isDefeat ? (Color){ 159, 18, 57, 255 }  : (isDraw ? (Color){ 51, 65, 85, 255 }    : (Color){ 185, 28, 28, 255 });
    Color ribLight = isDefeat ? (Color){ 244, 63, 94, 255 }  : (isDraw ? (Color){ 148, 163, 184, 255 } : (Color){ 239, 68, 68, 255 });
    Color ribDark  = isDefeat ? (Color){ 88, 12, 42, 255 }   : (isDraw ? (Color){ 30, 41, 59, 255 }    : (Color){ 127, 29, 29, 255 });
    Color ribStar  = isDefeat ? (Color){ 232, 121, 249, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 250, 204, 21, 255 });
    Color ribText  = isDefeat ? (Color){ 255, 228, 230, 255 } : (Color){ 255, 250, 220, 255 };
    DrawPixelRibbon(mcx, my - 26, 360, 48, ribbonTxt, isDefeat, isDraw, ribMain, ribLight, ribDark, outerMid, ribStar, ribText);

    char winTitle[128];
    if (winner == -1) {
        snprintf(winTitle, sizeof(winTitle), "%s %s", Player1_name, Tr("THẮNG!!", "WINS!!"));
    } else if (winner == 1) {
        const char* p2Disp = (GameMode == 2) ? GetBotFormName(BotMode) : Player2_name;
        snprintf(winTitle, sizeof(winTitle), "%s %s", p2Disp, Tr("THẮNG!!", "WINS!!"));
    } else {
        snprintf(winTitle, sizeof(winTitle), "%s", Tr("HAI BÊN HÒA NHAU!", "IT'S A DRAW!"));
    }
    Color titleCol = isDefeat ? (Color){ 253, 164, 175, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 250, 204, 21, 255 });
    DrawTextCenteredPixelShadow(winTitle, (Rectangle){ (float)(mx + 28), (float)(my + 168), (float)(mw - 56), 40 }, 28.0f, titleCol, outline, 3, 3);

    if (matchOver) {
        char champ[128];
        if (isDefeat) {
            snprintf(champ, sizeof(champ), Tr("MÁY ĐẠT CHUỖI %d/%d — TRẬN ĐẤU KẾT THÚC!", "BOT REACHED %d/%d STREAK — MATCH OVER!"), BestOfMode, BestOfMode);
        } else {
            snprintf(champ, sizeof(champ), Tr("ĐẠT CHUỖI %d/%d — TRẬN ĐẤU KẾT THÚC!", "REACHED %d/%d STREAK — MATCH OVER!"), BestOfMode, BestOfMode);
        }
        Color champCol = isDefeat ? (Color){ 232, 121, 249, 255 } : (Color){ 134, 239, 172, 255 };
        DrawTextCenteredPixelShadow(champ, (Rectangle){ (float)(mx + 20), (float)(my + 206), (float)(mw - 40), 26 }, 16.0f, champCol, outline, 2, 2);
    }

    int sbX = mx + 44, sbY = my + 236, sbW = mw - 88, sbH = 112;
    Color sbBg = isDefeat ? (Color){ 14, 7, 22, 255 } : (Color){ 9, 15, 30, 255 };
    DrawRectangle(sbX - 2, sbY - 2, sbW + 4, sbH + 4, outline);
    DrawRectangle(sbX, sbY, sbW, sbH, innerDark);
    DrawRectangle(sbX + 2, sbY + 2, sbW - 4, sbH - 4, sbBg);
    DrawRectangle(sbX + 2, sbY + 2, sbW - 4, 2, (Color){ 0, 0, 0, 120 });

    char scoreLine[96];
    snprintf(scoreLine, sizeof(scoreLine), "%s: %d - %d", Tr("Tỉ số", "Score"), Score1, Score2);
    DrawTextCenteredPixelShadow(scoreLine, (Rectangle){ (float)sbX, (float)(sbY + 12), (float)sbW, 34 }, 22.0f, (Color){ 248, 250, 252, 255 }, outline, 2, 2);

    DrawRectangle(sbX + 28, sbY + 52, sbW - 56, 2, innerDark);
    DrawRectangle(sbX + 28, sbY + 54, sbW - 56, 2, (Color){ 0, 0, 0, 110 });

    int activeStreak = (winner == -1) ? Streak1 : ((winner == 1) ? Streak2 : 0);
    int rowCenterY = sbY + 83;
    if (BestOfMode > 0) {
        char streakLbl[64];
        snprintf(streakLbl, sizeof(streakLbl), "%s: %d / %d", Tr("Chuỗi", "Streak"), activeStreak, BestOfMode);
        float lblFont = 19.0f;
        float lblW = MeasureTextU(streakLbl, lblFont);
        int slotCount = (BestOfMode <= 7) ? BestOfMode : 7;
        int slotSize = 24, slotGap = 10;
        int slotsTotalW = slotCount * slotSize + (slotCount - 1) * slotGap;
        int combinedW = (int)roundf(lblW) + 20 + slotsTotalW;
        int startX = mcx - combinedW / 2;

        Color streakTxtCol = isDefeat ? (Color){ 251, 113, 133, 255 } : (Color){ 253, 224, 71, 255 };
        DrawTextPixelShadow(streakLbl, (float)startX, (float)(rowCenterY - 10), lblFont, streakTxtCol, outline, 2, 2);

        int slotStartX = startX + (int)roundf(lblW) + 20 + slotSize / 2;
        int litCount = activeStreak;
        if (BestOfMode > 7 && activeStreak > 0) litCount = (activeStreak * slotCount + BestOfMode - 1) / BestOfMode;
        if (litCount > slotCount) litCount = slotCount;
        for (int k = 0; k < slotCount; k++) {
            DrawPixelStreakSlot(slotStartX + k * (slotSize + slotGap), rowCenterY, (k < litCount), isDefeat, modalSec + k * 0.25f);
        }
    } else {
        char streakLbl[64];
        snprintf(streakLbl, sizeof(streakLbl), "%s: %d", Tr("Chuỗi", "Streak"), activeStreak);
        float lblFont = 19.0f;
        float lblW = MeasureTextU(streakLbl, lblFont);
        int pipCount = (activeStreak > 5) ? 5 : activeStreak;
        int pipSize = 24, pipGap = 8;
        int pipsTotalW = (pipCount > 0) ? (pipCount * pipSize + (pipCount - 1) * pipGap) : 0;
        int combinedW = (int)roundf(lblW) + ((pipCount > 0) ? (18 + pipsTotalW) : 0);
        int startX = mcx - combinedW / 2;

        Color streakTxtCol = isDefeat ? (Color){ 251, 113, 133, 255 } : (Color){ 253, 224, 71, 255 };
        DrawTextPixelShadow(streakLbl, (float)startX, (float)(rowCenterY - 10), lblFont, streakTxtCol, outline, 2, 2);

        int pipStartX = startX + (int)roundf(lblW) + 18 + pipSize / 2;
        for (int k = 0; k < pipCount; k++) {
            DrawPixelStreakSlot(pipStartX + k * (pipSize + pipGap), rowCenterY, true, isDefeat, modalSec + k * 0.25f);
        }
    }

    bool allowClick = (modalElapsedMs >= 200.0f);
    int action = 0;
    if (matchOver) {
        // Match ended (target win streak reached): NO Match Replay here; show New Setup & Main Menu
        Rectangle setupBtn = { (float)(mx + 44),  (float)(my + 372), 236.0f, 58.0f };
        Rectangle menuBtn  = { (float)(mx + 304), (float)(my + 372), 236.0f, 58.0f };

        if (DrawPixel3DButton(setupBtn, Tr("Đổi Thiết Lập", "New Setup"), true, isDefeat, allowClick, 3)) action = 3;
        if (DrawPixel3DButton(menuBtn, Tr("Menu Chính", "Main Menu"), false, isDefeat, allowClick, 2)) action = 2;
        if (action == 0 && modalElapsedMs >= 280.0f && IsKeyPressed(KEY_ESCAPE)) action = 2;
    } else {
        // Normal round end: show Next Round, Match Replay (every round), and Main Menu
        Rectangle nextBtn   = { (float)(mx + 24),  (float)(my + 372), 168.0f, 58.0f };
        Rectangle replayBtn = { (float)(mx + 208), (float)(my + 372), 168.0f, 58.0f };
        Rectangle menuBtn   = { (float)(mx + 392), (float)(my + 372), 168.0f, 58.0f };

        if (DrawPixel3DButton(nextBtn, Tr("Ván Tiếp Theo", "Next Round"), true, isDefeat, allowClick, 1)) action = 1;
        if (DrawPixel3DButton(replayBtn, Tr("Xem Lại", "Match Replay"), false, isDefeat, allowClick, 4)) action = 4;
        if (DrawPixel3DButton(menuBtn, Tr("Menu Chính", "Main Menu"), false, isDefeat, allowClick, 2)) action = 2;
        if (action == 0 && modalElapsedMs >= 280.0f) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) action = 1;
            else if (IsKeyPressed(KEY_ESCAPE)) action = 2;
        }
    }

    EndMode2D();
    DrawVictoryParticlesLayer(true);
    return action;
}
