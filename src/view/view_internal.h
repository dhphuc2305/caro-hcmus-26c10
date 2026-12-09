#ifndef CARO_VIEW_INTERNAL_H
#define CARO_VIEW_INTERNAL_H

#include "view/view.h"

#define MAX_THEMES 32
#define BUILTIN_THEME_COUNT 16
#define MAX_THEME_CHARS 16

struct ThemeDef {
    char id[48];
    char folder[260];
    char nameVi[64];
    char nameEn[64];
    Color bgTop, bgBot;
    Color sidebarBg, cardBg, panelBg;
    Color borderCol, titleCol;
    Color btnBg, btnHover, btnText;
    Color boardBg, gridCol;
    Color xCol, oCol;
    int styleId;
    int charCount;
};

// Shared helpers from view_core.cpp
void ExtractFileNameOnly(const char* path, char* out, int maxLen);
void StripFileExtension(char* name);
bool HasExtIgnoreCase(const char* path, const char* ext);
void ScanFonts();
void DrawPortraitFrameGlint(Rectangle box, float phaseOffset);
void SetButtonClipRect(Rectangle clip);
void ClearButtonClipRect();

// Shared helpers from view_themes.cpp
void ScanThemes();
void UnloadThemeTextures();
void UnloadMixAvatarCache();
void LoadBotTextures();
void UnloadBotTextures();
bool TryLoadTexFromDir(const char* dir, const char* stem, Texture2D* outTex, char* outFoundPath);
const ThemeDef* CurTheme();
const ThemeDef* CurPieceTheme();
bool HasCustomPieceTex(bool isX);
bool HasCustomBotTex(int botMode);
void DrawPieceIconTint(bool isX, float cx, float cy, float size, bool useCustomTex, Color tint);

// Shared helpers from view_audio.cpp
void ScanMusic();
void InitVictorySfx();
void UnloadVictorySfx();
void PlayUiClickSfx();
void PlayImpactSlashSfx();
void PlayEndFanfareSfx(bool isDefeat);
void StopVictorySfx();

#endif // CARO_VIEW_INTERNAL_H
