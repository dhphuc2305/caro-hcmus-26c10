#ifndef CARO_VIEW_H
#define CARO_VIEW_H

#include "raylib.h"
#include "model/model.h"

#define SCREEN_W 1280
#define SCREEN_H 720
#define CELL_SIZE 36
#define BOARD_PX (BOARD_SIZE * CELL_SIZE)
#define BOARD_ORIGIN_X ((SCREEN_W - BOARD_PX) / 2)
#define BOARD_ORIGIN_Y 112

// Dynamic asset lists exposed for UI
extern char FontNames[32][64];
extern int FontCount;
extern char MusicNames[32][64];
extern int MusicCount;
extern int ThemeCount;

// Action enums returned by pure View screens to Controller
enum GameplayHudAction {
    HUD_ACT_NONE = 0,
    HUD_ACT_EXIT,
    HUD_ACT_SAVE,
    HUD_ACT_SETTINGS
};

enum ReplayUiAction {
    RPL_ACT_NONE = 0,
    RPL_ACT_BACK,
    RPL_ACT_FIRST,
    RPL_ACT_PREV,
    RPL_ACT_TOGGLE_PLAY,
    RPL_ACT_NEXT,
    RPL_ACT_LAST,
    RPL_ACT_CYCLE_SPEED
};

// Lifecycle & core canvas (view_core.cpp)
void InitRaylibView();
void CloseRaylibView();
Vector2 GetVirtualMouse();
void ApplyResolution(int mode);
void BeginVirtualDrawing();
void EndVirtualDrawing();
const char* Tr(const char* vi, const char* en);
void LoadSelectedFont();

// Text & generic UI widgets (view_core.cpp)
void DrawTextU(const char* text, float x, float y, float fontSize, Color color);
void DrawTextFit(const char* text, float x, float y, float maxWidth, float fontSize, Color color);
float MeasureTextU(const char* text, float fontSize);
void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color);
void DrawCaroTitleLogo(float centerX, float centerY, float maxWidth);
void DrawCard(Rectangle r, Color bg, Color border, float roundness);
bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active);
bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active);

// Themes, avatars, pieces, backgrounds (view_themes.cpp)
void LoadSelectedTheme();
void RollRandomMixTheme();
const char* GetCurrentThemeName();
const char* GetThemeNameByIndex(int idx);
const char* GetMixBgThemeName();
const char* GetMixPieceThemeName();
int GetThemeCharCount();
int GetTotalGlobalCharCount();
void NormalizePlayerAvatarsForActiveMode();
Color GetThemePanelBg();
Color GetThemeCardBg();
Color GetThemeBorderColor();
Color GetThemeTitleColor();
Color GetThemePieceColor(bool isX);
void DrawFestiveBackground(bool isMenu);
void DrawPieceIcon(bool isX, float cx, float cy, float size, bool useCustomTex);
void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent);
const char* GetBotFormName(int botMode);
void DrawBotAvatar(int botMode, float cx, float cy, float radius, Color accent);

// Audio (view_audio.cpp)
void StartBackgroundMusic();
void StopBackgroundMusic();
void ToggleMusic();
void UpdateMusicLoop();
void SetMusicVol(float vol);
void SetSfxVol(float vol);
void SetGameplayUrgencyMusic(bool active);
void PlayPiecePlaceSfx(bool isX, bool isBotMove, int botMode);
void PlayCountdownTickSfx(int secLeft);

// Board, side card, VFX & victory modal (view_board_vfx.cpp)
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]);
void DrawReplayBoardRaylib(const int board[BOARD_SIZE][BOARD_SIZE], int lastR, int lastC, bool showWinLine, const int winCoords[5][2]);
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int wins, int losses, int steps, int streak, int targetStreak, bool isX, bool isActiveTurn, bool isBotSide, int botDifficulty);
void StartVictorySequence(int winner, bool hasWinLine, int winCoords[5][2], int fifthR, int fifthC, bool matchOver);
void ResetVictorySequence();
void UpdateVictorySequence(float dt);
bool IsVictoryModalVisible();
Vector2 GetVictoryShakeOffset();
void DrawVictoryBoardParticles();
int DrawVictoryModal();
void NotifyPiecePlaced(int r, int c, bool isX);
void DrawHighTierGameplayVignette();
void DrawUrgencyBorderFx(float turnTimeLeft);

// Screen layouts (view_screens.cpp)
int DrawMainMenuScreen();
int DrawModeSelectScreen();
int DrawSetupScreen(bool postMatchEdit, int* activeTextBox, char* streakInputBuf, const char* errorMsg);
GameplayHudAction DrawGameplayHud(int cursorR, int cursorC, int hoverR, int hoverC,
                                  int roundWinner, bool hasWinLine, int winLineCoords[5][2],
                                  float turnTimeLeft, float turnTimeMax, bool allowHudClicks);
int DrawSaveGameModal(char* saveInputBuf, const char* statusMsg, bool statusError);
int DrawExitConfirmModal();
int DrawLoadGameScreen(float* scrollOffset, bool* draggingScrollbar, int* outSelectedIndex);
bool DrawSettingsScreen(int* settingsTab, bool* draggingBgmVol, bool* draggingSfxVol);
bool DrawStatsScreen(float* scrollOffset, bool* draggingScrollbar, int* selectedSaveIdx);
ReplayUiAction DrawReplayViewerScreen(const ReplayRecord* rec, int currentStep, bool isPlaying, int speedMult);
bool DrawInfoScreen(bool isAbout);

#endif // CARO_VIEW_H
