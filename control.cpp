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
extern int SelectedThemeIndex;
extern int ResolutionMode;
extern bool RandomMixMode;
extern int GraphicsQuality;
extern bool HighUrgencyFx;
extern bool HighCrtFx;
extern int BoardOpacityMode;
extern bool ShowBoardCoords;
extern bool ShowFpsCounter;
extern bool SfxEnabled;
extern float SfxVolume;
extern bool MuteOnUnfocus;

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
extern int ThemeCount;
const char* Tr(const char* vi, const char* en);
const char* GetCurrentThemeName();
const char* GetMixBgThemeName();
const char* GetMixPieceThemeName();
int GetThemeCharCount();
int GetTotalGlobalCharCount();
void NormalizePlayerAvatarsForActiveMode();
void RollRandomMixTheme();
void LoadSelectedTheme();
void LoadSelectedFont();
void StartBackgroundMusic();
void ToggleMusic();
void UpdateMusicLoop();
void SetMusicVol(float vol);
void SetSfxVol(float vol);
void SetGameplayUrgencyMusic(bool active);
Vector2 GetVirtualMouse();
void ApplyResolution(int mode);
void BeginVirtualDrawing();
void EndVirtualDrawing();
Color GetThemePanelBg();
Color GetThemeCardBg();
Color GetThemeBorderColor();
Color GetThemeTitleColor();
Color GetThemePieceColor(bool isX);
void DrawPieceIcon(bool isX, float cx, float cy, float size, bool useCustomTex);
void DrawTextU(const char* text, float x, float y, float fontSize, Color color);
void DrawTextFit(const char* text, float x, float y, float maxWidth, float fontSize, Color color);
float MeasureTextU(const char* text, float fontSize);
void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color);
void DrawFestiveBackground(bool isMenu);
void DrawCaroTitleLogo(float centerX, float centerY, float maxWidth);
void DrawCard(Rectangle r, Color bg, Color border, float roundness);
bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active);
bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active);
void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent);
const char* GetBotFormName(int botMode);
void DrawBotAvatar(int botMode, float cx, float cy, float radius, Color accent);
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]);
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int score, int losses, int steps, int streak, int targetStreak, int totalRounds, bool isX, bool isActiveTurn);
void StartVictorySequence(int winner, bool hasWinLine, int winCoords[5][2], int fifthR, int fifthC, bool matchOver);
void ResetVictorySequence();
void UpdateVictorySequence(float dt);
bool IsVictoryModalVisible();
Vector2 GetVictoryShakeOffset();
void DrawVictoryBoardParticles();
int DrawVictoryModal();
void PlayPiecePlaceSfx(bool isX, bool isBotMove, int botMode);
void PlayCountdownTickSfx(int secLeft);
void NotifyPiecePlaced(int r, int c, bool isX);
void DrawHighTierGameplayVignette();
void DrawUrgencyBorderFx(float turnTimeLeft);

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
static AppScreen ReturnScreenFromSettings = SCR_MAIN_MENU;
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
static int LastCountdownTickSec = -1;

// Load Game scroll state
static float LoadScrollOffset = 0.0f;
static bool DraggingScrollbar = false;

// Setup state
static int ActiveTextBox = 0; // 0: none, 1: P1 name, 2: P2 name, 3: Consecutive wins input
static char StreakInputBuf[8] = "3";

// ============================================================================
// Text Input Helpers (UTF-8 aware backspace)
// ============================================================================
static void PopLastUtf8Char(char* buf) {
    int len = (int)strlen(buf);
    if (len <= 0) return;
    int i = len - 1;
    while (i > 0 && ((unsigned char)buf[i] & 0xC0) == 0x80) i--;
    buf[i] = '\0';
}

static void HandleTextInput(char* buf, int maxBytes, bool digitsOnly) {
    int key = GetCharPressed();
    while (key > 0) {
        if (digitsOnly) {
            if (key >= '0' && key <= '9') {
                int len = (int)strlen(buf);
                if (len < maxBytes - 1) {
                    buf[len] = (char)key;
                    buf[len + 1] = '\0';
                }
            }
        } else if (key >= 32) {
            int utfLen = 0;
            const char* utf = CodepointToUTF8(key, &utfLen);
            int len = (int)strlen(buf);
            if (utf && utfLen > 0 && len + utfLen < maxBytes - 1) {
                memcpy(buf + len, utf, utfLen);
                buf[len + utfLen] = '\0';
            }
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        PopLastUtf8Char(buf);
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
    LastCountdownTickSec = -1;
    ResetVictorySequence();
}

static void ProcessMoveResult() {
    PlayPiecePlaceSfx(_TURN, (GameMode == 2 && !_TURN), BotMode);
    NotifyPiecePlaced(LastMoveR, LastMoveC, _TURN);
    LastCountdownTickSec = -1;
    int res = TestBoard();
    if (res == 2) {
        _TURN = !_TURN;
        TurnTimeLeft = TURN_TIME_MAX;
        BotDelayTimer = 0.25f;
    } else {
        RoundWinner = res;
        HasWinLine = false;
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
        bool matchOver = (BestOfMode > 0 && (Streak1 >= BestOfMode || Streak2 >= BestOfMode));
        StartVictorySequence(res, HasWinLine, WinLineCoords, LastMoveR, LastMoveC, matchOver);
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
        LastCountdownTickSec = -1;
        NormalizePlayerAvatarsForActiveMode();
        ResetVictorySequence();
    }
}

void ExitGame() {
    GabageCollect();
}

// ============================================================================
// Screen: Main Menu (Left Sidebar + Only "CARO" title)
// ============================================================================
static void UpdateDrawMainMenu() {
    DrawFestiveBackground(true);

    // 16-bit Pixel Art "CARO" logo on top-left sidebar
    DrawCaroTitleLogo(188.0f, 106.0f, 288.0f);

    const char* labels[7] = {
        Tr("Game Mới", "New Game"),
        Tr("Tiếp Tục", "Load Game"),
        Tr("Thống Kê", "Statistics"),
        Tr("Tác Giả", "About"),
        Tr("Hướng Dẫn", "How To Play"),
        Tr("Cài Đặt", "Settings"),
        Tr("Thoát", "Exit")
    };

    float startY = 190;
    float btnW = 280;
    float btnH = 58;
    float gap = 16;
    for (int i = 0; i < 7; i++) {
        Rectangle r = { 48, startY + i * (btnH + gap), btnW, btnH };
        if (DrawCrimsonButton(r, labels[i], 22, false)) {
            if (i == 0) { CurrentScreen = SCR_MODE_SELECT; }
            else if (i == 1) { ReturnScreenFromLoad = SCR_MAIN_MENU; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME; }
            else if (i == 2) { CurrentScreen = SCR_STATS; }
            else if (i == 3) { CurrentScreen = SCR_ABOUT; }
            else if (i == 4) { CurrentScreen = SCR_HOW_TO_PLAY; }
            else if (i == 5) { ReturnScreenFromSettings = SCR_MAIN_MENU; CurrentScreen = SCR_SETTINGS; }
            else if (i == 6) { ShouldExitApp = true; }
        }
    }
}

// ============================================================================
// Screen: Step 1 of New Game - Choose Mode (2 Players or Vs Bot)
// ============================================================================
static void UpdateDrawModeSelect() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 300, 130, 680, 500 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    const char* hdr = Tr("CHỌN CHẾ ĐỘ CHƠI", "SELECT GAME MODE");
    DrawTextCentered(hdr, (Rectangle){ 300, 162, 680, 44 }, 32, GetThemeTitleColor());

    // Mode 1: PvP (Đấu Với Người) on top
    if (DrawCrimsonButton((Rectangle){ 380, 250, 520, 84 }, Tr("ĐẤU VỚI NGƯỜI", "PVP"), 26, false)) {
        GameMode = 1;
        Player1_name[0] = '\0';
        Player2_name[0] = '\0';
        ActiveTextBox = 1;
        CurrentScreen = SCR_NEW_GAME_SETUP;
    }

    // Mode 2: PvE (Đấu Với Máy) on bottom
    if (DrawCrimsonButton((Rectangle){ 380, 368, 520, 84 }, Tr("ĐẤU VỚI MÁY", "PVE"), 26, false)) {
        GameMode = 2;
        if (BotMode < 1 || BotMode > 3) BotMode = 2;
        Player1_name[0] = '\0';
        strcpy(Player2_name, "BOT");
        ActiveTextBox = 1;
        CurrentScreen = SCR_NEW_GAME_SETUP;
    }

    if (DrawButton((Rectangle){ 520, 536, 240, 52 }, Tr("Quay Lại", "Back"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: Step 2 of New Game - Enter Names, Avatars, and Win Streak Target
// ============================================================================
static void UpdateDrawNewGameSetup() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 140, 48, 1000, 664 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    char hdr[96];
    if (GameMode == 1) sprintf(hdr, "%s", Tr("THIẾT LẬP - 2 NGƯỜI CHƠI", "SETUP - 2 PLAYERS"));
    else sprintf(hdr, "%s", Tr("CHẾ ĐỘ CHƠI", "MATCH SETUP"));
    DrawTextCentered(hdr, (Rectangle){ 140, 70, 1000, 42 }, 30, GetThemeTitleColor());

    // Consecutive Wins Target Input Box
    DrawTextFit(Tr("Số trận thắng liên tiếp để thắng chung cuộc (0 = Tự do):", "Consecutive wins to win match (0 = Free):"), 190, 136, 645, 19, WHITE);
    Rectangle streakBox = { 850, 126, 120, 44 };
    bool streakAct = (ActiveTextBox == 3);
    DrawRectangleRounded(streakBox, 0.16f, 6, (Color){ 16, 12, 18, 235 });
    DrawRectangleRoundedLinesEx(streakBox, 0.16f, 6, streakAct ? 3.0f : 2.0f, streakAct ? GetThemeTitleColor() : GetThemeBorderColor());
    if (strlen(StreakInputBuf) > 0) {
        DrawTextCentered(StreakInputBuf, streakBox, 22, WHITE);
    } else {
        DrawTextCentered("0", streakBox, 22, (Color){ 148, 163, 184, 180 });
    }
    if (CheckCollisionPointRec(GetVirtualMouse(), streakBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ActiveTextBox = 3;
    if (streakAct) HandleTextInput(StreakInputBuf, 3, true);

    // Player Cards (No "Player 1" / "Player 2" clutter)
    for (int p = 0; p < 2; p++) {
        float px = (p == 0) ? 190.0f : 660.0f;
        Rectangle pCard = { px, 198, 430, 395 };
        Color accent = GetThemePieceColor(p == 0);
        DrawCard(pCard, GetThemePanelBg(), GetThemeBorderColor(), 0.06f);

        DrawPieceIcon(p == 0, px + 36, 229, 11.0f, false);
        const char* sideTag = (p == 0) ? Tr("BÊN X", "SIDE X") : (GameMode == 2 ? Tr("MÁY (O)", "BOT (O)") : Tr("BÊN O", "SIDE O"));
        DrawTextU(sideTag, px + 62, 218, 22, GetThemeTitleColor());

        // Player 2 is a fixed Bot form when GameMode == 2 (untouched!)
        if (p == 1 && GameMode == 2) {
            // Bot Difficulty Selector (Easy / Medium / Hard)
            const char* diffLabels[3] = { Tr("DỄ", "EASY"), Tr("TB", "MED"), Tr("KHÓ", "HARD") };
            for (int d = 0; d < 3; d++) {
                Rectangle dr = { px + 26.0f + d * 128.0f, 260, 120, 44 };
                if (DrawCrimsonButton(dr, diffLabels[d], 18, BotMode == d + 1)) {
                    BotMode = d + 1;
                }
            }

            // Enlarged Fixed Bot Form Portrait (no bot name caption)
            DrawBotAvatar(BotMode, px + 215, 448, 112, accent);
        } else {
            // Name box (clean empty input with placeholder)
            Rectangle nameBox = { px + 30, 260, 370, 46 };
            bool boxActive = (ActiveTextBox == p + 1);
            DrawRectangleRounded(nameBox, 0.16f, 6, (Color){ 16, 12, 18, 235 });
            DrawRectangleRoundedLinesEx(nameBox, 0.16f, 6, boxActive ? 3.0f : 2.0f, boxActive ? GetThemeTitleColor() : GetThemeBorderColor());
            char* namePtr = (p == 0) ? Player1_name : Player2_name;
            if (strlen(namePtr) > 0) {
                DrawTextFit(namePtr, nameBox.x + 14, nameBox.y + 12, nameBox.width - 28, 20, WHITE);
            } else {
                DrawTextFit(Tr("Nhập tên...", "Enter name..."), nameBox.x + 14, nameBox.y + 12, nameBox.width - 28, 18, (Color){ 148, 163, 184, 190 });
            }
            if (CheckCollisionPointRec(GetVirtualMouse(), nameBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ActiveTextBox = p + 1;
            if (boxActive) HandleTextInput(namePtr, 36, false);

            // Enlarged Theme / Global Character selector (no character name caption)
            int charCnt = RandomMixMode ? GetTotalGlobalCharCount() : GetThemeCharCount();
            if (charCnt <= 0) charCnt = 1;
            int* avPtr = (p == 0) ? &Player1_avatar : &Player2_avatar;
            *avPtr = ((*avPtr % charCnt) + charCnt) % charCnt;

            // Compact Random Character button in top-right of human card when RandomMixMode is active
            if (RandomMixMode && charCnt > 1) {
                if (DrawCrimsonButton((Rectangle){ px + 286, 210, 114, 36 }, Tr("Ngẫu Nhiên", "Random"), 14, false)) {
                    *avPtr = (*avPtr + 1 + (rand() % (charCnt - 1))) % charCnt;
                }
            }

            DrawAvatar(*avPtr, px + 215, 448, 112, accent);

            if (DrawCrimsonButton((Rectangle){ px + 28, 424, 52, 48 }, "<", 24, false)) {
                *avPtr = (*avPtr + charCnt - 1) % charCnt;
            }
            if (DrawCrimsonButton((Rectangle){ px + 350, 424, 52, 48 }, ">", 24, false)) {
                *avPtr = (*avPtr + 1) % charCnt;
            }
        }
    }

    // Bottom buttons
    if (DrawButton((Rectangle){ 190, 624, 210, 54 }, Tr("Quay Lại", "Back"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MODE_SELECT;
    }
    if (DrawCrimsonButton((Rectangle){ 830, 624, 260, 54 }, Tr("BẮT ĐẦU", "START MATCH"), 24, true)) {
        if (strlen(Player1_name) == 0) strcpy(Player1_name, "X");
        if (GameMode == 2) {
            strcpy(Player2_name, BotMode == 1 ? "Frieza" : (BotMode == 3 ? "Black Frieza" : "Golden Frieza"));
        } else if (strlen(Player2_name) == 0) {
            strcpy(Player2_name, "O");
        }
        BestOfMode = (strlen(StreakInputBuf) > 0) ? atoi(StreakInputBuf) : 0;
        if (BestOfMode < 0) BestOfMode = 0;
        isLoadGame = 0;
        StartGame();
        CurrentScreen = SCR_GAMEPLAY;
    }
}

// ============================================================================
// Screen: Gameplay (Centered Board, Players on Left/Right, Top Timer)
// ============================================================================
static void UpdateDrawGameplay() {
    DrawFestiveBackground(false);
    DrawHighTierGameplayVignette();

    if (RoundWinner == 2 && !ShowSaveModal) {
        float dt = GetFrameTime();
        PlaytimeAccum += dt;
        if (PlaytimeAccum >= 1.0f) {
            int sec = (int)PlaytimeAccum;
            MatchPlaytimeSec += sec;
            RoundDurationSec += sec;
            PlaytimeAccum -= (float)sec;
        }

        if (GameMode == 2 && !_TURN) {
            LastCountdownTickSec = -1;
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
            TurnTimeLeft -= dt;
            if (TurnTimeLeft > 5.0f) {
                LastCountdownTickSec = -1;
            } else if (TurnTimeLeft > 0.0f) {
                int ceilSec = (int)ceilf(TurnTimeLeft);
                if (ceilSec >= 1 && ceilSec <= 5 && ceilSec != LastCountdownTickSec) {
                    LastCountdownTickSec = ceilSec;
                    PlayCountdownTickSfx(ceilSec);
                }
            }
            if (TurnTimeLeft <= 0.0f) {
                int rr = 0, rc = 0;
                if (MakeRandomMove(&rr, &rc) != 0) {
                    CursorR = rr;
                    CursorC = rc;
                    ProcessMoveResult();
                }
            }
        }
    } else if (RoundWinner != 2) {
        UpdateVictorySequence(GetFrameTime());
    }

    Vector2 mp = GetVirtualMouse();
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
            ResetVictorySequence();
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

    // Apply victory screen-shake camera to gameplay board, HUD, and impact particles
    Vector2 shake = (RoundWinner != 2) ? GetVictoryShakeOffset() : (Vector2){ 0.0f, 0.0f };
    bool useShakeCam = (shake.x != 0.0f || shake.y != 0.0f);
    if (useShakeCam) {
        Camera2D shakeCam = {0};
        shakeCam.offset = shake;
        shakeCam.target = (Vector2){ 0.0f, 0.0f };
        shakeCam.rotation = 0.0f;
        shakeCam.zoom = 1.0f;
        BeginMode2D(shakeCam);
    }

    // ---- TOP CENTER: Title + 30s Turn Timer Bar (shifted cleanly above optional A-O coords) ----
    const char* matchHdr = Tr("TRẬN ĐẤU", "MATCH");
    DrawTextCentered(matchHdr, (Rectangle){ (float)BOARD_ORIGIN_X, 8, (float)BOARD_PX, 34 }, 32, GetThemeTitleColor());

    Rectangle timerFrame = { (float)BOARD_ORIGIN_X, 46, (float)BOARD_PX, 40 };
    DrawCard(timerFrame, GetThemeCardBg(), GetThemeBorderColor(), 0.2f);
    char secBuf[48];
    sprintf(secBuf, "%s: %ds", Tr("THỜI GIAN", "TIMER"), (int)ceilf(TurnTimeLeft > 0 ? TurnTimeLeft : 0));
    Color timerCol = (TurnTimeLeft <= 5.0f) ? (Color){ 239, 68, 68, 255 } : ((TurnTimeLeft <= 10.0f) ? (Color){ 245, 158, 11, 255 } : (Color){ 52, 211, 153, 255 });
    DrawTextU(secBuf, timerFrame.x + 16, timerFrame.y + 11, 18, timerCol);

    Rectangle barBg = { timerFrame.x + 205, timerFrame.y + 13, timerFrame.width - 225, 14 };
    DrawRectangleRounded(barBg, 0.5f, 6, (Color){ 16, 12, 18, 235 });
    float ratio = TurnTimeLeft / TURN_TIME_MAX;
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    if (ratio > 0.01f) {
        DrawRectangleRounded((Rectangle){ barBg.x, barBg.y, barBg.width * ratio, barBg.height }, 0.5f, 6, timerCol);
    }

    // ---- CENTER: 15x15 Caro Board ----
    DrawBoardRaylib(CursorR, CursorC, (RoundWinner == 2) ? hoverR : -1, (RoundWinner == 2) ? hoverC : -1, HasWinLine, WinLineCoords);

    // ---- BOTTOM CENTER BAR: Streak Goal + Playtime ----
    Rectangle botBar = { (float)BOARD_ORIGIN_X, (float)(BOARD_ORIGIN_Y + BOARD_PX + 14), (float)BOARD_PX, 38 };
    DrawCard(botBar, GetThemeCardBg(), GetThemeBorderColor(), 0.2f);
    char infoBot[128];
    if (BestOfMode > 0) {
        sprintf(infoBot, "%s: %d  |  %s: %02d:%02d", Tr("MỤC TIÊU CHUỖI THẮNG", "STREAK GOAL"), BestOfMode, Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    } else {
        sprintf(infoBot, "%s  |  %s: %02d:%02d", Tr("CHẾ ĐỘ TỰ DO", "FREE PLAY"), Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    }
    DrawTextCentered(infoBot, botBar, 17, GetThemeTitleColor());

    // ---- LEFT SIDE: Player 1 Portrait Card + Individual Stats + Buttons ----
    bool allowHudClicks = (RoundWinner == 2 && !ShowSaveModal);
    int totalRounds = Score1 + Score2 + MatchDraws;
    DrawPlayerSideCard((Rectangle){ 26, 130, 296, 446 }, Player1_name, Player1_avatar, Score1, Score2, Step1, Streak1, BestOfMode, totalRounds, true, _TURN && RoundWinner == 2);

    if (DrawCrimsonButton((Rectangle){ 26, 594, 142, 46 }, Tr("Lưu (L)", "Save (L)"), 17, false) && allowHudClicks) {
        ShowSaveModal = true; SaveInputBuf[0] = '\0'; SaveStatusMsg[0] = '\0';
    }
    if (DrawCrimsonButton((Rectangle){ 180, 594, 142, 46 }, Tr("Tải (T)", "Load (T)"), 17, false) && allowHudClicks) {
        ReturnScreenFromLoad = SCR_GAMEPLAY; LoadScrollOffset = 0; CurrentScreen = SCR_LOAD_GAME;
    }
    if (DrawButton((Rectangle){ 26, 654, 296, 46 }, Tr("<< Thoát (ESC)", "<< Exit (ESC)"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 18, false) && allowHudClicks) {
        ResetVictorySequence();
        CurrentScreen = SCR_MAIN_MENU;
    }

    // ---- RIGHT SIDE: Player 2 / Bot Portrait Card + Individual Stats + Buttons ----
    DrawPlayerSideCard((Rectangle){ 958, 130, 296, 446 }, Player2_name, Player2_avatar, Score2, Score1, Step2, Streak2, BestOfMode, totalRounds, false, !_TURN && RoundWinner == 2);

    const char* mLbl = MusicEnabled ? Tr("Nhạc: BẬT", "Music: ON") : Tr("Nhạc: TẮT", "Music: OFF");
    if (DrawCrimsonButton((Rectangle){ 958, 594, 142, 46 }, mLbl, 16, false) && allowHudClicks) {
        ToggleMusic();
    }
    if (DrawCrimsonButton((Rectangle){ 1112, 594, 142, 46 }, Tr("Ván Mới", "Restart"), 16, false) && allowHudClicks) {
        StartNewRound(false);
    }
    if (DrawCrimsonButton((Rectangle){ 958, 654, 296, 46 }, Tr("Cài Đặt", "Settings"), 18, false) && allowHudClicks) {
        ReturnScreenFromSettings = SCR_GAMEPLAY;
        CurrentScreen = SCR_SETTINGS;
    }

    // Board-layer crisp square pixel particles bursting from winning cells & slash
    if (RoundWinner != 2) {
        DrawVictoryBoardParticles();
    }

    if (useShakeCam) {
        EndMode2D();
    }

    // High-tier optional 5s countdown urgency border pulse
    if (RoundWinner == 2 && !ShowSaveModal && GraphicsQuality == 2 && HighUrgencyFx && TurnTimeLeft <= 5.0f) {
        DrawUrgencyBorderFx(TurnTimeLeft);
    }

    // ---- Upgraded 16-Bit Pixel Art Victory / Defeat / Draw Modal ----
    if (RoundWinner != 2 && IsVictoryModalVisible()) {
        int modalAction = DrawVictoryModal();
        if (modalAction == 1) {
            bool matchOver = (BestOfMode > 0 && (Streak1 >= BestOfMode || Streak2 >= BestOfMode));
            StartNewRound(matchOver);
        } else if (modalAction == 2) {
            ResetVictorySequence();
            RoundWinner = 2;
            HasWinLine = false;
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

    // ---- Save Game Modal ----
    if (ShowSaveModal) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 6, 8, 165 });
        Rectangle modal = { 380, 220, 520, 280 };
        DrawCard(modal, GetThemeCardBg(), GetThemeTitleColor(), 0.08f);
        DrawTextU(Tr("LƯU VÁN CỜ", "SAVE GAME"), modal.x + 30, modal.y + 24, 24, GetThemeTitleColor());
        DrawTextU(Tr("Nhập tên file (không cần .txt):", "Enter save name (without .txt):"), modal.x + 30, modal.y + 68, 17, WHITE);

        Rectangle box = { modal.x + 30, modal.y + 100, 460, 44 };
        DrawRectangleRounded(box, 0.16f, 6, (Color){ 16, 12, 18, 235 });
        DrawRectangleRoundedLinesEx(box, 0.16f, 6, 2.0f, GetThemeTitleColor());
        DrawTextU(SaveInputBuf, box.x + 12, box.y + 12, 19, WHITE);
        HandleTextInput(SaveInputBuf, 48, false);

        if (strlen(SaveStatusMsg) > 0) {
            DrawTextFit(SaveStatusMsg, modal.x + 30, modal.y + 156, modal.width - 60, 16, SaveStatusError ? (Color){ 252, 165, 165, 255 } : (Color){ 134, 239, 172, 255 });
        }

        if (DrawButton((Rectangle){ modal.x + 30, modal.y + 204, 210, 46 }, Tr("Hủy", "Cancel"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 18, false) || IsKeyPressed(KEY_ESCAPE)) {
            ShowSaveModal = false;
        }
        if (DrawCrimsonButton((Rectangle){ modal.x + 280, modal.y + 204, 210, 46 }, Tr("Lưu Ngay", "Save"), 18, true) || IsKeyPressed(KEY_ENTER)) {
            if (strlen(SaveInputBuf) > 0) {
                bool validName = true;
                for (const char* p = SaveInputBuf; *p != '\0'; p++) {
                    if (*p == '\\' || *p == '/' || *p == ':' || *p == '*' || *p == '?' || *p == '"' || *p == '<' || *p == '>' || *p == '|') {
                        validName = false;
                        break;
                    }
                }
                if (!validName) {
                    strcpy(SaveStatusMsg, Tr("Tên file chứa ký tự không hợp lệ!", "Filename contains invalid characters!"));
                    SaveStatusError = true;
                } else {
                    char fname[100];
                    sprintf(fname, "%s.txt", SaveInputBuf);
                    int count = GetSavedFileList(FileName, MAX_SAVES);
                    bool existsInList = false;
                    for (int i = 0; i < count; i++) {
                        if (strcmp(FileName[i], fname) == 0) existsInList = true;
                    }
                    if (!existsInList && count >= MAX_SAVES) {
                        strcpy(SaveStatusMsg, Tr("Đã đạt tối đa 20 file lưu!", "Max 20 save files reached!"));
                        SaveStatusError = true;
                    } else if (SaveData(fname)) {
                        if (!existsInList) {
                            FILE* gf = fopen("gamelist.txt", "a");
                            if (gf) { fprintf(gf, "%s\n", fname); fclose(gf); }
                        }
                        ShowSaveModal = false;
                    } else {
                        strcpy(SaveStatusMsg, Tr("Không thể lưu file! Kiểm tra tên hợp lệ.", "Failed to save file! Check filename."));
                        SaveStatusError = true;
                    }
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
    DrawCard((Rectangle){ 100, 32, 1080, 696 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    DrawTextU(Tr("DANH SÁCH VÁN CỜ ĐÃ LƯU", "SAVED GAMES"), 140, 56, 26, GetThemeTitleColor());
    if (DrawCrimsonButton((Rectangle){ 1010, 48, 130, 42 }, Tr("Quay Lại", "Back"), 18, false) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = ReturnScreenFromLoad;
        return;
    }

    int count = GetSavedFileList(FileName, MAX_SAVES);
    Rectangle listArea = { 130, 110, 990, 590 };

    if (count == 0) {
        DrawTextCentered(Tr("Chưa có file lưu nào!", "No saved games found!"), listArea, 24, (Color){ 203, 213, 225, 220 });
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
        DrawCard(card, GetThemePanelBg(), GetThemeBorderColor(), 0.08f);

        SaveMeta meta;
        float maxMetaW = card.width - 255;
        if (GetSaveMetadata(FileName[i], &meta)) {
            DrawTextFit(meta.filename, card.x + 20, card.y + 14, maxMetaW, 21, GetThemeTitleColor());

            char modeStr[80];
            if (meta.gameMode == 1) {
                if (meta.bestOfMode > 0) sprintf(modeStr, "%s (%s %d)", Tr("2 Người", "2P"), Tr("Chuỗi", "Streak"), meta.bestOfMode);
                else sprintf(modeStr, "%s", Tr("2 Người", "2P"));
            } else {
                sprintf(modeStr, "%s (%s)", Tr("Đấu Máy", "Bot"), meta.botMode == 1 ? Tr("Dễ", "Easy") : (meta.botMode == 2 ? Tr("TB", "Med") : Tr("Khó", "Hard")));
            }
            char infoLine1[256];
            snprintf(infoLine1, sizeof(infoLine1), "%s  |  %s (%d) vs (%d) %s", modeStr, meta.p1Name, meta.score1, meta.score2, meta.p2Name);
            DrawTextFit(infoLine1, card.x + 20, card.y + 44, maxMetaW, 17, WHITE);

            char infoLine2[128];
            sprintf(infoLine2, "%s: %02d:%02d   |   %s: %s", Tr("Thời gian chơi", "Playtime"), meta.playtimeSec / 60, meta.playtimeSec % 60, Tr("Ngày lưu", "Saved"), meta.saveDate);
            DrawTextFit(infoLine2, card.x + 20, card.y + 70, maxMetaW, 15, (Color){ 203, 213, 225, 220 });
        } else {
            DrawTextFit(FileName[i], card.x + 20, card.y + 38, maxMetaW, 20, WHITE);
        }

        if (DrawCrimsonButton((Rectangle){ card.x + card.width - 220, card.y + 28, 100, 44 }, Tr("Tải", "Load"), 18, true)) {
            if (LoadData(FileName[i])) {
                StartGame();
                CurrentScreen = SCR_GAMEPLAY;
                EndScissorMode();
                return;
            }
        }
        if (DrawButton((Rectangle){ card.x + card.width - 110, card.y + 28, 90, 44 }, Tr("Xóa", "Del"), (Color){ 96, 22, 26, 255 }, (Color){ 156, 32, 38, 255 }, WHITE, 18, false)) {
            DeleteSaveFile(FileName[i]);
            EndScissorMode();
            return;
        }
    }
    EndScissorMode();

    if (maxScroll > 0.0f) {
        Rectangle track = { listArea.x + listArea.width + 6, listArea.y, 14, listArea.height };
        DrawRectangleRounded(track, 0.5f, 4, (Color){ 16, 12, 18, 220 });
        float thumbH = (listArea.height / contentH) * listArea.height;
        if (thumbH < 40) thumbH = 40;
        float thumbY = track.y + (LoadScrollOffset / maxScroll) * (track.height - thumbH);
        Rectangle thumb = { track.x, thumbY, track.width, thumbH };
        DrawRectangleRounded(thumb, 0.5f, 4, GetThemeBorderColor());

        Vector2 mp = GetVirtualMouse();
        if (CheckCollisionPointRec(mp, track) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) DraggingScrollbar = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) DraggingScrollbar = false;
        if (DraggingScrollbar) {
            float rel = (mp.y - track.y - thumbH * 0.5f) / (track.height - thumbH);
            if (rel < 0) rel = 0;
            if (rel > 1) rel = 1;
            LoadScrollOffset = rel * maxScroll;
        }
    }
}

// ============================================================================
// Screen: Settings (3 Clean Tabs: General | Display | Audio)
// ============================================================================
static int SettingsTab = 0; // 0: General, 1: Display, 2: Audio
static bool DraggingBgmVol = false;
static bool DraggingSfxVol = false;

static void UpdateDrawSettings() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 190, 44, 900, 672 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);
    DrawTextU(Tr("CÀI ĐẶT HỆ THỐNG", "SETTINGS"), 240, 62, 26, GetThemeTitleColor());

    // Top 3-Tab Navigation Bar
    const char* tabLabels[3] = {
        Tr("Chung", "General"),
        Tr("Hiển Thị", "Display"),
        Tr("Âm Thanh", "Audio")
    };
    for (int t = 0; t < 3; t++) {
        Rectangle tr = { 240.0f + t * 272.0f, 104.0f, 256.0f, 44.0f };
        if (DrawCrimsonButton(tr, tabLabels[t], 19, SettingsTab == t)) {
            SettingsTab = t;
            DraggingBgmVol = false;
            DraggingSfxVol = false;
        }
    }
    DrawLineEx((Vector2){ 230, 158 }, (Vector2){ 1050, 158 }, 2.0f, Fade(GetThemeBorderColor(), 0.45f));

    if (SettingsTab == 0) {
        // ==================== TAB 1: GENERAL ====================
        // 1. Language
        DrawTextU(Tr("Ngôn ngữ:", "Language:"), 240, 198, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 188, 185, 44 }, "Tiếng Việt", 18, Language == 0)) {
            Language = 0; SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 705, 188, 185, 44 }, "English", 18, Language == 1)) {
            Language = 1; SaveSettings();
        }

        // 2. Theme Selector ([ < ] [ Theme Name ] [ > ] + Separate Random Button)
        char themeLbl[80];
        if (RandomMixMode) {
            snprintf(themeLbl, sizeof(themeLbl), "%s:", Tr("Chủ đề (Ngẫu nhiên)", "Theme (Random)"));
        } else {
            snprintf(themeLbl, sizeof(themeLbl), "%s (%d/%d):", Tr("Chủ đề", "Theme"), ThemeCount > 0 ? SelectedThemeIndex + 1 : 0, ThemeCount);
        }
        DrawTextFit(themeLbl, 240, 278, 250, 20, WHITE);

        Rectangle themeBox = { 552, 268, 286, 44 };
        DrawCard(themeBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        const char* dispTheme = RandomMixMode ? Tr("Phối Ngẫu Nhiên", "Random Mix") : GetCurrentThemeName();
        DrawTextCentered(dispTheme, themeBox, 17, GetThemeTitleColor());

        if (ThemeCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 268, 44, 44 }, "<", 20, false)) {
                RandomMixMode = false;
                SelectedThemeIndex = (SelectedThemeIndex - 1 + ThemeCount) % ThemeCount;
                LoadSelectedTheme();
                NormalizePlayerAvatarsForActiveMode();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 268, 44, 44 }, ">", 20, false)) {
                RandomMixMode = false;
                SelectedThemeIndex = (SelectedThemeIndex + 1) % ThemeCount;
                LoadSelectedTheme();
                NormalizePlayerAvatarsForActiveMode();
                SaveSettings();
            }
        }

        // Dedicated Random Mix Button right beside '>' on the same row
        if (DrawCrimsonButton((Rectangle){ 900, 268, 146, 44 }, Tr("Ngẫu Nhiên", "Random"), 16, RandomMixMode)) {
            RandomMixMode = true;
            RollRandomMixTheme();
            int gCnt = GetTotalGlobalCharCount();
            if (gCnt > 1) {
                Player1_avatar = rand() % gCnt;
                Player2_avatar = (Player1_avatar + 1 + (rand() % (gCnt - 1))) % gCnt;
            } else {
                NormalizePlayerAvatarsForActiveMode();
            }
            SaveSettings();
        }

        // Subtle 1-line summary below Theme row when RandomMixMode is active
        if (RandomMixMode) {
            char mixSummary[192];
            snprintf(mixSummary, sizeof(mixSummary), "%s: %s   |   %s: %s",
                     Tr("Nền", "BG"), GetMixBgThemeName(),
                     Tr("Quân cờ", "Pieces"), GetMixPieceThemeName());
            DrawTextFit(mixSummary, 500, 320, 546, 15, GetThemeTitleColor());
        }

        // 3. Font Selector (Exact same [ < ] [ Font Name ] [ > ] arrow switcher)
        char fontLbl[64];
        snprintf(fontLbl, sizeof(fontLbl), "%s (%d/%d):", Tr("Font chữ", "Font"), FontCount > 0 ? SelectedFontIndex + 1 : 0, FontCount);
        DrawTextFit(fontLbl, 240, 376, 250, 20, WHITE);

        Rectangle fontBox = { 552, 366, 286, 44 };
        const char* curFont = (FontCount > 0) ? FontNames[SelectedFontIndex] : "Default";
        DrawCard(fontBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        DrawTextCentered(curFont, fontBox, 16, WHITE);
        if (FontCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 366, 44, 44 }, "<", 20, false)) {
                SelectedFontIndex = (SelectedFontIndex - 1 + FontCount) % FontCount;
                LoadSelectedFont();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 366, 44, 44 }, ">", 20, false)) {
                SelectedFontIndex = (SelectedFontIndex + 1) % FontCount;
                LoadSelectedFont();
                SaveSettings();
            }
        }

        // Live mini preview of active X & O piece emblems beside Font row
        DrawTextFit(Tr("Xem trước quân cờ:", "Piece preview:"), 240, 456, 250, 18, (Color){ 203, 213, 225, 230 });
        DrawCard((Rectangle){ 500, 442, 150, 48 }, (Color){ 16, 12, 18, 210 }, GetThemeBorderColor(), 0.16f);
        DrawPieceIcon(true, 545, 466, 13.0f, false);
        DrawPieceIcon(false, 605, 466, 13.0f, false);

    } else if (SettingsTab == 1) {
        // ==================== TAB 2: DISPLAY ====================
        // 1. Resolution (HD / Full HD / Borderless)
        DrawTextFit(Tr("Độ phân giải:", "Resolution:"), 240, 186, 240, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 490, 176, 176, 42 }, "HD (1280x720)", 16, ResolutionMode == 0)) {
            ApplyResolution(0); SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 676, 176, 184, 42 }, "Full HD (1920x1080)", 15, ResolutionMode == 1)) {
            ApplyResolution(1); SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 870, 176, 178, 42 }, Tr("Không Viền", "Borderless"), 16, ResolutionMode == 2)) {
            ApplyResolution(2); SaveSettings();
        }

        // 2. Graphics Quality (Low / Medium / High + 1-line tier summary)
        DrawTextFit(Tr("Chất lượng đồ họa:", "Graphics Quality:"), 240, 252, 240, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 490, 242, 176, 42 }, Tr("Thấp", "LOW"), 17, GraphicsQuality == 0)) {
            GraphicsQuality = 0; SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 676, 242, 184, 42 }, Tr("Trung Bình", "MEDIUM"), 17, GraphicsQuality == 1)) {
            GraphicsQuality = 1; SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 870, 242, 178, 42 }, Tr("Cao", "HIGH"), 17, GraphicsQuality == 2)) {
            GraphicsQuality = 2; SaveSettings();
        }

        const char* qDesc = (GraphicsQuality == 0)
            ? Tr("Tắt hạt nền & rung màn hình để tối ưu hiệu năng mượt nhẹ.", "Disables ambient particles & screen shake for max performance.")
            : ((GraphicsQuality == 1)
                ? Tr("Bóng mờ quân cờ, hiệu ứng nảy quân, hạt nền vừa phải & rung chuẩn.", "Ghost piece, piece pop, balanced particles & full win shake.")
                : Tr("Hạt nền dày, sóng xung kích đặt quân, ánh kim khung & mở khóa FX Cao.", "Full particles, placement shockwave, frame glint & High FX."));
        DrawTextFit(qDesc, 490, 290, 558, 14, GetThemeTitleColor());

        // 3. Board Opacity (80% | 90% | 100%)
        DrawTextFit(Tr("Độ đậm bàn cờ:", "Board Opacity:"), 240, 334, 240, 20, WHITE);
        const char* opLabels[3] = { "80%", "90%", "100%" };
        for (int o = 0; o < 3; o++) {
            float ox = (o == 0) ? 490.0f : ((o == 1) ? 676.0f : 870.0f);
            float ow = (o == 0) ? 176.0f : ((o == 1) ? 184.0f : 178.0f);
            if (DrawCrimsonButton((Rectangle){ ox, 324, ow, 42 }, opLabels[o], 17, BoardOpacityMode == o)) {
                BoardOpacityMode = o; SaveSettings();
            }
        }

        // 4. Helper Toggles (side-by-side: Board Coords & Show FPS)
        DrawTextFit(Tr("Hỗ trợ hiển thị:", "Display Helpers:"), 240, 400, 240, 20, WHITE);
        const char* coordTxt = ShowBoardCoords ? Tr("Tọa độ bàn cờ: BẬT", "Board Coords: ON") : Tr("Tọa độ bàn cờ: TẮT", "Board Coords: OFF");
        const char* fpsTxt   = ShowFpsCounter  ? Tr("Hiện FPS: BẬT", "Show FPS: ON")          : Tr("Hiện FPS: TẮT", "Show FPS: OFF");
        if (DrawCrimsonButton((Rectangle){ 490, 390, 272, 42 }, coordTxt, 16, ShowBoardCoords)) {
            ShowBoardCoords = !ShowBoardCoords; SaveSettings();
        }
        if (DrawCrimsonButton((Rectangle){ 776, 390, 272, 42 }, fpsTxt, 16, ShowFpsCounter)) {
            ShowFpsCounter = !ShowFpsCounter; SaveSettings();
        }

        // 5. High-Tier Extra FX Toggles (dimmed/locked when GraphicsQuality < 2)
        DrawTextFit(Tr("Hiệu ứng bậc Cao:", "High-Tier FX:"), 240, 466, 240, 20, (GraphicsQuality == 2) ? WHITE : (Color){ 148, 163, 184, 170 });
        Rectangle urgRect = { 490, 456, 272, 42 };
        Rectangle crtRect = { 776, 456, 272, 42 };
        const char* urgTxt = HighUrgencyFx ? Tr("Cảnh báo 5s cuối: BẬT", "5s Urgency FX: ON") : Tr("Cảnh báo 5s cuối: TẮT", "5s Urgency FX: OFF");
        const char* crtTxt = HighCrtFx     ? Tr("Lọc màn hình CRT: BẬT", "CRT Scanlines: ON") : Tr("Lọc màn hình CRT: TẮT", "CRT Scanlines: OFF");

        if (GraphicsQuality == 2) {
            if (DrawCrimsonButton(urgRect, urgTxt, 16, HighUrgencyFx)) {
                HighUrgencyFx = !HighUrgencyFx; SaveSettings();
            }
            if (DrawCrimsonButton(crtRect, crtTxt, 16, HighCrtFx)) {
                HighCrtFx = !HighCrtFx; SaveSettings();
            }
        } else {
            Color lockBg = (Color){ 24, 28, 38, 175 };
            Color lockBd = (Color){ 71, 85, 105, 140 };
            Color lockTx = (Color){ 130, 142, 160, 170 };
            DrawRectangleRounded(urgRect, 0.16f, 6, lockBg);
            DrawRectangleRoundedLinesEx(urgRect, 0.16f, 6, 1.5f, lockBd);
            DrawTextCentered(urgTxt, urgRect, 15, lockTx);

            DrawRectangleRounded(crtRect, 0.16f, 6, lockBg);
            DrawRectangleRoundedLinesEx(crtRect, 0.16f, 6, 1.5f, lockBd);
            DrawTextCentered(crtTxt, crtRect, 15, lockTx);

            DrawTextFit(Tr("* Chọn Chất lượng đồ họa CAO để mở khóa các hiệu ứng này.", "* Set Graphics Quality to HIGH to unlock these effects."),
                        490, 506, 558, 14, (Color){ 148, 163, 184, 200 });
        }

    } else {
        // ==================== TAB 3: AUDIO ====================
        Vector2 mp = GetVirtualMouse();

        // 1. Background Music (BGM) On/Off
        DrawTextFit(Tr("Nhạc nền (BGM):", "Background Music:"), 240, 186, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 176, 210, 42 }, MusicEnabled ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, MusicEnabled)) {
            ToggleMusic();
        }

        // 2. BGM Volume Slider (0% - 100%)
        DrawTextFit(Tr("Âm lượng BGM:", "BGM Volume:"), 240, 246, 250, 20, WHITE);
        Rectangle bgmTrack = { 500, 252, 340, 12 };
        DrawRectangleRounded(bgmTrack, 0.5f, 4, (Color){ 16, 12, 18, 235 });
        DrawRectangleRounded((Rectangle){ bgmTrack.x, bgmTrack.y, bgmTrack.width * MusicVolume, bgmTrack.height }, 0.5f, 4, GetThemeBorderColor());
        DrawCircleV((Vector2){ bgmTrack.x + bgmTrack.width * MusicVolume, bgmTrack.y + 6 }, 11, GetThemeTitleColor());
        char bgmPct[16]; sprintf(bgmPct, "%d%%", (int)roundf(MusicVolume * 100));
        DrawTextU(bgmPct, 858, 244, 18, WHITE);

        Rectangle bgmHit = { bgmTrack.x - 10, bgmTrack.y - 14, bgmTrack.width + 20, 40 };
        if (CheckCollisionPointRec(mp, bgmHit) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) DraggingBgmVol = true;
        if (DraggingBgmVol) {
            SetMusicVol((mp.x - bgmTrack.x) / bgmTrack.width);
        }

        // 3. Music Track ([ < ] [ Current Track Name ] [ > ])
        char trackLbl[64];
        snprintf(trackLbl, sizeof(trackLbl), "%s (%d/%d):", Tr("Bài nhạc", "Music Track"), MusicCount > 0 ? SelectedMusicIndex + 1 : 0, MusicCount);
        DrawTextFit(trackLbl, 240, 308, 250, 20, WHITE);
        const char* curTrack = (MusicCount > 0) ? MusicNames[SelectedMusicIndex] : Tr("Không có nhạc", "No tracks");
        Rectangle trackBox = { 552, 298, 286, 42 };
        DrawCard(trackBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        DrawTextCentered(curTrack, trackBox, 16, WHITE);
        if (MusicCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 298, 44, 42 }, "<", 20, false)) {
                SelectedMusicIndex = (SelectedMusicIndex - 1 + MusicCount) % MusicCount;
                if (MusicEnabled) StartBackgroundMusic();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 298, 44, 42 }, ">", 20, false)) {
                SelectedMusicIndex = (SelectedMusicIndex + 1) % MusicCount;
                if (MusicEnabled) StartBackgroundMusic();
                SaveSettings();
            }
        }

        // 4. Sound Effects (SFX) On/Off
        DrawTextFit(Tr("Hiệu ứng âm (SFX):", "Sound Effects (SFX):"), 240, 380, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 370, 210, 42 }, SfxEnabled ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, SfxEnabled)) {
            SfxEnabled = !SfxEnabled;
            SaveSettings();
        }

        // 5. SFX Volume Slider (0% - 100%) + Compact Test Button
        DrawTextFit(Tr("Âm lượng SFX:", "SFX Volume:"), 240, 442, 250, 20, WHITE);
        Rectangle sfxTrack = { 500, 448, 340, 12 };
        DrawRectangleRounded(sfxTrack, 0.5f, 4, (Color){ 16, 12, 18, 235 });
        DrawRectangleRounded((Rectangle){ sfxTrack.x, sfxTrack.y, sfxTrack.width * SfxVolume, sfxTrack.height }, 0.5f, 4, GetThemeBorderColor());
        DrawCircleV((Vector2){ sfxTrack.x + sfxTrack.width * SfxVolume, sfxTrack.y + 6 }, 11, GetThemeTitleColor());
        char sfxPct[16]; sprintf(sfxPct, "%d%%", (int)roundf(SfxVolume * 100));
        DrawTextU(sfxPct, 858, 440, 18, WHITE);

        Rectangle sfxHit = { sfxTrack.x - 10, sfxTrack.y - 14, sfxTrack.width + 20, 40 };
        if (CheckCollisionPointRec(mp, sfxHit) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) DraggingSfxVol = true;
        if (DraggingSfxVol) {
            SetSfxVol((mp.x - sfxTrack.x) / sfxTrack.width);
        }

        if (DrawCrimsonButton((Rectangle){ 928, 432, 118, 40 }, Tr("Thử Âm", "Test"), 16, false)) {
            PlayPiecePlaceSfx(true, false, 1);
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (DraggingBgmVol || DraggingSfxVol) SaveSettings();
            DraggingBgmVol = false;
            DraggingSfxVol = false;
        }

        // 6. Mute When Unfocused
        DrawTextFit(Tr("Tắt tiếng khi ẩn cửa sổ:", "Mute When Unfocused:"), 240, 510, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 500, 210, 42 }, MuteOnUnfocus ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, MuteOnUnfocus)) {
            MuteOnUnfocus = !MuteOnUnfocus;
            SaveSettings();
        }
    }

    if (DrawCrimsonButton((Rectangle){ 540, 640, 200, 50 }, Tr("Quay Lại", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE)) {
        DraggingBgmVol = false;
        DraggingSfxVol = false;
        CurrentScreen = ReturnScreenFromSettings;
    }
}

// ============================================================================
// Screen: Statistics
// ============================================================================
static void UpdateDrawStats() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 180, 48, 920, 664 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);
    DrawTextU(Tr("THỐNG KÊ TỔNG QUAN", "OVERALL STATISTICS"), 230, 76, 28, GetThemeTitleColor());

    float p1WinRate = (Stats.totalGames > 0) ? (100.0f * Stats.p1Wins / Stats.totalGames) : 0.0f;
    float p2WinRate = (Stats.totalGames > 0) ? (100.0f * (Stats.p2Wins + Stats.botWins) / Stats.totalGames) : 0.0f;
    float drawRate = (Stats.totalGames > 0) ? (100.0f * Stats.draws / Stats.totalGames) : 0.0f;

    static char lines[8][128];
    sprintf(lines[0], "%s: %d  (%s: %d  |  %s: %d)", Tr("Tổng số ván", "Total Games"), Stats.totalGames, Tr("2 Người", "2P"), Stats.pvpGames, Tr("Đấu Máy", "Vs Bot"), Stats.pveGames);
    sprintf(lines[1], "%s: %d  (%.1f%%)", Tr("Bên X thắng", "X Wins"), Stats.p1Wins, p1WinRate);
    sprintf(lines[2], "%s: %d  (%s: %d | %s: %d - %.1f%%)", Tr("Bên O thắng", "O Wins"), Stats.p2Wins + Stats.botWins, Tr("Người", "Human"), Stats.p2Wins, Tr("Máy", "Bot"), Stats.botWins, p2WinRate);
    sprintf(lines[3], "%s: %d  (%.1f%%)", Tr("Hòa", "Draws"), Stats.draws, drawRate);
    sprintf(lines[4], "%s: %d / %d / %d", Tr("Thắng Máy (Dễ / TB / Khó)", "Wins vs Bot (E / M / H)"), Stats.pveEasyWins, Stats.pveMedWins, Stats.pveHardWins);
    sprintf(lines[5], "%s: %d", Tr("Tổng số nước đi", "Total Moves"), Stats.totalMoves);
    sprintf(lines[6], "%s: %02d:%02d", Tr("Tổng thời gian chơi", "Total Playtime"), Stats.totalPlaytimeSec / 60, Stats.totalPlaytimeSec % 60);
    float avgMoves = (Stats.totalGames > 0) ? ((float)Stats.totalMoves / Stats.totalGames) : 0.0f;
    sprintf(lines[7], "%s: %.1f", Tr("Trung bình nước đi / ván", "Avg Moves / Game"), avgMoves);

    for (int i = 0; i < 8; i++) {
        DrawCard((Rectangle){ 230, 130.0f + i * 52.0f, 820, 42 }, GetThemePanelBg(), GetThemeBorderColor(), 0.15f);
        DrawTextFit(lines[i], 250, 141.0f + i * 52.0f, 780, 18, WHITE);
    }

    DrawTextU(Tr("Tỉ lệ thắng X / Hòa / O:", "Win Rate Bar (X / Draw / O):"), 230, 560, 17, GetThemeTitleColor());
    Rectangle bar = { 230, 588, 820, 22 };
    DrawRectangleRounded(bar, 0.4f, 6, (Color){ 16, 12, 18, 235 });
    if (Stats.totalGames > 0) {
        float w1 = bar.width * (p1WinRate / 100.0f);
        float wd = bar.width * (drawRate / 100.0f);
        float w2 = bar.width - w1 - wd;
        if (w1 > 0) DrawRectangle((int)bar.x, (int)bar.y, (int)w1, (int)bar.height, GetThemePieceColor(true));
        if (wd > 0) DrawRectangle((int)(bar.x + w1), (int)bar.y, (int)wd, (int)bar.height, (Color){ 148, 163, 184, 255 });
        if (w2 > 0) DrawRectangle((int)(bar.x + w1 + wd), (int)bar.y, (int)w2, (int)bar.height, GetThemePieceColor(false));
    }

    if (DrawButton((Rectangle){ 230, 636, 220, 48 }, Tr("Xóa Thống Kê", "Reset Stats"), (Color){ 96, 22, 26, 255 }, (Color){ 156, 32, 38, 255 }, WHITE, 18, false)) {
        ResetStats();
    }
    if (DrawCrimsonButton((Rectangle){ 850, 636, 200, 48 }, Tr("Quay Lại", "Back"), 19, true) || IsKeyPressed(KEY_ESCAPE)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Screen: How To Play & About
// ============================================================================
static void UpdateDrawInfoScreen(bool isAbout) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 220, 80, 840, 580 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    if (!isAbout) {
        DrawTextFit(Tr("HƯỚNG DẪN CHƠI CARO", "HOW TO PLAY CARO"), 265, 110, 750, 28, GetThemeTitleColor());
        const char* lines[6] = {
            Tr("1. Bàn cờ 15x15. Hai bên lần lượt đánh quân X và O.", "1. 15x15 board. Players take turns placing X and O."),
            Tr("2. Nhấp chuột trái hoặc dùng WASD / Mũi tên + Enter để đánh.", "2. Left-click or use WASD / Arrow keys + Enter."),
            Tr("3. Xếp đủ 5 quân liên tiếp ngang, dọc hoặc chéo để thắng ván.", "3. Connect 5 in a row horizontally, vertically, or diagonally."),
            Tr("4. Mỗi lượt có 30 giây suy nghĩ. Hết giờ máy tự đánh ngẫu nhiên!", "4. 30-second turn timer. Timeout plays a random move!"),
            Tr("5. Nhập số trận thắng liên tiếp để đặt điều kiện thắng chung cuộc.", "5. Set consecutive wins target to win the full match."),
            Tr("6. Phím [L] Lưu, [T] Tải, [M] Nhạc, [ESC] Menu chính.", "6. Keys: [L] Save, [T] Load, [M] Music, [ESC] Main Menu.")
        };
        for (int i = 0; i < 6; i++) DrawTextFit(lines[i], 265, 180.0f + i * 52.0f, 760, 18, WHITE);
    } else {
        DrawTextFit(Tr("TÁC GIẢ", "ABOUT"), 265, 108, 750, 28, GetThemeTitleColor());
        DrawTextFit(Tr("Đồ án game caro - Cơ Sở Lập Trình HCMUS", "Caro game seminar - Fundamentals of Programming HCMUS"), 265, 162, 760, 21, GetThemeTitleColor());
        DrawTextFit(Tr("Giáo viên hướng dẫn: Trương Toàn Thịnh", "Instructor: Truong Toan Thinh"), 265, 212, 760, 20, WHITE);
        DrawTextFit(Tr("Thành viên:", "Members:"), 265, 260, 760, 20, GetThemeTitleColor());
        if (Language == 0) {
            const char* membersVi[5] = {
                "- Đặng Hoàng Phúc",
                "- Nguyễn Lê Vĩnh Hưng",
                "- Đào Ngọc Quỳnh Anh",
                "- Trần Quốc Tiến",
                "- Nguyễn Việt Dũng"
            };
            for (int i = 0; i < 5; i++) {
                DrawTextFit(membersVi[i], 295, 298.0f + i * 42.0f, 720, 19, WHITE);
            }
        } else {
            const char* membersEn[5] = {
                "Dang Hoang Phuc",
                "Nguyen Le Vinh Hung",
                "Dao Ngoc Quynh Anh",
                "Tran Quoc Tien",
                "Nguyen Viet Dung"
            };
            for (int i = 0; i < 5; i++) {
                float y = 298.0f + i * 42.0f;
                // Crisp 16-bit pixel bullet dot (avoids missing Unicode U+2022 glyph in pixel fonts)
                DrawRectangle(297, (int)(y + 6.0f), 6, 6, WHITE);
                DrawTextFit(membersEn[i], 314, y, 700, 19, WHITE);
            }
        }
    }

    if (DrawCrimsonButton((Rectangle){ 540, 560, 200, 50 }, Tr("Quay Lại", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE)) {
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
        bool urgencyMusicNow = (CurrentScreen == SCR_GAMEPLAY && GraphicsQuality == 2 &&
                                HighUrgencyFx && RoundWinner == 2 && !ShowSaveModal &&
                                TurnTimeLeft <= 5.0f && TurnTimeLeft > 0.0f);
        SetGameplayUrgencyMusic(urgencyMusicNow);
        UpdateMusicLoop();

        BeginVirtualDrawing();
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
        EndVirtualDrawing();
    }
}
