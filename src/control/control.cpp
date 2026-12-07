#define _CRT_SECURE_NO_WARNINGS
#include "control/control.h"
#include "model/model.h"
#include "view/view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum AppScreen {
    SCR_MAIN_MENU = 0,
    SCR_MODE_SELECT,
    SCR_NEW_GAME_SETUP,
    SCR_GAMEPLAY,
    SCR_LOAD_GAME,
    SCR_SETTINGS,
    SCR_STATS,
    SCR_REPLAY,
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

// Load Game / Settings / Stats scroll & tab state
static float LoadScrollOffset = 0.0f;
static bool DraggingScrollbar = false;
static int SettingsTab = 0;
static bool DraggingBgmVol = false;
static bool DraggingSfxVol = false;
static float StatsScrollOffset = 0.0f;
static bool DraggingStatsScrollbar = false;

// Setup state
static bool PostMatchEditMode = false;
static int ActiveTextBox = 0; // 0: none, 1: P1 name, 2: P2 name, 3: Consecutive wins
static char StreakInputBuf[8] = "3";

// Replay viewer playback state
static ReplayRecord ActiveReplay;
static int ReplayStep = 0;
static bool ReplayPlaying = false;
static int ReplaySpeed = 1; // 1x, 2x, 4x
static float ReplayTimer = 0.0f;

// ============================================================================
// UTF-8 Aware Text Input Helpers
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
        SaveMatchReplay(res, HasWinLine, WinLineCoords, RoundDurationSec);
        bool matchOver = (BestOfMode > 0 && (Streak1 >= BestOfMode || Streak2 >= BestOfMode));
        StartVictorySequence(res, HasWinLine, WinLineCoords, LastMoveR, LastMoveC, matchOver);
    }
}

void StartGame() {
    if (!isLoadGame) {
        StartNewRound(true);
    } else {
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
// Screen Controllers
// ============================================================================
static void UpdateMainMenu() {
    int choice = DrawMainMenuScreen();
    if (choice == 0) {
        CurrentScreen = SCR_MODE_SELECT;
    } else if (choice == 1) {
        ReturnScreenFromLoad = SCR_MAIN_MENU;
        LoadScrollOffset = 0.0f;
        CurrentScreen = SCR_LOAD_GAME;
    } else if (choice == 2) {
        StatsScrollOffset = 0.0f;
        DraggingStatsScrollbar = false;
        CurrentScreen = SCR_STATS;
    } else if (choice == 3) {
        CurrentScreen = SCR_ABOUT;
    } else if (choice == 4) {
        CurrentScreen = SCR_HOW_TO_PLAY;
    } else if (choice == 5) {
        ReturnScreenFromSettings = SCR_MAIN_MENU;
        CurrentScreen = SCR_SETTINGS;
    } else if (choice == 6) {
        ShouldExitApp = true;
    }
}

static void UpdateModeSelect() {
    int mode = DrawModeSelectScreen();
    if (mode == 1) {
        GameMode = 1;
        Player1_name[0] = '\0';
        Player2_name[0] = '\0';
        PostMatchEditMode = false;
        ActiveTextBox = 1;
        CurrentScreen = SCR_NEW_GAME_SETUP;
    } else if (mode == 2) {
        GameMode = 2;
        if (BotMode < 1 || BotMode > 3) BotMode = 2;
        Player1_name[0] = '\0';
        strcpy(Player2_name, BotMode == 1 ? "Easy" : (BotMode == 3 ? "Hard" : "Medium"));
        PostMatchEditMode = false;
        ActiveTextBox = 1;
        CurrentScreen = SCR_NEW_GAME_SETUP;
    } else if (mode == -1) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

static void UpdateNewGameSetup() {
    if (PostMatchEditMode && (ActiveTextBox == 1 || ActiveTextBox == 2)) {
        ActiveTextBox = 3;
    }

    int act = DrawSetupScreen(PostMatchEditMode, &ActiveTextBox, StreakInputBuf);

    if (ActiveTextBox == 3) {
        HandleTextInput(StreakInputBuf, 3, true);
    } else if (!PostMatchEditMode) {
        if (ActiveTextBox == 1) HandleTextInput(Player1_name, 36, false);
        else if (ActiveTextBox == 2 && GameMode == 1) HandleTextInput(Player2_name, 36, false);
    }

    if (act == -1) {
        CurrentScreen = PostMatchEditMode ? SCR_MAIN_MENU : SCR_MODE_SELECT;
        PostMatchEditMode = false;
    } else if (act == 1) {
        if (strlen(Player1_name) == 0) strcpy(Player1_name, "X");
        if (GameMode == 2) {
            strcpy(Player2_name, BotMode == 1 ? "Easy" : (BotMode == 3 ? "Hard" : "Medium"));
        } else if (strlen(Player2_name) == 0) {
            strcpy(Player2_name, "O");
        }
        BestOfMode = (strlen(StreakInputBuf) > 0) ? atoi(StreakInputBuf) : 0;
        if (BestOfMode < 0) BestOfMode = 0;
        PostMatchEditMode = false;
        isLoadGame = 0;
        StartGame();
        CurrentScreen = SCR_GAMEPLAY;
    }
}

static void UpdateGameplay() {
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
        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))    { if (CursorR > 0) CursorR--; }
        if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  { if (CursorR < BOARD_SIZE - 1) CursorR++; }
        if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  { if (CursorC > 0) CursorC--; }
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
            LoadScrollOffset = 0.0f;
            CurrentScreen = SCR_LOAD_GAME;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            ResetVictorySequence();
            CurrentScreen = SCR_MAIN_MENU;
        }
    }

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

    bool allowHudClicks = (RoundWinner == 2 && !ShowSaveModal);
    GameplayHudAction hudAct = DrawGameplayHud(CursorR, CursorC, hoverR, hoverC,
                                               RoundWinner, HasWinLine, WinLineCoords,
                                               TurnTimeLeft, TURN_TIME_MAX, allowHudClicks);

    if (RoundWinner != 2) {
        DrawVictoryBoardParticles();
    }
    if (useShakeCam) {
        EndMode2D();
    }

    if (hudAct == HUD_ACT_EXIT) {
        ResetVictorySequence();
        CurrentScreen = SCR_MAIN_MENU;
    } else if (hudAct == HUD_ACT_SAVE) {
        ShowSaveModal = true;
        SaveInputBuf[0] = '\0';
        SaveStatusMsg[0] = '\0';
    } else if (hudAct == HUD_ACT_SETTINGS) {
        ReturnScreenFromSettings = SCR_GAMEPLAY;
        CurrentScreen = SCR_SETTINGS;
    } else if (hudAct == HUD_ACT_LOAD) {
        ReturnScreenFromLoad = SCR_GAMEPLAY;
        LoadScrollOffset = 0.0f;
        CurrentScreen = SCR_LOAD_GAME;
    } else if (hudAct == HUD_ACT_TOGGLE_MUSIC) {
        ToggleMusic();
    } else if (hudAct == HUD_ACT_RESTART) {
        StartNewRound(false);
    }

    if (RoundWinner == 2 && !ShowSaveModal && GraphicsQuality == 2 && HighUrgencyFx && TurnTimeLeft <= 5.0f) {
        DrawUrgencyBorderFx(TurnTimeLeft);
    }

    if (RoundWinner != 2 && IsVictoryModalVisible()) {
        int modalAction = DrawVictoryModal();
        if (modalAction == 1) {
            bool matchOver = (BestOfMode > 0 && (Streak1 >= BestOfMode || Streak2 >= BestOfMode));
            if (matchOver) {
                if (GetReplayRecord(0, &ActiveReplay)) {
                    ReplayStep = 0;
                    ReplayPlaying = true;
                    ReplaySpeed = 1;
                    ReplayTimer = 0.0f;
                    CurrentScreen = SCR_REPLAY;
                }
            } else {
                StartNewRound(false);
            }
        } else if (modalAction == 2) {
            ResetVictorySequence();
            RoundWinner = 2;
            HasWinLine = false;
            CurrentScreen = SCR_MAIN_MENU;
        } else if (modalAction == 3) {
            // Post-match update: keep character names fixed, allow changing Avatar & Consecutive Wins only
            ResetVictorySequence();
            RoundWinner = 2;
            HasWinLine = false;
            PostMatchEditMode = true;
            ActiveTextBox = 3;
            snprintf(StreakInputBuf, sizeof(StreakInputBuf), "%d", BestOfMode);
            CurrentScreen = SCR_NEW_GAME_SETUP;
        }
    }

    if (ShowSaveModal) {
        HandleTextInput(SaveInputBuf, 48, false);
        int saveAct = DrawSaveGameModal(SaveInputBuf, SaveStatusMsg, SaveStatusError);
        if (saveAct == -1) {
            ShowSaveModal = false;
        } else if (saveAct == 1 && strlen(SaveInputBuf) > 0) {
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
                snprintf(fname, sizeof(fname), "%s.dat", SaveInputBuf);
                int count = GetSavedFileList(FileName, MAX_SAVES);
                bool existsInList = false;
                for (int i = 0; i < count; i++) {
                    if (strcmp(FileName[i], fname) == 0) existsInList = true;
                }
                if (!existsInList && count >= MAX_SAVES) {
                    strcpy(SaveStatusMsg, Tr("Đã đạt tối đa 10 file lưu!", "Max 10 save files reached!"));
                    SaveStatusError = true;
                } else if (SaveData(fname)) {
                    AddSaveToList(fname);
                    ShowSaveModal = false;
                } else {
                    strcpy(SaveStatusMsg, Tr("Không thể lưu file! Kiểm tra tên hợp lệ.", "Failed to save file! Check filename."));
                    SaveStatusError = true;
                }
            }
        }
    }
}

static void UpdateLoadGame() {
    int selectedIdx = -1;
    int act = DrawLoadGameScreen(&LoadScrollOffset, &DraggingScrollbar, &selectedIdx);
    if (act == -1) {
        CurrentScreen = ReturnScreenFromLoad;
    } else if (act == 1 && selectedIdx >= 0 && selectedIdx < MAX_SAVES) {
        if (LoadData(FileName[selectedIdx])) {
            StartGame();
            CurrentScreen = SCR_GAMEPLAY;
        }
    } else if (act == 2 && selectedIdx >= 0 && selectedIdx < MAX_SAVES) {
        DeleteSaveFile(FileName[selectedIdx]);
    }
}

static void UpdateSettings() {
    if (DrawSettingsScreen(&SettingsTab, &DraggingBgmVol, &DraggingSfxVol)) {
        CurrentScreen = ReturnScreenFromSettings;
    }
}

static void UpdateStats() {
    if (DrawStatsScreen(&StatsScrollOffset, &DraggingStatsScrollbar)) {
        DraggingStatsScrollbar = false;
        CurrentScreen = SCR_MAIN_MENU;
    }
}

static void UpdateReplayViewer() {
    if (ReplayPlaying) {
        float interval = 0.70f / (float)ReplaySpeed;
        ReplayTimer += GetFrameTime();
        if (ReplayTimer >= interval) {
            ReplayTimer = 0.0f;
            if (ReplayStep < ActiveReplay.moveCount) {
                ReplayStep++;
                bool isX = (ActiveReplay.moves[ReplayStep - 1].piece == -1);
                PlayPiecePlaceSfx(isX, (ActiveReplay.gameMode == 2 && !isX), ActiveReplay.botMode);
            } else {
                ReplayPlaying = false;
            }
        }
    }

    if (IsKeyPressed(KEY_SPACE)) {
        if (ReplayStep >= ActiveReplay.moveCount) ReplayStep = 0;
        ReplayPlaying = !ReplayPlaying;
        ReplayTimer = 0.0f;
    } else if (IsKeyPressed(KEY_LEFT)) {
        ReplayPlaying = false;
        if (ReplayStep > 0) ReplayStep--;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        ReplayPlaying = false;
        if (ReplayStep < ActiveReplay.moveCount) {
            ReplayStep++;
            bool isX = (ActiveReplay.moves[ReplayStep - 1].piece == -1);
            PlayPiecePlaceSfx(isX, (ActiveReplay.gameMode == 2 && !isX), ActiveReplay.botMode);
        }
    } else if (IsKeyPressed(KEY_HOME)) {
        ReplayPlaying = false;
        ReplayStep = 0;
    } else if (IsKeyPressed(KEY_END)) {
        ReplayPlaying = false;
        ReplayStep = ActiveReplay.moveCount;
    }

    ReplayUiAction act = DrawReplayViewerScreen(&ActiveReplay, ReplayStep, ReplayPlaying, ReplaySpeed);
    if (act == RPL_ACT_BACK) {
        ReplayPlaying = false;
        CurrentScreen = SCR_GAMEPLAY;
    } else if (act == RPL_ACT_FIRST) {
        ReplayPlaying = false;
        ReplayStep = 0;
    } else if (act == RPL_ACT_PREV) {
        ReplayPlaying = false;
        if (ReplayStep > 0) ReplayStep--;
    } else if (act == RPL_ACT_TOGGLE_PLAY) {
        if (ReplayStep >= ActiveReplay.moveCount) ReplayStep = 0;
        ReplayPlaying = !ReplayPlaying;
        ReplayTimer = 0.0f;
    } else if (act == RPL_ACT_NEXT) {
        ReplayPlaying = false;
        if (ReplayStep < ActiveReplay.moveCount) {
            ReplayStep++;
            bool isX = (ActiveReplay.moves[ReplayStep - 1].piece == -1);
            PlayPiecePlaceSfx(isX, (ActiveReplay.gameMode == 2 && !isX), ActiveReplay.botMode);
        }
    } else if (act == RPL_ACT_LAST) {
        ReplayPlaying = false;
        ReplayStep = ActiveReplay.moveCount;
    } else if (act == RPL_ACT_CYCLE_SPEED) {
        ReplaySpeed = (ReplaySpeed == 1) ? 2 : ((ReplaySpeed == 2) ? 4 : 1);
    }
}

static void UpdateInfoScreen(bool isAbout) {
    if (DrawInfoScreen(isAbout)) {
        CurrentScreen = SCR_MAIN_MENU;
    }
}

// ============================================================================
// Main Application Loop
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
            case SCR_MAIN_MENU:      UpdateMainMenu(); break;
            case SCR_MODE_SELECT:    UpdateModeSelect(); break;
            case SCR_NEW_GAME_SETUP: UpdateNewGameSetup(); break;
            case SCR_GAMEPLAY:       UpdateGameplay(); break;
            case SCR_LOAD_GAME:      UpdateLoadGame(); break;
            case SCR_SETTINGS:       UpdateSettings(); break;
            case SCR_STATS:          UpdateStats(); break;
            case SCR_REPLAY:         UpdateReplayViewer(); break;
            case SCR_HOW_TO_PLAY:    UpdateInfoScreen(false); break;
            case SCR_ABOUT:          UpdateInfoScreen(true); break;
        }
        EndVirtualDrawing();
    }
}
