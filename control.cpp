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
extern int _COMMAND;
extern int _X, _Y;
extern int Score1, Score2, Step1, Step2;
extern int isLoadGame, GameMode, BotMode, BestOfMode;
extern int Player1_avatar, Player2_avatar;
extern int MatchPlaytimeSec;
extern int LastMoveR, LastMoveC;
extern char Player1_name[50];
extern char Player2_name[50];
extern char FileName[MAX_SAVES][100];
extern int Language;
extern bool MusicEnabled;
extern float MusicVolume;
extern int SelectedMusicIndex;
extern int SelectedFontIndex;

struct SaveMeta {
    char filename[100];
    int gameMode;
    int botMode;
    int bestOfMode;
    int score1;
    int score2;
    int playtimeSec;
    char saveDate[32];
    char p1Name[50];
    char p2Name[50];
};

struct GameStats {
    int totalGames;
    int pvpGames;
    int pveGames;
    int p1Wins;
    int p2Wins;
    int botWins;
    int draws;
    int totalMoves;
    int totalPlaytimeSec;
    int pveEasyWins;
    int pveMedWins;
    int pveHardWins;
};
extern GameStats Stats;

// model.cpp
void ResetGame();
void ResetData();
void GabageCollect();
void SaveSettings();
void LoadStats();
void ResetStats();
void RecordMatchResult(int winner, int gameMode, int botMode, int moves, int durationSec);
int CheckBoard(int pX, int pY);
int MakeRandomMove(int* outRow, int* outCol);
int TestBoard();
bool GetWinningLine(int turn, int outCoords[5][2]);
bool Existence(const char* filename);
int SaveData(const char* filename);
int LoadData(const char* filename);
int GetSavedFileList(char list[][100], int maxFiles);
bool GetSaveMetadata(const char* filename, SaveMeta* meta);
int DeleteSaveFile(const char* filename);
void Bot(int playerX, int playerY, int* pRow, int* pCol, int mode);

// view.cpp
extern char FontNames[32][64];
extern int FontCount;
extern char MusicNames[32][64];
extern int MusicCount;
const char* Tr(const char* vi, const char* en);
void LoadSelectedFont();
void StartBackgroundMusic();
void ToggleMusic();
void UpdateMusicLoop();
void SetMusicVol(float vol);
void DrawTextU(const char* text, float x, float y, float fontSize, Color color);
float MeasureTextU(const char* text, float fontSize);
void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color);
void DrawCard(Rectangle r, Color bg, Color border, float roundness);
bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active);
const char* GetAvatarName(int id);
void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent);
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]);
void DrawPlayerPanelCard(Rectangle r, const char* name, int avatarId, int score, int steps, bool isX, bool isActiveTurn);

enum AppScreen {
    SCR_MAIN_MENU = 0,
    SCR_NEW_GAME_SETUP,
    SCR_GAMEPLAY,
    SCR_LOAD_GAME,
    SCR_SETTINGS,
    SCR_STATS,
    SCR_HOW_TO_PLAY,
    SCR_ABOUT
};

static AppScreen CurrentScreen = SCR_MAIN_MENU;
static AppScreen ReturnScreenFromLoad = SCR_MAIN_MENU;
static bool ShouldExitApp = false;

// Gameplay state
static int CursorR = 7, CursorC = 7;
static float TurnTimeLeft = 30.0f;
static const float TURN_TIME_MAX = 30.0f;
static float PlaytimeAccum = 0.0f;
static int RoundDurationSec = 0;
static float BotDelayTimer = 0.0f;
static int RoundWinner = 2; // 2: ongoing, -1: P1, 1: P2/Bot, 0: Draw
static int WinLineCoords[5][2];
static bool HasWinLine = false;
static bool ShowSaveModal = false;
static char SaveInputBuf[64] = "";
static char SaveStatusMsg[128] = "";
static bool SaveStatusError = false;

// Load Game scroll state
static float LoadScrollOffset = 0.0f;
static bool DraggingScrollbar = false;

// Setup state
static int ActiveTextBox = 0; // 0: none, 1: P1 name, 2: P2 name

// ============================================================================
// Text Input Helper
// ============================================================================
static void HandleTextInput(char* buf, int maxLen) {
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 125) {
            int len = (int)strlen(buf);
            if (len < maxLen - 1) {
                buf[len] = (char)key;
                buf[len + 1] = '\0';
            }
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int len = (int)strlen(buf);
        if (len > 0) buf[len - 1] = '\0';
    }
}

static void StartNewRound(bool resetScores) {
    if (resetScores) ResetData();
    else ResetGame();
    CursorR = BOARD_SIZE / 2;
    CursorC = BOARD_SIZE / 2;
    _X = _A[CursorR][CursorC].x;
    _Y = _A[CursorR][CursorC].y;
    TurnTimeLeft = TURN_TIME_MAX;
    RoundDurationSec = 0;
    PlaytimeAccum = 0.0f;
    BotDelayTimer = 0.0f;
    RoundWinner = 2;
    HasWinLine = false;
    ShowSaveModal = false;
    SaveStatusMsg[0] = '\0';
}

static void ProcessMoveResult() {
    int res = TestBoard();
    if (res == 2) {
        _TURN = !_TURN;
        TurnTimeLeft = TURN_TIME_MAX;
        BotDelayTimer = 0.25f;
    } else {
        RoundWinner = res;
        if (res == -1) {
            Score1++;
            HasWinLine = GetWinningLine(-1, WinLineCoords);
        } else if (res == 1) {
            Score2++;
            HasWinLine = GetWinningLine(1, WinLineCoords);
        }
        RecordMatchResult(res, GameMode, BotMode, Step1 + Step2, RoundDurationSec);
    }
}

void StartGame() {
    if (!isLoadGame) StartNewRound(true);
    else {
        CursorR = BOARD_SIZE / 2;
        CursorC = BOARD_SIZE / 2;
        _X = _A[CursorR][CursorC].x;
        _Y = _A[CursorR][CursorC].y;
        TurnTimeLeft = TURN_TIME_MAX;
        RoundDurationSec = 0;
        PlaytimeAccum = 0.0f;
        BotDelayTimer = 0.25f;
        RoundWinner = 2;
        HasWinLine = false;
        isLoadGame = 0;
    }
}

void ExitGame() {
    GabageCollect();
}

// ============================================================================
// Screen: Main Menu
// ============================================================================
static void UpdateDrawMainMenu() {
    Color bg = (Color){ 241, 245, 249, 255 };
    ClearBackground(bg);

    // Header banner
    DrawCard((Rectangle){ 340, 44, 600, 128 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.15f);
    const char* title = "CARO";
    float tw = MeasureTextU(title, 62);
    DrawTextU(title, 640 - tw * 0.5f, 58, 62, (Color){ 37, 99, 235, 255 });
    const char* sub = Tr("Co Caro - Giao dien Raylib (HCMUS)", "Caro Gomoku - Raylib Edition (HCMUS)");
    float sw = MeasureTextU(sub, 20);
    DrawTextU(sub, 640 - sw * 0.5f, 128, 20, (Color){ 100, 116, 139, 255 });

    // Menu buttons
    const char* labels[7] = {
        Tr("Choi Moi (PvP / PvE)", "New Game (PvP / PvE)"),
        Tr("Tai Game Da Luu", "Load Saved Game"),
        Tr("Thong Ke Tran Dau", "Match Statistics"),
        Tr("Cai Dat (Am thanh / Font / Ngon ngu)", "Settings (Audio / Font / Language)"),
        Tr("Huong Dan Choi", "How To Play"),
        Tr("Thong Tin Do An", "About Project"),
        Tr("Thoat Chuong Trinh", "Exit Game")
    };

    float startY = 204;
    float btnW = 440;
    float btnH = 58;
    float gap = 14;
    for (int i = 0; i < 7; i++) {
        Rectangle r = { 640 - btnW * 0.5f, startY + i * (btnH + gap), btnW, btnH };
        Color bCol = (i == 0) ? (Color){ 239, 246, 255, 255 } : WHITE;
        Color hCol = (i == 6) ? (Color){ 254, 226, 226, 255 } : (Color){ 219, 234, 254, 255 };
        Color tCol = (i == 6) ? (Color){ 185, 28, 28, 255 } : (Color){ 15, 23, 42, 255 };
        if (DrawButton(r, labels[i], bCol, hCol, tCol, 22, false)) {
            if (i == 0) { ActiveTextBox = 0; CurrentScreen = SCR_NEW_GAME_SETUP; }
            else if (i == 1) { ReturnScreenFromLoad = SCR_MAIN_MENU; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME; }
            else if (i == 2) { CurrentScreen = SCR_STATS; }
            else if (i == 3) { CurrentScreen = SCR_SETTINGS; }
            else if (i == 4) { CurrentScreen = SCR_HOW_TO_PLAY; }
            else if (i == 5) { CurrentScreen = SCR_ABOUT; }
            else if (i == 6) { ShouldExitApp = true; }
        }
    }
}

// ============================================================================
// Screen: New Game Setup (Mode, BoN, Names, Avatars)
// ============================================================================
static void UpdateDrawNewGameSetup() {
    ClearBackground((Color){ 241, 245, 249, 255 });
    DrawCard((Rectangle){ 140, 36, 1000, 688 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.06f);

    const char* hdr = Tr("THIET LAP TRAN DAU MOI", "NEW MATCH SETUP");
    DrawTextU(hdr, 640 - MeasureTextU(hdr, 30) * 0.5f, 56, 30, (Color){ 15, 23, 42, 255 });

    // Mode Selection
    DrawTextU(Tr("Che do choi:", "Game Mode:"), 190, 110, 20, (Color){ 51, 65, 85, 255 });
    const char* modeLabels[4] = {
        Tr("PvP (2 Nguoi)", "PvP (2 Players)"),
        Tr("PvE - De", "PvE - Easy"),
        Tr("PvE - Trung Binh", "PvE - Medium"),
        Tr("PvE - Kho", "PvE - Hard")
    };
    for (int i = 0; i < 4; i++) {
        Rectangle r = { 190.0f + i * 230.0f, 142, 215, 46 };
        bool isAct = (i == 0 && GameMode == 1) || (i > 0 && GameMode == 2 && BotMode == i);
        if (DrawButton(r, modeLabels[i], (Color){ 248, 250, 252, 255 }, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, isAct)) {
            if (i == 0) {
                GameMode = 1;
                if (strncmp(Player2_name, "Bot", 3) == 0) strcpy(Player2_name, "Player 2");
            } else {
                GameMode = 2;
                BotMode = i;
                sprintf(Player2_name, "Bot (%s)", i == 1 ? Tr("De", "Easy") : (i == 2 ? Tr("TB", "Med") : Tr("Kho", "Hard")));
            }
        }
    }

    // Best-of-N Selection (for PvP)
    DrawTextU(Tr("The thuc thi dau (PvP):", "Match Format (PvP):"), 190, 208, 20, (Color){ 51, 65, 85, 255 });
    int boVals[5] = { 0, 1, 3, 5, 7 };
    const char* boLabels[5] = { Tr("Tu do", "Free"), "Bo1", "Bo3", "Bo5", "Bo7" };
    for (int i = 0; i < 5; i++) {
        Rectangle r = { 190.0f + i * 182.0f, 240, 166, 42 };
        bool isAct = (BestOfMode == boVals[i]);
        if (DrawButton(r, boLabels[i], (Color){ 248, 250, 252, 255 }, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, isAct)) {
            BestOfMode = boVals[i];
        }
    }

    // Player 1 & Player 2 Cards (Name + Avatar)
    for (int p = 0; p < 2; p++) {
        float px = (p == 0) ? 190.0f : 660.0f;
        Rectangle pCard = { px, 305, 430, 310 };
        Color accent = (p == 0) ? (Color){ 220, 38, 38, 255 } : (Color){ 37, 99, 235, 255 };
        DrawCard(pCard, (Color){ 248, 250, 252, 255 }, (Color){ 203, 213, 225, 255 }, 0.08f);

        const char* pTitle = (p == 0) ? Tr("NGUOI CHOI 1 (X)", "PLAYER 1 (X)") : (GameMode == 2 ? "BOT (O)" : Tr("NGUOI CHOI 2 (O)", "PLAYER 2 (O)"));
        DrawTextU(pTitle, px + 24, 322, 20, accent);

        // Name box
        DrawTextU(Tr("Ten:", "Name:"), px + 24, 358, 17, (Color){ 71, 85, 105, 255 });
        Rectangle nameBox = { px + 24, 384, 382, 42 };
        bool boxActive = (ActiveTextBox == p + 1);
        DrawRectangleRounded(nameBox, 0.2f, 6, WHITE);
        DrawRectangleRoundedLinesEx(nameBox, 0.2f, 6, boxActive ? 2.5f : 1.5f, boxActive ? accent : (Color){ 203, 213, 225, 255 });
        char* namePtr = (p == 0) ? Player1_name : Player2_name;
        DrawTextU(namePtr, nameBox.x + 12, nameBox.y + 11, 19, (Color){ 15, 23, 42, 255 });
        if (CheckCollisionPointRec(GetMousePosition(), nameBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            ActiveTextBox = p + 1;
        }
        if (boxActive) {
            HandleTextInput(namePtr, 24);
        }

        // Avatar selector
        int* avPtr = (p == 0) ? &Player1_avatar : &Player2_avatar;
        DrawTextU(Tr("Nhan vat (Avatar):", "Avatar:"), px + 24, 444, 17, (Color){ 71, 85, 105, 255 });
        DrawAvatar(*avPtr, px + 215, 515, 42, accent);
        const char* avName = GetAvatarName(*avPtr);
        DrawTextU(avName, px + 215 - MeasureTextU(avName, 17) * 0.5f, 568, 17, (Color){ 51, 65, 85, 255 });

        if (DrawButton((Rectangle){ px + 90, 495, 46, 40 }, "<", WHITE, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            *avPtr = (*avPtr + 5) % 6;
        }
        if (DrawButton((Rectangle){ px + 294, 495, 46, 40 }, ">", WHITE, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            *avPtr = (*avPtr + 1) % 6;
        }
    }

    // Bottom buttons
    if (DrawButton((Rectangle){ 190, 642, 200, 52 }, Tr("Quay Lai", "Back"), (Color){ 241, 245, 249, 255 }, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
    if (DrawButton((Rectangle){ 840, 642, 250, 52 }, Tr("Bat Dau Tran Dau", "Start Match"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 22, false)) {
        if (strlen(Player1_name) == 0) strcpy(Player1_name, "Player 1");
        if (strlen(Player2_name) == 0) strcpy(Player2_name, GameMode == 2 ? "Bot" : "Player 2");
        isLoadGame = 0;
        StartGame();
        CurrentScreen = SCR_GAMEPLAY;
    }
}

// ============================================================================
// Screen: Gameplay (Board + Timer + Info Panel + Save Modal)
// ============================================================================
static void UpdateDrawGameplay() {
    ClearBackground((Color){ 241, 245, 249, 255 });

    // Playtime & Turn Timer
    if (RoundWinner == 2 && !ShowSaveModal) {
        float dt = GetFrameTime();
        PlaytimeAccum += dt;
        if (PlaytimeAccum >= 1.0f) {
            int sec = (int)PlaytimeAccum;
            MatchPlaytimeSec += sec;
            RoundDurationSec += sec;
            PlaytimeAccum -= (float)sec;
        }

        // Bot Turn in PvE
        if (GameMode == 2 && !_TURN) {
            BotDelayTimer -= dt;
            if (BotDelayTimer <= 0.0f) {
                int br = 0, bc = 0;
                Bot(_X, _Y, &br, &bc, BotMode);
                CursorR = br;
                CursorC = bc;
                _X = _A[br][bc].x;
                _Y = _A[br][bc].y;
                ProcessMoveResult();
            }
        } else {
            // Human Turn 30s countdown
            TurnTimeLeft -= dt;
            if (TurnTimeLeft <= 0.0f) {
                int rr = 0, rc = 0;
                if (MakeRandomMove(&rr, &rc) != 0) {
                    CursorR = rr;
                    CursorC = rc;
                    ProcessMoveResult();
                }
            }
        }
    }

    // Hover & Board Input
    Vector2 mp = GetMousePosition();
    int hoverR = -1, hoverC = -1;
    if (mp.x >= BOARD_ORIGIN_X && mp.x < BOARD_ORIGIN_X + BOARD_SIZE * CELL_SIZE &&
        mp.y >= BOARD_ORIGIN_Y && mp.y < BOARD_ORIGIN_Y + BOARD_SIZE * CELL_SIZE) {
        hoverC = (int)((mp.x - BOARD_ORIGIN_X) / CELL_SIZE);
        hoverR = (int)((mp.y - BOARD_ORIGIN_Y) / CELL_SIZE);
    }

    if (RoundWinner == 2 && !ShowSaveModal && !(GameMode == 2 && !_TURN)) {
        // Keyboard navigation (WASD + Arrows)
        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) { if (CursorR > 0) CursorR--; }
        if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) { if (CursorR < BOARD_SIZE - 1) CursorR++; }
        if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) { if (CursorC > 0) CursorC--; }
        if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) { if (CursorC < BOARD_SIZE - 1) CursorC++; }
        _X = _A[CursorR][CursorC].x;
        _Y = _A[CursorR][CursorC].y;

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (CheckBoard(_X, _Y) != 0) ProcessMoveResult();
        }
        if (hoverR >= 0 && hoverC >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            CursorR = hoverR;
            CursorC = hoverC;
            _X = _A[CursorR][CursorC].x;
            _Y = _A[CursorR][CursorC].y;
            if (CheckBoard(_X, _Y) != 0) ProcessMoveResult();
        }

        if (IsKeyPressed(KEY_M)) ToggleMusic();
        if (IsKeyPressed(KEY_L)) {
            ShowSaveModal = true;
            SaveInputBuf[0] = '\0';
            SaveStatusMsg[0] = '\0';
        }
        if (IsKeyPressed(KEY_T)) {
            ReturnScreenFromLoad = SCR_GAMEPLAY;
            LoadScrollOffset = 0;
            CurrentScreen = SCR_LOAD_GAME;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

    // Draw Board
    DrawBoardRaylib(CursorR, CursorC, hoverR, hoverC, HasWinLine, WinLineCoords);

    // Draw Right Info Panel (x = 768..1244)
    float px = 768, pw = 476;
    DrawCard((Rectangle){ px, 28, pw, 704 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.05f);

    // Match Mode & Playtime header
    char modeTxt[64];
    if (GameMode == 1) {
        if (BestOfMode > 0) sprintf(modeTxt, "PvP - Bo%d", BestOfMode);
        else sprintf(modeTxt, "%s", Tr("PvP - Tu Do", "PvP - Free"));
    } else {
        sprintf(modeTxt, "PvE - %s", BotMode == 1 ? Tr("De", "Easy") : (BotMode == 2 ? Tr("Trung Binh", "Medium") : Tr("Kho", "Hard")));
    }
    DrawTextU(modeTxt, px + 24, 46, 22, (Color){ 15, 23, 42, 255 });

    char timeTxt[32];
    sprintf(timeTxt, "%02d:%02d", MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    DrawTextU(timeTxt, px + pw - MeasureTextU(timeTxt, 20) - 24, 48, 20, (Color){ 100, 116, 139, 255 });

    // 30s Turn Timer Bar
    DrawTextU(Tr("Thoi gian luot:", "Turn Timer:"), px + 24, 88, 17, (Color){ 71, 85, 105, 255 });
    char secBuf[16];
    sprintf(secBuf, "%ds", (int)ceilf(TurnTimeLeft > 0 ? TurnTimeLeft : 0));
    Color timerCol = (TurnTimeLeft <= 5.0f) ? (Color){ 220, 38, 38, 255 } : ((TurnTimeLeft <= 10.0f) ? (Color){ 245, 158, 11, 255 } : (Color){ 16, 185, 129, 255 });
    DrawTextU(secBuf, px + pw - MeasureTextU(secBuf, 20) - 24, 86, 20, timerCol);

    Rectangle barBg = { px + 24, 116, pw - 48, 14 };
    DrawRectangleRounded(barBg, 0.5f, 6, (Color){ 226, 232, 240, 255 });
    float ratio = TurnTimeLeft / TURN_TIME_MAX;
    if (ratio < 0) ratio = 0; if (ratio > 1) ratio = 1;
    if (ratio > 0.01f) {
        DrawRectangleRounded((Rectangle){ barBg.x, barBg.y, barBg.width * ratio, barBg.height }, 0.5f, 6, timerCol);
    }

    // Player 1 & Player 2 Cards
    DrawPlayerPanelCard((Rectangle){ px + 24, 150, pw - 48, 110 }, Player1_name, Player1_avatar, Score1, Step1, true, _TURN && RoundWinner == 2);
    DrawPlayerPanelCard((Rectangle){ px + 24, 276, pw - 48, 110 }, Player2_name, Player2_avatar, Score2, Step2, false, !_TURN && RoundWinner == 2);

    // Controls hint
    DrawCard((Rectangle){ px + 24, 404, pw - 48, 96 }, (Color){ 248, 250, 252, 255 }, (Color){ 226, 232, 240, 255 }, 0.1f);
    DrawTextU(Tr("Dieu khien:", "Controls:"), px + 38, 416, 16, (Color){ 51, 65, 85, 255 });
    DrawTextU(Tr("Chuot trai hoac WASD/Mui ten + Enter", "Left Click or WASD/Arrows + Enter"), px + 38, 440, 15, (Color){ 100, 116, 139, 255 });
    DrawTextU(Tr("[L] Luu  |  [T] Tai  |  [M] Nhac  |  [ESC] Menu", "[L] Save | [T] Load | [M] Music | [ESC] Menu"), px + 38, 464, 15, (Color){ 100, 116, 139, 255 });

    // Action Buttons
    if (DrawButton((Rectangle){ px + 24, 520, 206, 46 }, Tr("Luu Game (L)", "Save Game (L)"), WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, false)) {
        ShowSaveModal = true; SaveInputBuf[0] = '\0'; SaveStatusMsg[0] = '\0';
    }
    if (DrawButton((Rectangle){ px + 246, 520, 206, 46 }, Tr("Tai Game (T)", "Load Game (T)"), WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, false)) {
        ReturnScreenFromLoad = SCR_GAMEPLAY; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME;
    }
    const char* mLbl = MusicEnabled ? Tr("Nhac: BAT (M)", "Music: ON (M)") : Tr("Nhac: TAT (M)", "Music: OFF (M)");
    if (DrawButton((Rectangle){ px + 24, 578, 206, 46 }, mLbl, WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, false)) {
        ToggleMusic();
    }
    if (DrawButton((Rectangle){ px + 246, 578, 206, 46 }, Tr("Choi Lai Van", "Restart Round"), WHITE, (Color){ 254, 243, 199, 255 }, (Color){ 15, 23, 42, 255 }, 18, false)) {
        StartNewRound(false);
    }
    if (DrawButton((Rectangle){ px + 24, 636, pw - 48, 48 }, Tr("Ve Menu Chinh (ESC)", "Main Menu (ESC)"), (Color){ 254, 226, 226, 255 }, (Color){ 254, 202, 202, 255 }, (Color){ 185, 28, 28, 255 }, 19, false)) {
        CurrentScreen = SCR_MAIN_MENU;
    }

    // End-of-Round / Match Overlay
    if (RoundWinner != 2) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 15, 23, 42, 110 });
        Rectangle modal = { 390, 230, 500, 270 };
        DrawCard(modal, WHITE, (Color){ 37, 99, 235, 255 }, 0.1f);

        int winsNeeded = (BestOfMode > 0) ? (BestOfMode / 2 + 1) : 999999;
        bool matchOver = (GameMode == 1 && BestOfMode > 0 && (Score1 >= winsNeeded || Score2 >= winsNeeded));

        char winTitle[128];
        if (RoundWinner == -1) sprintf(winTitle, "%s %s!", Player1_name, Tr("THANG!", "WINS!"));
        else if (RoundWinner == 1) sprintf(winTitle, "%s %s!", Player2_name, Tr("THANG!", "WINS!"));
        else sprintf(winTitle, "%s", Tr("HAI BEN HOA NHAU!", "IT'S A DRAW!"));

        DrawTextCentered(winTitle, (Rectangle){ modal.x, modal.y + 30, modal.width, 40 }, 28, (Color){ 15, 23, 42, 255 });

        if (matchOver) {
            char champ[128];
            sprintf(champ, Tr("Vo dich Bo%d (%d - %d)!", "Bo%d Champion (%d - %d)!"), BestOfMode, Score1, Score2);
            DrawTextCentered(champ, (Rectangle){ modal.x, modal.y + 84, modal.width, 30 }, 20, (Color){ 16, 185, 129, 255 });
        } else {
            char sc[64];
            sprintf(sc, "%s: %d  -  %d", Tr("Ti so", "Score"), Score1, Score2);
            DrawTextCentered(sc, (Rectangle){ modal.x, modal.y + 84, modal.width, 30 }, 20, (Color){ 71, 85, 105, 255 });
        }

        const char* nextLbl = matchOver ? Tr("Tran Moi", "New Match") : Tr("Van Tiep Theo", "Next Round");
        if (DrawButton((Rectangle){ modal.x + 40, modal.y + 180, 200, 50 }, nextLbl, (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 19, false)) {
            StartNewRound(matchOver);
        }
        if (DrawButton((Rectangle){ modal.x + 260, modal.y + 180, 200, 50 }, Tr("Menu Chinh", "Main Menu"), (Color){ 241, 245, 249, 255 }, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 19, false)) {
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

    // Save Game Modal
    if (ShowSaveModal) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 15, 23, 42, 130 });
        Rectangle modal = { 380, 220, 520, 280 };
        DrawCard(modal, WHITE, (Color){ 37, 99, 235, 255 }, 0.1f);
        DrawTextU(Tr("LUU VAN CO", "SAVE GAME"), modal.x + 30, modal.y + 24, 24, (Color){ 15, 23, 42, 255 });
        DrawTextU(Tr("Nhap ten file (khong can .txt):", "Enter save name (without .txt):"), modal.x + 30, modal.y + 68, 17, (Color){ 71, 85, 105, 255 });

        Rectangle box = { modal.x + 30, modal.y + 100, 460, 44 };
        DrawRectangleRounded(box, 0.2f, 6, (Color){ 248, 250, 252, 255 });
        DrawRectangleRoundedLinesEx(box, 0.2f, 6, 2.0f, (Color){ 37, 99, 235, 255 });
        DrawTextU(SaveInputBuf, box.x + 12, box.y + 12, 19, (Color){ 15, 23, 42, 255 });
        HandleTextInput(SaveInputBuf, 48);

        if (strlen(SaveStatusMsg) > 0) {
            DrawTextU(SaveStatusMsg, modal.x + 30, modal.y + 156, 16, SaveStatusError ? RED : (Color){ 16, 185, 129, 255 });
        }

        if (DrawButton((Rectangle){ modal.x + 30, modal.y + 204, 210, 46 }, Tr("Huy", "Cancel"), (Color){ 241, 245, 249, 255 }, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 18, false) || IsKeyPressed(KEY_ESCAPE)) {
            ShowSaveModal = false;
        }
        if (DrawButton((Rectangle){ modal.x + 280, modal.y + 204, 210, 46 }, Tr("Luu Ngay", "Save"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 18, false) || IsKeyPressed(KEY_ENTER)) {
            if (strlen(SaveInputBuf) > 0) {
                char fname[100];
                sprintf(fname, "%s.txt", SaveInputBuf);
                int count = GetSavedFileList(FileName, MAX_SAVES);
                bool existsInList = false;
                for (int i = 0; i < count; i++) {
                    if (strcmp(FileName[i], fname) == 0) existsInList = true;
                }
                if (!existsInList && count >= MAX_SAVES) {
                    strcpy(SaveStatusMsg, Tr("Da dat toi da 20 file save!", "Max 20 save files reached!"));
                    SaveStatusError = true;
                } else if (SaveData(fname)) {
                    if (!existsInList) {
                        FILE* gf = fopen("gamelist.txt", "a");
                        if (gf) { fprintf(gf, "%s\n", fname); fclose(gf); }
                    }
                    ShowSaveModal = false;
                }
            }
        }
    }
}

// ============================================================================
// Screen: Load Game (Up to 20 files, rectangular cards, scrollbar)
// ============================================================================
static void UpdateDrawLoadGame() {
    ClearBackground((Color){ 241, 245, 249, 255 });
    DrawCard((Rectangle){ 100, 32, 1080, 696 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.05f);

    DrawTextU(Tr("DANH SACH VAN CO DA LUU (TOI DA 20)", "SAVED GAMES (MAX 20)"), 140, 56, 26, (Color){ 15, 23, 42, 255 });
    if (DrawButton((Rectangle){ 1010, 48, 130, 42 }, Tr("Quay Lai", "Back"), (Color){ 241, 245, 249, 255 }, (Color){ 226, 232, 240, 255 }, (Color){ 15, 23, 42, 255 }, 18, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = ReturnScreenFromLoad;
        return;
    }

    int count = GetSavedFileList(FileName, MAX_SAVES);
    Rectangle listArea = { 130, 110, 990, 590 };

    if (count == 0) {
        DrawTextCentered(Tr("Chua co file luu nao!", "No saved games found!"), listArea, 24, (Color){ 100, 116, 139, 255 });
        return;
    }

    float cardH = 104, gap = 14;
    float contentH = count * (cardH + gap);
    float maxScroll = (contentH > listArea.height) ? (contentH - listArea.height) : 0.0f;

    float wheel = GetMouseWheelMove();
    LoadScrollOffset -= wheel * 42.0f;
    if (LoadScrollOffset < 0) LoadScrollOffset = 0;
    if (LoadScrollOffset > maxScroll) LoadScrollOffset = maxScroll;

    BeginScissorMode((int)listArea.x, (int)listArea.y, (int)listArea.width, (int)listArea.height);
    for (int i = 0; i < count; i++) {
        float cy = listArea.y + i * (cardH + gap) - LoadScrollOffset;
        if (cy + cardH < listArea.y || cy > listArea.y + listArea.height) continue;

        Rectangle card = { listArea.x + 6, cy + 2, listArea.width - 28, cardH };
        DrawCard(card, (Color){ 248, 250, 252, 255 }, (Color){ 203, 213, 225, 255 }, 0.1f);

        SaveMeta meta;
        if (GetSaveMetadata(FileName[i], &meta)) {
            DrawTextU(meta.filename, card.x + 20, card.y + 14, 21, (Color){ 37, 99, 235, 255 });

            char modeStr[64];
            if (meta.gameMode == 1) {
                if (meta.bestOfMode > 0) sprintf(modeStr, "PvP (Bo%d)", meta.bestOfMode);
                else sprintf(modeStr, "PvP");
            } else {
                sprintf(modeStr, "PvE (%s)", meta.botMode == 1 ? Tr("De", "Easy") : (meta.botMode == 2 ? Tr("TB", "Med") : Tr("Kho", "Hard")));
            }
            char infoLine1[160];
            sprintf(infoLine1, "%s  |  %s (%d) vs (%d) %s", modeStr, meta.p1Name, meta.score1, meta.score2, meta.p2Name);
            DrawTextU(infoLine1, card.x + 20, card.y + 44, 17, (Color){ 51, 65, 85, 255 });

            char infoLine2[128];
            sprintf(infoLine2, "%s: %02d:%02d   |   %s: %s", Tr("Thoi gian choi", "Playtime"), meta.playtimeSec / 60, meta.playtimeSec % 60, Tr("Ngay luu", "Saved"), meta.saveDate);
            DrawTextU(infoLine2, card.x + 20, card.y + 70, 15, (Color){ 100, 116, 139, 255 });
        } else {
            DrawTextU(FileName[i], card.x + 20, card.y + 38, 20, (Color){ 15, 23, 42, 255 });
        }

        if (DrawButton((Rectangle){ card.x + card.width - 220, card.y + 28, 100, 44 }, Tr("Tai", "Load"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 18, false)) {
            if (LoadData(FileName[i])) {
                StartGame();
                CurrentScreen = SCR_GAMEPLAY;
                EndScissorMode();
                return;
            }
        }
        if (DrawButton((Rectangle){ card.x + card.width - 110, card.y + 28, 90, 44 }, Tr("Xoa", "Del"), (Color){ 254, 226, 226, 255 }, (Color){ 252, 165, 165, 255 }, (Color){ 185, 28, 28, 255 }, 18, false)) {
            DeleteSaveFile(FileName[i]);
            EndScissorMode();
            return;
        }
    }
    EndScissorMode();

    // Scrollbar when saves overflow
    if (maxScroll > 0.0f) {
        Rectangle track = { listArea.x + listArea.width + 6, listArea.y, 14, listArea.height };
        DrawRectangleRounded(track, 0.5f, 4, (Color){ 226, 232, 240, 255 });
        float thumbH = (listArea.height / contentH) * listArea.height;
        if (thumbH < 40) thumbH = 40;
        float thumbY = track.y + (LoadScrollOffset / maxScroll) * (track.height - thumbH);
        Rectangle thumb = { track.x, thumbY, track.width, thumbH };
        DrawRectangleRounded(thumb, 0.5f, 4, (Color){ 100, 116, 139, 255 });

        Vector2 mp = GetMousePosition();
        if (CheckCollisionPointRec(mp, track) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) DraggingScrollbar = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) DraggingScrollbar = false;
        if (DraggingScrollbar) {
            float rel = (mp.y - track.y - thumbH * 0.5f) / (track.height - thumbH);
            if (rel < 0) rel = 0; if (rel > 1) rel = 1;
            LoadScrollOffset = rel * maxScroll;
        }
    }
}

// ============================================================================
// Screen: Settings (Volume Slider, Language, Font, Music Track)
// ============================================================================
static bool DraggingVol = false;

static void UpdateDrawSettings() {
    ClearBackground((Color){ 241, 245, 249, 255 });
    DrawCard((Rectangle){ 220, 56, 840, 648 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.06f);
    DrawTextU(Tr("CAI DAT HE THONG", "SETTINGS"), 270, 84, 28, (Color){ 15, 23, 42, 255 });

    // 1. Language
    DrawTextU(Tr("Ngon ngu / Language:", "Language:"), 270, 150, 20, (Color){ 51, 65, 85, 255 });
    if (DrawButton((Rectangle){ 560, 142, 180, 42 }, "Tieng Viet", (Color){ 248, 250, 252, 255 }, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, Language == 0)) {
        Language = 0; SaveSettings();
    }
    if (DrawButton((Rectangle){ 760, 142, 180, 42 }, "English", (Color){ 248, 250, 252, 255 }, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, Language == 1)) {
        Language = 1; SaveSettings();
    }

    // 2. Music On/Off
    DrawTextU(Tr("Nhac nen:", "Background Music:"), 270, 222, 20, (Color){ 51, 65, 85, 255 });
    if (DrawButton((Rectangle){ 560, 214, 180, 42 }, MusicEnabled ? Tr("DANG BAT", "ENABLED") : Tr("DANG TAT", "DISABLED"),
                   MusicEnabled ? (Color){ 220, 252, 231, 255 } : (Color){ 254, 226, 226, 255 },
                   (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 18, false)) {
        ToggleMusic();
    }

    // 3. Volume Slider
    DrawTextU(Tr("Am luong nhac:", "Music Volume:"), 270, 294, 20, (Color){ 51, 65, 85, 255 });
    Rectangle sliderTrack = { 560, 300, 320, 12 };
    DrawRectangleRounded(sliderTrack, 0.5f, 4, (Color){ 226, 232, 240, 255 });
    DrawRectangleRounded((Rectangle){ sliderTrack.x, sliderTrack.y, sliderTrack.width * MusicVolume, sliderTrack.height }, 0.5f, 4, (Color){ 37, 99, 235, 255 });
    float knobX = sliderTrack.x + sliderTrack.width * MusicVolume;
    DrawCircleV((Vector2){ knobX, sliderTrack.y + 6 }, 11, (Color){ 37, 99, 235, 255 });
    char volPct[16]; sprintf(volPct, "%d%%", (int)roundf(MusicVolume * 100));
    DrawTextU(volPct, 898, 294, 18, (Color){ 51, 65, 85, 255 });

    Vector2 mp = GetMousePosition();
    Rectangle sliderHit = { sliderTrack.x - 10, sliderTrack.y - 14, sliderTrack.width + 20, 40 };
    if (CheckCollisionPointRec(mp, sliderHit) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) DraggingVol = true;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (DraggingVol) SaveSettings();
        DraggingVol = false;
    }
    if (DraggingVol) {
        float v = (mp.x - sliderTrack.x) / sliderTrack.width;
        SetMusicVol(v);
    }

    // 4. Music Track Selector
    DrawTextU(Tr("Bai nhac (music/):", "Music Track (music/):"), 270, 366, 20, (Color){ 51, 65, 85, 255 });
    const char* curTrack = (MusicCount > 0) ? MusicNames[SelectedMusicIndex] : Tr("Khong co file nhac", "No tracks found");
    DrawCard((Rectangle){ 615, 358, 270, 42 }, (Color){ 248, 250, 252, 255 }, (Color){ 203, 213, 225, 255 }, 0.2f);
    DrawTextCentered(curTrack, (Rectangle){ 615, 358, 270, 42 }, 17, (Color){ 15, 23, 42, 255 });
    if (MusicCount > 1) {
        if (DrawButton((Rectangle){ 560, 358, 45, 42 }, "<", WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            SelectedMusicIndex = (SelectedMusicIndex - 1 + MusicCount) % MusicCount;
            if (MusicEnabled) StartBackgroundMusic();
            SaveSettings();
        }
        if (DrawButton((Rectangle){ 895, 358, 45, 42 }, ">", WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            SelectedMusicIndex = (SelectedMusicIndex + 1) % MusicCount;
            if (MusicEnabled) StartBackgroundMusic();
            SaveSettings();
        }
    }

    // 5. Font Selector
    DrawTextU(Tr("Font chu (fonts/):", "Font (fonts/):"), 270, 438, 20, (Color){ 51, 65, 85, 255 });
    const char* curFont = (FontCount > 0) ? FontNames[SelectedFontIndex] : "Default";
    DrawCard((Rectangle){ 615, 430, 270, 42 }, (Color){ 248, 250, 252, 255 }, (Color){ 203, 213, 225, 255 }, 0.2f);
    DrawTextCentered(curFont, (Rectangle){ 615, 430, 270, 42 }, 17, (Color){ 15, 23, 42, 255 });
    if (FontCount > 1) {
        if (DrawButton((Rectangle){ 560, 430, 45, 42 }, "<", WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            SelectedFontIndex = (SelectedFontIndex - 1 + FontCount) % FontCount;
            LoadSelectedFont();
            SaveSettings();
        }
        if (DrawButton((Rectangle){ 895, 430, 45, 42 }, ">", WHITE, (Color){ 219, 234, 254, 255 }, (Color){ 15, 23, 42, 255 }, 20, false)) {
            SelectedFontIndex = (SelectedFontIndex + 1) % FontCount;
            LoadSelectedFont();
            SaveSettings();
        }
    }

    DrawTextU(Tr("Meo Dev: Them file .ttf/.otf vao thu muc fonts/ va .wav/.mp3/.ogg vao music/.", "Dev Tip: Drop .ttf/.otf into fonts/ and .wav/.mp3/.ogg into music/."), 270, 510, 15, (Color){ 100, 116, 139, 255 });

    if (DrawButton((Rectangle){ 540, 610, 200, 50 }, Tr("Quay Lai", "Back"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: Statistics
// ============================================================================
static void UpdateDrawStats() {
    ClearBackground((Color){ 241, 245, 249, 255 });
    DrawCard((Rectangle){ 180, 48, 920, 664 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.06f);
    DrawTextU(Tr("THONG KE TRAN DAU", "MATCH STATISTICS"), 230, 76, 28, (Color){ 15, 23, 42, 255 });

    float p1WinRate = (Stats.totalGames > 0) ? (100.0f * Stats.p1Wins / Stats.totalGames) : 0.0f;
    float p2WinRate = (Stats.totalGames > 0) ? (100.0f * (Stats.p2Wins + Stats.botWins) / Stats.totalGames) : 0.0f;
    float drawRate = (Stats.totalGames > 0) ? (100.0f * Stats.draws / Stats.totalGames) : 0.0f;

    char buf[128];
    const char* rows[8];
    static char lines[8][128];
    sprintf(lines[0], "%s: %d  (PvP: %d  |  PvE: %d)", Tr("Tong so van da choi", "Total Games Played"), Stats.totalGames, Stats.pvpGames, Stats.pveGames);
    sprintf(lines[1], "%s: %d  (%.1f%%)", Tr("Nguoi choi 1 (X) thang", "Player 1 (X) Wins"), Stats.p1Wins, p1WinRate);
    sprintf(lines[2], "%s: %d  (PvP P2: %d  |  Bot: %d  -  %.1f%%)", Tr("Phe O thang", "O Side Wins"), Stats.p2Wins + Stats.botWins, Stats.p2Wins, Stats.botWins, p2WinRate);
    sprintf(lines[3], "%s: %d  (%.1f%%)", Tr("So van hoa", "Draws"), Stats.draws, drawRate);
    sprintf(lines[4], "%s: %d / %d / %d", Tr("Thang Bot (De / TB / Kho)", "Bot Wins (Easy / Med / Hard)"), Stats.pveEasyWins, Stats.pveMedWins, Stats.pveHardWins);
    sprintf(lines[5], "%s: %d", Tr("Tong so nuoc da danh", "Total Moves Played"), Stats.totalMoves);
    sprintf(lines[6], "%s: %02d:%02d", Tr("Tong thoi gian choi", "Total Playtime"), Stats.totalPlaytimeSec / 60, Stats.totalPlaytimeSec % 60);
    float avgMoves = (Stats.totalGames > 0) ? ((float)Stats.totalMoves / Stats.totalGames) : 0.0f;
    sprintf(lines[7], "%s: %.1f", Tr("Trung binh nuoc di / van", "Avg Moves / Game"), avgMoves);

    for (int i = 0; i < 8; i++) {
        rows[i] = lines[i];
        DrawCard((Rectangle){ 230, 130.0f + i * 52.0f, 820, 42 }, (Color){ 248, 250, 252, 255 }, (Color){ 226, 232, 240, 255 }, 0.2f);
        DrawTextU(rows[i], 250, 141.0f + i * 52.0f, 18, (Color){ 30, 41, 59, 255 });
    }

    // Visual Win-Rate Bar
    DrawTextU(Tr("Ty le thang X / Hoa / O:", "Win Rate Bar (X / Draw / O):"), 230, 560, 17, (Color){ 71, 85, 105, 255 });
    Rectangle bar = { 230, 588, 820, 22 };
    DrawRectangleRounded(bar, 0.4f, 6, (Color){ 226, 232, 240, 255 });
    if (Stats.totalGames > 0) {
        float w1 = bar.width * (p1WinRate / 100.0f);
        float wd = bar.width * (drawRate / 100.0f);
        float w2 = bar.width - w1 - wd;
        if (w1 > 0) DrawRectangle((int)bar.x, (int)bar.y, (int)w1, (int)bar.height, (Color){ 220, 38, 38, 255 });
        if (wd > 0) DrawRectangle((int)(bar.x + w1), (int)bar.y, (int)wd, (int)bar.height, (Color){ 148, 163, 184, 255 });
        if (w2 > 0) DrawRectangle((int)(bar.x + w1 + wd), (int)bar.y, (int)w2, (int)bar.height, (Color){ 37, 99, 235, 255 });
    }
    (void)buf;

    if (DrawButton((Rectangle){ 230, 636, 220, 48 }, Tr("Xoa Thong Ke", "Reset Stats"), (Color){ 254, 226, 226, 255 }, (Color){ 252, 165, 165, 255 }, (Color){ 185, 28, 28, 255 }, 18, false)) {
        ResetStats();
    }
    if (DrawButton((Rectangle){ 850, 636, 200, 48 }, Tr("Quay Lai", "Back"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 19, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: How To Play & About
// ============================================================================
static void UpdateDrawInfoScreen(bool isAbout) {
    ClearBackground((Color){ 241, 245, 249, 255 });
    DrawCard((Rectangle){ 220, 80, 840, 580 }, WHITE, (Color){ 203, 213, 225, 255 }, 0.06f);

    if (!isAbout) {
        DrawTextU(Tr("HUONG DAN CHOI CARO", "HOW TO PLAY CARO"), 270, 110, 28, (Color){ 15, 23, 42, 255 });
        const char* lines[6] = {
            Tr("1. Ban co 15x15. Nguoi choi 1 danh X (Do), Nguoi choi 2 / Bot danh O (Xanh).", "1. 15x15 board. Player 1 plays X (Red), Player 2 / Bot plays O (Blue)."),
            Tr("2. Dung chuot trai click vao o trong hoac dung WASD / Mui ten + Enter.", "2. Left-click an empty cell or use WASD / Arrow keys + Enter."),
            Tr("3. Ai xep duoc 5 quan lien tiep theo hang ngang, doc, cheo se thang.", "3. First to get 5 consecutive pieces horizontally, vertically, or diagonally wins."),
            Tr("4. Moi luot co 30 giay suy nghi. Het gio may se tu danh ngau nhien!", "4. Each turn has a 30-second timer. Timeout triggers a random move!"),
            Tr("5. Ho tro dau PvP (Bo1, Bo3, Bo5, Bo7) va PvE (De, Trung binh, Kho).", "5. Supports PvP (Bo1, Bo3, Bo5, Bo7) and PvE (Easy, Medium, Hard)."),
            Tr("6. Nhan [L] de luu van co, [T] de tai lai van co bat ky luc nao.", "6. Press [L] to save or [T] to load a game at any time.")
        };
        for (int i = 0; i < 6; i++) DrawTextU(lines[i], 270, 180.0f + i * 52.0f, 18, (Color){ 51, 65, 85, 255 });
    } else {
        DrawTextU(Tr("THONG TIN DO AN", "ABOUT PROJECT"), 270, 110, 28, (Color){ 15, 23, 42, 255 });
        const char* lines[5] = {
            Tr("Do an mon: Co So Lap Trinh - HCMUS", "Course Project: Introduction to Programming - HCMUS"),
            Tr("Kien truc: MVC (model.cpp, view.cpp, control.cpp, main.cpp)", "Architecture: MVC (model.cpp, view.cpp, control.cpp, main.cpp)"),
            Tr("Giao dien do hoa: Raylib 5.5 (Ho tro chuot, ban phim, am thanh, font)", "Graphics UI: Raylib 5.5 (Mouse, Keyboard, Audio, Custom Fonts)"),
            Tr("Tinh nang: PvP BoN, PvE Minimax Alpha-Beta, Save/Load 20 slot, Thong ke.", "Features: PvP BoN, PvE Minimax Alpha-Beta, 20-slot Save/Load, Statistics."),
            Tr("Chuc ban choi game vui ve!", "Have fun playing!")
        };
        for (int i = 0; i < 5; i++) DrawTextU(lines[i], 270, 180.0f + i * 56.0f, 19, (Color){ 51, 65, 85, 255 });
    }

    if (DrawButton((Rectangle){ 540, 560, 200, 50 }, Tr("Quay Lai", "Back"), (Color){ 37, 99, 235, 255 }, (Color){ 29, 78, 216, 255 }, WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Main Loop Entry Point
// ============================================================================
void Play() {
    LoadStats();
    CurrentScreen = SCR_MAIN_MENU;
    ShouldExitApp = false;

    while (!WindowShouldClose() && !ShouldExitApp) {
        UpdateMusicLoop();

        BeginDrawing();
        switch (CurrentScreen) {
            case SCR_MAIN_MENU:      UpdateDrawMainMenu(); break;
            case SCR_NEW_GAME_SETUP: UpdateDrawNewGameSetup(); break;
            case SCR_GAMEPLAY:       UpdateDrawGameplay(); break;
            case SCR_LOAD_GAME:      UpdateDrawLoadGame(); break;
            case SCR_SETTINGS:       UpdateDrawSettings(); break;
            case SCR_STATS:          UpdateDrawStats(); break;
            case SCR_HOW_TO_PLAY:    UpdateDrawInfoScreen(false); break;
            case SCR_ABOUT:          UpdateDrawInfoScreen(true); break;
        }
        EndDrawing();
    }
}
