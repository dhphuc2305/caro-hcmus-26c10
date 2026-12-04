#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <math.h>
#include "raylib.h"

#define BOARD_SIZE 15
#define LEFT 3
#define TOP 1
#define OPTION_HIGH 2
#define OPTION_WIDTH 20
#define MAX_SAVES 20

#define SCREEN_W 1280
#define SCREEN_H 760
#define CELL_SIZE 38
#define BOARD_PX (BOARD_SIZE * CELL_SIZE)
#define BOARD_ORIGIN_X ((SCREEN_W - BOARD_PX) / 2)
#define BOARD_ORIGIN_Y 126

typedef struct _POINT { int x, y, c; } _POINT;
extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int _X, _Y;
extern int Score1, Score2, Step1, Step2;
extern int GameMode, BotMode, BestOfMode;
extern int Streak1, Streak2, MatchDraws;
extern int Player1_avatar, Player2_avatar;
extern int MatchPlaytimeSec;
extern int LastMoveR, LastMoveC;
extern char Player1_name[50];
extern char Player2_name[50];
extern int Language;
extern bool MusicEnabled;
extern float MusicVolume;
extern int SelectedMusicIndex;
extern int SelectedFontIndex;

bool Existence(const char* filename);
void SaveSettings();

// ============================================================================
// Localization
// ============================================================================
const char* Tr(const char* vi, const char* en) {
    return (Language == 0) ? vi : en;
}

// ============================================================================
// Dynamic Font Management (ONLY fonts in fonts/ directory + default fallback)
// ============================================================================
#define MAX_FONTS 32
char FontPaths[MAX_FONTS][260];
char FontNames[MAX_FONTS][64];
int FontCount = 0;
Font ActiveFont = {0};
bool HasCustomFont = false;

static void ExtractFileNameOnly(const char* path, char* out, int maxLen) {
    const char* slash1 = strrchr(path, '/');
    const char* slash2 = strrchr(path, '\\');
    const char* base = path;
    if (slash1 && slash1 + 1 > base) base = slash1 + 1;
    if (slash2 && slash2 + 1 > base) base = slash2 + 1;
    strncpy(out, base, maxLen - 1);
    out[maxLen - 1] = '\0';
}

static bool HasExtIgnoreCase(const char* path, const char* ext) {
    size_t plen = strlen(path), elen = strlen(ext);
    if (plen < elen) return false;
    const char* tail = path + (plen - elen);
    for (size_t i = 0; i < elen; i++) {
        if (tolower((unsigned char)tail[i]) != tolower((unsigned char)ext[i])) return false;
    }
    return true;
}

static void AddFontCandidate(const char* path) {
    if (FontCount >= MAX_FONTS) return;
    if (!FileExists(path)) return;
    for (int i = 0; i < FontCount; i++) {
        if (strcmp(FontPaths[i], path) == 0) return;
    }
    strncpy(FontPaths[FontCount], path, 259);
    FontPaths[FontCount][259] = '\0';
    ExtractFileNameOnly(path, FontNames[FontCount], 64);
    FontCount++;
}

void ScanFonts() {
    FontCount = 0;
    if (DirectoryExists("fonts")) {
        FilePathList allFiles = LoadDirectoryFiles("fonts");
        for (unsigned int i = 0; i < allFiles.count; i++) {
            if (HasExtIgnoreCase(allFiles.paths[i], ".ttf") || HasExtIgnoreCase(allFiles.paths[i], ".otf")) {
                AddFontCandidate(allFiles.paths[i]);
            }
        }
        UnloadDirectoryFiles(allFiles);
    }

    if (FontCount == 0) {
        strcpy(FontPaths[0], "");
        strcpy(FontNames[0], "Raylib Default");
        FontCount = 1;
    }
    if (SelectedFontIndex < 0 || SelectedFontIndex >= FontCount) SelectedFontIndex = 0;
}

void LoadSelectedFont() {
    if (HasCustomFont) {
        UnloadFont(ActiveFont);
        HasCustomFont = false;
    }
    if (SelectedFontIndex < 0 || SelectedFontIndex >= FontCount) SelectedFontIndex = 0;

    if (strlen(FontPaths[SelectedFontIndex]) > 0 && FileExists(FontPaths[SelectedFontIndex])) {
        ActiveFont = LoadFontEx(FontPaths[SelectedFontIndex], 36, NULL, 95);
        SetTextureFilter(ActiveFont.texture, TEXTURE_FILTER_POINT);
        HasCustomFont = true;
    } else {
        ActiveFont = GetFontDefault();
        HasCustomFont = false;
    }
}

void DrawTextU(const char* text, float x, float y, float fontSize, Color color) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float spacing = HasCustomFont ? 1.0f : 1.0f;
    DrawTextEx(f, text, (Vector2){ x, y }, fontSize, spacing, color);
}

float MeasureTextU(const char* text, float fontSize) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float spacing = HasCustomFont ? 1.0f : 1.0f;
    return MeasureTextEx(f, text, fontSize, spacing).x;
}

void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color) {
    float tw = MeasureTextU(text, fontSize);
    float tx = rect.x + (rect.width - tw) * 0.5f;
    float ty = rect.y + (rect.height - fontSize) * 0.5f;
    DrawTextU(text, tx, ty, fontSize, color);
}

// ============================================================================
// Dynamic Music Management (bgm.wav + music/ folder)
// ============================================================================
#define MAX_TRACKS 32
char MusicPaths[MAX_TRACKS][260];
char MusicNames[MAX_TRACKS][64];
int MusicCount = 0;
Music ActiveMusic = {0};
bool HasLoadedMusic = false;

static void AddMusicCandidate(const char* path) {
    if (MusicCount >= MAX_TRACKS) return;
    if (!FileExists(path)) return;
    for (int i = 0; i < MusicCount; i++) {
        if (strcmp(MusicPaths[i], path) == 0) return;
    }
    strncpy(MusicPaths[MusicCount], path, 259);
    MusicPaths[MusicCount][259] = '\0';
    ExtractFileNameOnly(path, MusicNames[MusicCount], 64);
    MusicCount++;
}

void ScanMusic() {
    MusicCount = 0;
    AddMusicCandidate("bgm.wav");
    AddMusicCandidate("bgm.mp3");
    AddMusicCandidate("bgm.ogg");
    if (DirectoryExists("music")) {
        FilePathList allFiles = LoadDirectoryFiles("music");
        for (unsigned int i = 0; i < allFiles.count; i++) {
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
        StopMusicStream(ActiveMusic);
        UnloadMusicStream(ActiveMusic);
        HasLoadedMusic = false;
    }
}

void StartBackgroundMusic() {
    StopBackgroundMusic();
    if (!MusicEnabled || MusicCount == 0) return;
    if (SelectedMusicIndex < 0 || SelectedMusicIndex >= MusicCount) SelectedMusicIndex = 0;

    ActiveMusic = LoadMusicStream(MusicPaths[SelectedMusicIndex]);
    if (ActiveMusic.ctxData != NULL) {
        ActiveMusic.looping = true;
        SetMusicVolume(ActiveMusic, MusicVolume);
        PlayMusicStream(ActiveMusic);
        HasLoadedMusic = true;
    }
}

void UpdateMusicLoop() {
    if (HasLoadedMusic && MusicEnabled) {
        UpdateMusicStream(ActiveMusic);
    }
}

void SetMusicVol(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    MusicVolume = vol;
    if (HasLoadedMusic) {
        SetMusicVolume(ActiveMusic, MusicVolume);
    }
}

void ToggleMusic() {
    MusicEnabled = !MusicEnabled;
    if (MusicEnabled) StartBackgroundMusic();
    else StopBackgroundMusic();
    SaveSettings();
}

// ============================================================================
// Window Lifecycle
// ============================================================================
void InitRaylibView() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "CARO");
    SetTargetFPS(60);
    SetExitKey(0);
    InitAudioDevice();
    ScanFonts();
    LoadSelectedFont();
    ScanMusic();
    if (MusicEnabled) StartBackgroundMusic();
}

void CloseRaylibView() {
    StopBackgroundMusic();
    if (HasCustomFont) {
        UnloadFont(ActiveFont);
        HasCustomFont = false;
    }
    CloseAudioDevice();
    CloseWindow();
}

// ============================================================================
// Festive Pixel-Styled Theme & UI Components
// ============================================================================
void DrawFestiveBackground(bool isMenu) {
    // Deep warm night gradient
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 32, 18, 28, 255 }, (Color){ 58, 24, 22, 255 });

    // Subtle twinkling stars / fireworks dots
    double t = GetTime();
    for (int i = 0; i < 28; i++) {
        float sx = (float)((i * 197 + 43) % SCREEN_W);
        float sy = (float)((i * 89 + 25) % 240);
        unsigned char alpha = (unsigned char)(110 + 90 * sin(t * 2.2 + i));
        Color starCol = (i % 3 == 0) ? (Color){ 255, 220, 120, alpha } : (Color){ 255, 160, 140, alpha };
        DrawRectangle((int)sx, (int)sy, 4, 4, starCol);
    }

    // Decorative lanterns at top
    int lanternXs[4] = { 120, 420, 860, 1160 };
    for (int i = 0; i < 4; i++) {
        int lx = lanternXs[i];
        DrawLineEx((Vector2){ (float)lx, 0 }, (Vector2){ (float)lx, 26 }, 2.0f, (Color){ 230, 184, 76, 180 });
        DrawRectangleRounded((Rectangle){ (float)(lx - 18), 24, 36, 30 }, 0.45f, 6, (Color){ 185, 28, 28, 210 });
        DrawRectangleRoundedLinesEx((Rectangle){ (float)(lx - 18), 24, 36, 30 }, 0.45f, 6, 2.0f, (Color){ 245, 196, 81, 220 });
        DrawRectangle(lx - 8, 20, 16, 5, (Color){ 245, 196, 81, 230 });
        DrawRectangle(lx - 8, 53, 16, 5, (Color){ 245, 196, 81, 230 });
    }

    // Left dark sidebar panel on Main Menu (matching Image 1)
    if (isMenu) {
        DrawRectangle(0, 0, 390, SCREEN_H, (Color){ 18, 10, 14, 210 });
        DrawLineEx((Vector2){ 390, 0 }, (Vector2){ 390, SCREEN_H }, 3.0f, (Color){ 217, 167, 68, 200 });

        // Warm decorative showcase frame on the right side
        Rectangle rightFrame = { 450, 95, 760, 580 };
        DrawRectangleRounded(rightFrame, 0.04f, 8, (Color){ 44, 22, 24, 215 });
        DrawRectangleRoundedLinesEx(rightFrame, 0.04f, 8, 3.0f, (Color){ 217, 167, 68, 220 });

        // Decorative mini Caro board preview inside the right showcase
        float bx = 620, by = 190, cs = 36;
        for (int r = 0; r < 10; r++) {
            for (int c = 0; c < 11; c++) {
                DrawRectangle((int)(bx + c * cs), (int)(by + r * cs), (int)cs - 2, (int)cs - 2, (Color){ 252, 231, 236, 230 });
                DrawRectangleLines((int)(bx + c * cs), (int)(by + r * cs), (int)cs - 2, (int)cs - 2, (Color){ 217, 167, 68, 160 });
            }
        }
        // Sample X and O pieces on decorative preview
        int demoX[5][2] = { {3,3}, {4,4}, {5,5}, {6,6}, {7,7} };
        int demoO[4][2] = { {3,6}, {4,5}, {5,4}, {6,3} };
        for (int k = 0; k < 5; k++) {
            float cx = bx + demoX[k][1] * cs + cs * 0.5f;
            float cy = by + demoX[k][0] * cs + cs * 0.5f;
            DrawLineEx((Vector2){ cx - 9, cy - 9 }, (Vector2){ cx + 9, cy + 9 }, 4.0f, (Color){ 210, 35, 35, 255 });
            DrawLineEx((Vector2){ cx + 9, cy - 9 }, (Vector2){ cx - 9, cy + 9 }, 4.0f, (Color){ 210, 35, 35, 255 });
        }
        for (int k = 0; k < 4; k++) {
            float cx = bx + demoO[k][1] * cs + cs * 0.5f;
            float cy = by + demoO[k][0] * cs + cs * 0.5f;
            DrawRing((Vector2){ cx, cy }, 7, 11, 0, 360, 24, (Color){ 37, 99, 235, 255 });
        }
        // Winning glow line on preview
        DrawLineEx((Vector2){ bx + 3 * cs + 18, by + 3 * cs + 18 }, (Vector2){ bx + 7 * cs + 18, by + 7 * cs + 18 }, 4.5f, (Color){ 245, 196, 81, 230 });

        const char* quote = Tr("5 QUAN LIEN TIEP DE CHIEN THANG!", "CONNECT 5 IN A ROW TO WIN!");
        DrawTextCentered(quote, (Rectangle){ rightFrame.x, 585, rightFrame.width, 40 }, 20, (Color){ 245, 210, 120, 255 });
    }
}

void DrawCard(Rectangle r, Color bg, Color border, float roundness) {
    DrawRectangleRounded((Rectangle){ r.x + 3, r.y + 4, r.width, r.height }, roundness, 8, (Color){ 0, 0, 0, 90 });
    DrawRectangleRounded(r, roundness, 8, bg);
    DrawRectangleRoundedLinesEx(r, roundness, 8, 2.5f, border);
}

bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active) {
    Vector2 mp = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mp, r);
    Color fill = active ? hoverBg : (hovered ? hoverBg : bg);
    Color border = active ? (Color){ 255, 226, 112, 255 } : (hovered ? (Color){ 250, 210, 100, 255 } : (Color){ 217, 167, 68, 255 });

    DrawRectangleRounded((Rectangle){ r.x + 2, r.y + 3, r.width, r.height }, 0.16f, 6, (Color){ 0, 0, 0, 110 });
    DrawRectangleRounded(r, 0.16f, 6, fill);
    DrawRectangleRoundedLinesEx(r, 0.16f, 6, active ? 3.0f : 2.0f, border);
    DrawTextCentered(label, r, fontSize, textCol);
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active) {
    Color bg = active ? (Color){ 190, 42, 36, 255 } : (Color){ 142, 24, 24, 255 };
    Color hoverBg = (Color){ 185, 38, 34, 255 };
    return DrawButton(r, label, bg, hoverBg, (Color){ 255, 244, 214, 255 }, fontSize, active);
}

const char* GetAvatarName(int id) {
    switch (id % 6) {
        case 0: return Tr("Hiep Si", "Knight");
        case 1: return "Robot";
        case 2: return Tr("Meo Con", "Kitty");
        case 3: return Tr("Phap Su", "Wizard");
        case 4: return "Ninja";
        default: return Tr("Hoang De", "King");
    }
}

void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent) {
    int id = ((avatarId % 6) + 6) % 6;
    DrawCircleV((Vector2){ cx, cy }, radius, (Color){ 250, 240, 222, 255 });
    DrawCircleLinesV((Vector2){ cx, cy }, radius, accent);

    float r = radius;
    if (id == 0) { // Knight
        DrawCircleV((Vector2){ cx, cy + r * 0.08f }, r * 0.62f, (Color){ 148, 163, 184, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.45f, cy - r * 0.12f, r * 0.9f, r * 0.24f }, 0.4f, 4, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx - r * 0.18f, cy }, r * 0.07f, (Color){ 56, 189, 248, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy }, r * 0.07f, (Color){ 56, 189, 248, 255 });
        DrawTriangle((Vector2){ cx, cy - r * 0.85f }, (Vector2){ cx - r * 0.22f, cy - r * 0.48f }, (Vector2){ cx + r * 0.22f, cy - r * 0.48f }, accent);
    } else if (id == 1) { // Robot
        DrawLineEx((Vector2){ cx, cy - r * 0.55f }, (Vector2){ cx, cy - r * 0.82f }, 2.5f, (Color){ 71, 85, 105, 255 });
        DrawCircleV((Vector2){ cx, cy - r * 0.82f }, r * 0.1f, accent);
        DrawRectangleRounded((Rectangle){ cx - r * 0.52f, cy - r * 0.52f, r * 1.04f, r * 0.96f }, 0.25f, 6, (Color){ 100, 116, 139, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.36f, cy - r * 0.22f, r * 0.72f, r * 0.26f }, 0.3f, 4, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx - r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 34, 211, 238, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 34, 211, 238, 255 });
        DrawLineEx((Vector2){ cx - r * 0.24f, cy + r * 0.22f }, (Vector2){ cx + r * 0.24f, cy + r * 0.22f }, 2.5f, WHITE);
    } else if (id == 2) { // Kitty
        DrawTriangle((Vector2){ cx - r * 0.52f, cy - r * 0.65f }, (Vector2){ cx - r * 0.52f, cy - r * 0.1f }, (Vector2){ cx - r * 0.1f, cy - r * 0.38f }, (Color){ 251, 146, 60, 255 });
        DrawTriangle((Vector2){ cx + r * 0.52f, cy - r * 0.65f }, (Vector2){ cx + r * 0.1f, cy - r * 0.38f }, (Vector2){ cx + r * 0.52f, cy - r * 0.1f }, (Color){ 251, 146, 60, 255 });
        DrawCircleV((Vector2){ cx, cy + r * 0.06f }, r * 0.54f, (Color){ 253, 186, 116, 255 });
        DrawCircleV((Vector2){ cx - r * 0.2f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.2f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawTriangle((Vector2){ cx, cy + r * 0.16f }, (Vector2){ cx - r * 0.09f, cy + r * 0.07f }, (Vector2){ cx + r * 0.09f, cy + r * 0.07f }, (Color){ 244, 63, 94, 255 });
    } else if (id == 3) { // Wizard
        DrawCircleV((Vector2){ cx, cy + r * 0.18f }, r * 0.48f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx, cy - r * 0.88f }, (Vector2){ cx - r * 0.58f, cy - r * 0.08f }, (Vector2){ cx + r * 0.58f, cy - r * 0.08f }, (Color){ 99, 102, 241, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.65f, cy - r * 0.15f, r * 1.3f, r * 0.14f }, 0.5f, 4, (Color){ 79, 70, 229, 255 });
        DrawCircleV((Vector2){ cx - r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx, cy - r * 0.42f }, r * 0.09f, GOLD);
    } else if (id == 4) { // Ninja
        DrawCircleV((Vector2){ cx, cy + r * 0.04f }, r * 0.56f, (Color){ 30, 41, 59, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.44f, cy - r * 0.14f, r * 0.88f, r * 0.24f }, 0.35f, 4, (Color){ 254, 215, 170, 255 });
        DrawRectangle((int)(cx - r * 0.56f), (int)(cy - r * 0.34f), (int)(r * 1.12f), (int)(r * 0.16f), accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
    } else { // King
        DrawCircleV((Vector2){ cx, cy + r * 0.12f }, r * 0.52f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx - r * 0.42f, cy - r * 0.62f }, (Vector2){ cx - r * 0.48f, cy - r * 0.2f }, (Vector2){ cx - r * 0.1f, cy - r * 0.2f }, GOLD);
        DrawTriangle((Vector2){ cx, cy - r * 0.72f }, (Vector2){ cx - r * 0.22f, cy - r * 0.2f }, (Vector2){ cx + r * 0.22f, cy - r * 0.2f }, GOLD);
        DrawTriangle((Vector2){ cx + r * 0.42f, cy - r * 0.62f }, (Vector2){ cx + r * 0.1f, cy - r * 0.2f }, (Vector2){ cx + r * 0.48f, cy - r * 0.2f }, GOLD);
        DrawCircleV((Vector2){ cx, cy - r * 0.34f }, r * 0.08f, accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    }
}

// ============================================================================
// Centered Board Rendering (Image 2 style)
// ============================================================================
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]) {
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };
    DrawCard(boardBg, (Color){ 255, 232, 238, 255 }, (Color){ 217, 167, 68, 255 }, 0.02f);

    // Cells & highlights
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float x = (float)(BOARD_ORIGIN_X + j * CELL_SIZE);
            float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
            Rectangle cell = { x, y, (float)CELL_SIZE, (float)CELL_SIZE };

            if (i == LastMoveR && j == LastMoveC) {
                DrawRectangleRec(cell, (Color){ 254, 240, 138, 210 });
            }
            if (i == hoverR && j == hoverC && _A[i][j].c == 0) {
                DrawRectangleRec(cell, (Color){ 253, 186, 116, 140 });
            }
            if (i == cursorR && j == cursorC) {
                DrawRectangleLinesEx((Rectangle){ x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4 }, 2.5f, (Color){ 185, 28, 28, 255 });
            }
        }
    }

    // Golden Grid lines (like Image 2)
    Color gridCol = (Color){ 217, 167, 68, 210 };
    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, gridCol);
    }

    // Pieces X and O
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float cx = BOARD_ORIGIN_X + j * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f;
            if (_A[i][j].c == -1) {
                float off = CELL_SIZE * 0.28f;
                Color xCol = (Color){ 210, 32, 32, 255 };
                DrawLineEx((Vector2){ cx - off, cy - off }, (Vector2){ cx + off, cy + off }, 4.2f, xCol);
                DrawLineEx((Vector2){ cx + off, cy - off }, (Vector2){ cx - off, cy + off }, 4.2f, xCol);
            } else if (_A[i][j].c == 1) {
                Color oCol = (Color){ 29, 78, 216, 255 };
                DrawRing((Vector2){ cx, cy }, CELL_SIZE * 0.20f, CELL_SIZE * 0.31f, 0, 360, 32, oCol);
            }
        }
    }

    // Winning 5-in-a-row line
    if (showWinLine) {
        float x1 = BOARD_ORIGIN_X + winCoords[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + winCoords[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + winCoords[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + winCoords[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x2, y2 }, 6.0f, (Color){ 16, 185, 129, 235 });
    }
}

// ============================================================================
// Left / Right Framed Player Portrait Card with Individual Stats (Image 2)
// ============================================================================
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int score, int losses, int steps, int streak, int targetStreak, int totalRounds, bool isX, bool isActiveTurn) {
    Color accent = isX ? (Color){ 239, 68, 68, 255 } : (Color){ 59, 130, 246, 255 };
    Color goldBorder = isActiveTurn ? (Color){ 255, 224, 96, 255 } : (Color){ 186, 146, 68, 220 };
    Color panelBg = isActiveTurn ? (Color){ 78, 46, 36, 245 } : (Color){ 54, 34, 32, 235 };

    // Outer frame
    DrawCard(r, panelBg, goldBorder, 0.06f);
    if (isActiveTurn) {
        DrawRectangleRoundedLinesEx(r, 0.06f, 8, 3.5f, (Color){ 255, 224, 96, 255 });
    }

    // Top name plaque
    Rectangle plaque = { r.x + 28, r.y - 18, r.width - 56, 38 };
    DrawRectangleRounded(plaque, 0.2f, 6, (Color){ 142, 24, 24, 255 });
    DrawRectangleRoundedLinesEx(plaque, 0.2f, 6, 2.0f, (Color){ 245, 196, 81, 255 });
    DrawTextCentered(name, plaque, 18, (Color){ 255, 244, 214, 255 });

    // Avatar Portrait Box
    Rectangle avBox = { r.x + 24, r.y + 34, r.width - 48, 175 };
    DrawRectangleRounded(avBox, 0.06f, 6, (Color){ 36, 22, 24, 240 });
    DrawRectangleRoundedLinesEx(avBox, 0.06f, 6, 2.0f, (Color){ 217, 167, 68, 200 });
    DrawAvatar(avatarId, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, 64, accent);

    // Piece & Turn badge
    char pieceStr[48];
    if (isActiveTurn) sprintf(pieceStr, "[%s] %s", isX ? "X" : "O", Tr("DEN LUOT", "YOUR TURN"));
    else sprintf(pieceStr, "[%s] %s", isX ? "X" : "O", Tr("CHO LUOT", "WAITING"));
    DrawTextCentered(pieceStr, (Rectangle){ r.x + 12, r.y + 220, r.width - 24, 28 }, 16, isActiveTurn ? (Color){ 255, 224, 96, 255 } : (Color){ 203, 213, 225, 220 });

    // Individual Player Stats Box (attached directly to this player!)
    Rectangle statBox = { r.x + 18, r.y + 256, r.width - 36, r.height - 274 };
    DrawRectangleRounded(statBox, 0.08f, 6, (Color){ 32, 18, 22, 220 });
    DrawRectangleRoundedLinesEx(statBox, 0.08f, 6, 1.5f, (Color){ 186, 146, 68, 180 });

    float sy = statBox.y + 14;
    float sx = statBox.x + 14;
    float lineGap = 30;

    char line1[64], line2[64], line3[64], line4[64], line5[64];
    sprintf(line1, "%s: %d", Tr("DIEM", "SCORE"), score);
    sprintf(line2, "%s: %d / %s: %d", Tr("THANG", "W"), score, Tr("THUA", "L"), losses);
    float winPct = (totalRounds > 0) ? (100.0f * score / totalRounds) : 0.0f;
    sprintf(line3, "%s: %.0f%%", Tr("TI LE", "WIN%"), winPct);
    sprintf(line4, "%s: %d", Tr("BUOC DI", "STEPS"), steps);
    if (targetStreak > 0) sprintf(line5, "%s: %d/%d", Tr("CHUOI", "STREAK"), streak, targetStreak);
    else sprintf(line5, "%s: %d", Tr("CHUOI", "STREAK"), streak);

    DrawTextU(line1, sx, sy, 16, (Color){ 255, 224, 96, 255 });
    DrawTextU(line2, sx, sy + lineGap, 15, (Color){ 241, 245, 249, 255 });
    DrawTextU(line3, sx, sy + lineGap * 2, 15, (Color){ 134, 239, 172, 255 });
    DrawTextU(line4, sx, sy + lineGap * 3, 15, (Color){ 203, 213, 225, 255 });
    DrawTextU(line5, sx, sy + lineGap * 4, 15, (Color){ 253, 186, 116, 255 });
}
