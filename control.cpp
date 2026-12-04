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
#define CELL_SIZE 38
#define BOARD_PX (BOARD_SIZE * CELL_SIZE)
#define BOARD_ORIGIN_X ((SCREEN_W - BOARD_PX) / 2)
#define BOARD_ORIGIN_Y 126

typedef struct _POINT { int x, y, c; } _POINT;
extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int _COMMAND;
extern int _X, _Y;
extern int Score1, Score2, Step1, Step2;
extern int isLoadGame, GameMode, BotMode, BestOfMode;
extern int Streak1, Streak2, MatchDraws;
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
void DrawFestiveBackground(bool isMenu);
void DrawCard(Rectangle r, Color bg, Color border, float roundness);
bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active);
bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active);
const char* GetAvatarName(int id);
void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent);
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]);
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int score, int losses, int steps, int streak, int targetStreak, int totalRounds, bool isX, bool isActiveTurn);

enum AppScreen {
    SCR_MAIN_MENU = 0,
    SCR_MODE_SELECT,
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
static int ActiveTextBox = 0; // 0: none, 1: P1 name, 2: P2 name, 3: Consecutive wins input
static char StreakInputBuf[8] = "3";

// ============================================================================
// Text Input Helpers
// ============================================================================
static void HandleTextInput(char* buf, int maxLen, bool digitsOnly) {
    int key = GetCharPressed();
    while (key > 0) {
        bool ok = digitsOnly ? (key >= '0' && key <= '9') : (key >= 32 && key <= 125);
        if (ok) {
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
            Streak1++;
            Streak2 = 0;
            HasWinLine = GetWinningLine(-1, WinLineCoords);
        } else if (res == 1) {
            Score2++;
            Streak2++;
            Streak1 = 0;
            HasWinLine = GetWinningLine(1, WinLineCoords);
        } else {
            MatchDraws++;
            Streak1 = 0;
            Streak2 = 0;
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
// Screen: Main Menu (Image 1 Layout - Left Sidebar + Only "CARO" title)
// ============================================================================
static void UpdateDrawMainMenu() {
    DrawFestiveBackground(true);

    // ONLY "CARO" title on top-left (no subtitle!)
    const char* title = "CARO";
    float tw = MeasureTextU(title, 66);
    float tx = 195 - tw * 0.5f;
    DrawTextU(title, tx + 3, 75, 66, (Color){ 80, 12, 12, 255 });
    DrawTextU(title, tx, 72, 66, (Color){ 255, 204, 77, 255 });

    const char* labels[7] = {
        Tr("Game Moi", "New Game"),
        Tr("Tiep Tuc", "Load Game"),
        Tr("Thong Ke", "Statistics"),
        Tr("Tac Gia", "About"),
        Tr("Huong Dan", "How To Play"),
        Tr("Cai Dat", "Settings"),
        Tr("Thoat", "Exit")
    };

    float startY = 190;
    float btnW = 280;
    float btnH = 58;
    float gap = 16;
    for (int i = 0; i < 7; i++) {
        Rectangle r = { 55, startY + i * (btnH + gap), btnW, btnH };
        if (DrawCrimsonButton(r, labels[i], 22, false)) {
            if (i == 0) { CurrentScreen = SCR_MODE_SELECT; }
            else if (i == 1) { ReturnScreenFromLoad = SCR_MAIN_MENU; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME; }
            else if (i == 2) { CurrentScreen = SCR_STATS; }
            else if (i == 3) { CurrentScreen = SCR_ABOUT; }
            else if (i == 4) { CurrentScreen = SCR_HOW_TO_PLAY; }
            else if (i == 5) { CurrentScreen = SCR_SETTINGS; }
            else if (i == 6) { ShouldExitApp = true; }
        }
    }
}

// ============================================================================
// Screen: Step 1 of New Game - Choose Mode (PvP or PvE Difficulty)
// ============================================================================
static void UpdateDrawModeSelect() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 260, 110, 760, 540 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);

    const char* hdr = Tr("CHON CHE DO CHOI", "SELECT GAME MODE");
    DrawTextCentered(hdr, (Rectangle){ 260, 138, 760, 44 }, 34, (Color){ 255, 214, 96, 255 });

    // PvP Button
    if (DrawCrimsonButton((Rectangle){ 370, 215, 540, 72 }, Tr("PvP - 2 NGUOI CHOI", "PvP - 2 PLAYERS"), 24, false)) {
        GameMode = 1;
        Player1_name[0] = '\0';
        Player2_name[0] = '\0';
        ActiveTextBox = 1;
        CurrentScreen = SCR_NEW_GAME_SETUP;
    }

    // PvE Section
    DrawTextCentered(Tr("HOAC DAU VOI MAY (PvE)", "OR PLAY VS BOT (PvE)"), (Rectangle){ 260, 312, 760, 32 }, 20, (Color){ 245, 210, 140, 255 });

    const char* botLabels[3] = {
        Tr("PvE - DE", "PvE - EASY"),
        Tr("PvE - TRUNG BINH", "PvE - MEDIUM"),
        Tr("PvE - KHO", "PvE - HARD")
    };
    for (int i = 0; i < 3; i++) {
        Rectangle r = { 320.0f + i * 220.0f, 365, 200, 76 };
        if (DrawCrimsonButton(r, botLabels[i], 20, false)) {
            GameMode = 2;
            BotMode = i + 1;
            Player1_name[0] = '\0';
            sprintf(Player2_name, "BOT");
            ActiveTextBox = 1;
            CurrentScreen = SCR_NEW_GAME_SETUP;
        }
    }

    if (DrawButton((Rectangle){ 520, 550, 240, 52 }, Tr("Quay Lai", "Back"), (Color){ 68, 36, 36, 255 }, (Color){ 100, 48, 46, 255 }, (Color){ 255, 244, 214, 255 }, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: Step 2 of New Game - Enter Names, Avatars, and Win Streak Target
// ============================================================================
static void UpdateDrawNewGameSetup() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 140, 48, 1000, 664 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);

    char hdr[64];
    if (GameMode == 1) sprintf(hdr, "%s", Tr("THIET LAP TRAN PvP", "PvP MATCH SETUP"));
    else sprintf(hdr, "PvE (%s)", BotMode == 1 ? Tr("DE", "EASY") : (BotMode == 2 ? Tr("TRUNG BINH", "MEDIUM") : Tr("KHO", "HARD")));
    DrawTextCentered(hdr, (Rectangle){ 140, 70, 1000, 42 }, 32, (Color){ 255, 214, 96, 255 });

    // Consecutive Wins Target Input Box
    DrawTextU(Tr("So tran thang lien tiep de win (0 = Tu do):", "Consecutive wins to win match (0 = Free):"), 190, 136, 20, (Color){ 255, 238, 200, 255 });
    Rectangle streakBox = { 820, 126, 120, 44 };
    bool streakAct = (ActiveTextBox == 3);
    DrawRectangleRounded(streakBox, 0.16f, 6, (Color){ 28, 14, 16, 255 });
    DrawRectangleRoundedLinesEx(streakBox, 0.16f, 6, streakAct ? 3.0f : 2.0f, streakAct ? (Color){ 255, 224, 96, 255 } : (Color){ 186, 146, 68, 220 });
    if (strlen(StreakInputBuf) > 0) {
        DrawTextCentered(StreakInputBuf, streakBox, 22, (Color){ 255, 244, 214, 255 });
    } else {
        DrawTextCentered("0", streakBox, 22, (Color){ 140, 110, 95, 200 });
    }
    if (CheckCollisionPointRec(GetMousePosition(), streakBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ActiveTextBox = 3;
    if (streakAct) HandleTextInput(StreakInputBuf, 3, true);

    // Player Cards (No "Player 1" / "Player 2" clutter!)
    for (int p = 0; p < 2; p++) {
        float px = (p == 0) ? 190.0f : 660.0f;
        Rectangle pCard = { px, 198, 430, 395 };
        Color accent = (p == 0) ? (Color){ 239, 68, 68, 255 } : (Color){ 59, 130, 246, 255 };
        DrawCard(pCard, (Color){ 58, 30, 32, 235 }, (Color){ 217, 167, 68, 220 }, 0.06f);

        const char* sideTag = (p == 0) ? Tr("PHE X", "SIDE X") : (GameMode == 2 ? "BOT (O)" : Tr("PHE O", "SIDE O"));
        DrawTextCentered(sideTag, (Rectangle){ px, 214, 430, 30 }, 22, accent);

        // Name box (clean empty input with placeholder)
        Rectangle nameBox = { px + 30, 260, 370, 46 };
        bool boxActive = (ActiveTextBox == p + 1);
        DrawRectangleRounded(nameBox, 0.16f, 6, (Color){ 28, 14, 16, 255 });
        DrawRectangleRoundedLinesEx(nameBox, 0.16f, 6, boxActive ? 3.0f : 2.0f, boxActive ? (Color){ 255, 224, 96, 255 } : (Color){ 186, 146, 68, 200 });
        char* namePtr = (p == 0) ? Player1_name : Player2_name;
        if (strlen(namePtr) > 0) {
            DrawTextU(namePtr, nameBox.x + 14, nameBox.y + 12, 20, (Color){ 255, 244, 214, 255 });
        } else {
            DrawTextU(Tr("Nhap ten...", "Enter name..."), nameBox.x + 14, nameBox.y + 12, 18, (Color){ 140, 110, 95, 200 });
        }
        if (CheckCollisionPointRec(GetMousePosition(), nameBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ActiveTextBox = p + 1;
        if (boxActive) HandleTextInput(namePtr, 20, false);

        // Avatar selector
        int* avPtr = (p == 0) ? &Player1_avatar : &Player2_avatar;
        DrawAvatar(*avPtr, px + 215, 420, 62, accent);
        const char* avName = GetAvatarName(*avPtr);
        DrawTextCentered(avName, (Rectangle){ px, 504, 430, 30 }, 19, (Color){ 255, 238, 200, 255 });

        if (DrawCrimsonButton((Rectangle){ px + 56, 396, 52, 48 }, "<", 24, false)) {
            *avPtr = (*avPtr + 5) % 6;
        }
        if (DrawCrimsonButton((Rectangle){ px + 322, 396, 52, 48 }, ">", 24, false)) {
            *avPtr = (*avPtr + 1) % 6;
        }
    }

    // Bottom buttons
    if (DrawButton((Rectangle){ 190, 624, 210, 54 }, Tr("Quay Lai", "Back"), (Color){ 68, 36, 36, 255 }, (Color){ 100, 48, 46, 255 }, (Color){ 255, 244, 214, 255 }, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MODE_SELECT;
    }
    if (DrawCrimsonButton((Rectangle){ 830, 624, 260, 54 }, Tr("BAT DAU", "START MATCH"), 24, true)) {
        if (strlen(Player1_name) == 0) strcpy(Player1_name, "X");
        if (strlen(Player2_name) == 0) strcpy(Player2_name, GameMode == 2 ? "BOT" : "O");
        BestOfMode = (strlen(StreakInputBuf) > 0) ? atoi(StreakInputBuf) : 0;
        if (BestOfMode < 0) BestOfMode = 0;
        isLoadGame = 0;
        StartGame();
        CurrentScreen = SCR_GAMEPLAY;
    }
}

// ============================================================================
// Screen: Gameplay (Image 2 Layout: Centered Board, Players on Left/Right, Top Timer)
// ============================================================================
static void UpdateDrawGameplay() {
    DrawFestiveBackground(false);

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
    if (mp.x >= BOARD_ORIGIN_X && mp.x < BOARD_ORIGIN_X + BOARD_PX &&
        mp.y >= BOARD_ORIGIN_Y && mp.y < BOARD_ORIGIN_Y + BOARD_PX) {
        hoverC = (int)((mp.x - BOARD_ORIGIN_X) / CELL_SIZE);
        hoverR = (int)((mp.y - BOARD_ORIGIN_Y) / CELL_SIZE);
    }

    if (RoundWinner == 2 && !ShowSaveModal && !(GameMode == 2 && !_TURN)) {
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

    // ---- TOP CENTER: Title + 30s Turn Timer Bar (above the board) ----
    const char* matchHdr = Tr("TRAN DAU", "MATCH");
    DrawTextCentered(matchHdr, (Rectangle){ (float)BOARD_ORIGIN_X, 14, (float)BOARD_PX, 38 }, 36, (Color){ 255, 204, 77, 255 });

    // Timer bar right below title, above board
    Rectangle timerFrame = { (float)BOARD_ORIGIN_X, 60, (float)BOARD_PX, 46 };
    DrawCard(timerFrame, (Color){ 42, 22, 24, 230 }, (Color){ 217, 167, 68, 220 }, 0.2f);
    char secBuf[32];
    sprintf(secBuf, "%s: %ds", Tr("THOI GIAN", "TIMER"), (int)ceilf(TurnTimeLeft > 0 ? TurnTimeLeft : 0));
    Color timerCol = (TurnTimeLeft <= 5.0f) ? (Color){ 239, 68, 68, 255 } : ((TurnTimeLeft <= 10.0f) ? (Color){ 245, 158, 11, 255 } : (Color){ 52, 211, 153, 255 });
    DrawTextU(secBuf, timerFrame.x + 16, timerFrame.y + 13, 18, timerCol);

    Rectangle barBg = { timerFrame.x + 190, timerFrame.y + 16, timerFrame.width - 210, 14 };
    DrawRectangleRounded(barBg, 0.5f, 6, (Color){ 24, 12, 14, 255 });
    float ratio = TurnTimeLeft / TURN_TIME_MAX;
    if (ratio < 0) ratio = 0; if (ratio > 1) ratio = 1;
    if (ratio > 0.01f) {
        DrawRectangleRounded((Rectangle){ barBg.x, barBg.y, barBg.width * ratio, barBg.height }, 0.5f, 6, timerCol);
    }

    // ---- CENTER: 15x15 Caro Board ----
    DrawBoardRaylib(CursorR, CursorC, hoverR, hoverC, HasWinLine, WinLineCoords);

    // ---- BOTTOM CENTER BAR: Mode + Streak Goal + Playtime ----
    Rectangle botBar = { (float)BOARD_ORIGIN_X, (float)(BOARD_ORIGIN_Y + BOARD_PX + 14), (float)BOARD_PX, 38 };
    DrawCard(botBar, (Color){ 110, 22, 22, 235 }, (Color){ 217, 167, 68, 230 }, 0.2f);
    char infoBot[128];
    if (BestOfMode > 0) {
        sprintf(infoBot, "%s: %d  |  %s: %02d:%02d", Tr("MUC TIEU THANG LIEN TIEP", "STREAK GOAL"), BestOfMode, Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    } else {
        sprintf(infoBot, "%s  |  %s: %02d:%02d", Tr("CHE DO TU DO", "FREE PLAY"), Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    }
    DrawTextCentered(infoBot, botBar, 17, (Color){ 255, 240, 200, 255 });

    // ---- LEFT SIDE: Player 1 Portrait Card + Individual Stats + Buttons ----
    int totalRounds = Score1 + Score2 + MatchDraws;
    DrawPlayerSideCard((Rectangle){ 26, 130, 296, 446 }, Player1_name, Player1_avatar, Score1, Score2, Step1, Streak1, BestOfMode, totalRounds, true, _TURN && RoundWinner == 2);

    if (DrawCrimsonButton((Rectangle){ 26, 594, 142, 46 }, Tr("Luu (L)", "Save (L)"), 17, false)) {
        ShowSaveModal = true; SaveInputBuf[0] = '\0'; SaveStatusMsg[0] = '\0';
    }
    if (DrawCrimsonButton((Rectangle){ 180, 594, 142, 46 }, Tr("Tai (T)", "Load (T)"), 17, false)) {
        ReturnScreenFromLoad = SCR_GAMEPLAY; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME;
    }
    if (DrawButton((Rectangle){ 26, 654, 296, 46 }, Tr("<< Thoat (ESC)", "<< Exit (ESC)"), (Color){ 88, 22, 24, 255 }, (Color){ 135, 30, 32, 255 }, (Color){ 255, 244, 214, 255 }, 18, false)) {
        CurrentScreen = SCR_MAIN_MENU;
    }

    // ---- RIGHT SIDE: Player 2 / Bot Portrait Card + Individual Stats + Buttons ----
    DrawPlayerSideCard((Rectangle){ 958, 130, 296, 446 }, Player2_name, Player2_avatar, Score2, Score1, Step2, Streak2, BestOfMode, totalRounds, false, !_TURN && RoundWinner == 2);

    const char* mLbl = MusicEnabled ? Tr("Nhac: BAT", "Music: ON") : Tr("Nhac: TAT", "Music: OFF");
    if (DrawCrimsonButton((Rectangle){ 958, 594, 142, 46 }, mLbl, 16, false)) {
        ToggleMusic();
    }
    if (DrawCrimsonButton((Rectangle){ 1112, 594, 142, 46 }, Tr("Van Moi", "Restart"), 16, false)) {
        StartNewRound(false);
    }
    if (DrawCrimsonButton((Rectangle){ 958, 654, 296, 46 }, Tr("Cai Dat", "Settings"), 18, false)) {
        CurrentScreen = SCR_SETTINGS;
    }

    // ---- End-of-Round / Consecutive Streak Champion Overlay ----
    if (RoundWinner != 2) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 6, 8, 150 });
        Rectangle modal = { 380, 225, 520, 290 };
        DrawCard(modal, (Color){ 46, 22, 24, 250 }, (Color){ 255, 214, 96, 255 }, 0.08f);

        bool matchOver = (BestOfMode > 0 && (Streak1 >= BestOfMode || Streak2 >= BestOfMode));

        char winTitle[128];
        if (RoundWinner == -1) sprintf(winTitle, "%s %s!", Player1_name, Tr("THANG!", "WINS!"));
        else if (RoundWinner == 1) sprintf(winTitle, "%s %s!", Player2_name, Tr("THANG!", "WINS!"));
        else sprintf(winTitle, "%s", Tr("HAI BEN HOA NHAU!", "IT'S A DRAW!"));

        DrawTextCentered(winTitle, (Rectangle){ modal.x, modal.y + 28, modal.width, 42 }, 30, (Color){ 255, 214, 96, 255 });

        if (matchOver) {
            char champ[128];
            sprintf(champ, Tr("CHIEN THANG HOAN TOAN! (%d tran lien tiep)", "MATCH CHAMPION! (%d wins in a row)"), BestOfMode);
            DrawTextCentered(champ, (Rectangle){ modal.x, modal.y + 84, modal.width, 32 }, 18, (Color){ 134, 239, 172, 255 });
        } else {
            char sc[96];
            if (BestOfMode > 0) sprintf(sc, "%s: %d - %d  |  %s: %d / %d", Tr("Ti so", "Score"), Score1, Score2, Tr("Chuoi", "Streak"), (RoundWinner == -1 ? Streak1 : Streak2), BestOfMode);
            else sprintf(sc, "%s: %d - %d", Tr("Ti so", "Score"), Score1, Score2);
            DrawTextCentered(sc, (Rectangle){ modal.x, modal.y + 84, modal.width, 32 }, 19, (Color){ 255, 244, 214, 255 });
        }

        const char* nextLbl = matchOver ? Tr("Tran Moi", "New Match") : Tr("Van Tiep Theo", "Next Round");
        if (DrawCrimsonButton((Rectangle){ modal.x + 40, modal.y + 196, 210, 52 }, nextLbl, 19, true)) {
            StartNewRound(matchOver);
        }
        if (DrawButton((Rectangle){ modal.x + 270, modal.y + 196, 210, 52 }, Tr("Menu Chinh", "Main Menu"), (Color){ 68, 36, 36, 255 }, (Color){ 100, 48, 46, 255 }, (Color){ 255, 244, 214, 255 }, 19, false)) {
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

    // ---- Save Game Modal ----
    if (ShowSaveModal) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 6, 8, 160 });
        Rectangle modal = { 380, 220, 520, 280 };
        DrawCard(modal, (Color){ 46, 22, 24, 250 }, (Color){ 255, 214, 96, 255 }, 0.08f);
        DrawTextU(Tr("LUU VAN CO", "SAVE GAME"), modal.x + 30, modal.y + 24, 24, (Color){ 255, 214, 96, 255 });
        DrawTextU(Tr("Nhap ten file (khong can .txt):", "Enter save name (without .txt):"), modal.x + 30, modal.y + 68, 17, (Color){ 255, 238, 200, 255 });

        Rectangle box = { modal.x + 30, modal.y + 100, 460, 44 };
        DrawRectangleRounded(box, 0.16f, 6, (Color){ 28, 14, 16, 255 });
        DrawRectangleRoundedLinesEx(box, 0.16f, 6, 2.0f, (Color){ 255, 214, 96, 255 });
        DrawTextU(SaveInputBuf, box.x + 12, box.y + 12, 19, (Color){ 255, 244, 214, 255 });
        HandleTextInput(SaveInputBuf, 48, false);

        if (strlen(SaveStatusMsg) > 0) {
            DrawTextU(SaveStatusMsg, modal.x + 30, modal.y + 156, 16, SaveStatusError ? (Color){ 252, 165, 165, 255 } : (Color){ 134, 239, 172, 255 });
        }

        if (DrawButton((Rectangle){ modal.x + 30, modal.y + 204, 210, 46 }, Tr("Huy", "Cancel"), (Color){ 68, 36, 36, 255 }, (Color){ 100, 48, 46, 255 }, (Color){ 255, 244, 214, 255 }, 18, false) || IsKeyPressed(KEY_ESCAPE)) {
            ShowSaveModal = false;
        }
        if (DrawCrimsonButton((Rectangle){ modal.x + 280, modal.y + 204, 210, 46 }, Tr("Luu Ngay", "Save"), 18, true) || IsKeyPressed(KEY_ENTER)) {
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
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 100, 32, 1080, 696 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);

    DrawTextU(Tr("DANH SACH VAN CO DA LUU (TOI DA 20)", "SAVED GAMES (MAX 20)"), 140, 56, 26, (Color){ 255, 214, 96, 255 });
    if (DrawCrimsonButton((Rectangle){ 1010, 48, 130, 42 }, Tr("Quay Lai", "Back"), 18, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = ReturnScreenFromLoad;
        return;
    }

    int count = GetSavedFileList(FileName, MAX_SAVES);
    Rectangle listArea = { 130, 110, 990, 590 };

    if (count == 0) {
        DrawTextCentered(Tr("Chua co file luu nao!", "No saved games found!"), listArea, 24, (Color){ 210, 180, 160, 255 });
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
        DrawCard(card, (Color){ 58, 30, 32, 235 }, (Color){ 186, 146, 68, 220 }, 0.08f);

        SaveMeta meta;
        if (GetSaveMetadata(FileName[i], &meta)) {
            DrawTextU(meta.filename, card.x + 20, card.y + 14, 21, (Color){ 255, 214, 96, 255 });

            char modeStr[64];
            if (meta.gameMode == 1) {
                if (meta.bestOfMode > 0) sprintf(modeStr, "PvP (Streak %d)", meta.bestOfMode);
                else sprintf(modeStr, "PvP");
            } else {
                sprintf(modeStr, "PvE (%s)", meta.botMode == 1 ? Tr("De", "Easy") : (meta.botMode == 2 ? Tr("TB", "Med") : Tr("Kho", "Hard")));
            }
            char infoLine1[160];
            sprintf(infoLine1, "%s  |  %s (%d) vs (%d) %s", modeStr, meta.p1Name, meta.score1, meta.score2, meta.p2Name);
            DrawTextU(infoLine1, card.x + 20, card.y + 44, 17, (Color){ 255, 244, 214, 255 });

            char infoLine2[128];
            sprintf(infoLine2, "%s: %02d:%02d   |   %s: %s", Tr("Playtime", "Playtime"), meta.playtimeSec / 60, meta.playtimeSec % 60, Tr("Ngay luu", "Saved"), meta.saveDate);
            DrawTextU(infoLine2, card.x + 20, card.y + 70, 15, (Color){ 203, 180, 160, 255 });
        } else {
            DrawTextU(FileName[i], card.x + 20, card.y + 38, 20, (Color){ 255, 244, 214, 255 });
        }

        if (DrawCrimsonButton((Rectangle){ card.x + card.width - 220, card.y + 28, 100, 44 }, Tr("Tai", "Load"), 18, true)) {
            if (LoadData(FileName[i])) {
                StartGame();
                CurrentScreen = SCR_GAMEPLAY;
                EndScissorMode();
                return;
            }
        }
        if (DrawButton((Rectangle){ card.x + card.width - 110, card.y + 28, 90, 44 }, Tr("Xoa", "Del"), (Color){ 90, 20, 22, 255 }, (Color){ 150, 30, 32, 255 }, (Color){ 255, 220, 220, 255 }, 18, false)) {
            DeleteSaveFile(FileName[i]);
            EndScissorMode();
            return;
        }
    }
    EndScissorMode();

    // Scrollbar when saves overflow
    if (maxScroll > 0.0f) {
        Rectangle track = { listArea.x + listArea.width + 6, listArea.y, 14, listArea.height };
        DrawRectangleRounded(track, 0.5f, 4, (Color){ 28, 14, 16, 255 });
        float thumbH = (listArea.height / contentH) * listArea.height;
        if (thumbH < 40) thumbH = 40;
        float thumbY = track.y + (LoadScrollOffset / maxScroll) * (track.height - thumbH);
        Rectangle thumb = { track.x, thumbY, track.width, thumbH };
        DrawRectangleRounded(thumb, 0.5f, 4, (Color){ 217, 167, 68, 255 });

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
// Screen: Settings (Volume Slider, Language, Custom Fonts, Multiple Music Tracks)
// ============================================================================
static bool DraggingVol = false;

static void UpdateDrawSettings() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 200, 56, 880, 648 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);
    DrawTextU(Tr("CAI DAT HE THONG", "SETTINGS"), 250, 84, 28, (Color){ 255, 214, 96, 255 });

    // 1. Language
    DrawTextU(Tr("Ngon ngu:", "Language:"), 250, 152, 20, (Color){ 255, 238, 200, 255 });
    if (DrawCrimsonButton((Rectangle){ 550, 142, 180, 44 }, "Tieng Viet", 18, Language == 0)) {
        Language = 0; SaveSettings();
    }
    if (DrawCrimsonButton((Rectangle){ 750, 142, 180, 44 }, "English", 18, Language == 1)) {
        Language = 1; SaveSettings();
    }

    // 2. Music On/Off
    DrawTextU(Tr("Nhac nen:", "Background Music:"), 250, 224, 20, (Color){ 255, 238, 200, 255 });
    if (DrawCrimsonButton((Rectangle){ 550, 214, 180, 44 }, MusicEnabled ? Tr("DANG BAT", "ENABLED") : Tr("DANG TAT", "DISABLED"), 18, MusicEnabled)) {
        ToggleMusic();
    }

    // 3. Volume Slider
    DrawTextU(Tr("Am luong:", "Volume:"), 250, 296, 20, (Color){ 255, 238, 200, 255 });
    Rectangle sliderTrack = { 550, 302, 320, 12 };
    DrawRectangleRounded(sliderTrack, 0.5f, 4, (Color){ 24, 12, 14, 255 });
    DrawRectangleRounded((Rectangle){ sliderTrack.x, sliderTrack.y, sliderTrack.width * MusicVolume, sliderTrack.height }, 0.5f, 4, (Color){ 245, 196, 81, 255 });
    float knobX = sliderTrack.x + sliderTrack.width * MusicVolume;
    DrawCircleV((Vector2){ knobX, sliderTrack.y + 6 }, 11, (Color){ 255, 224, 96, 255 });
    char volPct[16]; sprintf(volPct, "%d%%", (int)roundf(MusicVolume * 100));
    DrawTextU(volPct, 890, 294, 18, (Color){ 255, 244, 214, 255 });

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

    // 4. Music Track Selector (Multiple tracks from bgm.wav + music/)
    char trackLbl[64];
    sprintf(trackLbl, "%s (%d/%d):", Tr("Bai nhac", "Music Track"), MusicCount > 0 ? SelectedMusicIndex + 1 : 0, MusicCount);
    DrawTextU(trackLbl, 250, 368, 20, (Color){ 255, 238, 200, 255 });
    const char* curTrack = (MusicCount > 0) ? MusicNames[SelectedMusicIndex] : Tr("Khong co nhac", "No tracks");
    DrawCard((Rectangle){ 605, 358, 320, 44 }, (Color){ 28, 14, 16, 255 }, (Color){ 186, 146, 68, 220 }, 0.16f);
    DrawTextCentered(curTrack, (Rectangle){ 605, 358, 320, 44 }, 16, (Color){ 255, 244, 214, 255 });
    if (MusicCount > 1) {
        if (DrawCrimsonButton((Rectangle){ 550, 358, 46, 44 }, "<", 20, false)) {
            SelectedMusicIndex = (SelectedMusicIndex - 1 + MusicCount) % MusicCount;
            if (MusicEnabled) StartBackgroundMusic();
            SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 934, 358, 46, 44 }, ">", 20, false)) {
            SelectedMusicIndex = (SelectedMusicIndex + 1) % MusicCount;
            if (MusicEnabled) StartBackgroundMusic();
            SaveSettings();
        }
    }

    // 5. Font Selector (4 custom pixel fonts in fonts/)
    char fontLbl[64];
    sprintf(fontLbl, "%s (%d/%d):", Tr("Font chu", "Font"), FontCount > 0 ? SelectedFontIndex + 1 : 0, FontCount);
    DrawTextU(fontLbl, 250, 440, 20, (Color){ 255, 238, 200, 255 });
    const char* curFont = (FontCount > 0) ? FontNames[SelectedFontIndex] : "Default";
    DrawCard((Rectangle){ 605, 430, 320, 44 }, (Color){ 28, 14, 16, 255 }, (Color){ 186, 146, 68, 220 }, 0.16f);
    DrawTextCentered(curFont, (Rectangle){ 605, 430, 320, 44 }, 16, (Color){ 255, 244, 214, 255 });
    if (FontCount > 1) {
        if (DrawCrimsonButton((Rectangle){ 550, 430, 46, 44 }, "<", 20, false)) {
            SelectedFontIndex = (SelectedFontIndex - 1 + FontCount) % FontCount;
            LoadSelectedFont();
            SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 934, 430, 46, 44 }, ">", 20, false)) {
            SelectedFontIndex = (SelectedFontIndex + 1) % FontCount;
            LoadSelectedFont();
            SaveSettings();
        }
    }

    DrawTextU(Tr("Dev: Them/xoa file font o fonts/ va file nhac o music/.", "Dev: Add/remove fonts in fonts/ and music in music/."), 250, 516, 15, (Color){ 203, 180, 160, 255 });

    if (DrawCrimsonButton((Rectangle){ 540, 610, 200, 52 }, Tr("Quay Lai", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: Statistics
// ============================================================================
static void UpdateDrawStats() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 180, 48, 920, 664 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);
    DrawTextU(Tr("THONG KE TONG QUAN", "OVERALL STATISTICS"), 230, 76, 28, (Color){ 255, 214, 96, 255 });

    float p1WinRate = (Stats.totalGames > 0) ? (100.0f * Stats.p1Wins / Stats.totalGames) : 0.0f;
    float p2WinRate = (Stats.totalGames > 0) ? (100.0f * (Stats.p2Wins + Stats.botWins) / Stats.totalGames) : 0.0f;
    float drawRate = (Stats.totalGames > 0) ? (100.0f * Stats.draws / Stats.totalGames) : 0.0f;

    static char lines[8][128];
    sprintf(lines[0], "%s: %d  (PvP: %d  |  PvE: %d)", Tr("Tong so van", "Total Games"), Stats.totalGames, Stats.pvpGames, Stats.pveGames);
    sprintf(lines[1], "%s: %d  (%.1f%%)", Tr("Phe X thang", "X Wins"), Stats.p1Wins, p1WinRate);
    sprintf(lines[2], "%s: %d  (PvP: %d | Bot: %d - %.1f%%)", Tr("Phe O thang", "O Wins"), Stats.p2Wins + Stats.botWins, Stats.p2Wins, Stats.botWins, p2WinRate);
    sprintf(lines[3], "%s: %d  (%.1f%%)", Tr("Hoa", "Draws"), Stats.draws, drawRate);
    sprintf(lines[4], "%s: %d / %d / %d", Tr("Thang Bot (De/TB/Kho)", "Bot Wins (E/M/H)"), Stats.pveEasyWins, Stats.pveMedWins, Stats.pveHardWins);
    sprintf(lines[5], "%s: %d", Tr("Tong so nuoc di", "Total Moves"), Stats.totalMoves);
    sprintf(lines[6], "%s: %02d:%02d", Tr("Tong thoi gian", "Total Playtime"), Stats.totalPlaytimeSec / 60, Stats.totalPlaytimeSec % 60);
    float avgMoves = (Stats.totalGames > 0) ? ((float)Stats.totalMoves / Stats.totalGames) : 0.0f;
    sprintf(lines[7], "%s: %.1f", Tr("TB nuoc di / van", "Avg Moves / Game"), avgMoves);

    for (int i = 0; i < 8; i++) {
        DrawCard((Rectangle){ 230, 130.0f + i * 52.0f, 820, 42 }, (Color){ 58, 30, 32, 230 }, (Color){ 186, 146, 68, 180 }, 0.15f);
        DrawTextU(lines[i], 250, 141.0f + i * 52.0f, 18, (Color){ 255, 244, 214, 255 });
    }

    // Visual Win-Rate Bar
    DrawTextU(Tr("Ty le thang X / Hoa / O:", "Win Rate Bar (X / Draw / O):"), 230, 560, 17, (Color){ 255, 238, 200, 255 });
    Rectangle bar = { 230, 588, 820, 22 };
    DrawRectangleRounded(bar, 0.4f, 6, (Color){ 28, 14, 16, 255 });
    if (Stats.totalGames > 0) {
        float w1 = bar.width * (p1WinRate / 100.0f);
        float wd = bar.width * (drawRate / 100.0f);
        float w2 = bar.width - w1 - wd;
        if (w1 > 0) DrawRectangle((int)bar.x, (int)bar.y, (int)w1, (int)bar.height, (Color){ 220, 38, 38, 255 });
        if (wd > 0) DrawRectangle((int)(bar.x + w1), (int)bar.y, (int)wd, (int)bar.height, (Color){ 148, 163, 184, 255 });
        if (w2 > 0) DrawRectangle((int)(bar.x + w1 + wd), (int)bar.y, (int)w2, (int)bar.height, (Color){ 37, 99, 235, 255 });
    }

    if (DrawButton((Rectangle){ 230, 636, 220, 48 }, Tr("Xoa Thong Ke", "Reset Stats"), (Color){ 90, 20, 22, 255 }, (Color){ 150, 30, 32, 255 }, (Color){ 255, 220, 220, 255 }, 18, false)) {
        ResetStats();
    }
    if (DrawCrimsonButton((Rectangle){ 850, 636, 200, 48 }, Tr("Quay Lai", "Back"), 19, true) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: How To Play & About
// ============================================================================
static void UpdateDrawInfoScreen(bool isAbout) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 220, 80, 840, 580 }, (Color){ 42, 22, 24, 242 }, (Color){ 217, 167, 68, 255 }, 0.05f);

    if (!isAbout) {
        DrawTextU(Tr("HUONG DAN CHOI CARO", "HOW TO PLAY CARO"), 270, 110, 28, (Color){ 255, 214, 96, 255 });
        const char* lines[6] = {
            Tr("1. Ban co 15x15. X (Do) dau voi O (Xanh).", "1. 15x15 board. X (Red) plays against O (Blue)."),
            Tr("2. Click chuot trai hoac WASD / Mui ten + Enter de danh.", "2. Left-click or use WASD / Arrow keys + Enter."),
            Tr("3. Xep 5 quan lien tiep ngang, doc, cheo de thang van.", "3. Connect 5 in a row to win a round."),
            Tr("4. Moi luot co 30 giay. Het gio may tu danh ngau nhien!", "4. 30-second turn timer. Timeout plays a random move!"),
            Tr("5. Nhap so tran thang lien tiep de dat dieu kien win.", "5. Set consecutive wins target to win the full match."),
            Tr("6. Phim [L] Luu, [T] Tai, [M] Nhac, [ESC] Menu.", "6. Keys: [L] Save, [T] Load, [M] Music, [ESC] Menu.")
        };
        for (int i = 0; i < 6; i++) DrawTextU(lines[i], 270, 180.0f + i * 52.0f, 18, (Color){ 255, 244, 214, 255 });
    } else {
        DrawTextU(Tr("TAC GIA & THONG TIN", "ABOUT PROJECT"), 270, 110, 28, (Color){ 255, 214, 96, 255 });
        const char* lines[4] = {
            Tr("Do an mon Co So Lap Trinh - HCMUS", "Introduction to Programming Project - HCMUS"),
            Tr("Kien truc MVC: model.cpp, view.cpp, control.cpp, main.cpp", "MVC Architecture: model.cpp, view.cpp, control.cpp, main.cpp"),
            Tr("Ho tro PvP, PvE AI (Minimax Alpha-Beta), Save/Load 20 slot.", "Supports PvP, PvE AI (Minimax Alpha-Beta), 20-slot Save/Load."),
            Tr("Tuy chinh Font chu, Nhac nen va Thong ke chi tiet.", "Custom Fonts, Multiple Music Tracks, and Detailed Stats.")
        };
        for (int i = 0; i < 4; i++) DrawTextU(lines[i], 270, 190.0f + i * 64.0f, 19, (Color){ 255, 244, 214, 255 });
    }

    if (DrawCrimsonButton((Rectangle){ 540, 560, 200, 50 }, Tr("Quay Lai", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE)) {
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
            case SCR_MODE_SELECT:    UpdateDrawModeSelect(); break;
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
