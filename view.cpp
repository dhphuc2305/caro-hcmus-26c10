#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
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
#define BOARD_ORIGIN_X 64
#define BOARD_ORIGIN_Y 52
#define CELL_SIZE 44

typedef struct _POINT { int x, y, c; } _POINT;
extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int _X, _Y;
extern int Score1, Score2, Step1, Step2;
extern int GameMode, BotMode, BestOfMode;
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
// Dynamic Font Management (supports dev adding/removing .ttf/.otf in fonts/)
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
        FilePathList ttfList = LoadDirectoryFilesEx("fonts", ".ttf", false);
        for (unsigned int i = 0; i < ttfList.count; i++) AddFontCandidate(ttfList.paths[i]);
        UnloadDirectoryFiles(ttfList);

        FilePathList otfList = LoadDirectoryFilesEx("fonts", ".otf", false);
        for (unsigned int i = 0; i < otfList.count; i++) AddFontCandidate(otfList.paths[i]);
        UnloadDirectoryFiles(otfList);
    }
    // Windows system font fallbacks for crisp Vietnamese UTF-8 rendering
    AddFontCandidate("C:/Windows/Fonts/segoeui.ttf");
    AddFontCandidate("C:/Windows/Fonts/arial.ttf");
    AddFontCandidate("C:/Windows/Fonts/consola.ttf");
    AddFontCandidate("C:/Windows/Fonts/times.ttf");

    if (FontCount == 0) {
        strcpy(FontPaths[0], "");
        strcpy(FontNames[0], "Raylib Default");
        FontCount = 1;
    }
    if (SelectedFontIndex >= FontCount) SelectedFontIndex = 0;
}

void LoadSelectedFont() {
    if (HasCustomFont) {
        UnloadFont(ActiveFont);
        HasCustomFont = false;
    }
    if (SelectedFontIndex < 0 || SelectedFontIndex >= FontCount) SelectedFontIndex = 0;

    if (strlen(FontPaths[SelectedFontIndex]) > 0 && FileExists(FontPaths[SelectedFontIndex])) {
        // Build codepoint list: ASCII + Latin Extended + Vietnamese Extended
        int codepoints[512];
        int cpCount = 0;
        for (int cp = 0x0020; cp <= 0x017F && cpCount < 512; cp++) codepoints[cpCount++] = cp;
        for (int cp = 0x1EA0; cp <= 0x1EF9 && cpCount < 512; cp++) codepoints[cpCount++] = cp;

        ActiveFont = LoadFontEx(FontPaths[SelectedFontIndex], 32, codepoints, cpCount);
        SetTextureFilter(ActiveFont.texture, TEXTURE_FILTER_BILINEAR);
        HasCustomFont = true;
    } else {
        ActiveFont = GetFontDefault();
        HasCustomFont = false;
    }
}

void DrawTextU(const char* text, float x, float y, float fontSize, Color color) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float spacing = (HasCustomFont) ? 0.5f : 1.0f;
    DrawTextEx(f, text, (Vector2){ x, y }, fontSize, spacing, color);
}

float MeasureTextU(const char* text, float fontSize) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float spacing = (HasCustomFont) ? 0.5f : 1.0f;
    return MeasureTextEx(f, text, fontSize, spacing).x;
}

void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color) {
    float tw = MeasureTextU(text, fontSize);
    float tx = rect.x + (rect.width - tw) * 0.5f;
    float ty = rect.y + (rect.height - fontSize) * 0.5f;
    DrawTextU(text, tx, ty, fontSize, color);
}

// ============================================================================
// Dynamic Music Management (supports dev adding/removing tracks in music/)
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
        const char* exts[3] = { ".wav", ".mp3", ".ogg" };
        for (int e = 0; e < 3; e++) {
            FilePathList list = LoadDirectoryFilesEx("music", exts[e], false);
            for (unsigned int i = 0; i < list.count; i++) AddMusicCandidate(list.paths[i]);
            UnloadDirectoryFiles(list);
        }
    }
    if (SelectedMusicIndex >= MusicCount) SelectedMusicIndex = 0;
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
    InitWindow(SCREEN_W, SCREEN_H, "Caro - HCMUS (Raylib Edition)");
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
// UI Components & Avatars
// ============================================================================
void DrawCard(Rectangle r, Color bg, Color border, float roundness) {
    DrawRectangleRounded((Rectangle){ r.x + 2, r.y + 3, r.width, r.height }, roundness, 8, (Color){ 15, 23, 42, 24 });
    DrawRectangleRounded(r, roundness, 8, bg);
    DrawRectangleRoundedLinesEx(r, roundness, 8, 1.5f, border);
}

bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active) {
    Vector2 mp = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mp, r);
    Color fill = active ? hoverBg : (hovered ? hoverBg : bg);
    Color border = active ? (Color){ 37, 99, 235, 255 } : (hovered ? (Color){ 100, 116, 139, 255 } : (Color){ 203, 213, 225, 255 });

    DrawRectangleRounded(r, 0.22f, 8, fill);
    DrawRectangleRoundedLinesEx(r, 0.22f, 8, active ? 2.5f : 1.5f, border);
    DrawTextCentered(label, r, fontSize, textCol);
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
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
    DrawCircleV((Vector2){ cx, cy }, radius, (Color){ 241, 245, 249, 255 });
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
// Board & Side Panel Rendering
// ============================================================================
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]) {
    float boardPx = BOARD_SIZE * CELL_SIZE;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 24, (float)BOARD_ORIGIN_Y - 24, boardPx + 48, boardPx + 48 };
    DrawCard(boardBg, (Color){ 253, 248, 238, 255 }, (Color){ 203, 184, 152, 255 }, 0.03f);

    // Coordinate labels (A-O, 1-15)
    for (int i = 0; i < BOARD_SIZE; i++) {
        char colLbl[4] = { (char)('A' + i), '\0' };
        char rowLbl[4];
        sprintf(rowLbl, "%d", i + 1);
        float cx = BOARD_ORIGIN_X + i * CELL_SIZE + CELL_SIZE * 0.5f - MeasureTextU(colLbl, 14) * 0.5f;
        DrawTextU(colLbl, cx, BOARD_ORIGIN_Y - 20, 14, (Color){ 100, 116, 139, 255 });
        float rw = MeasureTextU(rowLbl, 14);
        DrawTextU(rowLbl, BOARD_ORIGIN_X - rw - 8, BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f - 7, 14, (Color){ 100, 116, 139, 255 });
    }

    // Cells & highlights
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float x = (float)(BOARD_ORIGIN_X + j * CELL_SIZE);
            float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
            Rectangle cell = { x, y, (float)CELL_SIZE, (float)CELL_SIZE };

            if (i == LastMoveR && j == LastMoveC) {
                DrawRectangleRec(cell, (Color){ 254, 240, 138, 180 });
            }
            if (i == hoverR && j == hoverC && _A[i][j].c == 0) {
                DrawRectangleRec(cell, (Color){ 191, 219, 254, 140 });
            }
            if (i == cursorR && j == cursorC) {
                DrawRectangleLinesEx((Rectangle){ x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4 }, 2.5f, (Color){ 245, 158, 11, 255 });
            }
        }
    }

    // Grid lines
    Color gridCol = (Color){ 180, 162, 136, 255 };
    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.2f, gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.2f, gridCol);
    }

    // Pieces X and O
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float cx = BOARD_ORIGIN_X + j * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f;
            if (_A[i][j].c == -1) {
                float off = CELL_SIZE * 0.28f;
                Color xCol = (Color){ 220, 38, 38, 255 };
                DrawLineEx((Vector2){ cx - off, cy - off }, (Vector2){ cx + off, cy + off }, 4.2f, xCol);
                DrawLineEx((Vector2){ cx + off, cy - off }, (Vector2){ cx - off, cy + off }, 4.2f, xCol);
            } else if (_A[i][j].c == 1) {
                Color oCol = (Color){ 37, 99, 235, 255 };
                DrawRing((Vector2){ cx, cy }, CELL_SIZE * 0.21f, CELL_SIZE * 0.31f, 0, 360, 32, oCol);
            }
        }
    }

    // Winning 5-in-a-row line
    if (showWinLine) {
        float x1 = BOARD_ORIGIN_X + winCoords[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + winCoords[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + winCoords[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + winCoords[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x2, y2 }, 6.0f, (Color){ 16, 185, 129, 220 });
    }
}

void DrawPlayerPanelCard(Rectangle r, const char* name, int avatarId, int score, int steps, bool isX, bool isActiveTurn) {
    Color accent = isX ? (Color){ 220, 38, 38, 255 } : (Color){ 37, 99, 235, 255 };
    Color border = isActiveTurn ? accent : (Color){ 203, 213, 225, 255 };
    Color bg = isActiveTurn ? (isX ? (Color){ 254, 242, 242, 255 } : (Color){ 239, 246, 255, 255 }) : WHITE;
    DrawCard(r, bg, border, 0.12f);
    if (isActiveTurn) {
        DrawRectangleRoundedLinesEx(r, 0.12f, 8, 2.5f, accent);
    }

    DrawAvatar(avatarId, r.x + 48, r.y + r.height * 0.5f, 30, accent);

    DrawTextU(name, r.x + 92, r.y + 16, 20, (Color){ 15, 23, 42, 255 });
    char pieceStr[32];
    sprintf(pieceStr, "%s: %s", Tr("Quan", "Piece"), isX ? "X" : "O");
    DrawTextU(pieceStr, r.x + 92, r.y + 44, 15, accent);

    char statStr[64];
    sprintf(statStr, "%s: %d   |   %s: %d", Tr("Diem", "Score"), score, Tr("Buoc", "Steps"), steps);
    DrawTextU(statStr, r.x + 92, r.y + 70, 16, (Color){ 71, 85, 105, 255 });

    if (isActiveTurn) {
        DrawTextU(Tr("DEN LUOT", "YOUR TURN"), r.x + r.width - 105, r.y + 16, 14, accent);
    }
}
