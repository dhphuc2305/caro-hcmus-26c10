#define _CRT_SECURE_NO_WARNINGS
#include "view/view_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ============================================================================
// Screen: Main Menu
// ============================================================================
int DrawMainMenuScreen() {
    DrawFestiveBackground(true);
    DrawCaroTitleLogo(188.0f, 92.0f, 276.0f);

    const char* labels[7] = {
        Tr("Game Mới", "New Game"),
        Tr("Tiếp Tục", "Load Game"),
        Tr("Thống Kê", "Statistics"),
        Tr("Tác Giả", "About"),
        Tr("Hướng Dẫn", "How To Play"),
        Tr("Cài Đặt", "Settings"),
        Tr("Thoát", "Exit")
    };

    float startY = 172.0f;
    float btnW = 280.0f;
    float btnH = 58.0f;
    float gap = 15.0f;
    int clickedIdx = -1;
    for (int i = 0; i < 7; i++) {
        Rectangle r = { 48.0f, startY + i * (btnH + gap), btnW, btnH };
        if (DrawCrimsonButton(r, labels[i], 22, false)) {
            clickedIdx = i;
        }
    }
    return clickedIdx;
}

// ============================================================================
// Screen: Mode Select
// ============================================================================
int DrawModeSelectScreen() {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 300, 110, 680, 500 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    const char* hdr = Tr("CHỌN CHẾ ĐỘ CHƠI", "SELECT GAME MODE");
    DrawTextCentered(hdr, (Rectangle){ 300, 142, 680, 44 }, 32, GetThemeTitleColor());

    if (DrawCrimsonButton((Rectangle){ 380, 230, 520, 84 }, Tr("ĐẤU VỚI NGƯỜI", "PVP"), 26, false)) {
        return 1;
    }
    if (DrawCrimsonButton((Rectangle){ 380, 348, 520, 84 }, Tr("ĐẤU VỚI MÁY", "PVE"), 26, false)) {
        return 2;
    }
    if (DrawButton((Rectangle){ 520, 516, 240, 52 }, Tr("Quay Lại", "Back"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        return -1;
    }
    return 0;
}

// ============================================================================
// Screen: Setup (Full edit on New Game; Locked Names + Bot Diff in Post-Match)
// ============================================================================
int DrawSetupScreen(bool postMatchEdit, int* activeTextBox, char* streakInputBuf, const char* errorMsg) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 140, 22, 1000, 676 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    char hdr[96];
    if (postMatchEdit) {
        sprintf(hdr, "%s", Tr("CẬP NHẬT SAU TRẬN ĐẤU", "POST-MATCH UPDATE"));
    } else if (GameMode == 1) {
        sprintf(hdr, "%s", Tr("THIẾT LẬP - 2 NGƯỜI CHƠI", "SETUP - 2 PLAYERS"));
    } else {
        sprintf(hdr, "%s", Tr("CHẾ ĐỘ CHƠI", "MATCH SETUP"));
    }
    DrawTextCentered(hdr, (Rectangle){ 140, 38, 1000, 38 }, 30, GetThemeTitleColor());

    if (postMatchEdit) {
        DrawTextCentered(
            Tr("Giữ nguyên tên nhân vật — Chỉ thay đổi Ảnh đại diện và Số chuỗi thắng!",
               "Character names fixed — You can update Avatar and Consecutive Wins only!"),
            (Rectangle){ 160, 76, 960, 22 }, 15, (Color){ 134, 239, 172, 235 });
    }

    // Consecutive Wins Target Input Box (always editable)
    DrawTextFit(Tr("Số trận thắng liên tiếp để thắng chung cuộc (0 = Tự do):",
                   "Consecutive wins to win match (0 = Free):"), 190, 112, 645, 19, WHITE);
    Rectangle streakBox = { 850, 102, 120, 42 };
    bool streakAct = (*activeTextBox == 3);
    DrawRectangleRounded(streakBox, 0.16f, 6, (Color){ 16, 12, 18, 235 });
    DrawRectangleRoundedLinesEx(streakBox, 0.16f, 6, streakAct ? 3.0f : 2.0f, streakAct ? GetThemeTitleColor() : GetThemeBorderColor());
    if (strlen(streakInputBuf) > 0) {
        DrawTextCentered(streakInputBuf, streakBox, 22, WHITE);
    } else {
        DrawTextCentered("0", streakBox, 22, (Color){ 148, 163, 184, 180 });
    }
    if (CheckCollisionPointRec(GetVirtualMouse(), streakBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        *activeTextBox = 3;
    }

    // Player Cards (Side X & Side O — no piece icons before labels)
    for (int p = 0; p < 2; p++) {
        float px = (p == 0) ? 190.0f : 660.0f;
        Rectangle pCard = { px, 164, 430, 396 };
        Color accent = GetThemePieceColor(p == 0);
        DrawCard(pCard, GetThemePanelBg(), GetThemeBorderColor(), 0.06f);

        const char* sideTag = (p == 0) ? Tr("BÊN X", "SIDE X") : Tr("BÊN O", "SIDE O");
        DrawTextU(sideTag, px + 30, 182, 22, GetThemeTitleColor());

        if (p == 1 && GameMode == 2) {
            // Bot Difficulty Selector (locked during postMatchEdit so bot name stays fixed)
            const char* diffLabels[3] = { Tr("Dễ", "Easy"), Tr("Trung Bình", "Medium"), Tr("Khó", "Hard") };
            for (int d = 0; d < 3; d++) {
                Rectangle dr = { px + 26.0f + d * 128.0f, 224, 120, 44 };
                bool isSel = (BotMode == d + 1);
                if (postMatchEdit) {
                    Color bg = isSel ? (Color){ 56, 36, 44, 220 } : (Color){ 24, 28, 38, 175 };
                    Color bd = isSel ? GetThemeBorderColor() : (Color){ 71, 85, 105, 140 };
                    Color tx = isSel ? GetThemeTitleColor() : (Color){ 130, 142, 160, 170 };
                    DrawRectangleRounded(dr, 0.16f, 6, bg);
                    DrawRectangleRoundedLinesEx(dr, 0.16f, 6, isSel ? 2.5f : 1.5f, bd);
                    DrawTextCentered(diffLabels[d], dr, 16, tx);
                } else {
                    if (DrawCrimsonButton(dr, diffLabels[d], 16, isSel)) {
                        BotMode = d + 1;
                    }
                }
            }
            DrawBotAvatar(BotMode, px + 215, 414, 112, accent);
        } else {
            // Player Name box (locked read-only in postMatchEdit)
            Rectangle nameBox = { px + 30, 224, 370, 46 };
            char* namePtr = (p == 0) ? Player1_name : Player2_name;
            if (postMatchEdit) {
                DrawRectangleRounded(nameBox, 0.16f, 6, (Color){ 24, 28, 38, 210 });
                DrawRectangleRoundedLinesEx(nameBox, 0.16f, 6, 1.5f, (Color){ 100, 116, 139, 175 });
                DrawTextFit(strlen(namePtr) > 0 ? namePtr : (p == 0 ? "X" : "O"),
                            nameBox.x + 14, nameBox.y + 12, nameBox.width - 112, 20, (Color){ 203, 213, 225, 220 });
                DrawTextFit(Tr("[CỐ ĐỊNH]", "[LOCKED]"), nameBox.x + nameBox.width - 96, nameBox.y + 14, 88, 14, (Color){ 148, 163, 184, 210 });
            } else {
                bool boxActive = (*activeTextBox == p + 1);
                bool hasErr = (errorMsg && strlen(errorMsg) > 0);
                bool nameErr = hasErr && (strlen(namePtr) == 0 || (GameMode == 1 && strlen(Player1_name) > 0 && strlen(Player2_name) > 0) || (GameMode == 2 && p == 0));
                Color boxBorder = nameErr ? (Color){ 239, 68, 68, 255 } : (boxActive ? GetThemeTitleColor() : GetThemeBorderColor());
                DrawRectangleRounded(nameBox, 0.16f, 6, (Color){ 16, 12, 18, 235 });
                DrawRectangleRoundedLinesEx(nameBox, 0.16f, 6, (boxActive || nameErr) ? 3.0f : 2.0f, boxBorder);
                if (strlen(namePtr) > 0) {
                    DrawTextFit(namePtr, nameBox.x + 14, nameBox.y + 12, nameBox.width - 28, 20, WHITE);
                } else {
                    DrawTextFit(Tr("Nhập tên (tối đa 16 ký tự)...", "Enter name (max 16 chars)..."), nameBox.x + 14, nameBox.y + 12, nameBox.width - 28, 17, (Color){ 148, 163, 184, 190 });
                }
                if (CheckCollisionPointRec(GetVirtualMouse(), nameBox) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    *activeTextBox = p + 1;
                }
            }

            // Human Avatar Selector (always editable!)
            int charCnt = RandomMixMode ? GetTotalGlobalCharCount() : GetThemeCharCount();
            if (charCnt <= 0) charCnt = 1;
            int* avPtr = (p == 0) ? &Player1_avatar : &Player2_avatar;
            *avPtr = ((*avPtr % charCnt) + charCnt) % charCnt;

            if (RandomMixMode && charCnt > 1) {
                if (DrawCrimsonButton((Rectangle){ px + 286, 176, 114, 36 }, Tr("Ngẫu Nhiên", "Random"), 14, false)) {
                    *avPtr = (*avPtr + 1 + (rand() % (charCnt - 1))) % charCnt;
                }
            }

            DrawAvatar(*avPtr, px + 215, 414, 112, accent);

            if (DrawCrimsonButton((Rectangle){ px + 28, 390, 52, 48 }, "<", 24, false)) {
                *avPtr = (*avPtr + charCnt - 1) % charCnt;
            }
            if (DrawCrimsonButton((Rectangle){ px + 350, 390, 52, 48 }, ">", 24, false)) {
                *avPtr = (*avPtr + 1) % charCnt;
            }
        }
    }

    if (errorMsg && strlen(errorMsg) > 0) {
        DrawTextCentered(errorMsg, (Rectangle){ 190, 568, 900, 24 }, 16, (Color){ 252, 165, 165, 255 });
    }

    const char* backLbl = postMatchEdit ? Tr("Menu Chính", "Main Menu") : Tr("Quay Lại", "Back");
    if (DrawButton((Rectangle){ 190, 602, 210, 54 }, backLbl, GetThemePanelBg(), GetThemeCardBg(), WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        return -1;
    }
    if (DrawCrimsonButton((Rectangle){ 830, 602, 260, 54 }, Tr("BẮT ĐẦU", "START MATCH"), 24, true)) {
        return 1;
    }
    return 0;
}

// ============================================================================
// Screen: Gameplay HUD (Upper-Left Exit, Upper-Right Save & Settings)
// ============================================================================
GameplayHudAction DrawGameplayHud(int cursorR, int cursorC, int hoverR, int hoverC,
                                  int roundWinner, bool hasWinLine, int winLineCoords[5][2],
                                  float turnTimeLeft, float turnTimeMax, bool allowHudClicks) {
    GameplayHudAction act = HUD_ACT_NONE;

    // ---- UPPER-LEFT CORNER: Exit button ----
    if (DrawButton((Rectangle){ 26, 16, 210, 44 }, Tr("<< Thoát (ESC)", "<< Exit (ESC)"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 17, false) && allowHudClicks) {
        act = HUD_ACT_EXIT;
    }

    // ---- UPPER-RIGHT CORNER: Save & Settings buttons ----
    if (DrawCrimsonButton((Rectangle){ 944, 16, 148, 44 }, Tr("Lưu (L)", "Save (L)"), 16, false) && allowHudClicks) {
        act = HUD_ACT_SAVE;
    }
    if (DrawCrimsonButton((Rectangle){ 1106, 16, 148, 44 }, Tr("Cài Đặt", "Settings"), 16, false) && allowHudClicks) {
        act = HUD_ACT_SETTINGS;
    }

    // ---- TOP CENTER: Title + 30s Turn Timer Bar ----
    const char* matchHdr = Tr("TRẬN ĐẤU", "MATCH");
    DrawTextCentered(matchHdr, (Rectangle){ (float)BOARD_ORIGIN_X, 8, (float)BOARD_PX, 34 }, 30, GetThemeTitleColor());

    Rectangle timerFrame = { (float)BOARD_ORIGIN_X, 46, (float)BOARD_PX, 42 };
    DrawCard(timerFrame, GetThemeCardBg(), GetThemeBorderColor(), 0.2f);
    char secBuf[48];
    sprintf(secBuf, "%s: %ds", Tr("THỜI GIAN", "TIMER"), (int)ceilf(turnTimeLeft > 0 ? turnTimeLeft : 0));
    Color timerCol = (turnTimeLeft <= 5.0f) ? (Color){ 239, 68, 68, 255 } : ((turnTimeLeft <= 10.0f) ? (Color){ 245, 158, 11, 255 } : (Color){ 52, 211, 153, 255 });
    DrawTextU(secBuf, timerFrame.x + 16, timerFrame.y + 11, 18, timerCol);

    Rectangle barBg = { timerFrame.x + 200, timerFrame.y + 14, timerFrame.width - 218, 14 };
    DrawRectangleRounded(barBg, 0.5f, 6, (Color){ 16, 12, 18, 235 });
    float ratio = (turnTimeMax > 0.0f) ? (turnTimeLeft / turnTimeMax) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    if (ratio > 0.01f) {
        DrawRectangleRounded((Rectangle){ barBg.x, barBg.y, barBg.width * ratio, barBg.height }, 0.5f, 6, timerCol);
    }

    // ---- CENTER: 15x15 Caro Board ----
    DrawBoardRaylib(cursorR, cursorC, (roundWinner == 2) ? hoverR : -1, (roundWinner == 2) ? hoverC : -1, hasWinLine, winLineCoords);

    // ---- BOTTOM CENTER BAR: Streak Goal + Playtime ----
    Rectangle botBar = { (float)BOARD_ORIGIN_X, (float)(BOARD_ORIGIN_Y + BOARD_PX + 14), (float)BOARD_PX, 40 };
    DrawCard(botBar, GetThemeCardBg(), GetThemeBorderColor(), 0.2f);
    char infoBot[128];
    if (BestOfMode > 0) {
        sprintf(infoBot, "%s: %d  |  %s: %02d:%02d", Tr("MỤC TIÊU CHUỖI THẮNG", "STREAK GOAL"), BestOfMode, Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    } else {
        sprintf(infoBot, "%s  |  %s: %02d:%02d", Tr("CHẾ ĐỘ TỰ DO", "FREE PLAY"), Tr("TG", "TIME"), MatchPlaytimeSec / 60, MatchPlaytimeSec % 60);
    }
    DrawTextCentered(infoBot, botBar, 17, GetThemeTitleColor());

    // ---- LEFT SIDE: Player 1 Portrait Card (Enlarged W/L, Steps, Streak; aligned with Board) ----
    DrawPlayerSideCard((Rectangle){ 26, (float)BOARD_ORIGIN_Y, 310, (float)BOARD_PX }, Player1_name, Player1_avatar,
                       Score1, Score2, Step1, Streak1, BestOfMode, true, _TURN && roundWinner == 2, false, 0);

    // ---- RIGHT SIDE: Player 2 / Bot Portrait Card (Enlarged W/L, Steps, Streak; aligned with Board) ----
    const char* p2Display = (GameMode == 2) ? GetBotFormName(BotMode) : Player2_name;
    DrawPlayerSideCard((Rectangle){ 944, (float)BOARD_ORIGIN_Y, 310, (float)BOARD_PX }, p2Display, Player2_avatar,
                       Score2, Score1, Step2, Streak2, BestOfMode, false, !_TURN && roundWinner == 2, (GameMode == 2), BotMode);

    return act;
}

// ============================================================================
// Modal: Exit Match Confirmation (Save & Exit | Continue Playing | Main Menu)
// ============================================================================
int DrawExitConfirmModal() {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 10, 18, 180 });
    Rectangle modal = { 380, 188, 520, 344 };
    DrawCard(modal, GetThemeCardBg(), GetThemeTitleColor(), 0.07f);

    DrawTextCentered(Tr("THOÁT TRẬN ĐẤU?", "EXIT MATCH?"), (Rectangle){ modal.x, modal.y + 22, modal.width, 40 }, 26, GetThemeTitleColor());
    DrawTextCentered(Tr("Bạn muốn làm gì trước khi rời khỏi bàn cờ?", "What would you like to do?"),
                     (Rectangle){ modal.x + 24, modal.y + 68, modal.width - 48, 28 }, 16, (Color){ 203, 213, 225, 235 });

    if (DrawCrimsonButton((Rectangle){ modal.x + 56, modal.y + 114, modal.width - 112, 54 }, Tr("Lưu & Thoát", "Save & Exit"), 20, true)) {
        return 1;
    }
    if (DrawButton((Rectangle){ modal.x + 56, modal.y + 182, modal.width - 112, 54 }, Tr("Tiếp Tục Chơi", "Continue Playing"),
                   GetThemePanelBg(), GetThemeCardBg(), WHITE, 20, false) || IsKeyPressed(KEY_ESCAPE)) {
        return 2;
    }
    if (DrawButton((Rectangle){ modal.x + 56, modal.y + 250, modal.width - 112, 54 }, Tr("Về Menu Chính", "Back to Main Menu"),
                   (Color){ 96, 22, 26, 255 }, (Color){ 156, 32, 38, 255 }, WHITE, 20, false)) {
        return 3;
    }
    return 0;
}

// ============================================================================
// Modal: Save Game (.dat binary format)
// ============================================================================
int DrawSaveGameModal(char* saveInputBuf, const char* statusMsg, bool statusError) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 6, 8, 165 });
    Rectangle modal = { 380, 220, 520, 280 };
    DrawCard(modal, GetThemeCardBg(), GetThemeTitleColor(), 0.08f);
    DrawTextU(Tr("LƯU VÁN CỜ", "SAVE GAME"), modal.x + 30, modal.y + 24, 24, GetThemeTitleColor());
    DrawTextU(Tr("Nhập tên file (không cần .dat):", "Enter save name (without .dat):"), modal.x + 30, modal.y + 68, 17, WHITE);

    Rectangle box = { modal.x + 30, modal.y + 100, 460, 44 };
    DrawRectangleRounded(box, 0.16f, 6, (Color){ 16, 12, 18, 235 });
    DrawRectangleRoundedLinesEx(box, 0.16f, 6, 2.0f, GetThemeTitleColor());
    DrawTextU(saveInputBuf, box.x + 12, box.y + 12, 19, WHITE);

    if (statusMsg && strlen(statusMsg) > 0) {
        DrawTextFit(statusMsg, modal.x + 30, modal.y + 156, modal.width - 60, 16,
                    statusError ? (Color){ 252, 165, 165, 255 } : (Color){ 134, 239, 172, 255 });
    }

    if (DrawButton((Rectangle){ modal.x + 30, modal.y + 204, 210, 46 }, Tr("Hủy", "Cancel"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 18, false) || IsKeyPressed(KEY_ESCAPE)) {
        return -1;
    }
    if (DrawCrimsonButton((Rectangle){ modal.x + 280, modal.y + 204, 210, 46 }, Tr("Lưu Ngay", "Save"), 18, true) || IsKeyPressed(KEY_ENTER)) {
        return 1;
    }
    return 0;
}

// ============================================================================
// Screen: Load Game (Sequentially Numbered 1..10, Max 10 Saves)
// ============================================================================
int DrawLoadGameScreen(float* scrollOffset, bool* draggingScrollbar, int* outSelectedIndex) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 100, 24, 1080, 672 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    int count = GetSavedFileList(FileName, MAX_SAVES);
    char hdr[96];
    snprintf(hdr, sizeof(hdr), "%s (%d/%d)", Tr("DANH SÁCH VÁN CỜ ĐÃ LƯU", "SAVED GAMES"), count, MAX_SAVES);
    DrawTextU(hdr, 140, 46, 26, GetThemeTitleColor());

    if (DrawCrimsonButton((Rectangle){ 1010, 38, 130, 42 }, Tr("Quay Lại", "Back"), 18, false) || IsKeyPressed(KEY_ESCAPE)) {
        return -1;
    }

    Rectangle listArea = { 130, 96, 990, 580 };
    if (count == 0) {
        DrawTextCentered(Tr("Chưa có file lưu nào!", "No saved games found!"), listArea, 24, (Color){ 203, 213, 225, 220 });
        return 0;
    }

    float cardH = 104.0f, gap = 14.0f;
    float contentH = count * (cardH + gap);
    float maxScroll = (contentH > listArea.height) ? (contentH - listArea.height) : 0.0f;

    float wheel = GetMouseWheelMove();
    *scrollOffset -= wheel * 42.0f;
    if (*scrollOffset < 0.0f) *scrollOffset = 0.0f;
    if (*scrollOffset > maxScroll) *scrollOffset = maxScroll;

    bool mouseInList = CheckCollisionPointRec(GetVirtualMouse(), listArea);
    int result = 0;
    BeginScissorMode((int)listArea.x, (int)listArea.y, (int)listArea.width, (int)listArea.height);
    SetButtonClipRect(listArea);
    for (int i = 0; i < count; i++) {
        float cy = listArea.y + i * (cardH + gap) - *scrollOffset;
        if (cy + cardH < listArea.y || cy > listArea.y + listArea.height) continue;

        Rectangle card = { listArea.x + 6, cy + 2, listArea.width - 28, cardH };
        DrawCard(card, GetThemePanelBg(), GetThemeBorderColor(), 0.08f);

        char cleanName[100];
        ExtractFileNameOnly(FileName[i], cleanName, sizeof(cleanName));
        StripFileExtension(cleanName);

        char numberedTitle[128];
        snprintf(numberedTitle, sizeof(numberedTitle), "%d. %s", i + 1, cleanName);

        SaveMeta meta;
        float maxMetaW = card.width - 255;
        if (GetSaveMetadata(FileName[i], &meta)) {
            DrawTextFit(numberedTitle, card.x + 20, card.y + 14, maxMetaW, 21, GetThemeTitleColor());

            char modeStr[80];
            if (meta.gameMode == 1) {
                if (meta.bestOfMode > 0) sprintf(modeStr, "%s (%s %d)", Tr("2 Người", "2P"), Tr("Chuỗi", "Streak"), meta.bestOfMode);
                else sprintf(modeStr, "%s", Tr("2 Người", "2P"));
            } else {
                sprintf(modeStr, "%s (%s)", Tr("Đấu Máy", "Bot"), GetBotFormName(meta.botMode));
            }
            const char* p2Label = (meta.gameMode == 2) ? GetBotFormName(meta.botMode) : meta.p2Name;
            char infoLine1[256];
            snprintf(infoLine1, sizeof(infoLine1), "%s  |  %s (%d) vs (%d) %s", modeStr, meta.p1Name, meta.score1, meta.score2, p2Label);
            DrawTextFit(infoLine1, card.x + 20, card.y + 44, maxMetaW, 17, WHITE);

            char infoLine2[192];
            const char* thLbl = meta.randomMixMode ? Tr("Ngẫu Nhiên", "Random Mix") : GetThemeNameByIndex(meta.themeIndex);
            snprintf(infoLine2, sizeof(infoLine2), "%s: %s   |   %s: %02d:%02d   |   %s: %s",
                     Tr("Chủ đề", "Theme"), thLbl,
                     Tr("TG", "Time"), meta.playtimeSec / 60, meta.playtimeSec % 60,
                     Tr("Ngày lưu", "Saved"), meta.saveDate);
            DrawTextFit(infoLine2, card.x + 20, card.y + 70, maxMetaW, 15, (Color){ 203, 213, 225, 220 });
        } else {
            DrawTextFit(numberedTitle, card.x + 20, card.y + 38, maxMetaW, 20, WHITE);
        }

        if (DrawCrimsonButton((Rectangle){ card.x + card.width - 220, card.y + 28, 100, 44 }, Tr("Tải", "Load"), 18, true) && mouseInList) {
            if (outSelectedIndex) *outSelectedIndex = i;
            result = 1;
            break;
        }
        if (DrawButton((Rectangle){ card.x + card.width - 110, card.y + 28, 90, 44 }, Tr("Xóa", "Del"), (Color){ 96, 22, 26, 255 }, (Color){ 156, 32, 38, 255 }, WHITE, 18, false) && mouseInList) {
            if (outSelectedIndex) *outSelectedIndex = i;
            result = 2;
            break;
        }
    }
    ClearButtonClipRect();
    EndScissorMode();

    if (result != 0) return result;

    if (maxScroll > 0.0f) {
        Rectangle track = { listArea.x + listArea.width + 6, listArea.y, 14, listArea.height };
        DrawRectangleRounded(track, 0.5f, 4, (Color){ 16, 12, 18, 220 });
        float thumbH = (listArea.height / contentH) * listArea.height;
        if (thumbH < 40.0f) thumbH = 40.0f;
        float thumbY = track.y + (*scrollOffset / maxScroll) * (track.height - thumbH);
        DrawRectangleRounded((Rectangle){ track.x, thumbY, track.width, thumbH }, 0.5f, 4, GetThemeBorderColor());

        Vector2 mp = GetVirtualMouse();
        if (CheckCollisionPointRec(mp, track) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) *draggingScrollbar = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) *draggingScrollbar = false;
        if (*draggingScrollbar) {
            float rel = (mp.y - track.y - thumbH * 0.5f) / (track.height - thumbH);
            if (rel < 0.0f) rel = 0.0f;
            if (rel > 1.0f) rel = 1.0f;
            *scrollOffset = rel * maxScroll;
        }
    }
    return 0;
}

// ============================================================================
// Screen: Settings (3 Tabs: General | Display | Audio)
// ============================================================================
bool DrawSettingsScreen(int* settingsTab, bool* draggingBgmVol, bool* draggingSfxVol) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 190, 24, 900, 672 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);
    DrawTextU(Tr("CÀI ĐẶT HỆ THỐNG", "SETTINGS"), 240, 42, 26, GetThemeTitleColor());

    const char* tabLabels[3] = {
        Tr("Chung", "General"),
        Tr("Hiển Thị", "Display"),
        Tr("Âm Thanh", "Audio")
    };
    for (int t = 0; t < 3; t++) {
        Rectangle tr = { 240.0f + t * 272.0f, 84.0f, 256.0f, 44.0f };
        if (DrawCrimsonButton(tr, tabLabels[t], 19, *settingsTab == t)) {
            *settingsTab = t;
            *draggingBgmVol = false;
            *draggingSfxVol = false;
        }
    }
    DrawLineEx((Vector2){ 230, 138 }, (Vector2){ 1050, 138 }, 2.0f, Fade(GetThemeBorderColor(), 0.45f));

    if (*settingsTab == 0) {
        DrawTextU(Tr("Ngôn ngữ:", "Language:"), 240, 178, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 168, 185, 44 }, "Tiếng Việt", 18, Language == 0)) { Language = 0; SaveSettings(); }
        if (DrawCrimsonButton((Rectangle){ 705, 168, 185, 44 }, "English", 18, Language == 1))    { Language = 1; SaveSettings(); }

        char themeLbl[80];
        if (RandomMixMode) snprintf(themeLbl, sizeof(themeLbl), "%s:", Tr("Chủ đề (Ngẫu nhiên)", "Theme (Random)"));
        else snprintf(themeLbl, sizeof(themeLbl), "%s (%d/%d):", Tr("Chủ đề", "Theme"), ThemeCount > 0 ? SelectedThemeIndex + 1 : 0, ThemeCount);
        DrawTextFit(themeLbl, 240, 258, 250, 20, WHITE);

        Rectangle themeBox = { 552, 248, 286, 44 };
        DrawCard(themeBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        const char* dispTheme = RandomMixMode ? Tr("Phối Ngẫu Nhiên", "Random Mix") : GetCurrentThemeName();
        DrawTextCentered(dispTheme, themeBox, 17, GetThemeTitleColor());

        if (ThemeCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 248, 44, 44 }, "<", 20, false)) {
                RandomMixMode = false;
                SelectedThemeIndex = (SelectedThemeIndex - 1 + ThemeCount) % ThemeCount;
                LoadSelectedTheme();
                NormalizePlayerAvatarsForActiveMode();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 248, 44, 44 }, ">", 20, false)) {
                RandomMixMode = false;
                SelectedThemeIndex = (SelectedThemeIndex + 1) % ThemeCount;
                LoadSelectedTheme();
                NormalizePlayerAvatarsForActiveMode();
                SaveSettings();
            }
        }

        if (DrawCrimsonButton((Rectangle){ 900, 248, 146, 44 }, Tr("Ngẫu Nhiên", "Random"), 16, RandomMixMode)) {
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

        if (RandomMixMode) {
            char mixSummary[192];
            snprintf(mixSummary, sizeof(mixSummary), "%s: %s   |   %s: %s",
                     Tr("Nền", "BG"), GetMixBgThemeName(), Tr("Quân cờ", "Pieces"), GetMixPieceThemeName());
            DrawTextFit(mixSummary, 500, 300, 546, 15, GetThemeTitleColor());
        }

        char fontLbl[64];
        snprintf(fontLbl, sizeof(fontLbl), "%s (%d/%d):", Tr("Font chữ", "Font"), FontCount > 0 ? SelectedFontIndex + 1 : 0, FontCount);
        DrawTextFit(fontLbl, 240, 356, 250, 20, WHITE);

        Rectangle fontBox = { 552, 346, 286, 44 };
        const char* curFont = (FontCount > 0) ? FontNames[SelectedFontIndex] : "Default";
        DrawCard(fontBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        DrawTextCentered(curFont, fontBox, 16, WHITE);
        if (FontCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 346, 44, 44 }, "<", 20, false)) {
                SelectedFontIndex = (SelectedFontIndex - 1 + FontCount) % FontCount;
                LoadSelectedFont();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 346, 44, 44 }, ">", 20, false)) {
                SelectedFontIndex = (SelectedFontIndex + 1) % FontCount;
                LoadSelectedFont();
                SaveSettings();
            }
        }

    } else if (*settingsTab == 1) {
        DrawTextFit(Tr("Độ phân giải:", "Resolution:"), 240, 166, 240, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 490, 156, 176, 42 }, "HD (1280x720)", 16, ResolutionMode == 0)) { ApplyResolution(0); SaveSettings(); }
        if (DrawCrimsonButton((Rectangle){ 676, 156, 184, 42 }, "Full HD (1920x1080)", 15, ResolutionMode == 1)) { ApplyResolution(1); SaveSettings(); }
        if (DrawCrimsonButton((Rectangle){ 870, 156, 178, 42 }, Tr("Không Viền", "Borderless"), 16, ResolutionMode == 2)) { ApplyResolution(2); SaveSettings(); }

        DrawTextFit(Tr("Chất lượng đồ họa:", "Graphics Quality:"), 240, 232, 240, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 490, 222, 176, 42 }, Tr("Thấp", "LOW"), 17, GraphicsQuality == 0)) { GraphicsQuality = 0; SaveSettings(); }
        if (DrawCrimsonButton((Rectangle){ 676, 222, 184, 42 }, Tr("Trung Bình", "MEDIUM"), 17, GraphicsQuality == 1)) { GraphicsQuality = 1; SaveSettings(); }
        if (DrawCrimsonButton((Rectangle){ 870, 222, 178, 42 }, Tr("Cao", "HIGH"), 17, GraphicsQuality == 2)) { GraphicsQuality = 2; SaveSettings(); }

        const char* qDesc = (GraphicsQuality == 0)
            ? Tr("Tắt hạt nền & rung màn hình để tối ưu hiệu năng mượt nhẹ.", "Disables ambient particles & screen shake for max performance.")
            : ((GraphicsQuality == 1)
                ? Tr("Bóng mờ quân cờ, hiệu ứng nảy quân, hạt nền vừa phải & rung chuẩn.", "Ghost piece, piece pop, balanced particles & full win shake.")
                : Tr("Hạt nền dày, sóng xung kích đặt quân, ánh kim khung & mở khóa FX Cao.", "Full particles, placement shockwave, frame glint & High FX."));
        DrawTextFit(qDesc, 490, 270, 558, 14, GetThemeTitleColor());

        DrawTextFit(Tr("Độ đậm bàn cờ:", "Board Opacity:"), 240, 314, 240, 20, WHITE);
        const char* opLabels[3] = { "80%", "90%", "100%" };
        for (int o = 0; o < 3; o++) {
            float ox = (o == 0) ? 490.0f : ((o == 1) ? 676.0f : 870.0f);
            float ow = (o == 0) ? 176.0f : ((o == 1) ? 184.0f : 178.0f);
            if (DrawCrimsonButton((Rectangle){ ox, 304, ow, 42 }, opLabels[o], 17, BoardOpacityMode == o)) {
                BoardOpacityMode = o; SaveSettings();
            }
        }

        DrawTextFit(Tr("Hiệu ứng bậc Cao:", "High-Tier FX:"), 240, 388, 240, 20, (GraphicsQuality == 2) ? WHITE : (Color){ 148, 163, 184, 170 });
        Rectangle urgRect = { 490, 378, 286, 42 };
        const char* urgTxt = HighUrgencyFx ? Tr("Cảnh báo 5s cuối: BẬT", "5s Urgency FX: ON") : Tr("Cảnh báo 5s cuối: TẮT", "5s Urgency FX: OFF");
        if (GraphicsQuality == 2) {
            if (DrawCrimsonButton(urgRect, urgTxt, 16, HighUrgencyFx)) { HighUrgencyFx = !HighUrgencyFx; SaveSettings(); }
        } else {
            DrawRectangleRounded(urgRect, 0.16f, 6, (Color){ 24, 28, 38, 175 });
            DrawRectangleRoundedLinesEx(urgRect, 0.16f, 6, 1.5f, (Color){ 71, 85, 105, 140 });
            DrawTextCentered(urgTxt, urgRect, 15, (Color){ 130, 142, 160, 170 });
            DrawTextFit(Tr("* Chọn Chất lượng đồ họa CAO để mở khóa hiệu ứng này.", "* Set Graphics Quality to HIGH to unlock this effect."),
                        490, 430, 558, 14, (Color){ 148, 163, 184, 200 });
        }

    } else {
        Vector2 mp = GetVirtualMouse();
        DrawTextFit(Tr("Nhạc nền:", "Background Music:"), 240, 166, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 156, 210, 42 }, MusicEnabled ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, MusicEnabled)) {
            ToggleMusic();
        }

        DrawTextFit(Tr("Âm lượng nhạc nền:", "Music Volume:"), 240, 226, 250, 20, WHITE);
        Rectangle bgmTrack = { 500, 232, 340, 12 };
        DrawRectangleRounded(bgmTrack, 0.5f, 4, (Color){ 16, 12, 18, 235 });
        DrawRectangleRounded((Rectangle){ bgmTrack.x, bgmTrack.y, bgmTrack.width * MusicVolume, bgmTrack.height }, 0.5f, 4, GetThemeBorderColor());
        DrawCircleV((Vector2){ bgmTrack.x + bgmTrack.width * MusicVolume, bgmTrack.y + 6 }, 11, GetThemeTitleColor());
        char bgmPct[16]; sprintf(bgmPct, "%d%%", (int)roundf(MusicVolume * 100));
        DrawTextU(bgmPct, 858, 224, 18, WHITE);

        Rectangle bgmHit = { bgmTrack.x - 10, bgmTrack.y - 14, bgmTrack.width + 20, 40 };
        if (CheckCollisionPointRec(mp, bgmHit) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) *draggingBgmVol = true;
        if (*draggingBgmVol) SetMusicVol((mp.x - bgmTrack.x) / bgmTrack.width);

        char trackLbl[64];
        snprintf(trackLbl, sizeof(trackLbl), "%s (%d/%d):", Tr("Bài nhạc", "Music Track"), MusicCount > 0 ? SelectedMusicIndex + 1 : 0, MusicCount);
        DrawTextFit(trackLbl, 240, 288, 250, 20, WHITE);
        const char* curTrack = (MusicCount > 0) ? MusicNames[SelectedMusicIndex] : Tr("Không có nhạc", "No tracks");
        Rectangle trackBox = { 552, 278, 286, 42 };
        DrawCard(trackBox, (Color){ 16, 12, 18, 235 }, GetThemeBorderColor(), 0.16f);
        DrawTextCentered(curTrack, trackBox, 16, WHITE);
        if (MusicCount > 1) {
            if (DrawCrimsonButton((Rectangle){ 500, 278, 44, 42 }, "<", 20, false)) {
                SelectedMusicIndex = (SelectedMusicIndex - 1 + MusicCount) % MusicCount;
                if (MusicEnabled) StartBackgroundMusic();
                SaveSettings();
            }
            if (DrawCrimsonButton((Rectangle){ 846, 278, 44, 42 }, ">", 20, false)) {
                SelectedMusicIndex = (SelectedMusicIndex + 1) % MusicCount;
                if (MusicEnabled) StartBackgroundMusic();
                SaveSettings();
            }
        }

        DrawTextFit(Tr("Hiệu ứng âm (SFX):", "Sound Effects (SFX):"), 240, 360, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 350, 210, 42 }, SfxEnabled ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, SfxEnabled)) {
            SfxEnabled = !SfxEnabled; SaveSettings();
        }

        DrawTextFit(Tr("Âm lượng SFX:", "SFX Volume:"), 240, 422, 250, 20, WHITE);
        Rectangle sfxTrack = { 500, 428, 340, 12 };
        DrawRectangleRounded(sfxTrack, 0.5f, 4, (Color){ 16, 12, 18, 235 });
        DrawRectangleRounded((Rectangle){ sfxTrack.x, sfxTrack.y, sfxTrack.width * SfxVolume, sfxTrack.height }, 0.5f, 4, GetThemeBorderColor());
        DrawCircleV((Vector2){ sfxTrack.x + sfxTrack.width * SfxVolume, sfxTrack.y + 6 }, 11, GetThemeTitleColor());
        char sfxPct[16]; sprintf(sfxPct, "%d%%", (int)roundf(SfxVolume * 100));
        DrawTextU(sfxPct, 858, 420, 18, WHITE);

        Rectangle sfxHit = { sfxTrack.x - 10, sfxTrack.y - 14, sfxTrack.width + 20, 40 };
        if (CheckCollisionPointRec(mp, sfxHit) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) *draggingSfxVol = true;
        if (*draggingSfxVol) SetSfxVol((mp.x - sfxTrack.x) / sfxTrack.width);

        if (DrawCrimsonButton((Rectangle){ 928, 412, 118, 40 }, Tr("Thử Âm", "Test"), 16, false)) {
            PlayPiecePlaceSfx(true, false, 1);
        }

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (*draggingBgmVol || *draggingSfxVol) SaveSettings();
            *draggingBgmVol = false;
            *draggingSfxVol = false;
        }

        DrawTextFit(Tr("Tắt tiếng khi ẩn cửa sổ:", "Mute When Unfocused:"), 240, 490, 250, 20, WHITE);
        if (DrawCrimsonButton((Rectangle){ 500, 480, 210, 42 }, MuteOnUnfocus ? Tr("ĐANG BẬT", "ENABLED") : Tr("ĐANG TẮT", "DISABLED"), 17, MuteOnUnfocus)) {
            MuteOnUnfocus = !MuteOnUnfocus; SaveSettings();
        }
    }

    if (DrawCrimsonButton((Rectangle){ 540, 622, 200, 50 }, Tr("Quay Lại", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE)) {
        *draggingBgmVol = false;
        *draggingSfxVol = false;
        return true;
    }
    return false;
}

// ============================================================================
// Screen: Statistics (Select a Saved File -> Full Statistics View for That File)
// ============================================================================
bool DrawStatsScreen(float* scrollOffset, bool* draggingScrollbar, int* selectedSaveIdx) {
    DrawFestiveBackground(false);
    int count = GetSavedFileList(FileName, MAX_SAVES);

    if (*selectedSaveIdx >= count) {
        *selectedSaveIdx = -1;
    }

    // ---- LEVEL 2: Full Statistics Detail View for Selected Saved File ----
    if (*selectedSaveIdx >= 0) {
        DrawCard((Rectangle){ 180, 24, 920, 672 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

        char cleanName[100];
        ExtractFileNameOnly(FileName[*selectedSaveIdx], cleanName, sizeof(cleanName));
        StripFileExtension(cleanName);

        char hdr[160];
        snprintf(hdr, sizeof(hdr), "%s: %d. %s", Tr("THỐNG KÊ FILE", "FILE STATS"), *selectedSaveIdx + 1, cleanName);
        DrawTextFit(hdr, 224, 44, 660, 26, GetThemeTitleColor());

        if (DrawCrimsonButton((Rectangle){ 900, 38, 160, 42 }, Tr("<< Danh Sách", "<< File List"), 16, false) || IsKeyPressed(KEY_ESCAPE)) {
            *selectedSaveIdx = -1;
            return false;
        }

        SaveMeta meta;
        if (!GetSaveMetadata(FileName[*selectedSaveIdx], &meta)) {
            DrawTextCentered(Tr("Không thể đọc dữ liệu thống kê của file này!", "Failed to read statistics from this save file!"),
                             (Rectangle){ 220, 120, 840, 480 }, 22, (Color){ 252, 165, 165, 255 });
            return false;
        }

        const char* p2Label = (meta.gameMode == 2) ? GetBotFormName(meta.botMode) : meta.p2Name;
        int totalRounds = meta.score1 + meta.score2 + meta.draws;
        float p1WinRate = (totalRounds > 0) ? (100.0f * meta.score1 / totalRounds) : 0.0f;
        float p2WinRate = (totalRounds > 0) ? (100.0f * meta.score2 / totalRounds) : 0.0f;
        float drawRate  = (totalRounds > 0) ? (100.0f * meta.draws / totalRounds) : 0.0f;
        float avgMoves  = (totalRounds > 0) ? ((float)meta.totalMoves / totalRounds) : (float)meta.moveCount;

        char modeInfo[96];
        if (meta.gameMode == 1) {
            snprintf(modeInfo, sizeof(modeInfo), "%s", Tr("2 Người", "2 Players"));
        } else {
            snprintf(modeInfo, sizeof(modeInfo), "%s (%s)", Tr("Đấu Máy", "Vs Bot"), GetBotFormName(meta.botMode));
        }

        const char* savedThemeLbl = meta.randomMixMode ? Tr("Phối Ngẫu Nhiên", "Random Mix") : GetThemeNameByIndex(meta.themeIndex);
        char lines[8][192];
        snprintf(lines[0], sizeof(lines[0]), "%s: %d   (%s  |  %s: %s)",
                 Tr("Tổng số ván", "Total Games"), totalRounds, modeInfo, Tr("Chủ đề", "Theme"), savedThemeLbl);
        snprintf(lines[1], sizeof(lines[1]), "%s (%s) %s: %d  (%.1f%%)",
                 Tr("Bên X", "Side X"), meta.p1Name, Tr("thắng", "Wins"), meta.score1, p1WinRate);
        snprintf(lines[2], sizeof(lines[2]), "%s (%s) %s: %d  (%.1f%%)",
                 Tr("Bên O", "Side O"), p2Label, Tr("thắng", "Wins"), meta.score2, p2WinRate);
        snprintf(lines[3], sizeof(lines[3]), "%s: %d  (%.1f%%)",
                 Tr("Hòa", "Draws"), meta.draws, drawRate);
        if (meta.bestOfMode > 0) {
            snprintf(lines[4], sizeof(lines[4]), "%s: X = %d/%d  |  O = %d/%d  (%s: %d)",
                     Tr("Chuỗi thắng hiện tại", "Current Streaks"), meta.streak1, meta.bestOfMode, meta.streak2, meta.bestOfMode,
                     Tr("Mục tiêu", "Goal"), meta.bestOfMode);
        } else {
            snprintf(lines[4], sizeof(lines[4]), "%s: X = %d  |  O = %d  (%s)",
                     Tr("Chuỗi thắng hiện tại", "Current Streaks"), meta.streak1, meta.streak2, Tr("Tự do", "Free Play"));
        }
        snprintf(lines[5], sizeof(lines[5]), "%s: %d   (%s: X = %d, O = %d)",
                 Tr("Tổng số nước đi", "Total Moves"), meta.totalMoves, Tr("Ván đang lưu", "Current Board"), meta.step1, meta.step2);
        snprintf(lines[6], sizeof(lines[6]), "%s: %02d:%02d   |   %s: %s",
                 Tr("Tổng thời gian chơi", "Total Playtime"), meta.playtimeSec / 60, meta.playtimeSec % 60,
                 Tr("Ngày lưu", "Saved"), meta.saveDate);
        snprintf(lines[7], sizeof(lines[7]), "%s: %.1f",
                 Tr("Trung bình nước đi / ván", "Avg Moves / Game"), avgMoves);

        for (int i = 0; i < 8; i++) {
            DrawCard((Rectangle){ 224, 96.0f + i * 50.0f, 832, 40 }, GetThemePanelBg(), GetThemeBorderColor(), 0.15f);
            DrawTextFit(lines[i], 244, 106.0f + i * 50.0f, 792, 18, WHITE);
        }

        DrawTextU(Tr("Tỉ lệ thắng X / Hòa / O:", "Win Rate Bar (X / Draw / O):"), 224, 506, 17, GetThemeTitleColor());
        Rectangle bar = { 224, 534, 832, 24 };
        DrawRectangleRounded(bar, 0.4f, 6, (Color){ 16, 12, 18, 235 });
        if (totalRounds > 0) {
            float w1 = bar.width * (p1WinRate / 100.0f);
            float wd = bar.width * (drawRate / 100.0f);
            float w2 = bar.width - w1 - wd;
            if (w1 > 0.5f) DrawRectangle((int)bar.x, (int)bar.y, (int)w1, (int)bar.height, GetThemePieceColor(true));
            if (wd > 0.5f) DrawRectangle((int)(bar.x + w1), (int)bar.y, (int)wd, (int)bar.height, (Color){ 148, 163, 184, 255 });
            if (w2 > 0.5f) DrawRectangle((int)(bar.x + w1 + wd), (int)bar.y, (int)w2, (int)bar.height, GetThemePieceColor(false));
        } else {
            DrawTextCentered(Tr("Chưa có ván hoàn tất trong file lưu này", "No completed rounds in this save yet"),
                             bar, 14, (Color){ 148, 163, 184, 210 });
        }

        if (DrawCrimsonButton((Rectangle){ 540, 616, 200, 48 }, Tr("Quay Lại", "Back"), 19, true)) {
            *selectedSaveIdx = -1;
        }
        return false;
    }

    // ---- LEVEL 1: Saved Files Selector List (1..10) ----
    DrawCard((Rectangle){ 100, 24, 1080, 672 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    char hdr[96];
    snprintf(hdr, sizeof(hdr), "%s (%d/%d)", Tr("THỐNG KÊ — CHỌN FILE LƯU", "STATISTICS — SELECT SAVED FILE"), count, MAX_SAVES);
    DrawTextU(hdr, 140, 46, 26, GetThemeTitleColor());

    if (DrawCrimsonButton((Rectangle){ 1010, 38, 130, 42 }, Tr("Quay Lại", "Back"), 18, true) || IsKeyPressed(KEY_ESCAPE)) {
        return true;
    }

    DrawLineEx((Vector2){ 130, 92 }, (Vector2){ 1150, 92 }, 2.0f, Fade(GetThemeBorderColor(), 0.45f));

    Rectangle listArea = { 130, 104, 990, 572 };
    if (count == 0) {
        DrawTextCentered(Tr("Chưa có file lưu nào để thống kê!\nHãy lưu ván đấu để xem thống kê chi tiết từng file.",
                            "No saved files found for statistics!\nSave a game to inspect per-file stats here."),
                         listArea, 22, (Color){ 203, 213, 225, 225 });
        return false;
    }

    float cardH = 104.0f, gap = 14.0f;
    float contentH = count * (cardH + gap);
    float maxScroll = (contentH > listArea.height) ? (contentH - listArea.height) : 0.0f;

    *scrollOffset -= GetMouseWheelMove() * 44.0f;
    if (*scrollOffset < 0.0f) *scrollOffset = 0.0f;
    if (*scrollOffset > maxScroll) *scrollOffset = maxScroll;

    bool mouseInList = CheckCollisionPointRec(GetVirtualMouse(), listArea);
    BeginScissorMode((int)listArea.x, (int)listArea.y, (int)listArea.width, (int)listArea.height);
    SetButtonClipRect(listArea);
    for (int i = 0; i < count; i++) {
        float cy = listArea.y + i * (cardH + gap) - *scrollOffset;
        if (cy + cardH < listArea.y || cy > listArea.y + listArea.height) continue;

        Rectangle card = { listArea.x + 6, cy + 2, listArea.width - 28, cardH };
        DrawCard(card, GetThemePanelBg(), GetThemeBorderColor(), 0.08f);

        char cleanName[100];
        ExtractFileNameOnly(FileName[i], cleanName, sizeof(cleanName));
        StripFileExtension(cleanName);

        char numberedTitle[128];
        snprintf(numberedTitle, sizeof(numberedTitle), "%d. %s", i + 1, cleanName);

        SaveMeta meta;
        float maxMetaW = card.width - 220;
        if (GetSaveMetadata(FileName[i], &meta)) {
            DrawTextFit(numberedTitle, card.x + 20, card.y + 14, maxMetaW, 21, GetThemeTitleColor());

            const char* p2Label = (meta.gameMode == 2) ? GetBotFormName(meta.botMode) : meta.p2Name;
            char modeStr[80];
            if (meta.gameMode == 1) {
                if (meta.bestOfMode > 0) sprintf(modeStr, "%s (%s %d)", Tr("2 Người", "2P"), Tr("Chuỗi", "Streak"), meta.bestOfMode);
                else sprintf(modeStr, "%s", Tr("2 Người", "2P"));
            } else {
                sprintf(modeStr, "%s (%s)", Tr("Đấu Máy", "Bot"), GetBotFormName(meta.botMode));
            }
            char infoLine1[256];
            snprintf(infoLine1, sizeof(infoLine1), "%s  |  %s (%d) vs (%d) %s", modeStr, meta.p1Name, meta.score1, meta.score2, p2Label);
            DrawTextFit(infoLine1, card.x + 20, card.y + 44, maxMetaW, 17, WHITE);

            char infoLine2[192];
            const char* thLbl = meta.randomMixMode ? Tr("Ngẫu Nhiên", "Random Mix") : GetThemeNameByIndex(meta.themeIndex);
            snprintf(infoLine2, sizeof(infoLine2), "%s: %s   |   %s: %02d:%02d   |   %s: %s",
                     Tr("Chủ đề", "Theme"), thLbl,
                     Tr("TG", "Time"), meta.playtimeSec / 60, meta.playtimeSec % 60,
                     Tr("Ngày lưu", "Saved"), meta.saveDate);
            DrawTextFit(infoLine2, card.x + 20, card.y + 70, maxMetaW, 15, (Color){ 203, 213, 225, 220 });
        } else {
            DrawTextFit(numberedTitle, card.x + 20, card.y + 38, maxMetaW, 20, WHITE);
        }

        if (DrawCrimsonButton((Rectangle){ card.x + card.width - 186, card.y + 28, 166, 46 }, Tr("Xem Thống Kê", "View Stats"), 17, true) && mouseInList) {
            *selectedSaveIdx = i;
            break;
        }
    }
    ClearButtonClipRect();
    EndScissorMode();

    if (maxScroll > 0.0f) {
        Rectangle track = { listArea.x + listArea.width + 6, listArea.y, 14, listArea.height };
        DrawRectangleRounded(track, 0.5f, 4, (Color){ 16, 12, 18, 220 });
        float thumbH = (listArea.height / contentH) * listArea.height;
        if (thumbH < 40.0f) thumbH = 40.0f;
        float thumbY = track.y + (*scrollOffset / maxScroll) * (track.height - thumbH);
        DrawRectangleRounded((Rectangle){ track.x, thumbY, track.width, thumbH }, 0.5f, 4, GetThemeBorderColor());

        Vector2 mp = GetVirtualMouse();
        if (CheckCollisionPointRec(mp, track) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) *draggingScrollbar = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) *draggingScrollbar = false;
        if (*draggingScrollbar) {
            float rel = (mp.y - track.y - thumbH * 0.5f) / (track.height - thumbH);
            if (rel < 0.0f) rel = 0.0f;
            if (rel > 1.0f) rel = 1.0f;
            *scrollOffset = rel * maxScroll;
        }
    }

    return false;
}

// ============================================================================
// Screen: Interactive Match Replay Viewer
// ============================================================================
ReplayUiAction DrawReplayViewerScreen(const ReplayRecord* rec, int currentStep, bool isPlaying, int speedMult) {
    DrawFestiveBackground(false);
    ReplayUiAction act = RPL_ACT_NONE;

    // Upper-left Back button
    if (DrawButton((Rectangle){ 26, 16, 210, 44 }, Tr("<< Quay Lại (ESC)", "<< Back (ESC)"), GetThemePanelBg(), GetThemeCardBg(), WHITE, 17, false) || IsKeyPressed(KEY_ESCAPE)) {
        return RPL_ACT_BACK;
    }

    int board[BOARD_SIZE][BOARD_SIZE];
    int lastR = -1, lastC = -1, s1 = 0, s2 = 0;
    ReconstructReplayBoard(rec, currentStep, board, &lastR, &lastC, &s1, &s2);

    // Top Center Header & Replay Timeline Bar
    DrawTextCentered(Tr("XEM LẠI TRẬN ĐẤU", "MATCH REPLAY"), (Rectangle){ (float)BOARD_ORIGIN_X, 8, (float)BOARD_PX, 34 }, 28, GetThemeTitleColor());

    Rectangle progFrame = { (float)BOARD_ORIGIN_X, 46, (float)BOARD_PX, 42 };
    DrawCard(progFrame, GetThemeCardBg(), GetThemeBorderColor(), 0.2f);
    char stepBuf[64];
    snprintf(stepBuf, sizeof(stepBuf), "%s: %d / %d", Tr("NƯỚC", "MOVE"), currentStep, rec->moveCount);
    DrawTextU(stepBuf, progFrame.x + 16, progFrame.y + 11, 18, GetThemeTitleColor());

    Rectangle barBg = { progFrame.x + 190, progFrame.y + 14, progFrame.width - 208, 14 };
    DrawRectangleRounded(barBg, 0.5f, 6, (Color){ 16, 12, 18, 235 });
    float ratio = (rec->moveCount > 0) ? ((float)currentStep / (float)rec->moveCount) : 0.0f;
    if (ratio > 0.01f) {
        DrawRectangleRounded((Rectangle){ barBg.x, barBg.y, barBg.width * ratio, barBg.height }, 0.5f, 6, (Color){ 52, 211, 153, 255 });
    }

    // Center Board
    bool showWin = (currentStep >= rec->moveCount && rec->hasWinLine);
    DrawReplayBoardRaylib(board, lastR, lastC, showWin, rec->winLine);

    // Left & Right Player Side Cards (aligned with 15x15 Board)
    bool p1LastMoved = (currentStep > 0 && currentStep <= rec->moveCount && rec->moves[currentStep - 1].piece == -1);
    bool p2LastMoved = (currentStep > 0 && currentStep <= rec->moveCount && rec->moves[currentStep - 1].piece == 1);
    int p1W = (rec->winner == -1) ? 1 : 0;
    int p2W = (rec->winner == 1) ? 1 : 0;
    const char* p2Display = (rec->gameMode == 2) ? GetBotFormName(rec->botMode) : rec->p2Name;

    DrawPlayerSideCard((Rectangle){ 26, (float)BOARD_ORIGIN_Y, 310, (float)BOARD_PX }, rec->p1Name, rec->p1Avatar,
                       p1W, p2W, s1, p1W, rec->bestOfMode, true, p1LastMoved, false, 0);
    DrawPlayerSideCard((Rectangle){ 944, (float)BOARD_ORIGIN_Y, 310, (float)BOARD_PX }, p2Display, rec->p2Avatar,
                       p2W, p1W, s2, p2W, rec->bestOfMode, false, p2LastMoved, (rec->gameMode == 2), rec->botMode);

    // Bottom Playback Controls Bar & Date/Result Pills aligned along y = BOARD_ORIGIN_Y + BOARD_PX + 14
    float by = (float)(BOARD_ORIGIN_Y + BOARD_PX + 14);
    float bx = (float)BOARD_ORIGIN_X;

    // Date Pill under Left Card
    DrawCard((Rectangle){ 26, by, 310, 40 }, GetThemeCardBg(), GetThemeBorderColor(), 0.16f);
    DrawTextCentered(rec->matchDate, (Rectangle){ 26, by, 310, 40 }, 16, WHITE);

    // Match Result Summary Pill under Right Card
    const char* resTxt = (rec->winner == -1) ? Tr("KẾT QUẢ: X THẮNG", "RESULT: X WON")
                       : ((rec->winner == 1) ? Tr("KẾT QUẢ: O THẮNG", "RESULT: O WON") : Tr("KẾT QUẢ: HÒA", "RESULT: DRAW"));
    DrawCard((Rectangle){ 944, by, 310, 40 }, GetThemeCardBg(), GetThemeBorderColor(), 0.16f);
    DrawTextCentered(resTxt, (Rectangle){ 944, by, 310, 40 }, 17, GetThemeTitleColor());

    // Playback Controls Bar under Board (total width = 540px = BOARD_PX)
    if (DrawCrimsonButton((Rectangle){ bx, by, 62, 40 }, "|<", 18, false)) act = RPL_ACT_FIRST;
    if (DrawCrimsonButton((Rectangle){ bx + 70, by, 62, 40 }, "<", 20, false)) act = RPL_ACT_PREV;
    if (DrawCrimsonButton((Rectangle){ bx + 140, by, 164, 40 }, isPlaying ? Tr("Tạm Dừng", "Pause") : Tr("Phát", "Play"), 18, isPlaying)) act = RPL_ACT_TOGGLE_PLAY;
    if (DrawCrimsonButton((Rectangle){ bx + 312, by, 62, 40 }, ">", 20, false)) act = RPL_ACT_NEXT;
    if (DrawCrimsonButton((Rectangle){ bx + 382, by, 62, 40 }, ">|", 18, false)) act = RPL_ACT_LAST;

    char spdLbl[16];
    snprintf(spdLbl, sizeof(spdLbl), "%dx", speedMult);
    if (DrawCrimsonButton((Rectangle){ bx + 452, by, 88, 40 }, spdLbl, 18, speedMult > 1)) act = RPL_ACT_CYCLE_SPEED;

    return act;
}

// ============================================================================
// Screen: How To Play & About
// ============================================================================
bool DrawInfoScreen(bool isAbout) {
    DrawFestiveBackground(false);
    DrawCard((Rectangle){ 220, 66, 840, 588 }, GetThemeCardBg(), GetThemeBorderColor(), 0.05f);

    if (!isAbout) {
        DrawTextFit(Tr("HƯỚNG DẪN CHƠI CARO", "HOW TO PLAY CARO"), 265, 96, 750, 28, GetThemeTitleColor());
        const char* lines[6] = {
            Tr("1. Bàn cờ 15x15. Hai bên lần lượt đánh quân X và O.", "1. 15x15 board. Players take turns placing X and O."),
            Tr("2. Nhấp chuột trái hoặc dùng WASD / Mũi tên + Enter để đánh.", "2. Left-click or use WASD / Arrow keys + Enter."),
            Tr("3. Xếp đủ 5 quân liên tiếp ngang, dọc hoặc chéo để thắng ván.", "3. Connect 5 in a row horizontally, vertically, or diagonally."),
            Tr("4. Mỗi lượt có 30 giây suy nghĩ. Hết giờ máy tự đánh ngẫu nhiên!", "4. 30-second turn timer. Timeout plays a random move!"),
            Tr("5. Nhập số trận thắng liên tiếp để đặt điều kiện thắng chung cuộc.", "5. Set consecutive wins target to win the full match."),
            Tr("6. Phím [L] Lưu, [ESC] Thoát trận đấu.", "6. Keys: [L] Save, [ESC] Exit match.")
        };
        for (int i = 0; i < 6; i++) DrawTextFit(lines[i], 265, 164.0f + i * 52.0f, 760, 18, WHITE);
    } else {
        DrawTextFit(Tr("TÁC GIẢ", "ABOUT"), 265, 94, 750, 28, GetThemeTitleColor());
        DrawTextFit(Tr("Đồ án game caro - Cơ Sở Lập Trình HCMUS", "Caro game seminar - Fundamentals of Programming HCMUS"), 265, 148, 760, 21, GetThemeTitleColor());
        DrawTextFit(Tr("Giáo viên hướng dẫn: Trương Toàn Thịnh", "Instructor: Truong Toan Thinh"), 265, 198, 760, 20, WHITE);
        DrawTextFit(Tr("Thành viên:", "Members:"), 265, 246, 760, 20, GetThemeTitleColor());
        if (Language == 0) {
            const char* membersVi[5] = {
                "- Đặng Hoàng Phúc",
                "- Nguyễn Lê Vĩnh Hưng",
                "- Đào Ngọc Quỳnh Anh",
                "- Trần Quốc Tiến",
                "- Nguyễn Việt Dũng"
            };
            for (int i = 0; i < 5; i++) DrawTextFit(membersVi[i], 295, 284.0f + i * 42.0f, 720, 19, WHITE);
        } else {
            const char* membersEn[5] = {
                "Dang Hoang Phuc",
                "Nguyen Le Vinh Hung",
                "Dao Ngoc Quynh Anh",
                "Tran Quoc Tien",
                "Nguyen Viet Dung"
            };
            for (int i = 0; i < 5; i++) {
                float y = 284.0f + i * 42.0f;
                DrawRectangle(297, (int)(y + 6.0f), 6, 6, WHITE);
                DrawTextFit(membersEn[i], 314, y, 700, 19, WHITE);
            }
        }
    }

    return (DrawCrimsonButton((Rectangle){ 540, 574, 200, 50 }, Tr("Quay Lại", "Back"), 20, true) || IsKeyPressed(KEY_ESCAPE));
}
