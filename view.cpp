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

bool Existence(const char* filename);
void SaveSettings();

// ============================================================================
// Localization
// ============================================================================
const char* Tr(const char* vi, const char* en) {
    return (Language == 0) ? vi : en;
}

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

// ============================================================================
// Vietnamese Unicode Pixel Font Synthesizer + Dynamic Font Management
// ============================================================================
#define MAX_FONTS 32
char FontPaths[MAX_FONTS][260];
char FontNames[MAX_FONTS][64];
int FontCount = 0;
Font ActiveFont = {0};
bool HasCustomFont = false;
float ActiveFontScale = 1.0f;
static float MinecraftRefRawWidth = 1190.0f;

enum VietMod  { VMOD_NONE = 0, VMOD_CIRC = 1, VMOD_BREVE = 2, VMOD_HORN = 3, VMOD_STROKE = 4 };
enum VietTone { VTONE_NONE = 0, VTONE_ACUTE = 1, VTONE_GRAVE = 2, VTONE_HOOK = 3, VTONE_TILDE = 4, VTONE_DOT = 5 };

struct VietCharSpec {
    int cp;
    char base;
    unsigned char mod;
    unsigned char tone;
};

static const VietCharSpec VIET_SPECS[] = {
    // A / a
    {0x00C0,'A',0,2}, {0x00C1,'A',0,1}, {0x1EA2,'A',0,3}, {0x00C3,'A',0,4}, {0x1EA0,'A',0,5},
    {0x00E0,'a',0,2}, {0x00E1,'a',0,1}, {0x1EA3,'a',0,3}, {0x00E3,'a',0,4}, {0x1EA1,'a',0,5},
    // A-breve / a-breve
    {0x0102,'A',2,0}, {0x1EB0,'A',2,2}, {0x1EAE,'A',2,1}, {0x1EB2,'A',2,3}, {0x1EB4,'A',2,4}, {0x1EB6,'A',2,5},
    {0x0103,'a',2,0}, {0x1EB1,'a',2,2}, {0x1EAF,'a',2,1}, {0x1EB3,'a',2,3}, {0x1EB5,'a',2,4}, {0x1EB7,'a',2,5},
    // A-circ / a-circ
    {0x00C2,'A',1,0}, {0x1EA6,'A',1,2}, {0x1EA4,'A',1,1}, {0x1EA8,'A',1,3}, {0x1EAA,'A',1,4}, {0x1EAC,'A',1,5},
    {0x00E2,'a',1,0}, {0x1EA7,'a',1,2}, {0x1EA5,'a',1,1}, {0x1EA9,'a',1,3}, {0x1EAB,'a',1,4}, {0x1EAD,'a',1,5},
    // D-stroke / d-stroke
    {0x0110,'D',4,0}, {0x0111,'d',4,0},
    // E / e
    {0x00C8,'E',0,2}, {0x00C9,'E',0,1}, {0x1EBA,'E',0,3}, {0x1EBC,'E',0,4}, {0x1EB8,'E',0,5},
    {0x00E8,'e',0,2}, {0x00E9,'e',0,1}, {0x1EBB,'e',0,3}, {0x1EBD,'e',0,4}, {0x1EB9,'e',0,5},
    // E-circ / e-circ
    {0x00CA,'E',1,0}, {0x1EC0,'E',1,2}, {0x1EBE,'E',1,1}, {0x1EC2,'E',1,3}, {0x1EC4,'E',1,4}, {0x1EC6,'E',1,5},
    {0x00EA,'e',1,0}, {0x1EC1,'e',1,2}, {0x1EBF,'e',1,1}, {0x1EC3,'e',1,3}, {0x1EC5,'e',1,4}, {0x1EC7,'e',1,5},
    // I / i
    {0x00CC,'I',0,2}, {0x00CD,'I',0,1}, {0x1EC8,'I',0,3}, {0x0128,'I',0,4}, {0x1ECA,'I',0,5},
    {0x00EC,'i',0,2}, {0x00ED,'i',0,1}, {0x1EC9,'i',0,3}, {0x0129,'i',0,4}, {0x1ECB,'i',0,5},
    // O / o
    {0x00D2,'O',0,2}, {0x00D3,'O',0,1}, {0x1ECE,'O',0,3}, {0x00D5,'O',0,4}, {0x1ECC,'O',0,5},
    {0x00F2,'o',0,2}, {0x00F3,'o',0,1}, {0x1ECF,'o',0,3}, {0x00F5,'o',0,4}, {0x1ECD,'o',0,5},
    // O-circ / o-circ
    {0x00D4,'O',1,0}, {0x1ED2,'O',1,2}, {0x1ED0,'O',1,1}, {0x1ED4,'O',1,3}, {0x1ED6,'O',1,4}, {0x1ED8,'O',1,5},
    {0x00F4,'o',1,0}, {0x1ED3,'o',1,2}, {0x1ED1,'o',1,1}, {0x1ED5,'o',1,3}, {0x1ED7,'o',1,4}, {0x1ED9,'o',1,5},
    // O-horn / o-horn
    {0x01A0,'O',3,0}, {0x1EDC,'O',3,2}, {0x1EDA,'O',3,1}, {0x1EDE,'O',3,3}, {0x1EE0,'O',3,4}, {0x1EE2,'O',3,5},
    {0x01A1,'o',3,0}, {0x1EDD,'o',3,2}, {0x1EDB,'o',3,1}, {0x1EDF,'o',3,3}, {0x1EE1,'o',3,4}, {0x1EE3,'o',3,5},
    // U / u
    {0x00D9,'U',0,2}, {0x00DA,'U',0,1}, {0x1EE6,'U',0,3}, {0x0168,'U',0,4}, {0x1EE4,'U',0,5},
    {0x00F9,'u',0,2}, {0x00FA,'u',0,1}, {0x1EE7,'u',0,3}, {0x0169,'u',0,4}, {0x1EE5,'u',0,5},
    // U-horn / u-horn
    {0x01AF,'U',3,0}, {0x1EEA,'U',3,2}, {0x1EE8,'U',3,1}, {0x1EEC,'U',3,3}, {0x1EEE,'U',3,4}, {0x1EF0,'U',3,5},
    {0x01B0,'u',3,0}, {0x1EEB,'u',3,2}, {0x1EE9,'u',3,1}, {0x1EED,'u',3,3}, {0x1EEF,'u',3,4}, {0x1EF1,'u',3,5},
    // Y / y
    {0x1EF2,'Y',0,2}, {0x00DD,'Y',0,1}, {0x1EF6,'Y',0,3}, {0x1EF8,'Y',0,4}, {0x1EF4,'Y',0,5},
    {0x1EF3,'y',0,2}, {0x00FD,'y',0,1}, {0x1EF7,'y',0,3}, {0x1EF9,'y',0,4}, {0x1EF5,'y',0,5}
};
static const int VIET_SPEC_COUNT = (int)(sizeof(VIET_SPECS) / sizeof(VIET_SPECS[0]));

static void PutGray(unsigned char* buf, int w, int h, int rx, int ry, int rw, int rh) {
    for (int y = ry; y < ry + rh; y++) {
        if (y < 0 || y >= h) continue;
        for (int x = rx; x < rx + rw; x++) {
            if (x >= 0 && x < w) buf[y * w + x] = 255;
        }
    }
}

// Synthesize crisp 1-byte-per-pixel GRAYSCALE Vietnamese glyph matching LoadFontData format
static void SynthesizeVietGlyph(GlyphInfo* dstGlyph, const GlyphInfo* baseGlyph, const VietCharSpec* spec) {
    int bw = baseGlyph->image.width;
    int bh = baseGlyph->image.height;
    if (bw <= 0 || bh <= 0 || baseGlyph->image.data == NULL) return;

    const int padTop = 22;
    const int padBot = 10;
    const int padLeft = 4;
    const int padRight = 7;
    int nw = bw + padLeft + padRight;
    int nh = bh + padTop + padBot;

    unsigned char* dst = (unsigned char*)MemAlloc(nw * nh);
    memset(dst, 0, (size_t)(nw * nh));
    const unsigned char* src = (const unsigned char*)baseGlyph->image.data;

    // For lowercase 'i' with upper tone mark, find dot separator row so tone replaces dot
    int eraseAboveRow = -1;
    if (spec->base == 'i' && spec->tone >= 1 && spec->tone <= 4) {
        bool seenInk = false;
        for (int y = 0; y < bh * 2 / 3; y++) {
            bool rowHasInk = false;
            for (int x = 0; x < bw; x++) {
                if (src[y * bw + x] > 32) { rowHasInk = true; break; }
            }
            if (rowHasInk) seenInk = true;
            else if (seenInk) { eraseAboveRow = y; break; }
        }
    }

    int inkMinX = bw, inkMaxX = 0, inkMinY = bh, inkMaxY = 0;
    for (int y = 0; y < bh; y++) {
        if (eraseAboveRow >= 0 && y < eraseAboveRow) continue;
        for (int x = 0; x < bw; x++) {
            unsigned char v = src[y * bw + x];
            if (v > 0) {
                dst[(y + padTop) * nw + (x + padLeft)] = v;
                if (x < inkMinX) inkMinX = x;
                if (x > inkMaxX) inkMaxX = x;
                if (y < inkMinY) inkMinY = y;
                if (y > inkMaxY) inkMaxY = y;
            }
        }
    }

    if (inkMinX > inkMaxX) { inkMinX = 0; inkMaxX = bw - 1; inkMinY = 0; inkMaxY = bh - 1; }
    inkMinX += padLeft;
    inkMaxX += padLeft;
    int cx = (inkMinX + inkMaxX + 1) / 2;
    int topY = padTop + inkMinY;
    int botY = padTop + inkMaxY;

    // 1. Draw Modifier
    int toneAnchorY = topY - 3;
    int toneAnchorX = cx;

    if (spec->mod == VMOD_CIRC) { // ^
        PutGray(dst, nw, nh, cx - 6, topY - 5, 3, 3);
        PutGray(dst, nw, nh, cx - 3, topY - 8, 6, 3);
        PutGray(dst, nw, nh, cx + 3, topY - 5, 3, 3);
        toneAnchorY = topY - 11;
        if (spec->tone == VTONE_ACUTE) toneAnchorX = cx + 4;
        else if (spec->tone == VTONE_GRAVE) toneAnchorX = cx - 4;
    } else if (spec->mod == VMOD_BREVE) { // breve
        PutGray(dst, nw, nh, cx - 6, topY - 8, 3, 3);
        PutGray(dst, nw, nh, cx - 3, topY - 5, 6, 3);
        PutGray(dst, nw, nh, cx + 3, topY - 8, 3, 3);
        toneAnchorY = topY - 10;
    } else if (spec->mod == VMOD_HORN) { // right horn for O/o, U/u
        PutGray(dst, nw, nh, inkMaxX + 1, topY - 2, 3, 4);
        PutGray(dst, nw, nh, inkMaxX + 3, topY - 5, 3, 4);
        PutGray(dst, nw, nh, inkMaxX,     topY + 1, 3, 2);
    } else if (spec->mod == VMOD_STROKE) { // D/d crossbar
        bool leftTopInk = false;
        for (int x = inkMinX; x <= inkMinX + 4 && x <= inkMaxX; x++) {
            if (dst[(topY + 2) * nw + x] > 64) leftTopInk = true;
        }
        int span = (inkMaxX - inkMinX) / 2 + 5;
        if (spec->base == 'D' || leftTopInk) {
            int barY = topY + (botY - topY) / 2 - 1;
            PutGray(dst, nw, nh, inkMinX - 3, barY, span, 3);
        } else {
            int barY = topY + (botY - topY) / 4;
            PutGray(dst, nw, nh, inkMaxX - span + 4, barY, span, 3);
        }
    }

    // 2. Draw Tone Mark
    if (spec->tone == VTONE_ACUTE) { // sac
        PutGray(dst, nw, nh, toneAnchorX - 2, toneAnchorY - 2, 3, 3);
        PutGray(dst, nw, nh, toneAnchorX + 1, toneAnchorY - 5, 3, 3);
    } else if (spec->tone == VTONE_GRAVE) { // huyen
        PutGray(dst, nw, nh, toneAnchorX - 4, toneAnchorY - 5, 3, 3);
        PutGray(dst, nw, nh, toneAnchorX - 1, toneAnchorY - 2, 3, 3);
    } else if (spec->tone == VTONE_HOOK) { // hoi
        PutGray(dst, nw, nh, toneAnchorX - 3, toneAnchorY - 8, 6, 2);
        PutGray(dst, nw, nh, toneAnchorX + 1, toneAnchorY - 6, 3, 3);
        PutGray(dst, nw, nh, toneAnchorX - 1, toneAnchorY - 3, 3, 2);
    } else if (spec->tone == VTONE_TILDE) { // nga
        PutGray(dst, nw, nh, toneAnchorX - 6, toneAnchorY - 3, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX - 3, toneAnchorY - 6, 3, 3);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 3, 3, 3);
        PutGray(dst, nw, nh, toneAnchorX + 3, toneAnchorY - 6, 3, 2);
    } else if (spec->tone == VTONE_DOT) { // nang
        PutGray(dst, nw, nh, cx - 2, botY + 3, 4, 4);
    }

    UnloadImage(dstGlyph->image);
    Image img = { dst, nw, nh, 1, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE };
    dstGlyph->image = img;
    dstGlyph->value = spec->cp;
    dstGlyph->offsetX = baseGlyph->offsetX - padLeft;
    dstGlyph->offsetY = baseGlyph->offsetY - padTop;
    dstGlyph->advanceX = baseGlyph->advanceX + (spec->mod == VMOD_HORN ? 4 : 0);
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

    const char* path = FontPaths[SelectedFontIndex];
    if (strlen(path) > 0 && FileExists(path)) {
        int dataSize = 0;
        unsigned char* fileData = LoadFileData(path, &dataSize);
        if (fileData != NULL && dataSize > 0) {
            int codepoints[256];
            int cpCount = 0;
            for (int c = 32; c <= 126; c++) codepoints[cpCount++] = c; // 0..94 = ASCII
            for (int i = 0; i < VIET_SPEC_COUNT; i++) codepoints[cpCount++] = VIET_SPECS[i].cp;

            const int baseSize = 36;
            const int atlasRowHeight = 68; // Tall enough for baseSize + padTop + padBot so rows never overlap
            const int padding = 4;
            GlyphInfo* glyphs = LoadFontData(fileData, dataSize, baseSize, codepoints, cpCount, FONT_DEFAULT);
            if (glyphs != NULL) {
                for (int i = 0; i < VIET_SPEC_COUNT; i++) {
                    int gIdx = 95 + i;
                    int baseIdx = (int)VIET_SPECS[i].base - 32;
                    if (baseIdx >= 0 && baseIdx < 95) {
                        SynthesizeVietGlyph(&glyphs[gIdx], &glyphs[baseIdx], &VIET_SPECS[i]);
                    }
                }
                Rectangle* recs = NULL;
                Image atlas = GenImageFontAtlas(glyphs, &recs, cpCount, atlasRowHeight, padding, 0);
                ActiveFont.baseSize = baseSize;
                ActiveFont.glyphCount = cpCount;
                ActiveFont.glyphPadding = padding;
                ActiveFont.texture = LoadTextureFromImage(atlas);
                SetTextureFilter(ActiveFont.texture, TEXTURE_FILTER_POINT);
                ActiveFont.glyphs = glyphs;
                ActiveFont.recs = recs;
                UnloadImage(atlas);
                HasCustomFont = true;
            }
            UnloadFileData(fileData);
        }
    }

    if (!HasCustomFont) {
        ActiveFont = GetFontDefault();
        ActiveFontScale = 1.0f;
    } else {
        const char* refSample = "1. Nhập số trận thắng liên tiếp để đặt điều kiện thắng chung cuộc.";
        float rawW = MeasureTextEx(ActiveFont, refSample, 36.0f, 1.0f).x;
        // If current font IS Minecraft.ttf, calibrate reference width directly
        if (strstr(FontNames[SelectedFontIndex], "Minecraft") != NULL || strstr(FontNames[SelectedFontIndex], "minecraft") != NULL) {
            if (rawW > 100.0f) MinecraftRefRawWidth = rawW;
            ActiveFontScale = 1.0f;
        } else if (rawW > MinecraftRefRawWidth && rawW > 100.0f) {
            ActiveFontScale = MinecraftRefRawWidth / rawW;
        } else {
            ActiveFontScale = 1.0f;
        }
    }
}

void DrawTextU(const char* text, float x, float y, float fontSize, Color color) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float scaled = fmaxf(10.0f, roundf(fontSize * ActiveFontScale));
    float yAdj = y + (fontSize - scaled) * 0.5f;
    DrawTextEx(f, text, (Vector2){ roundf(x), roundf(yAdj) }, scaled, 1.0f, color);
}

float MeasureTextU(const char* text, float fontSize) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    float scaled = fmaxf(10.0f, roundf(fontSize * ActiveFontScale));
    return MeasureTextEx(f, text, scaled, 1.0f).x;
}

void DrawTextFit(const char* text, float x, float y, float maxWidth, float fontSize, Color color) {
    float useSize = fontSize;
    float tw = MeasureTextU(text, useSize);
    if (maxWidth > 20.0f && tw > maxWidth) {
        useSize = fmaxf(10.0f, floorf(useSize * (maxWidth / tw)));
    }
    float yAdj = y + (fontSize - useSize) * 0.5f;
    DrawTextU(text, x, yAdj, useSize, color);
}

void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color) {
    float useSize = fontSize;
    float maxW = rect.width - 14.0f;
    float tw = MeasureTextU(text, useSize);
    if (maxW > 20.0f && tw > maxW) {
        useSize = fmaxf(10.0f, floorf(useSize * (maxW / tw)));
        tw = MeasureTextU(text, useSize);
    }
    float tx = rect.x + (rect.width - tw) * 0.5f;
    float ty = rect.y + (rect.height - useSize) * 0.5f;
    DrawTextU(text, tx, ty, useSize, color);
}

// ============================================================================
// Multi-Theme System (16 Built-in Themes + Custom Folders in themes/)
// Theme #0: Default 16-Bit Christmas + 12 Zodiac Pixel Portraits + Pixel X/O
// Themes #1..#15: 15 Anime Themes (5 Characters each) + Random Mix Mode
// ============================================================================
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

static ThemeDef Themes[MAX_THEMES];
int ThemeCount = 0;
static int MixBgThemeIdx = 1;
static int MixPieceThemeIdx = 1;

// Main Menu pixel-art CARO title logo texture
static Texture2D TexCaroLogo = {0};
static bool HasTexCaroLogo = false;

// Optional custom PNG overrides per active theme (from themes/<folder>/)
static Texture2D TexBgMenu = {0};
static Texture2D TexBgGame = {0};
static Texture2D TexPieceX = {0};
static Texture2D TexPieceO = {0};
static Texture2D TexChars[MAX_THEME_CHARS] = {{0}};
static bool HasTexBgMenu = false, HasTexBgGame = false, HasTexX = false, HasTexO = false;
static bool BgMenuHasBuiltInSidebar = false, BgGameSharesSidebarImg = false;
static bool HasTexChar[MAX_THEME_CHARS] = {false};

// 2-slot on-demand VRAM cache for Random Mix character portraits (zero 87-PNG preload!)
static Texture2D TexMixAvatar[2] = {{0}};
static bool HasTexMixAvatar[2] = {false};
static int CachedMixGlobalIdx[2] = { -1, -1 };
static unsigned int MixSlotStamp[2] = { 0, 0 };
static unsigned int MixStampCounter = 1;

static const ThemeDef BUILTIN_THEMES[BUILTIN_THEME_COUNT] = {
    // 0. Default Theme: 16-Bit Pixel Christmas + 12 Zodiac Animals
    { "00_christmas", "themes/00_christmas", "Giáng Sinh (Mặc Định)", "Christmas (Default)",
      {12,16,40,255}, {20,32,62,255}, {12,18,38,222}, {16,24,48,236}, {22,34,64,238},
      {245,196,68,255}, {254,240,138,255}, {185,28,28,255}, {220,38,38,255}, {255,252,240,255},
      {246,250,255,255}, {138,164,196,215}, {220,38,38,255}, {21,128,61,255}, 99, 12 },

    // 1. JoJo's Bizarre Adventure
    { "01_jojo", "themes/01_jojo", "JoJo's Bizarre Adventure", "JoJo's Bizarre Adventure",
      {24,14,44,255}, {48,20,76,255}, {20,12,38,225}, {30,18,54,238}, {42,24,72,238},
      {245,196,68,255}, {255,224,96,255}, {126,34,158,255}, {168,48,206,255}, {255,248,220,255},
      {250,244,255,255}, {168,124,204,210}, {168,32,200,255}, {234,179,8,255}, 10, 5 },

    // 2. Doraemon
    { "02_doraemon", "themes/02_doraemon", "Doraemon", "Doraemon",
      {14,27,46,255}, {24,52,88,255}, {14,27,46,225}, {16,32,58,236}, {22,44,78,236},
      {245,196,81,255}, {255,224,102,255}, {2,132,199,255}, {14,165,233,255}, {255,255,255,255},
      {248,252,255,255}, {125,182,224,215}, {225,38,52,255}, {234,179,8,255}, 12, 5 },

    // 3. One Piece
    { "03_one_piece", "themes/03_one_piece", "One Piece", "One Piece",
      {10,36,64,255}, {16,64,106,255}, {10,32,58,225}, {16,42,74,238}, {22,56,94,238},
      {245,196,81,255}, {255,224,102,255}, {185,28,28,255}, {220,38,38,255}, {255,248,224,255},
      {248,252,255,255}, {96,165,215,210}, {220,38,38,255}, {14,116,184,255}, 3, 5 },

    // 4. Naruto
    { "04_naruto", "themes/04_naruto", "Naruto", "Naruto",
      {34,20,14,255}, {64,34,18,255}, {28,16,12,225}, {44,24,16,238}, {58,32,20,238},
      {251,146,60,255}, {253,186,116,255}, {194,65,12,255}, {234,88,12,255}, {255,247,237,255},
      {255,248,236,255}, {204,142,88,210}, {234,88,12,255}, {37,99,235,255}, 5, 5 },

    // 5. Dragon Ball
    { "05_dragon_ball", "themes/05_dragon_ball", "Dragon Ball", "Dragon Ball",
      {14,26,48,255}, {24,48,84,255}, {14,24,44,225}, {20,34,62,238}, {28,46,80,238},
      {251,146,60,255}, {253,224,71,255}, {217,104,16,255}, {245,130,24,255}, {255,250,235,255},
      {255,250,240,255}, {168,184,212,210}, {234,88,12,255}, {2,132,199,255}, 9, 5 },

    // 6. Demon Slayer
    { "06_demon_slayer", "themes/06_demon_slayer", "Thanh Gươm Diệt Quỷ", "Demon Slayer",
      {26,14,26,255}, {48,24,52,255}, {22,12,18,225}, {36,20,40,238}, {48,28,54,238},
      {216,180,254,255}, {243,232,255,255}, {153,27,54,255}, {190,38,72,255}, {255,244,248,255},
      {250,244,252,255}, {168,136,192,210}, {22,163,74,255}, {225,29,72,255}, 5, 5 },

    // 7. Jujutsu Kaisen
    { "07_jujutsu_kaisen", "themes/07_jujutsu_kaisen", "Jujutsu Kaisen", "Jujutsu Kaisen",
      {14,18,28,255}, {24,30,48,255}, {12,16,26,225}, {20,26,40,238}, {28,36,56,238},
      {248,113,113,255}, {125,211,252,255}, {153,27,27,255}, {185,28,28,255}, {248,250,252,255},
      {244,248,252,255}, {148,163,184,210}, {220,38,38,255}, {14,165,233,255}, 2, 5 },

    // 8. Bleach
    { "08_bleach", "themes/08_bleach", "Bleach", "Bleach",
      {12,18,34,255}, {22,34,62,255}, {10,16,30,225}, {18,26,48,238}, {26,38,68,238},
      {125,211,252,255}, {224,242,254,255}, {234,88,12,255}, {249,115,22,255}, {255,255,255,255},
      {242,248,255,255}, {128,164,204,210}, {234,88,12,255}, {2,132,199,255}, 1, 5 },

    // 9. Detective Conan
    { "09_conan", "themes/09_conan", "Thám Tử Conan", "Detective Conan",
      {16,24,42,255}, {32,42,68,255}, {14,22,38,225}, {22,32,56,238}, {30,44,74,238},
      {245,196,81,255}, {254,240,138,255}, {29,78,216,255}, {37,99,235,255}, {248,250,252,255},
      {250,248,242,255}, {156,163,175,210}, {220,38,38,255}, {29,78,216,255}, 1, 5 },

    // 10. One Punch Man
    { "10_one_punch_man", "themes/10_one_punch_man", "One Punch Man", "One Punch Man",
      {20,22,30,255}, {44,24,22,255}, {18,20,28,225}, {32,26,34,238}, {44,34,42,238},
      {250,204,21,255}, {254,240,138,255}, {185,28,28,255}, {220,38,38,255}, {255,252,235,255},
      {255,250,240,255}, {192,160,128,210}, {220,38,38,255}, {202,138,4,255}, 9, 5 },

    // 11. Black Clover
    { "11_black_clover", "themes/11_black_clover", "Black Clover", "Black Clover",
      {22,24,34,255}, {42,36,52,255}, {18,20,30,225}, {30,32,46,238}, {42,44,62,238},
      {234,179,68,255}, {253,224,112,255}, {127,29,29,255}, {165,36,36,255}, {248,250,252,255},
      {246,244,240,255}, {148,140,132,210}, {185,28,28,255}, {22,163,74,255}, 1, 5 },

    // 12. Fairy Tail
    { "12_fairy_tail", "themes/12_fairy_tail", "Fairy Tail", "Fairy Tail",
      {28,32,52,255}, {48,46,72,255}, {24,28,46,225}, {36,40,64,238}, {48,54,82,238},
      {251,146,60,255}, {254,215,170,255}, {225,29,72,255}, {244,63,94,255}, {255,250,250,255},
      {255,248,242,255}, {196,154,124,210}, {225,29,72,255}, {2,132,199,255}, 9, 5 },

    // 13. Fate/Grand Order
    { "13_fate_grand_order", "themes/13_fate_grand_order", "Fate/Grand Order", "Fate/Grand Order",
      {12,18,38,255}, {26,32,62,255}, {10,16,32,225}, {18,26,52,238}, {28,38,72,238},
      {234,179,68,255}, {253,224,112,255}, {30,64,175,255}, {37,99,235,255}, {248,250,252,255},
      {246,248,255,255}, {148,163,204,210}, {185,28,28,255}, {29,78,216,255}, 1, 5 },

    // 14. Overlord
    { "14_overlord", "themes/14_overlord", "Overlord", "Overlord",
      {22,16,28,255}, {44,24,52,255}, {18,14,24,225}, {30,22,40,238}, {42,30,56,238},
      {217,167,68,255}, {250,204,21,255}, {107,33,168,255}, {147,51,234,255}, {250,245,255,255},
      {244,238,248,255}, {152,126,176,210}, {153,27,27,255}, {126,34,206,255}, 1, 5 },

    // 15. Seven Deadly Sins
    { "15_seven_deadly_sins", "themes/15_seven_deadly_sins", "Thất Hình Đại Tội", "Seven Deadly Sins",
      {18,34,28,255}, {32,58,42,255}, {16,28,24,225}, {24,44,36,238}, {34,60,48,238},
      {245,196,81,255}, {254,240,138,255}, {21,128,61,255}, {22,163,74,255}, {240,253,244,255},
      {248,252,244,255}, {134,176,132,210}, {185,28,28,255}, {202,138,4,255}, 4, 5 }
};

static bool IsDefaultChristmasThemeIdx(int idx) {
    return (idx >= 0 && idx < ThemeCount && strcmp(Themes[idx].id, "00_christmas") == 0);
}

static int ClampRandomMixIdx(int idx) {
    if (ThemeCount <= 0) return 0;
    if (ThemeCount == 1) return 0;
    if (idx < 0 || idx >= ThemeCount || IsDefaultChristmasThemeIdx(idx)) {
        for (int t = 0; t < ThemeCount; t++) {
            if (!IsDefaultChristmasThemeIdx(t)) return t;
        }
        return 0;
    }
    return idx;
}

static bool DetectLeftSidebarInImage(const char* imgPath) {
    if (!imgPath || !FileExists(imgPath)) return false;
    Image im = LoadImage(imgPath);
    if (im.data == NULL || im.width < 100 || im.height < 100) {
        if (im.data) UnloadImage(im);
        return false;
    }
    Color c0 = GetImageColor(im, im.width / 10, im.height / 2);
    int maxDiff = 0;
    for (int sy = 1; sy <= 8; sy++) {
        for (int sx = 1; sx <= 4; sx++) {
            Color c = GetImageColor(im, (im.width * sx) / 20, (im.height * sy) / 10);
            int dr = abs((int)c.r - (int)c0.r);
            int dg = abs((int)c.g - (int)c0.g);
            int db = abs((int)c.b - (int)c0.b);
            if (dr > maxDiff) maxDiff = dr;
            if (dg > maxDiff) maxDiff = dg;
            if (db > maxDiff) maxDiff = db;
        }
    }
    UnloadImage(im);
    return (maxDiff <= 20);
}

static bool TryLoadTexFromDir(const char* dir, const char* stem, Texture2D* outTex, char* outFoundPath) {
    char p1[300], p2[300];
    sprintf(p1, "%s/%s.png", dir, stem);
    sprintf(p2, "%s/%s.jpg", dir, stem);
    const char* found = FileExists(p1) ? p1 : (FileExists(p2) ? p2 : NULL);
    if (!found) return false;
    *outTex = LoadTexture(found);
    if (outTex->id != 0) {
        SetTextureFilter(*outTex, TEXTURE_FILTER_POINT);
        if (outFoundPath) strcpy(outFoundPath, found);
        return true;
    }
    return false;
}

static void UnloadMixAvatarCache() {
    for (int i = 0; i < 2; i++) {
        if (HasTexMixAvatar[i]) {
            UnloadTexture(TexMixAvatar[i]);
            HasTexMixAvatar[i] = false;
        }
        CachedMixGlobalIdx[i] = -1;
        MixSlotStamp[i] = 0;
    }
}

static void UnloadThemeTextures() {
    if (HasTexBgMenu) {
        if (HasTexBgGame && TexBgGame.id == TexBgMenu.id) HasTexBgGame = false;
        UnloadTexture(TexBgMenu);
        HasTexBgMenu = false;
    }
    if (HasTexBgGame) { UnloadTexture(TexBgGame); HasTexBgGame = false; }
    if (HasTexX)      { UnloadTexture(TexPieceX); HasTexX = false; }
    if (HasTexO)      { UnloadTexture(TexPieceO); HasTexO = false; }
    for (int i = 0; i < MAX_THEME_CHARS; i++) {
        if (HasTexChar[i]) { UnloadTexture(TexChars[i]); HasTexChar[i] = false; }
    }
    BgMenuHasBuiltInSidebar = false;
    BgGameSharesSidebarImg = false;
}

void ScanThemes() {
    ThemeCount = 0;
    for (int i = 0; i < BUILTIN_THEME_COUNT && ThemeCount < MAX_THEMES; i++) {
        Themes[ThemeCount++] = BUILTIN_THEMES[i];
    }

    // Also scan themes/ directory for any extra custom theme folders beyond the 16 built-ins!
    if (DirectoryExists("themes")) {
        FilePathList items = LoadDirectoryFiles("themes");
        for (unsigned int i = 0; i < items.count && ThemeCount < MAX_THEMES; i++) {
            if (!DirectoryExists(items.paths[i])) continue;
            char folderName[48];
            ExtractFileNameOnly(items.paths[i], folderName, sizeof(folderName));
            bool already = false;
            for (int k = 0; k < ThemeCount; k++) {
                if (strcmp(Themes[k].id, folderName) == 0) { already = true; break; }
            }
            if (!already) {
                ThemeDef td = BUILTIN_THEMES[1 + (ThemeCount % (BUILTIN_THEME_COUNT - 1))];
                strncpy(td.id, folderName, sizeof(td.id) - 1);
                strncpy(td.folder, items.paths[i], sizeof(td.folder) - 1);
                strncpy(td.nameVi, folderName, sizeof(td.nameVi) - 1);
                strncpy(td.nameEn, folderName, sizeof(td.nameEn) - 1);

                char metaPath[300];
                sprintf(metaPath, "%s/theme.txt", items.paths[i]);
                FILE* mf = fopen(metaPath, "r");
                if (mf) {
                    if (fgets(td.nameVi, sizeof(td.nameVi), mf)) {
                        size_t l = strlen(td.nameVi);
                        while (l > 0 && (td.nameVi[l-1] == '\n' || td.nameVi[l-1] == '\r')) td.nameVi[--l] = '\0';
                    }
                    if (fgets(td.nameEn, sizeof(td.nameEn), mf)) {
                        size_t l = strlen(td.nameEn);
                        while (l > 0 && (td.nameEn[l-1] == '\n' || td.nameEn[l-1] == '\r')) td.nameEn[--l] = '\0';
                    }
                    fclose(mf);
                }
                Themes[ThemeCount++] = td;
            }
        }
        UnloadDirectoryFiles(items);
    }

    if (SelectedThemeIndex < 0 || SelectedThemeIndex >= ThemeCount) SelectedThemeIndex = 0;
    MixBgThemeIdx = ClampRandomMixIdx(MixBgThemeIdx);
    MixPieceThemeIdx = ClampRandomMixIdx(MixPieceThemeIdx);
}

static const ThemeDef* CurTheme() {
    if (ThemeCount <= 0) return &BUILTIN_THEMES[0];
    int idx = RandomMixMode ? ClampRandomMixIdx(MixBgThemeIdx) : SelectedThemeIndex;
    if (idx < 0 || idx >= ThemeCount) idx = 0;
    return &Themes[idx];
}

static const ThemeDef* CurPieceTheme() {
    if (ThemeCount <= 0) return &BUILTIN_THEMES[0];
    int idx = RandomMixMode ? ClampRandomMixIdx(MixPieceThemeIdx) : SelectedThemeIndex;
    if (idx < 0 || idx >= ThemeCount) idx = 0;
    return &Themes[idx];
}

void LoadSelectedTheme() {
    UnloadThemeTextures();
    if (ThemeCount <= 0) return;
    if (SelectedThemeIndex < 0 || SelectedThemeIndex >= ThemeCount) SelectedThemeIndex = 0;
    MixBgThemeIdx = ClampRandomMixIdx(MixBgThemeIdx);
    MixPieceThemeIdx = ClampRandomMixIdx(MixPieceThemeIdx);

    int bgIdx = RandomMixMode ? MixBgThemeIdx : SelectedThemeIndex;
    int pieceIdx = RandomMixMode ? MixPieceThemeIdx : SelectedThemeIndex;
    ThemeDef* bgTh = &Themes[bgIdx];
    ThemeDef* pieceTh = &Themes[pieceIdx];

    if (DirectoryExists(bgTh->folder)) {
        char menuBgPath[300] = "";
        if (TryLoadTexFromDir(bgTh->folder, "bg_menu", &TexBgMenu, menuBgPath) ||
            TryLoadTexFromDir(bgTh->folder, "background", &TexBgMenu, menuBgPath) ||
            TryLoadTexFromDir(bgTh->folder, "bg", &TexBgMenu, menuBgPath)) {
            HasTexBgMenu = true;
            BgMenuHasBuiltInSidebar = DetectLeftSidebarInImage(menuBgPath);
        }

        char gameBgPath[300] = "";
        if (TryLoadTexFromDir(bgTh->folder, "bg_game", &TexBgGame, gameBgPath)) {
            HasTexBgGame = true;
            BgGameSharesSidebarImg = false;
        } else if (HasTexBgMenu) {
            TexBgGame = TexBgMenu;
            HasTexBgGame = true;
            BgGameSharesSidebarImg = BgMenuHasBuiltInSidebar;
        }
    }

    // Theme #0 (00_christmas) MUST NEVER use PNG textures for X and O (procedural pixel art only)
    if (strcmp(pieceTh->id, "00_christmas") == 0) {
        HasTexX = false;
        HasTexO = false;
    } else if (DirectoryExists(pieceTh->folder)) {
        HasTexX = TryLoadTexFromDir(pieceTh->folder, "x", &TexPieceX, NULL);
        HasTexO = TryLoadTexFromDir(pieceTh->folder, "o", &TexPieceO, NULL);
    }

    // Load character overrides for single-theme mode (optional char1..char12 in themes/00_christmas too)
    if (!RandomMixMode) {
        ThemeDef* selTh = &Themes[SelectedThemeIndex];
        if (DirectoryExists(selTh->folder)) {
            int loadedChars = 0;
            for (int i = 0; i < MAX_THEME_CHARS; i++) {
                char s1[16], s2[16];
                sprintf(s1, "char%d", i + 1);
                sprintf(s2, "av%d", i);
                HasTexChar[i] = TryLoadTexFromDir(selTh->folder, s1, &TexChars[i], NULL) ||
                                TryLoadTexFromDir(selTh->folder, s2, &TexChars[i], NULL);
                if (HasTexChar[i]) loadedChars = i + 1;
            }
            if (loadedChars > 0) selTh->charCount = loadedChars;
        }
    }
}

void RollRandomMixTheme() {
    if (ThemeCount <= 0) return;
    int pool[MAX_THEMES];
    int poolCnt = 0;
    for (int t = 0; t < ThemeCount; t++) {
        if (!IsDefaultChristmasThemeIdx(t)) pool[poolCnt++] = t;
    }
    if (poolCnt <= 0) {
        MixBgThemeIdx = 0;
        MixPieceThemeIdx = 0;
        LoadSelectedTheme();
        return;
    }
    int prevBg = MixBgThemeIdx;
    int prevPiece = MixPieceThemeIdx;
    MixBgThemeIdx = pool[rand() % poolCnt];
    MixPieceThemeIdx = pool[rand() % poolCnt];
    if (poolCnt > 1 && MixBgThemeIdx == prevBg && MixPieceThemeIdx == prevPiece) {
        for (int k = 0; k < poolCnt; k++) {
            if (pool[k] == MixBgThemeIdx) {
                MixBgThemeIdx = pool[(k + 1 + (rand() % (poolCnt - 1))) % poolCnt];
                break;
            }
        }
    }
    LoadSelectedTheme();
}

const char* GetMixBgThemeName() {
    if (ThemeCount <= 0) return "";
    int idx = ClampRandomMixIdx(MixBgThemeIdx);
    return Tr(Themes[idx].nameVi, Themes[idx].nameEn);
}

const char* GetMixPieceThemeName() {
    if (ThemeCount <= 0) return "";
    int idx = ClampRandomMixIdx(MixPieceThemeIdx);
    return Tr(Themes[idx].nameVi, Themes[idx].nameEn);
}

int GetThemeCharCount() {
    int idx = (SelectedThemeIndex >= 0 && SelectedThemeIndex < ThemeCount) ? SelectedThemeIndex : 0;
    int c = (ThemeCount > 0) ? Themes[idx].charCount : 12;
    return (c > 0 && c <= MAX_THEME_CHARS) ? c : 5;
}

int GetTotalGlobalCharCount() {
    int total = 0;
    for (int t = 0; t < ThemeCount; t++) {
        if (ThemeCount > 1 && IsDefaultChristmasThemeIdx(t)) continue;
        int c = Themes[t].charCount;
        if (c <= 0 || c > MAX_THEME_CHARS) c = 5;
        total += c;
    }
    return (total > 0) ? total : 5;
}

void ResolveGlobalChar(int globalIdx, int* outThemeIdx, int* outCharSlot) {
    int total = GetTotalGlobalCharCount();
    int norm = ((globalIdx % total) + total) % total;
    int acc = 0;
    for (int t = 0; t < ThemeCount; t++) {
        if (ThemeCount > 1 && IsDefaultChristmasThemeIdx(t)) continue;
        int c = Themes[t].charCount;
        if (c <= 0 || c > MAX_THEME_CHARS) c = 5;
        if (norm < acc + c) {
            if (outThemeIdx) *outThemeIdx = t;
            if (outCharSlot) *outCharSlot = norm - acc;
            return;
        }
        acc += c;
    }
    if (outThemeIdx) *outThemeIdx = (ThemeCount > 1) ? 1 : 0;
    if (outCharSlot) *outCharSlot = 0;
}

void NormalizePlayerAvatarsForActiveMode() {
    int cnt = RandomMixMode ? GetTotalGlobalCharCount() : GetThemeCharCount();
    if (cnt <= 0) cnt = 1;
    Player1_avatar = ((Player1_avatar % cnt) + cnt) % cnt;
    Player2_avatar = ((Player2_avatar % cnt) + cnt) % cnt;
}

const char* GetCurrentThemeName() {
    int idx = (SelectedThemeIndex >= 0 && SelectedThemeIndex < ThemeCount) ? SelectedThemeIndex : 0;
    const ThemeDef* th = (ThemeCount > 0) ? &Themes[idx] : &BUILTIN_THEMES[0];
    return Tr(th->nameVi, th->nameEn);
}

Color GetThemePanelBg()     { return CurTheme()->panelBg; }
Color GetThemeCardBg()      { return CurTheme()->cardBg; }
Color GetThemeBorderColor() { return CurTheme()->borderCol; }
Color GetThemeTitleColor()  { return CurTheme()->titleCol; }
Color GetThemePieceColor(bool isX) { return isX ? CurPieceTheme()->xCol : CurPieceTheme()->oCol; }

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

static bool CurrentMusicUrgent = false;

static bool IsAudioMutedByFocus() {
    return MuteOnUnfocus && !IsWindowFocused();
}

void StopBackgroundMusic() {
    if (HasLoadedMusic) {
        SetMusicPitch(ActiveMusic, 1.0f);
        StopMusicStream(ActiveMusic);
        UnloadMusicStream(ActiveMusic);
        HasLoadedMusic = false;
    }
    CurrentMusicUrgent = false;
}

void StartBackgroundMusic() {
    StopBackgroundMusic();
    if (!MusicEnabled || MusicCount == 0) return;
    if (SelectedMusicIndex < 0 || SelectedMusicIndex >= MusicCount) SelectedMusicIndex = 0;

    ActiveMusic = LoadMusicStream(MusicPaths[SelectedMusicIndex]);
    if (ActiveMusic.ctxData != NULL) {
        ActiveMusic.looping = true;
        SetMusicPitch(ActiveMusic, 1.0f);
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
        PlayMusicStream(ActiveMusic);
        HasLoadedMusic = true;
    }
}

void SetGameplayUrgencyMusic(bool active) {
    if (!HasLoadedMusic || !MusicEnabled) {
        CurrentMusicUrgent = false;
        return;
    }
    if (active != CurrentMusicUrgent) {
        CurrentMusicUrgent = active;
        SetMusicPitch(ActiveMusic, active ? 1.08f : 1.0f);
    }
}

void UpdateMusicLoop() {
    if (HasLoadedMusic && MusicEnabled) {
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
        UpdateMusicStream(ActiveMusic);
    }
}

void SetMusicVol(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    MusicVolume = vol;
    if (HasLoadedMusic) {
        SetMusicVolume(ActiveMusic, IsAudioMutedByFocus() ? 0.0f : MusicVolume);
    }
}

void SetSfxVol(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    SfxVolume = vol;
}

void ToggleMusic() {
    MusicEnabled = !MusicEnabled;
    if (MusicEnabled) StartBackgroundMusic();
    else StopBackgroundMusic();
    SaveSettings();
}

// ============================================================================
// Procedural 16-Bit Retro SFX Synthesizer (Decoupled from BGM via SfxEnabled/SfxVolume)
// ============================================================================
static Sound SfxImpactSlash = {0};
static Sound SfxVictoryFanfare = {0};
static Sound SfxDefeatFanfare = {0};
static Sound SfxPlaceX = {0};
static Sound SfxPlaceO = {0};
static Sound SfxUiClick = {0};
static Sound SfxCountdownTick = {0};
static bool HasVictorySfx = false;
static unsigned int SfxPitchRng = 0x2468ACE1u;

static Sound BuildSynthWaveSound(short* samples, unsigned int frameCount, unsigned int sampleRate) {
    Wave w = {0};
    w.frameCount = frameCount;
    w.sampleRate = sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = samples;
    Sound s = LoadSoundFromWave(w);
    return s;
}

static void InitVictorySfx() {
    if (HasVictorySfx) return;
    const unsigned int sr = 22050;

    // 1. Impact + Anime Energy Slash SFX (~260ms): punchy sub-hit + descending pulse/noise whoosh
    {
        unsigned int n = (unsigned int)(sr * 0.26f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x13579BDFu;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            // Sub punch thud (first 90ms)
            float punchEnv = (t < 0.09f) ? (1.0f - t / 0.09f) : 0.0f;
            float punchFreq = 165.0f - 105.0f * (t / 0.09f);
            float punch = sinf(2.0f * PI * punchFreq * t) * punchEnv * 0.70f;
            // Crisp 16-bit square slash sweep (980Hz -> 240Hz)
            float slashEnv = powf(1.0f - u, 1.4f);
            float slashFreq = 980.0f * powf(0.24f, u);
            float sq = (sinf(2.0f * PI * slashFreq * t) >= 0.0f) ? 1.0f : -1.0f;
            // High shimmer noise burst
            rng = rng * 1664525u + 1013904223u;
            float noise = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f - 1.0f) * slashEnv * 0.28f;
            float val = punch + sq * slashEnv * 0.26f + noise;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 22000.0f);
        }
        SfxImpactSlash = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 2. 16-Bit Victory Fanfare (~720ms): C5 -> E5 -> G5 -> C6 heroic pulse arpeggio
    {
        const float notes[4] = { 523.25f, 659.25f, 783.99f, 1046.50f };
        const float starts[4] = { 0.00f, 0.11f, 0.22f, 0.34f };
        const float durs[4]   = { 0.12f, 0.12f, 0.13f, 0.38f };
        unsigned int n = (unsigned int)(sr * 0.74f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float mix = 0.0f;
            for (int k = 0; k < 4; k++) {
                float lt = t - starts[k];
                if (lt >= 0.0f && lt < durs[k]) {
                    float env = 1.0f - (lt / durs[k]);
                    if (lt < 0.008f) env *= (lt / 0.008f);
                    float ph = fmodf(notes[k] * lt, 1.0f);
                    float pulse = (ph < 0.25f) ? 1.0f : -0.5f; // classic 25% duty NES/SNES lead
                    float harm = sinf(2.0f * PI * notes[k] * 0.5f * lt) * 0.35f;
                    mix += (pulse * 0.45f + harm) * env;
                }
            }
            if (mix > 1.0f) mix = 1.0f;
            if (mix < -1.0f) mix = -1.0f;
            buf[i] = (short)(mix * 18500.0f);
        }
        SfxVictoryFanfare = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 3. 16-Bit Boss Defeat Fanfare (~720ms): ominous descending minor boss notes
    {
        const float notes[4] = { 329.63f, 311.13f, 293.66f, 220.00f };
        const float starts[4] = { 0.00f, 0.14f, 0.28f, 0.42f };
        const float durs[4]   = { 0.15f, 0.15f, 0.15f, 0.32f };
        unsigned int n = (unsigned int)(sr * 0.76f);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float mix = 0.0f;
            for (int k = 0; k < 4; k++) {
                float lt = t - starts[k];
                if (lt >= 0.0f && lt < durs[k]) {
                    float env = 1.0f - (lt / durs[k]);
                    if (lt < 0.01f) env *= (lt / 0.01f);
                    float ph = fmodf(notes[k] * lt, 1.0f);
                    float saw = (2.0f * ph - 1.0f) * 0.45f;
                    float sub = ((sinf(2.0f * PI * notes[k] * 0.5f * lt) >= 0.0f) ? 0.30f : -0.30f);
                    mix += (saw + sub) * env;
                }
            }
            if (mix > 1.0f) mix = 1.0f;
            if (mix < -1.0f) mix = -1.0f;
            buf[i] = (short)(mix * 18000.0f);
        }
        SfxDefeatFanfare = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 4. Piece X Placement SFX (~55ms): crisp wooden "tach" clack (triangle sweep 620Hz->340Hz + 13.5ms noise burst)
    {
        const float dur = 0.055f;
        const float noiseDur = 0.0135f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x5A17C0DEu;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float fadeOut = (t > dur - 0.003f) ? ((dur - t) / 0.003f) : 1.0f;
            if (fadeOut < 0.0f) fadeOut = 0.0f;

            float freq = 620.0f * powf(340.0f / 620.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float tri = 4.0f * fabsf(phase - 0.5f) - 1.0f;
            float toneEnv = expf(-6.2f * u) * fadeIn * fadeOut;

            rng = rng * 1664525u + 1013904223u;
            float white = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f) - 1.0f;
            float noiseEnv = (t < noiseDur) ? ((1.0f - t / noiseDur) * fadeIn) : 0.0f;

            float val = tri * toneEnv * 0.78f + white * noiseEnv * 0.32f;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 23500.0f);
        }
        SfxPlaceX = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 5. Piece O Placement SFX (~65ms): warm rounded wooden "coc" tap (65% sine + 35% triangle 420Hz->210Hz + 11ms noise)
    {
        const float dur = 0.065f;
        const float noiseDur = 0.011f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x8B42F193u;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float fadeOut = (t > dur - 0.004f) ? ((dur - t) / 0.004f) : 1.0f;
            if (fadeOut < 0.0f) fadeOut = 0.0f;

            float freq = 420.0f * powf(210.0f / 420.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float sine = sinf(2.0f * PI * phase);
            float tri = 4.0f * fabsf(phase - 0.5f) - 1.0f;
            float tone = 0.65f * sine + 0.35f * tri;
            float toneEnv = expf(-4.6f * u) * fadeIn * fadeOut;

            rng = rng * 1664525u + 1013904223u;
            float white = ((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f) - 1.0f;
            float noiseEnv = (t < noiseDur) ? ((1.0f - t / noiseDur) * fadeIn) : 0.0f;

            float val = tone * toneEnv * 0.82f + white * noiseEnv * 0.20f;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 23500.0f);
        }
        SfxPlaceO = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 6. UI Button Click SFX (~25ms): soft 16-bit retro menu blip (760Hz -> 1040Hz)
    {
        const float dur = 0.025f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.002f) ? (t / 0.002f) : 1.0f;
            float env = expf(-4.5f * u) * fadeIn * (1.0f - u * 0.6f);
            float freq = 760.0f + 280.0f * u;
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float pulse = (phase < 0.30f) ? 0.55f : -0.35f;
            float sine = sinf(2.0f * PI * phase) * 0.45f;
            float val = (pulse + sine) * env;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 17500.0f);
        }
        SfxUiClick = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    // 7. Countdown Tick SFX (~30ms): crisp retro clock tick for last 5 seconds
    {
        const float dur = 0.030f;
        unsigned int n = (unsigned int)(sr * dur);
        short* buf = (short*)MemAlloc(n * sizeof(short));
        unsigned int rng = 0x31415926u;
        float phase = 0.0f;
        for (unsigned int i = 0; i < n; i++) {
            float t = (float)i / (float)sr;
            float u = (float)i / (float)n;
            float fadeIn = (t < 0.0015f) ? (t / 0.0015f) : 1.0f;
            float freq = 1180.0f * powf(640.0f / 1180.0f, u);
            phase += freq / (float)sr;
            if (phase >= 1.0f) phase -= 1.0f;
            float tone = 0.60f * sinf(2.0f * PI * phase) + 0.40f * (4.0f * fabsf(phase - 0.5f) - 1.0f);
            float env = expf(-6.8f * u) * fadeIn;
            rng = rng * 1664525u + 1013904223u;
            float click = (t < 0.005f) ? (((float)((int)(rng >> 16) & 0x7FFF) / 16384.0f - 1.0f) * 0.25f) : 0.0f;
            float val = tone * env * 0.80f + click;
            if (val > 1.0f) val = 1.0f;
            if (val < -1.0f) val = -1.0f;
            buf[i] = (short)(val * 21000.0f);
        }
        SfxCountdownTick = BuildSynthWaveSound(buf, n, sr);
        MemFree(buf);
    }

    HasVictorySfx = true;
}

static void UnloadVictorySfx() {
    if (!HasVictorySfx) return;
    StopSound(SfxImpactSlash);
    StopSound(SfxVictoryFanfare);
    StopSound(SfxDefeatFanfare);
    StopSound(SfxPlaceX);
    StopSound(SfxPlaceO);
    StopSound(SfxUiClick);
    StopSound(SfxCountdownTick);
    UnloadSound(SfxImpactSlash);
    UnloadSound(SfxVictoryFanfare);
    UnloadSound(SfxDefeatFanfare);
    UnloadSound(SfxPlaceX);
    UnloadSound(SfxPlaceO);
    UnloadSound(SfxUiClick);
    UnloadSound(SfxCountdownTick);
    HasVictorySfx = false;
}

static void PlaySfxScaled(Sound sfx, float gain) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    float vol = SfxVolume * gain;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(sfx, 1.0f);
    SetSoundVolume(sfx, vol);
    PlaySound(sfx);
}

void PlayUiClickSfx() {
    PlaySfxScaled(SfxUiClick, 0.45f);
}

void PlayCountdownTickSfx(int secLeft) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    float pitch = (secLeft <= 1) ? 1.14f : ((secLeft == 2) ? 1.06f : 1.0f);
    float vol = SfxVolume * 0.58f;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(SfxCountdownTick, pitch);
    SetSoundVolume(SfxCountdownTick, vol);
    PlaySound(SfxCountdownTick);
}

void PlayPiecePlaceSfx(bool isX, bool isBotMove, int botMode) {
    if (!HasVictorySfx || !SfxEnabled || SfxVolume <= 0.01f || IsAudioMutedByFocus()) return;
    Sound sfx = isX ? SfxPlaceX : SfxPlaceO;

    // Natural +/-4% pitch variation (0.96 .. 1.04) so consecutive moves sound organic
    SfxPitchRng = SfxPitchRng * 1664525u + 1013904223u;
    float r01 = (float)((SfxPitchRng >> 8) & 0x00FFFFFFu) / 16777216.0f;
    float pitch = 0.96f + r01 * 0.08f;

    // Heavier, deeper pitch & weight for Frieza Bot forms by difficulty
    float gain = 0.72f;
    if (isBotMove) {
        if (botMode == 1) {
            pitch *= 0.92f;
            gain = 0.72f;
        } else if (botMode == 3) {
            pitch *= 0.78f;
            gain = 0.78f;
        } else {
            pitch *= 0.86f;
            gain = 0.75f;
        }
    }

    float vol = SfxVolume * gain;
    if (vol > 1.0f) vol = 1.0f;
    SetSoundPitch(sfx, pitch);
    SetSoundVolume(sfx, vol);
    PlaySound(sfx);
}

// ============================================================================
// Window Lifecycle & Resolution (HD / Full HD fit above taskbar)
// ============================================================================
static RenderTexture2D VirtualCanvas = {0};
static Texture2D TexBotForms[3] = {{0}};
static bool HasTexBotForm[3] = {false};

Vector2 GetVirtualMouse() {
    Vector2 m = GetMousePosition();
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    if (sw <= 0) sw = (float)SCREEN_W;
    if (sh <= 0) sh = (float)SCREEN_H;
    return (Vector2){ m.x * (float)SCREEN_W / sw, m.y * (float)SCREEN_H / sh };
}

void ApplyResolution(int mode) {
    ResolutionMode = (mode >= 0 && mode <= 2) ? mode : 0;
    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon);
    int mh = GetMonitorHeight(mon);

    if (ResolutionMode == 2) {
        // Borderless Fullscreen Windowed
        if (IsWindowMaximized()) RestoreWindow();
        if (!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
            ToggleBorderlessWindowed();
        }
        return;
    }

    // Leaving Borderless -> restore decorated window cleanly first
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
        ToggleBorderlessWindowed();
    }
    ClearWindowState(FLAG_WINDOW_UNDECORATED);

    if (ResolutionMode == 1) {
        // On 1080p or smaller screens, maximize cleanly to Windows work area so it never overflows the taskbar!
        if (mw <= 1920 || mh <= 1080) {
            MaximizeWindow();
        } else {
            if (IsWindowMaximized()) RestoreWindow();
            SetWindowSize(1920, 1080);
            SetWindowPosition((mw - 1920) / 2, (mh - 48 - 1080) / 2);
        }
    } else {
        if (IsWindowMaximized()) RestoreWindow();
        SetWindowSize(1280, 720);
        int wx = (mw > 1280) ? (mw - 1280) / 2 : 0;
        int wy = (mh > 768) ? (mh - 48 - 720) / 2 : 32;
        if (wy < 32) wy = 32;
        SetWindowPosition(wx, wy);
    }
}

void BeginVirtualDrawing() {
    BeginTextureMode(VirtualCanvas);
}

void EndVirtualDrawing() {
    // High-tier optional subtle 16-bit CRT scanlines across virtual canvas
    if (GraphicsQuality == 2 && HighCrtFx) {
        for (int y = 0; y < SCREEN_H; y += 3) {
            DrawRectangle(0, y, SCREEN_W, 1, (Color){ 0, 0, 0, 18 });
        }
    }

    // Optional crisp pixel FPS badge in top-right corner
    if (ShowFpsCounter) {
        char fpsBuf[24];
        sprintf(fpsBuf, "FPS: %d", GetFPS());
        Rectangle badge = { (float)(SCREEN_W - 106), 10.0f, 96.0f, 28.0f };
        DrawRectangle((int)badge.x, (int)badge.y, (int)badge.width, (int)badge.height, (Color){ 8, 12, 22, 210 });
        DrawRectangleLinesEx(badge, 2.0f, GetThemeBorderColor());
        DrawTextCentered(fpsBuf, badge, 15.0f, (Color){ 134, 239, 172, 255 });
    }

    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(
        VirtualCanvas.texture,
        (Rectangle){ 0, 0, (float)SCREEN_W, -(float)SCREEN_H },
        (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
        (Vector2){ 0, 0 }, 0.0f, WHITE
    );
    EndDrawing();
}

void InitRaylibView() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "CARO");
    ApplyResolution(ResolutionMode);
    SetTargetFPS(60);
    SetExitKey(0);
    InitAudioDevice();

    VirtualCanvas = LoadRenderTexture(SCREEN_W, SCREEN_H);
    SetTextureFilter(VirtualCanvas.texture, TEXTURE_FILTER_POINT);

    InitVictorySfx();

    if (FileExists("assets/logo_caro.png")) {
        TexCaroLogo = LoadTexture("assets/logo_caro.png");
        if (TexCaroLogo.id != 0) {
            SetTextureFilter(TexCaroLogo, TEXTURE_FILTER_POINT);
            HasTexCaroLogo = true;
        }
    }

    const char* botStems[3] = { "bot_easy", "bot_medium", "bot_hard" };
    for (int i = 0; i < 3; i++) {
        HasTexBotForm[i] = TryLoadTexFromDir("bots", botStems[i], &TexBotForms[i], NULL);
    }

    ScanThemes();
    if (RandomMixMode) RollRandomMixTheme();
    else LoadSelectedTheme();
    NormalizePlayerAvatarsForActiveMode();
    ScanFonts();
    LoadSelectedFont();
    ScanMusic();
    if (MusicEnabled) StartBackgroundMusic();
}

void CloseRaylibView() {
    StopBackgroundMusic();
    UnloadVictorySfx();
    UnloadThemeTextures();
    UnloadMixAvatarCache();
    if (HasTexCaroLogo) {
        UnloadTexture(TexCaroLogo);
        HasTexCaroLogo = false;
    }
    for (int i = 0; i < 3; i++) {
        if (HasTexBotForm[i]) { UnloadTexture(TexBotForms[i]); HasTexBotForm[i] = false; }
    }
    if (VirtualCanvas.id != 0) { UnloadRenderTexture(VirtualCanvas); VirtualCanvas.id = 0; }
    if (HasCustomFont) {
        UnloadFont(ActiveFont);
        HasCustomFont = false;
    }
    CloseAudioDevice();
    CloseWindow();
}

void DrawCaroTitleLogo(float centerX, float centerY, float maxWidth) {
    if (HasTexCaroLogo && TexCaroLogo.width > 0 && TexCaroLogo.height > 0) {
        float w = maxWidth;
        float h = roundf(w * ((float)TexCaroLogo.height / (float)TexCaroLogo.width));
        Rectangle src = { 0.0f, 0.0f, (float)TexCaroLogo.width, (float)TexCaroLogo.height };
        Rectangle dst = { roundf(centerX - w * 0.5f), roundf(centerY - h * 0.5f), w, h };
        DrawTexturePro(TexCaroLogo, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
        return;
    }
    const char* title = "CARO";
    float tw = MeasureTextU(title, 66);
    float tx = centerX - tw * 0.5f;
    float ty = centerY - 33.0f;
    DrawTextU(title, tx + 3, ty + 3, 66, (Color){ 10, 10, 14, 220 });
    DrawTextU(title, tx, ty, 66, GetThemeTitleColor());
}

// ============================================================================
// Themed Piece Renderer (Procedural 16-Bit Christmas Pixel X/O + PNG override!)
// ============================================================================
static Color MulTint(Color c, Color tint) {
    return (Color){
        (unsigned char)((c.r * tint.r) / 255),
        (unsigned char)((c.g * tint.g) / 255),
        (unsigned char)((c.b * tint.b) / 255),
        (unsigned char)((c.a * tint.a) / 255)
    };
}

// Crisp 11x11 procedural 16-bit pixel-art Candy-Cane X & Holly Wreath O for Theme #0 (NO PNGs)
static void DrawChristmasPixelPiece(bool isX, float cx, float cy, float size, Color tint) {
    static const char* xMap[11] = {
        ".12.....21.",
        "121.....121",
        "2121...1212",
        ".1212.2121.",
        "..1234321..",
        "...24542...",
        "..1234321..",
        ".1212.2121.",
        "2121...1212",
        "121.....121",
        ".12.....21."
    };
    static const char* oMap[11] = {
        "...33533...",
        "..1234321..",
        ".1213.3121.",
        "141.....121",
        "21.......14",
        "12.......21",
        "41.......12",
        "121.....141",
        ".121...121.",
        "..1421241..",
        "...12121..."
    };

    const char* const* grid = isX ? xMap : oMap;
    int px = (int)fmaxf(2.0f, roundf((size * 2.0f) / 11.0f));
    int ox = (int)roundf(cx) - (11 * px) / 2;
    int oy = (int)roundf(cy) - (11 * px) / 2;
    Color outline = MulTint((Color){ 10, 16, 26, 255 }, tint);

    // Bold dark pixel outline pass
    for (int r = 0; r < 11; r++) {
        for (int c = 0; c < 11; c++) {
            if (grid[r][c] == '.') continue;
            DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
        }
    }

    // Crisp pixel color pass
    for (int r = 0; r < 11; r++) {
        for (int c = 0; c < 11; c++) {
            char ch = grid[r][c];
            if (ch == '.') continue;
            Color fill;
            if (isX) {
                if (ch == '1') fill = (Color){ 220, 38, 38, 255 };       // Candy-cane crimson
                else if (ch == '2') fill = (Color){ 248, 250, 252, 255 }; // Snow white stripe
                else if (ch == '3') fill = (Color){ 217, 144, 12, 255 };  // Warm gold bezel
                else if (ch == '4') fill = (Color){ 250, 204, 21, 255 };  // Bright gold star
                else fill = (Color){ 255, 253, 224, 255 };                // Starlight core
            } else {
                if (ch == '1') fill = (Color){ 21, 128, 61, 255 };       // Deep holly pine
                else if (ch == '2') fill = (Color){ 34, 197, 94, 255 };  // Fresh evergreen leaf
                else if (ch == '3') fill = (Color){ 225, 29, 72, 255 };  // Festive crimson bow
                else if (ch == '4') fill = (Color){ 250, 204, 21, 255 }; // Golden berry ornament
                else fill = (Color){ 254, 202, 202, 255 };               // Ribbon knot highlight
            }
            DrawRectangle(ox + c * px, oy + r * px, px, px, MulTint(fill, tint));
        }
    }
}

void DrawPieceIconTint(bool isX, float cx, float cy, float size, bool useCustomTex, Color tint) {
    const ThemeDef* pth = CurPieceTheme();
    if (pth->styleId == 99) {
        DrawChristmasPixelPiece(isX, cx, cy, size, tint);
        return;
    }
    if (useCustomTex && isX && HasTexX) {
        Rectangle src = { 0, 0, (float)TexPieceX.width, (float)TexPieceX.height };
        Rectangle dst = { roundf(cx - size), roundf(cy - size), roundf(size * 2), roundf(size * 2) };
        DrawTexturePro(TexPieceX, src, dst, (Vector2){0,0}, 0.0f, tint);
        return;
    }
    if (useCustomTex && !isX && HasTexO) {
        Rectangle src = { 0, 0, (float)TexPieceO.width, (float)TexPieceO.height };
        Rectangle dst = { roundf(cx - size), roundf(cy - size), roundf(size * 2), roundf(size * 2) };
        DrawTexturePro(TexPieceO, src, dst, (Vector2){0,0}, 0.0f, tint);
        return;
    }

    Color baseCol = isX ? pth->xCol : pth->oCol;
    Color col = MulTint(baseCol, tint);
    int st = pth->styleId;

    if (isX) {
        if (st == 12) { // Doraemon: Sky-blue & Red Bamboo-Copter / Gadget Cross with Golden Hub
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 5.0f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 5.0f, col);
            DrawCircleV((Vector2){ cx, cy }, 4.0f, (Color){ 250, 204, 21, tint.a });
            DrawCircleLines((int)cx, (int)cy, 4.0f, (Color){ 15, 23, 42, tint.a });
        } else if (st == 0) { // Tet: Crossed red/bamboo seal
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawRectangle((int)(cx - 3), (int)(cy - 3), 6, 6, (Color){ 255, 214, 96, tint.a });
        } else if (st == 1) { // Knight: Crossed swords with hilts
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx - size*0.8f, cy + size*0.3f }, (Vector2){ cx - size*0.3f, cy + size*0.8f }, 2.5f, Fade(GOLD, tint.a / 255.0f));
            DrawLineEx((Vector2){ cx + size*0.8f, cy + size*0.3f }, (Vector2){ cx + size*0.3f, cy + size*0.8f }, 2.5f, Fade(GOLD, tint.a / 255.0f));
        } else if (st == 2) { // Cyber: Neon glow X
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.0f, tint);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.0f, col);
        } else if (st == 5) { // Ninja: 4-blade Shuriken
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawCircleV((Vector2){ cx, cy }, 3.2f, tint);
        } else if (st == 8) { // Ice: Crystal X
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.0f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.0f, col);
            DrawLineEx((Vector2){ cx, cy - size*0.85f }, (Vector2){ cx, cy + size*0.85f }, 2.0f, Fade(col, 0.7f));
        } else if (st == 11) { // Retro 8-bit: Pixel blocks X
            int b = (int)fmaxf(3.0f, size * 0.35f);
            for (int k = -2; k <= 2; k++) {
                DrawRectangle((int)(cx + k * b * 0.7f - b/2), (int)(cy + k * b * 0.7f - b/2), b, b, col);
                DrawRectangle((int)(cx - k * b * 0.7f - b/2), (int)(cy + k * b * 0.7f - b/2), b, b, col);
            }
        } else {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.4f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.4f, col);
        }
    } else {
        if (st == 12) { // Doraemon: Golden Bell (Chuong Vang Doraemon)
            DrawCircleV((Vector2){ cx, cy }, size * 1.06f, (Color){ (unsigned char)(250*tint.r/255), (unsigned char)(204*tint.g/255), (unsigned char)(21*tint.b/255), tint.a });
            DrawCircleLines((int)cx, (int)cy, size * 1.06f, (Color){ 146, 64, 14, tint.a });
            DrawLineEx((Vector2){ cx - size * 1.02f, cy - size * 0.12f }, (Vector2){ cx + size * 1.02f, cy - size * 0.12f }, 2.4f, (Color){ 146, 64, 14, tint.a });
            DrawCircleV((Vector2){ cx, cy + size * 0.28f }, size * 0.24f, (Color){ 68, 32, 12, tint.a });
            DrawLineEx((Vector2){ cx, cy + size * 0.45f }, (Vector2){ cx, cy + size * 0.95f }, 2.0f, (Color){ 68, 32, 12, tint.a });
        } else if (st == 0) { // Tet: Golden lucky coin (circle + square hole)
            DrawCircleV((Vector2){ cx, cy }, size * 1.05f, col);
            DrawRectangle((int)(cx - size * 0.38f), (int)(cy - size * 0.38f), (int)(size * 0.76f), (int)(size * 0.76f), CurTheme()->boardBg);
            DrawRectangleLines((int)(cx - size * 0.38f), (int)(cy - size * 0.38f), (int)(size * 0.76f), (int)(size * 0.76f), (Color){ 140, 82, 10, tint.a });
        } else if (st == 1) { // Knight: Royal Shield O
            DrawCircleV((Vector2){ cx, cy }, size * 1.05f, col);
            DrawRing((Vector2){ cx, cy }, size * 0.65f, size * 1.05f, 0, 360, 24, Fade(GOLD, tint.a / 255.0f));
        } else if (st == 2) { // Cyber: Plasma ring
            DrawRing((Vector2){ cx, cy }, size * 0.55f, size * 1.15f, 0, 360, 28, Fade(col, 0.35f));
            DrawRing((Vector2){ cx, cy }, size * 0.72f, size * 1.02f, 0, 360, 28, col);
        } else if (st == 3) { // Ocean: Pearl bubble
            DrawRing((Vector2){ cx, cy }, size * 0.68f, size * 1.05f, 0, 360, 28, col);
            DrawCircleV((Vector2){ cx - size * 0.35f, cy - size * 0.35f }, size * 0.22f, tint);
        } else if (st == 7) { // Candy: Frosted Donut
            DrawRing((Vector2){ cx, cy }, size * 0.48f, size * 1.08f, 0, 360, 28, col);
            DrawRing((Vector2){ cx, cy }, size * 0.58f, size * 0.92f, 0, 360, 28, (Color){ 251, 113, 133, tint.a });
        } else if (st == 10) { // Egypt: Sun disc of Ra
            DrawCircleV((Vector2){ cx, cy }, size * 0.52f, Fade(GOLD, tint.a / 255.0f));
            DrawRing((Vector2){ cx, cy }, size * 0.72f, size * 1.05f, 0, 360, 28, col);
        } else {
            DrawRing((Vector2){ cx, cy }, size * 0.68f, size * 1.06f, 0, 360, 32, col);
        }
    }
}

void DrawPieceIcon(bool isX, float cx, float cy, float size, bool useCustomTex) {
    DrawPieceIconTint(isX, cx, cy, size, useCustomTex, WHITE);
}

// ============================================================================
// Procedural 16-Bit Pixel Christmas Scenery & Tiered Ambient Theme Particles
// ============================================================================
static void DrawPixelPineTree(int cx, int baseY, int scale, bool heroLights, double t) {
    int p = scale;
    // Trunk
    DrawRectangle(cx - p * 2, baseY - p * 4, p * 4, p * 4, (Color){ 78, 42, 20, 255 });
    // 3 stepped evergreen tiers + snow tips
    for (int tier = 0; tier < 3; tier++) {
        int ty = baseY - p * 4 - tier * (p * 5);
        int maxHalf = (4 - tier) * p * 2 + p * 2;
        for (int row = 0; row < 6; row++) {
            int hw = maxHalf - row * p;
            if (hw < p) hw = p;
            int ry = ty - row * p;
            Color pine = (row % 2 == 0) ? (Color){ 16, 78, 48, 255 } : (Color){ 22, 101, 58, 255 };
            DrawRectangle(cx - hw, ry, hw * 2, p, pine);
            if (row == 0) {
                // Crisp snow trim on tier tips
                DrawRectangle(cx - hw, ry, p * 2, p, (Color){ 226, 240, 250, 235 });
                DrawRectangle(cx + hw - p * 2, ry, p * 2, p, (Color){ 226, 240, 250, 235 });
            }
        }
    }
    if (heroLights) {
        int topY = baseY - p * 20;
        // Golden pixel star topper
        DrawRectangle(cx - p, topY - p * 2, p * 2, p * 3, (Color){ 250, 204, 21, 255 });
        DrawRectangle(cx - p * 2, topY - p, p * 4, p, (Color){ 254, 240, 138, 255 });
        // Twinkling pixel ornaments
        bool blink = (((int)(t * 3.0) & 1) == 0);
        Color cA = blink ? (Color){ 239, 68, 68, 255 } : (Color){ 250, 204, 21, 255 };
        Color cB = blink ? (Color){ 56, 189, 248, 255 } : (Color){ 239, 68, 68, 255 };
        DrawRectangle(cx - p * 3, baseY - p * 8, p, p, cA);
        DrawRectangle(cx + p * 2, baseY - p * 10, p, p, cB);
        DrawRectangle(cx - p * 2, baseY - p * 14, p, p, cB);
        DrawRectangle(cx + p, baseY - p * 16, p, p, cA);
    }
}

static void DrawChristmasProceduralBg(bool isMenu) {
    double t = GetTime();
    // Stepped 16-bit winter night sky bands (crisp integer bands, no blurry gradient)
    DrawRectangle(0, 0, SCREEN_W, 220, (Color){ 9, 19, 34, 255 });
    DrawRectangle(0, 220, SCREEN_W, 200, (Color){ 13, 30, 48, 255 });
    DrawRectangle(0, 420, SCREEN_W, 200, (Color){ 16, 42, 46, 255 });
    DrawRectangle(0, 620, SCREEN_W, SCREEN_H - 620, (Color){ 18, 52, 44, 255 });

    // Pixel full moon + winter starlight halo in upper-right sky
    int moonX = isMenu ? 1080 : 1120;
    int moonY = 112;
    DrawRectangle(moonX - 36, moonY - 36, 72, 72, (Color){ 254, 240, 138, 28 });
    DrawRectangle(moonX - 24, moonY - 28, 48, 56, (Color){ 254, 249, 195, 235 });
    DrawRectangle(moonX - 28, moonY - 24, 56, 48, (Color){ 254, 249, 195, 235 });
    DrawRectangle(moonX - 10, moonY - 14, 8, 8, (Color){ 234, 214, 138, 180 });
    DrawRectangle(moonX + 6, moonY + 6, 12, 8, (Color){ 234, 214, 138, 180 });

    // Distant snow-capped pixel hills + pine silhouettes
    DrawRectangle(0, 652, SCREEN_W, 108, (Color){ 20, 44, 52, 255 });
    for (int hx = 0; hx < SCREEN_W; hx += 64) {
        int hillH = 16 + ((hx * 13) % 24);
        DrawRectangle(hx, 652 - hillH, 64, hillH, (Color){ 22, 50, 56, 255 });
        DrawRectangle(hx, 652 - hillH, 64, 4, (Color){ 203, 225, 240, 140 });
    }

    // Stepped pixel pine & decorated Christmas trees along snowy horizon
    static const int treeXs[9] = { 76, 210, 344, 496, 660, 824, 968, 1110, 1224 };
    for (int i = 0; i < 9; i++) {
        if (isMenu && treeXs[i] > 420 && treeXs[i] < 1180) continue; // keep center clean behind showcase
        DrawPixelPineTree(treeXs[i], 722, (i % 2 == 0) ? 4 : 3, (i % 2 == 0), t + i * 0.4);
    }

    // Crisp pixel snowdrift ground strip along bottom edge
    DrawRectangle(0, 722, SCREEN_W, 38, (Color){ 214, 232, 245, 245 });
    DrawRectangle(0, 722, SCREEN_W, 6, (Color){ 248, 252, 255, 255 });

    // Festive pixel string-lights garland across top ceiling
    int startX = isMenu ? 394 : 0;
    for (int lx = startX; lx < SCREEN_W; lx += 8) {
        int sag = (int)(8.0f * sinf(((float)(lx % 160) / 160.0f) * 3.14159f));
        DrawRectangle(lx, 8 + sag, 8, 4, (Color){ 20, 83, 45, 240 });
        if ((lx % 32) == 16) {
            int idx = (lx / 32) % 4;
            bool bright = ((((int)(t * 2.6) + idx) & 1) == 0);
            static const Color bulbCols[4] = {
                { 239, 68, 68, 255 }, { 250, 204, 21, 255 },
                { 52, 211, 153, 255 }, { 56, 189, 248, 255 }
            };
            Color bc = bulbCols[idx];
            if (bright) {
                DrawRectangle(lx - 2, 12 + sag, 12, 12, Fade(bc, 0.32f));
            }
            DrawRectangle(lx + 2, 12 + sag, 4, 8, bc);
            DrawRectangle(lx + 2, 12 + sag, 4, 2, WHITE);
        }
    }
}

// Renders crisp 16-bit ambient particles ON TOP OF BOTH PNG and procedural backgrounds
// Low (0) = disabled, Medium (1) = ~15 particles, High (2) = ~35 particles with pixel twinkle
static void DrawAmbientThemeParticles() {
    if (GraphicsQuality <= 0) return;
    const ThemeDef* th = CurTheme();
    int count = (GraphicsQuality >= 2) ? 35 : 15;
    double t = GetTime();
    int st = th->styleId;

    for (int i = 0; i < count; i++) {
        float baseX = (float)((i * 197 + 53) % SCREEN_W);
        float baseY = (float)((i * 109 + 31) % SCREEN_H);
        bool highTwinkle = (GraphicsQuality >= 2) && ((((int)(t * 4.0 + i * 1.7)) % 5) == 0);

        if (st == 99 || st == 8) {
            // Christmas / Winter: crisp falling pixel snow + occasional 6px pixel snowflake on High
            float sx = fmodf(baseX + sinf((float)t * 1.3f + (float)i) * 18.0f + (float)SCREEN_W, (float)SCREEN_W);
            float sy = fmodf(baseY + (float)(t * (32.0 + (i % 4) * 9.0)), (float)SCREEN_H);
            int ix = (((int)sx) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            int sz = (i % 3 == 0) ? 4 : 2;
            Color snowCol = (i % 5 == 0) ? (Color){ 254, 249, 195, 215 } : (Color){ 241, 245, 249, 215 };
            DrawRectangle(ix, iy, sz, sz, snowCol);
            if (highTwinkle && sz == 4) {
                DrawRectangle(ix - 2, iy + 1, 8, 2, (Color){ 255, 255, 255, 190 });
                DrawRectangle(ix + 1, iy - 2, 2, 8, (Color){ 255, 255, 255, 190 });
            }
        } else if (st == 9) {
            // Fire / Action anime themes: rising crisp pixel embers
            float sx = fmodf(baseX + sinf((float)t * 2.0f + (float)i) * 14.0f + (float)SCREEN_W, (float)SCREEN_W);
            float sy = (float)SCREEN_H - fmodf(baseY + (float)(t * (42.0 + (i % 3) * 12.0)), (float)SCREEN_H);
            int ix = (((int)sx) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            Color emb = (i % 2 == 0) ? (Color){ 251, 146, 60, 210 } : (Color){ 250, 204, 21, 200 };
            DrawRectangle(ix, iy, (i % 3 == 0) ? 4 : 2, (i % 3 == 0) ? 4 : 2, emb);
            if (highTwinkle) DrawRectangle(ix, iy, 2, 2, WHITE);
        } else if (st == 5) {
            // Ninja / Demon Slayer: drifting pixel blossom petals
            float sx = fmodf(baseX + (float)(t * 22.0) + sinf((float)t * 1.8f + (float)i) * 16.0f, (float)SCREEN_W);
            float sy = fmodf(baseY + (float)(t * 30.0), (float)SCREEN_H);
            int ix = (((int)sx) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            Color petal = (i % 2 == 0) ? (Color){ 251, 113, 133, 205 } : Fade(th->titleCol, 0.78f);
            DrawRectangle(ix, iy, 4, 2, petal);
            DrawRectangle(ix + 2, iy + 2, 2, 2, petal);
        } else {
            // Mana sparks / stars / aura particles matched to active anime theme
            float sy = fmodf(baseY + (float)(t * 16.0), (float)SCREEN_H);
            int ix = (((int)baseX) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            unsigned char alpha = (unsigned char)(115 + 95 * sin(t * 2.6 + i));
            Color c = (i % 2 == 0) ? th->titleCol : th->borderCol;
            c.a = alpha;
            int sz = (i % 4 == 0) ? 4 : 2;
            DrawRectangle(ix, iy, sz, sz, c);
            if (highTwinkle) {
                DrawRectangle(ix - 2, iy, 6, 2, WHITE);
                DrawRectangle(ix, iy - 2, 2, 6, WHITE);
            }
        }
    }
}

void DrawFestiveBackground(bool isMenu) {
    const ThemeDef* th = CurTheme();

    // Custom background texture override if present in themes/<folder>/
    if (isMenu && HasTexBgMenu) {
        DrawTexturePro(TexBgMenu, (Rectangle){0,0,(float)TexBgMenu.width,(float)TexBgMenu.height},
                       (Rectangle){0,0,SCREEN_W,SCREEN_H}, (Vector2){0,0}, 0.0f, WHITE);
    } else if (!isMenu && HasTexBgGame) {
        float srcX = BgGameSharesSidebarImg ? (TexBgGame.width * 0.302f) : 0.0f;
        Rectangle src = { srcX, 0.0f, (float)TexBgGame.width - srcX, (float)TexBgGame.height };
        DrawTexturePro(TexBgGame, src, (Rectangle){0,0,SCREEN_W,SCREEN_H}, (Vector2){0,0}, 0.0f, WHITE);
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 14, 26, 55 });
    } else if (th->styleId == 99) {
        DrawChristmasProceduralBg(isMenu);
    } else {
        DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, th->bgTop, th->bgBot);
    }

    // Ambient theme particles rendered ON TOP of both PNG and procedural backgrounds
    DrawAmbientThemeParticles();

    // Left sidebar & live theme showcase on Main Menu
    if (isMenu) {
        if (!HasTexBgMenu || !BgMenuHasBuiltInSidebar) {
            DrawRectangle(0, 0, 390, SCREEN_H, th->sidebarBg);
            DrawLineEx((Vector2){ 390, 0 }, (Vector2){ 390, SCREEN_H }, 3.0f, th->borderCol);
        }

        if (!HasTexBgMenu) {
            Rectangle rightFrame = { 450, 95, 760, 580 };
            DrawRectangleRounded(rightFrame, 0.04f, 8, th->cardBg);
            DrawRectangleRoundedLinesEx(rightFrame, 0.04f, 8, 3.0f, th->borderCol);

            char badge[128];
            const char* activeBgName = RandomMixMode ? GetMixBgThemeName() : GetCurrentThemeName();
            sprintf(badge, "%s: %s", Tr("Chủ Đề", "Theme"), activeBgName);
            DrawTextCentered(badge, (Rectangle){ rightFrame.x, 122, rightFrame.width, 34 }, 22, th->titleCol);

            // Mini themed Caro board preview
            float bx = 632, by = 186, cs = 36;
            for (int r = 0; r < 10; r++) {
                for (int c = 0; c < 11; c++) {
                    DrawRectangle((int)(bx + c * cs), (int)(by + r * cs), (int)cs - 2, (int)cs - 2, th->boardBg);
                    DrawRectangleLines((int)(bx + c * cs), (int)(by + r * cs), (int)cs - 2, (int)cs - 2, th->gridCol);
                }
            }
            int demoX[5][2] = { {3,3}, {4,4}, {5,5}, {6,6}, {7,7} };
            int demoO[4][2] = { {3,6}, {4,5}, {5,4}, {6,3} };
            float demoSz = (CurPieceTheme()->styleId == 99) ? 13.0f : 9.5f;
            for (int k = 0; k < 5; k++) {
                DrawPieceIcon(true, bx + demoX[k][1] * cs + cs * 0.5f, by + demoX[k][0] * cs + cs * 0.5f, demoSz, false);
            }
            for (int k = 0; k < 4; k++) {
                DrawPieceIcon(false, bx + demoO[k][1] * cs + cs * 0.5f, by + demoO[k][0] * cs + cs * 0.5f, demoSz, false);
            }
            DrawLineEx((Vector2){ bx + 3 * cs + 18, by + 3 * cs + 18 }, (Vector2){ bx + 7 * cs + 18, by + 7 * cs + 18 }, 4.5f, th->titleCol);

            const char* quote = Tr("XẾP 5 QUÂN LIÊN TIẾP ĐỂ CHIẾN THẮNG!", "CONNECT 5 IN A ROW TO WIN!");
            DrawTextCentered(quote, (Rectangle){ rightFrame.x, 585, rightFrame.width, 40 }, 20, th->titleCol);
        }
    }
}

void DrawCard(Rectangle r, Color bg, Color border, float roundness) {
    if (GraphicsQuality > 0) {
        DrawRectangleRounded((Rectangle){ r.x + 3, r.y + 4, r.width, r.height }, roundness, 8, (Color){ 0, 0, 0, 90 });
    }
    DrawRectangleRounded(r, roundness, 8, bg);
    DrawRectangleRoundedLinesEx(r, roundness, 8, 2.5f, border);
}

bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active) {
    const ThemeDef* th = CurTheme();
    Vector2 mp = GetVirtualMouse();
    bool hovered = CheckCollisionPointRec(mp, r);
    Color fill = active ? hoverBg : (hovered ? hoverBg : bg);
    Color border = active ? th->titleCol : (hovered ? th->titleCol : th->borderCol);

    if (GraphicsQuality > 0) {
        DrawRectangleRounded((Rectangle){ r.x + 2, r.y + 3, r.width, r.height }, 0.16f, 6, (Color){ 0, 0, 0, 110 });
    }
    DrawRectangleRounded(r, 0.16f, 6, fill);
    DrawRectangleRoundedLinesEx(r, 0.16f, 6, active ? 3.0f : 2.0f, border);
    DrawTextCentered(label, r, fontSize, textCol);
    bool clicked = hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (clicked) PlayUiClickSfx();
    return clicked;
}

bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active) {
    const ThemeDef* th = CurTheme();
    return DrawButton(r, label, active ? th->btnHover : th->btnBg, th->btnHover, th->btnText, fontSize, active);
}

// Periodic diagonal 16-bit pixel glint sweeping across golden/portrait frames (GraphicsQuality == 2)
static void DrawPortraitFrameGlint(Rectangle box, float phaseOffset) {
    if (GraphicsQuality < 2) return;
    float cycle = fmodf((float)GetTime() + phaseOffset, 3.4f);
    if (cycle > 0.56f) return;
    float u = cycle / 0.56f;

    int bx = (int)roundf(box.x);
    int by = (int)roundf(box.y);
    int bw = (int)roundf(box.width);
    int bh = (int)roundf(box.height);
    int sweepMin = bx + by - 16;
    int sweepMax = bx + bw + by + bh + 16;
    int diag = sweepMin + (int)((float)(sweepMax - sweepMin) * u);

    for (int gy = by; gy < by + bh; gy += 4) {
        for (int dxBand = -4; dxBand <= 4; dxBand += 4) {
            int gx = (((diag - gy + dxBand) / 4) * 4);
            if (gx >= bx && gx + 4 <= bx + bw && gy >= by && gy + 4 <= by + bh) {
                bool onEdge = (gx < bx + 8 || gx + 8 > bx + bw || gy < by + 8 || gy + 8 > by + bh);
                unsigned char a = (dxBand == 0) ? (onEdge ? 165 : 44) : (onEdge ? 95 : 22);
                Color glintCol = (dxBand == 0 && onEdge) ? (Color){ 255, 255, 255, a } : (Color){ 254, 240, 138, a };
                DrawRectangle(gx, gy, 4, 4, glintCol);
            }
        }
    }
}

// ============================================================================
// 12 Zodiac Animals in 16-Bit Pixel Art (Theme #0) + Random Mix Avatar Cache
// Portraits ONLY (Zero character name captions)
// ============================================================================
struct ZodiacSpriteDef {
    Color c1; // Primary body/fur/scales
    Color c2; // Secondary ear/mane/horn/marking
    Color c3; // Snout/inner-ear/comb/flame/accent
    Color c4; // Highlight/ivory/white fur/blush
    const char* rows[16];
};

static const ZodiacSpriteDef ZODIAC_SPRITES[12] = {
    // 0: Rat (Ty) - Round ears, slate-blue fur, pink inner ears & nose, white whiskers
    { {100,116,139,255}, {71,85,105,255}, {244,114,182,255}, {241,245,249,255}, {
        "..####....####..",
        ".#1111#..#1111#.",
        "#133311##113331#",
        "#13331111113331#",
        ".#131111111131#.",
        "..#1111111111#..",
        "..#1114114111#..",
        "..#11WE11WE11#..",
        ".4411EE11EE1144.",
        "..#1114NN4111#..",
        ".44114433441144.",
        "..#1114444111#..",
        "...#11144111#...",
        "....##1111##....",
        "......####......",
        "................"
    }},
    // 1: Ox (Suu) - Curved golden-ivory horns, cocoa head, tan muzzle, bright gold nose ring
    { {92,64,51,255}, {217,168,78,255}, {214,178,142,255}, {250,204,21,255}, {
        ".44..........44.",
        "4224........4224",
        "4224..####..4224",
        ".222##1111##222.",
        "..##11111111##..",
        ".#221114411122#.",
        "..#1111441111#..",
        "..#11WE11WE11#..",
        "..#11EE11EE11#..",
        "..#1333333331#..",
        ".#133#3333#331#.",
        ".#133334433331#.",
        "..#3334..4333#..",
        "...###4444###...",
        "......####......",
        "................"
    }},
    // 2: Tiger (Dan) - Vibrant orange fur, bold black king stripes, white muzzle, pink nose
    { {249,115,22,255}, {194,65,12,255}, {244,63,94,255}, {255,251,235,255}, {
        "..###......###..",
        ".#131#....#131#.",
        ".#1111####1111#.",
        "..#11##11##11#..",
        ".#1111####1111#.",
        "#1#1111##1111#1#",
        "#11114111141111#",
        "#1#1WE1111WE1#1#",
        ".#11EE1111EE11#.",
        "#1#1444334441#1#",
        ".#144443344441#.",
        "..#444#44#444#..",
        "...#444##444#...",
        "....########....",
        "................",
        "................"
    }},
    // 3: Cat (Mao) - Pointed ears, warm cream-ginger tabby markings, pink nose & whiskers
    { {254,243,199,255}, {245,158,11,255}, {251,113,133,255}, {255,255,255,255}, {
        "..##........##..",
        ".#11#......#11#.",
        ".#131#....#131#.",
        ".#1331####1331#.",
        "..#1112112111#..",
        ".#111121121111#.",
        ".#111111111111#.",
        ".#11WE1111WE11#.",
        "4411EE1111EE1144",
        ".#114413314411#.",
        "4411114334111144",
        "..#1144##4411#..",
        "...#11444411#...",
        "....########....",
        "................",
        "................"
    }},
    // 4: Dragon (Thin) - Jade emerald scales, golden antlers, crimson flame mane & whiskers
    { {16,185,129,255}, {234,179,8,255}, {239,68,68,255}, {254,240,138,255}, {
        ".42....##....24.",
        ".242..#33#..242.",
        "..22.#1331#.22..",
        ".33#11133111#33.",
        "..3#11411411#3..",
        ".33#14W11W41#33.",
        "..#11EE11EE11#..",
        ".3#1111221111#3.",
        "..#1121111211#..",
        ".4#11#1221#11#4.",
        "44.#11122111#.44",
        "..4.#411114#.4..",
        "....#442244#....",
        ".....######.....",
        "................",
        "................"
    }},
    // 5: Snake (Ty) - Emerald cobra hood with golden diamond markings & forked red tongue
    { {22,163,74,255}, {132,204,22,255}, {239,68,68,255}, {253,224,71,255}, {
        ".....######.....",
        "...##112211##...",
        "..#1124114211#..",
        ".#124111111421#.",
        "#1211WE11WE1121#",
        "#1211EE11EE1121#",
        "#14111122111141#",
        ".#1211#11#1121#.",
        "..#1211111121#..",
        "...##113311##...",
        "....#123321#....",
        "...#11233211#...",
        "..#1122332211#..",
        "...####3.3###...",
        "......3...3.....",
        "................"
    }},
    // 6: Horse (Ngo) - Chestnut stallion head, dark flowing mane, white blaze, tan muzzle
    { {180,83,9,255}, {69,26,3,255}, {230,190,148,255}, {248,250,252,255}, {
        "..##....##222...",
        ".#11#..#11#222..",
        ".#131##131#222..",
        "..#11441111#22..",
        "..#11441111#222.",
        ".#1114411111#22.",
        ".#1WE4411WE1#2..",
        ".#1EE4411EE1#...",
        "..#11441111#....",
        "..#13344331#....",
        ".#3333333333#...",
        ".#33#3333#33#...",
        "..#33333333#....",
        "...########.....",
        "................",
        "................"
    }},
    // 7: Goat (Mui) - Fluffy snow wool, curled bronze horns, gentle eyes & chin beard
    { {241,245,249,255}, {161,98,7,255}, {251,146,160,255}, {255,255,255,255}, {
        ".222........222.",
        "22.22.####.22.22",
        "2...2#4444#2...2",
        ".22.#441144#.22.",
        "..##14444441##..",
        ".#311114411113#.",
        "..#11WE11WE11#..",
        "..#11EE11EE11#..",
        "..#1111111111#..",
        "..#1144334411#..",
        "...#14433441#...",
        "....#44##44#....",
        ".....##44##.....",
        "......#44#......",
        ".......##.......",
        "................"
    }},
    // 8: Monkey (Than) - Round side ears, warm brown fur, classic peach heart-shaped face
    { {146,64,14,255}, {92,40,10,255}, {253,186,116,255}, {255,237,213,255}, {
        "....########....",
        "..##11111111##..",
        ".#111331133111#.",
        "##113333333311##",
        "#31333311333313#",
        "#3333WE33WE3333#",
        "#3133EE33EE3313#",
        "##113333333311##",
        ".#11344##44311#.",
        "..#1344444431#..",
        "..#133#44#331#..",
        "...#133##331#...",
        "....########....",
        "................",
        "................",
        "................"
    }},
    // 9: Rooster (Dau) - Bright 3-peak crimson comb, snowy feathers, golden beak & red wattle
    { {248,250,252,255}, {245,158,11,255}, {225,29,72,255}, {254,240,138,255}, {
        "....33.33.33....",
        "...3333333333...",
        "....33333333....",
        "...##114411##...",
        "..#1114444111#..",
        ".#111111111111#.",
        ".#11WE1111WE11#.",
        ".#11EE1221EE11#.",
        ".#111124421111#.",
        "..#1112222111#..",
        "..#1113223111#..",
        "...#11333311#...",
        "....##1331##....",
        "......####......",
        "................",
        "................"
    }},
    // 10: Dog (Tuat) - Golden Shiba/hound, folded dark ears, cream brows & cheeks, red tongue
    { {234,152,40,255}, {120,53,15,255}, {244,63,94,255}, {254,249,232,255}, {
        ".###........###.",
        "#222##....##222#",
        "#22211####11222#",
        "#22111111111122#",
        ".#211441144112#.",
        "..#1111111111#..",
        "..#11WE11WE11#..",
        "..#11EE11EE11#..",
        "..#1444##4441#..",
        "..#444####444#..",
        "..#4444##4444#..",
        "...#44#33#44#...",
        "....##.33.##....",
        ".......33.......",
        "................",
        "................"
    }},
    // 11: Pig (Hoi) - Rosy pink chubby face, folded ears, rosy blush & 2-nostril oval snout
    { {251,182,206,255}, {236,72,153,255}, {244,114,182,255}, {252,231,243,255}, {
        ".###........###.",
        "#221##....##122#",
        "#23311####11332#",
        ".#211111111112#.",
        "..#1111111111#..",
        ".#111111111111#.",
        ".#11WE1111WE11#.",
        ".#11EE1111EE11#.",
        ".#144133331441#.",
        ".#144333333441#.",
        "..#113#33#311#..",
        "..#1133333311#..",
        "...#11333311#...",
        "....########....",
        "................",
        "................"
    }}
};

static void DrawZodiacPixelPortrait(int zodiacIdx, float cx, float cy, float radius, Color accent) {
    int idx = ((zodiacIdx % 12) + 12) % 12;
    const ZodiacSpriteDef* sp = &ZODIAC_SPRITES[idx];

    int rx = (int)roundf(cx - radius);
    int ry = (int)roundf(cy - radius);
    int rw = (int)roundf(radius * 2.0f);
    int rh = rw;

    // Festive winter-pine & gold 16-bit portrait backdrop
    DrawRectangle(rx, ry, rw, rh, (Color){ 10, 20, 32, 255 });
    DrawRectangle(rx + 4, ry + 4, rw - 8, rh - 8, (Color){ 16, 42, 38, 255 });
    DrawRectangle(rx + 8, ry + 8, rw - 16, (rh - 16) / 2, (Color){ 14, 34, 44, 255 });
    // Tiny festive pixel corner stars inside portrait backdrop
    Color starC = (Color){ 254, 240, 138, 175 };
    DrawRectangle(rx + 10, ry + 10, 4, 4, starC);
    DrawRectangle(rx + rw - 14, ry + 10, 4, 4, starC);
    DrawRectangle(rx + 10, ry + rh - 14, 4, 4, (Color){ 226, 240, 250, 150 });
    DrawRectangle(rx + rw - 14, ry + rh - 14, 4, 4, (Color){ 226, 240, 250, 150 });

    // Crisp integer pixel block scale for the 16x16 Zodiac animal sprite
    int px = (int)fmaxf(2.0f, floorf((radius * 1.65f) / 16.0f));
    int ox = (int)roundf(cx) - (16 * px) / 2;
    int oy = (int)roundf(cy) - (16 * px) / 2 + px / 2;
    Color outline = (Color){ 11, 16, 27, 255 };

    // Pass 1: Bold dark 1-pixel-block silhouette outline + hard drop shadow
    for (int r = 0; r < 16; r++) {
        for (int c = 0; c < 16; c++) {
            if (sp->rows[r][c] == '.') continue;
            DrawRectangle(ox + c * px - 2, oy + r * px - 2, px + 4, px + 4, outline);
        }
    }

    // Pass 2: Crisp 16-bit palette pixels
    for (int r = 0; r < 16; r++) {
        for (int c = 0; c < 16; c++) {
            char ch = sp->rows[r][c];
            if (ch == '.') continue;
            Color col = outline;
            if (ch == '1') col = sp->c1;
            else if (ch == '2') col = sp->c2;
            else if (ch == '3') col = sp->c3;
            else if (ch == '4') col = sp->c4;
            else if (ch == 'W') col = WHITE;
            else if (ch == 'E') col = (Color){ 15, 23, 42, 255 };
            else if (ch == 'N') col = (Color){ 244, 63, 94, 255 };
            DrawRectangle(ox + c * px, oy + r * px, px, px, col);
        }
    }

    // Crisp double pixel portrait border matching PNG portraits
    DrawRectangleLinesEx((Rectangle){ (float)rx, (float)ry, (float)rw, (float)rh }, 3.0f, accent);
    DrawRectangleLinesEx((Rectangle){ (float)(rx + 3), (float)(ry + 3), (float)(rw - 6), (float)(rh - 6) }, 1.5f, (Color){ 250, 204, 21, 165 });
}

static void DrawArchetypeFallbackAvatar(const ThemeDef* th, int id, float cx, float cy, float radius, Color accent) {
    Color bgDisc = { (unsigned char)fminf(255, th->panelBg.r + 35), (unsigned char)fminf(255, th->panelBg.g + 35), (unsigned char)fminf(255, th->panelBg.b + 35), 255 };
    DrawCircleV((Vector2){ cx, cy }, radius, bgDisc);
    DrawRing((Vector2){ cx, cy }, radius - 3.0f, radius, 0, 360, 36, accent);

    int arch = (id + th->styleId) % 8;
    float r = radius;
    Color helmCol = th->btnBg;
    Color trimCol = th->titleCol;

    if (arch == 0) {
        DrawCircleV((Vector2){ cx, cy + r * 0.14f }, r * 0.50f, (Color){ 254, 215, 170, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.55f, cy - r * 0.52f, r * 1.1f, r * 0.34f }, 0.3f, 6, helmCol);
        DrawRectangle((int)(cx - r * 0.72f), (int)(cy - r * 0.38f), (int)(r * 1.44f), (int)(r * 0.10f), trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.35f }, r * 0.10f, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    } else if (arch == 1) {
        DrawCircleV((Vector2){ cx, cy + r * 0.08f }, r * 0.60f, (Color){ 148, 163, 184, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.46f, cy - r * 0.14f, r * 0.92f, r * 0.25f }, 0.4f, 4, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.02f }, r * 0.08f, trimCol);
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.02f }, r * 0.08f, trimCol);
        DrawTriangle((Vector2){ cx, cy - r * 0.86f }, (Vector2){ cx - r * 0.24f, cy - r * 0.46f }, (Vector2){ cx + r * 0.24f, cy - r * 0.46f }, accent);
    } else if (arch == 2) {
        DrawLineEx((Vector2){ cx, cy - r * 0.54f }, (Vector2){ cx, cy - r * 0.82f }, 3.0f, trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.82f }, r * 0.10f, accent);
        DrawRectangleRounded((Rectangle){ cx - r * 0.52f, cy - r * 0.50f, r * 1.04f, r * 0.94f }, 0.25f, 6, helmCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.38f, cy - r * 0.22f, r * 0.76f, r * 0.26f }, 0.3f, 4, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx - r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 56, 232, 255, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 56, 232, 255, 255 });
    } else if (arch == 3) {
        DrawTriangle((Vector2){ cx - r * 0.54f, cy - r * 0.68f }, (Vector2){ cx - r * 0.52f, cy - r * 0.08f }, (Vector2){ cx - r * 0.08f, cy - r * 0.38f }, accent);
        DrawTriangle((Vector2){ cx + r * 0.54f, cy - r * 0.68f }, (Vector2){ cx + r * 0.08f, cy - r * 0.38f }, (Vector2){ cx + r * 0.52f, cy - r * 0.08f }, accent);
        DrawCircleV((Vector2){ cx, cy + r * 0.06f }, r * 0.54f, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.20f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.20f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawTriangle((Vector2){ cx, cy + r * 0.18f }, (Vector2){ cx - r * 0.10f, cy + r * 0.08f }, (Vector2){ cx + r * 0.10f, cy + r * 0.08f }, helmCol);
    } else if (arch == 4) {
        DrawCircleV((Vector2){ cx, cy + r * 0.18f }, r * 0.48f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx, cy - r * 0.88f }, (Vector2){ cx - r * 0.60f, cy - r * 0.08f }, (Vector2){ cx + r * 0.60f, cy - r * 0.08f }, helmCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.66f, cy - r * 0.15f, r * 1.32f, r * 0.14f }, 0.5f, 4, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx, cy - r * 0.42f }, r * 0.09f, trimCol);
    } else if (arch == 5) {
        DrawCircleV((Vector2){ cx, cy + r * 0.04f }, r * 0.56f, (Color){ 30, 41, 59, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.44f, cy - r * 0.14f, r * 0.88f, r * 0.24f }, 0.35f, 4, (Color){ 254, 215, 170, 255 });
        DrawRectangle((int)(cx - r * 0.56f), (int)(cy - r * 0.34f), (int)(r * 1.12f), (int)(r * 0.16f), accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
    } else if (arch == 6) {
        DrawCircleV((Vector2){ cx, cy + r * 0.12f }, r * 0.52f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx - r * 0.42f, cy - r * 0.64f }, (Vector2){ cx - r * 0.48f, cy - r * 0.20f }, (Vector2){ cx - r * 0.10f, cy - r * 0.20f }, trimCol);
        DrawTriangle((Vector2){ cx, cy - r * 0.74f }, (Vector2){ cx - r * 0.22f, cy - r * 0.20f }, (Vector2){ cx + r * 0.22f, cy - r * 0.20f }, trimCol);
        DrawTriangle((Vector2){ cx + r * 0.42f, cy - r * 0.64f }, (Vector2){ cx + r * 0.10f, cy - r * 0.20f }, (Vector2){ cx + r * 0.48f, cy - r * 0.20f }, trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.34f }, r * 0.08f, accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    } else {
        DrawTriangle((Vector2){ cx - r * 0.72f, cy - r * 0.62f }, (Vector2){ cx - r * 0.44f, cy - r * 0.14f }, (Vector2){ cx - r * 0.24f, cy - r * 0.42f }, trimCol);
        DrawTriangle((Vector2){ cx + r * 0.72f, cy - r * 0.62f }, (Vector2){ cx + r * 0.24f, cy - r * 0.42f }, (Vector2){ cx + r * 0.44f, cy - r * 0.14f }, trimCol);
        DrawCircleV((Vector2){ cx, cy + r * 0.08f }, r * 0.52f, helmCol);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.02f }, r * 0.09f, trimCol);
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.02f }, r * 0.09f, trimCol);
    }
}

void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent) {
    if (RandomMixMode && ThemeCount > 0) {
        int total = GetTotalGlobalCharCount();
        int normGlobal = ((avatarId % total) + total) % total;
        int tIdx = 0, cSlot = 0;
        ResolveGlobalChar(normGlobal, &tIdx, &cSlot);
        const ThemeDef* cTh = &Themes[tIdx];

        // Check 2-slot LRU VRAM cache for on-demand PNG portrait loading
        int hitSlot = -1;
        for (int s = 0; s < 2; s++) {
            if (CachedMixGlobalIdx[s] == normGlobal) { hitSlot = s; break; }
        }
        if (hitSlot < 0) {
            hitSlot = (MixSlotStamp[0] <= MixSlotStamp[1]) ? 0 : 1;
            if (HasTexMixAvatar[hitSlot]) {
                UnloadTexture(TexMixAvatar[hitSlot]);
                HasTexMixAvatar[hitSlot] = false;
            }
            CachedMixGlobalIdx[hitSlot] = normGlobal;
            if (DirectoryExists(cTh->folder)) {
                char s1[16], s2[16];
                sprintf(s1, "char%d", cSlot + 1);
                sprintf(s2, "av%d", cSlot);
                HasTexMixAvatar[hitSlot] = TryLoadTexFromDir(cTh->folder, s1, &TexMixAvatar[hitSlot], NULL) ||
                                           TryLoadTexFromDir(cTh->folder, s2, &TexMixAvatar[hitSlot], NULL);
            }
        }
        MixSlotStamp[hitSlot] = ++MixStampCounter;

        if (HasTexMixAvatar[hitSlot]) {
            Rectangle src = { 0, 0, (float)TexMixAvatar[hitSlot].width, (float)TexMixAvatar[hitSlot].height };
            Rectangle dst = { cx - radius, cy - radius, radius * 2.0f, radius * 2.0f };
            DrawTexturePro(TexMixAvatar[hitSlot], src, dst, (Vector2){0,0}, 0.0f, WHITE);
            DrawRectangleLinesEx(dst, 2.0f, accent);
            return;
        }
        if (cTh->styleId == 99) {
            DrawZodiacPixelPortrait(cSlot, cx, cy, radius, accent);
            return;
        }
        DrawArchetypeFallbackAvatar(cTh, cSlot, cx, cy, radius, accent);
        return;
    }

    int cnt = GetThemeCharCount();
    int id = ((avatarId % cnt) + cnt) % cnt;
    int selIdx = (SelectedThemeIndex >= 0 && SelectedThemeIndex < ThemeCount) ? SelectedThemeIndex : 0;
    const ThemeDef* selTh = (ThemeCount > 0) ? &Themes[selIdx] : &BUILTIN_THEMES[0];

    if (HasTexChar[id]) {
        Rectangle src = { 0, 0, (float)TexChars[id].width, (float)TexChars[id].height };
        Rectangle dst = { cx - radius, cy - radius, radius * 2.0f, radius * 2.0f };
        DrawTexturePro(TexChars[id], src, dst, (Vector2){0,0}, 0.0f, WHITE);
        DrawRectangleLinesEx(dst, 2.0f, accent);
        return;
    }

    if (selTh->styleId == 99) {
        DrawZodiacPixelPortrait(id, cx, cy, radius, accent);
        return;
    }

    DrawArchetypeFallbackAvatar(selTh, id, cx, cy, radius, accent);
}

const char* GetBotFormName(int botMode) {
    if (botMode == 1) return Tr("Frieza (Dễ)", "Frieza (Easy)");
    if (botMode == 3) return Tr("Black Frieza (Khó)", "Black Frieza (Hard)");
    return Tr("Golden Frieza (TB)", "Golden Frieza (Med)");
}

void DrawBotAvatar(int botMode, float cx, float cy, float radius, Color accent) {
    int idx = (botMode >= 1 && botMode <= 3) ? (botMode - 1) : 1;
    if (HasTexBotForm[idx]) {
        Rectangle src = { 0, 0, (float)TexBotForms[idx].width, (float)TexBotForms[idx].height };
        Rectangle dst = { cx - radius, cy - radius, radius * 2.0f, radius * 2.0f };
        DrawTexturePro(TexBotForms[idx], src, dst, (Vector2){0,0}, 0.0f, WHITE);
        DrawRectangleLinesEx(dst, 2.5f, accent);
        return;
    }

    float r = radius;
    Color bodyCol = (idx == 0) ? (Color){ 30, 82, 74, 255 } : ((idx == 1) ? (Color){ 78, 56, 26, 255 } : (Color){ 92, 20, 28, 255 });
    Color glowCol = (idx == 0) ? (Color){ 52, 211, 153, 255 } : ((idx == 1) ? (Color){ 251, 191, 36, 255 } : (Color){ 248, 113, 113, 255 });
    Color frameBg = (Color){ 16, 20, 32, 255 };

    Rectangle frame = { cx - r, cy - r, r * 2.0f, r * 2.0f };
    DrawRectangleRounded(frame, 0.12f, 6, frameBg);
    DrawRectangleRoundedLinesEx(frame, 0.12f, 6, 3.0f, glowCol);

    if (idx == 0) { // Form 1: Easy Rookie Bot
        DrawLineEx((Vector2){ cx, cy - r * 0.45f }, (Vector2){ cx, cy - r * 0.78f }, 3.0f, glowCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.78f }, r * 0.10f, glowCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.54f, cy - r * 0.45f, r * 1.08f, r * 0.90f }, 0.28f, 6, bodyCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.40f, cy - r * 0.22f, r * 0.80f, r * 0.30f }, 0.3f, 4, (Color){ 10, 16, 26, 255 });
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.07f }, r * 0.09f, glowCol);
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.07f }, r * 0.09f, glowCol);
        DrawLineEx((Vector2){ cx - r * 0.22f, cy + r * 0.24f }, (Vector2){ cx + r * 0.22f, cy + r * 0.24f }, 3.0f, WHITE);
    } else if (idx == 1) { // Form 2: Medium Tactical Bot
        DrawLineEx((Vector2){ cx - r * 0.34f, cy - r * 0.48f }, (Vector2){ cx - r * 0.46f, cy - r * 0.80f }, 3.0f, glowCol);
        DrawLineEx((Vector2){ cx + r * 0.34f, cy - r * 0.48f }, (Vector2){ cx + r * 0.46f, cy - r * 0.80f }, 3.0f, glowCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.56f, cy - r * 0.48f, r * 1.12f, r * 0.96f }, 0.20f, 6, bodyCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.44f, cy - r * 0.20f, r * 0.88f, r * 0.24f }, 0.2f, 4, (Color){ 10, 16, 26, 255 });
        DrawRectangle((int)(cx - r * 0.34f), (int)(cy - r * 0.12f), (int)(r * 0.68f), (int)(r * 0.09f), glowCol);
        DrawRectangle((int)(cx - r * 0.28f), (int)(cy + r * 0.20f), (int)(r * 0.56f), (int)(r * 0.12f), (Color){ 15, 23, 42, 255 });
    } else { // Form 3: Hard Overlord Boss Bot
        DrawTriangle((Vector2){ cx - r * 0.72f, cy - r * 0.74f }, (Vector2){ cx - r * 0.52f, cy - r * 0.20f }, (Vector2){ cx - r * 0.24f, cy - r * 0.46f }, glowCol);
        DrawTriangle((Vector2){ cx + r * 0.72f, cy - r * 0.74f }, (Vector2){ cx + r * 0.24f, cy - r * 0.46f }, (Vector2){ cx + r * 0.52f, cy - r * 0.20f }, glowCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.58f, cy - r * 0.46f, r * 1.16f, r * 0.98f }, 0.16f, 6, bodyCol);
        DrawRectangleRoundedLinesEx((Rectangle){ cx - r * 0.58f, cy - r * 0.46f, r * 1.16f, r * 0.98f }, 0.16f, 6, 2.0f, glowCol);
        DrawTriangle((Vector2){ cx - r * 0.36f, cy - r * 0.16f }, (Vector2){ cx - r * 0.08f, cy - r * 0.02f }, (Vector2){ cx - r * 0.32f, cy + r * 0.04f }, glowCol);
        DrawTriangle((Vector2){ cx + r * 0.36f, cy - r * 0.16f }, (Vector2){ cx + r * 0.32f, cy + r * 0.04f }, (Vector2){ cx + r * 0.08f, cy - r * 0.02f }, glowCol);
        DrawRectangle((int)(cx - r * 0.30f), (int)(cy + r * 0.24f), (int)(r * 0.60f), (int)(r * 0.10f), glowCol);
    }
}

// ============================================================================
// Victory Sequence Configuration (Easy-to-tweak Game Feel Constants)
// ============================================================================
static const float HIT_STOP_MS         = 90.0f;    // Freeze frame duration on 5th piece
static const float IMPACT_FLASH_MS     = 28.0f;    // 1-2 frame white impact flash (~2 frames @ 60fps)
static const float SHAKE_DURATION_MS   = 280.0f;   // Screen shake duration after hit-stop
static const float SHAKE_INTENSITY     = 8.0f;     // Starting shake offset (+/- px), decays exponentially
static const float SLASH_START_MS      = 125.0f;   // Delay before pixel energy slash begins sweeping
static const float SLASH_SWEEP_MS      = 250.0f;   // Duration of slash sweep from 1st to 5th winning cell
static const float DOMINO_START_MS     = 160.0f;   // Start time for 1st winning cell domino pulse
static const float DOMINO_STAGGER_MS   = 75.0f;    // Stagger delay between consecutive winning cells
static const float DOMINO_PULSE_MS     = 230.0f;   // Duration of each cell's 1.0 -> 1.2 -> 1.0 pulse
static const float MODAL_DELAY_MS      = 1400.0f;  // Total sequence duration before modal opens
static const float DRAW_MODAL_DELAY_MS = 320.0f;   // Short clean pause before Draw modal opens
static const float MODAL_POPIN_MS      = 300.0f;   // Modal entrance scale overshoot (0.8 -> 1.05 -> 1.0)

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
    int winner;            // -1: P1, 1: P2/Bot, 0: Draw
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
    int pressedModalBtn;   // 0: none, 1: primary button, 2: secondary button
};

static VictorySeqState VictorySeq = {0};
static PixelParticle VictoryParticles[MAX_VICTORY_PARTICLES] = {{0}};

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
            { 244, 63, 94, 255 },   // Crimson
            { 192, 38, 211, 255 },  // Boss Purple
            { 250, 204, 21, 255 },  // Golden Frieza spark
            { 251, 113, 133, 255 }, // Hot rose
            { 248, 250, 252, 255 }  // Crisp white flash
        };
        return bossPal[((idx % 5) + 5) % 5];
    }
    const ThemeDef* th = CurTheme();
    Color pal[5] = {
        th->titleCol,
        th->borderCol,
        th->xCol,
        th->oCol,
        (Color){ 255, 252, 235, 255 }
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
    // Modal bounds roughly x: 348..932, y: 158..626 -> spawn around edges so particles frame the modal!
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
        // Rising pixel embers around modal sides & bottom
        if (edge == 0) { px = 270.0f + VSeqRand01() * 95.0f; py = 540.0f + VSeqRand01() * 130.0f; }
        else if (edge == 1) { px = 915.0f + VSeqRand01() * 95.0f; py = 540.0f + VSeqRand01() * 130.0f; }
        else { px = 310.0f + VSeqRand01() * 660.0f; py = 620.0f + VSeqRand01() * 60.0f; }
        vx = (VSeqRand01() - 0.5f) * 34.0f;
        vy = -(55.0f + VSeqRand01() * 85.0f);
        grav = -18.0f;
        flutter = 24.0f;
    } else {
        // Celebratory pixel confetti / petals / theme sparks drifting around the modal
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

// Piece placement pop & High-tier shockwave/dust state
static int PlacedFxR = -1;
static int PlacedFxC = -1;
static bool PlacedFxIsX = true;
static float PlacedFxElapsedMs = 9999.0f;

void NotifyPiecePlaced(int r, int c, bool isX) {
    PlacedFxR = r;
    PlacedFxC = c;
    PlacedFxIsX = isX;
    PlacedFxElapsedMs = 0.0f;
}

void ResetVictorySequence() {
    if (HasVictorySfx) {
        StopSound(SfxImpactSlash);
        StopSound(SfxVictoryFanfare);
        StopSound(SfxDefeatFanfare);
    }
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

    // 1. Hit-stop release -> Impact/Slash SFX + Exponentially decaying Screen Shake
    if (VictorySeq.hasLine && ms >= HIT_STOP_MS) {
        if (!VictorySeq.impactSfxPlayed) {
            VictorySeq.impactSfxPlayed = true;
            PlaySfxScaled(SfxImpactSlash, 0.78f);
        }

        float shakeElapsed = ms - HIT_STOP_MS;
        if (shakeElapsed < SHAKE_DURATION_MS) {
            float u = shakeElapsed / SHAKE_DURATION_MS;
            float amp = SHAKE_INTENSITY * expf(-4.2f * u);
            float sx = (VSeqRand01() * 2.0f - 1.0f) * amp;
            float sy = (VSeqRand01() * 2.0f - 1.0f) * amp;
            // Ensure initial impact frame always feels punchy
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

    // 2. Trailing pixel sparks during the energy slash sweep (scaled by GraphicsQuality)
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

    // 3. Staggered domino pixel bursts on each of the 5 winning cells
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

    // 4. Modal reveal + Fanfare SFX + Continuous Modal Theme Particles
    if (ms >= VictorySeq.modalDelayMs) {
        if (!VictorySeq.fanfareSfxPlayed) {
            VictorySeq.fanfareSfxPlayed = true;
            if (VictorySeq.winner != 0) {
                PlaySfxScaled(IsPvEDefeat() ? SfxDefeatFanfare : SfxVictoryFanfare, 0.74f);
            }
            int initBurst = (GraphicsQuality <= 0) ? 4 : ((GraphicsQuality == 1) ? 14 : 28);
            for (int i = 0; i < initBurst; i++) SpawnModalAmbientParticle(true);
        }
        VictorySeq.modalParticleAccum += dt * (24.0f * pScale);
        while (VictorySeq.modalParticleAccum >= 1.0f) {
            VictorySeq.modalParticleAccum -= 1.0f;
            SpawnModalAmbientParticle(false);
        }
    }

    // 5. Update particle physics (board particles frozen during hit-stop)
    bool updateBoardParticles = (!VictorySeq.hasLine || ms >= HIT_STOP_MS);
    for (int i = 0; i < MAX_VICTORY_PARTICLES; i++) {
        PixelParticle* p = &VictoryParticles[i];
        if (!p->active) continue;
        if (!p->modalLayer && !updateBoardParticles) continue;

        p->life -= dt;
        if (p->life <= 0.0f) { p->active = false; continue; }
        p->vy += p->gravity * dt;
        p->flutterPhase += dt * 5.2f;
        float fx = (p->flutterAmp > 0.0f) ? (sinf(p->flutterPhase) * p->flutterAmp) : 0.0f;
        p->x += (p->vx + fx) * dt;
        p->y += p->vy * dt;
        if (!p->modalLayer) {
            p->vx *= (1.0f - 2.4f * dt);
        }
    }
}

bool IsVictoryModalVisible() {
    return VictorySeq.active && (VictorySeq.elapsedMs >= VictorySeq.modalDelayMs);
}

Vector2 GetVictoryShakeOffset() {
    if (GraphicsQuality <= 0) return (Vector2){ 0.0f, 0.0f };
    return VictorySeq.active ? VictorySeq.shakeOffset : (Vector2){ 0.0f, 0.0f };
}

// High-tier subtle 4-corner pixel vignette framing gameplay
void DrawHighTierGameplayVignette() {
    if (GraphicsQuality < 2) return;
    static const int steps = 6;
    for (int s = 0; s < steps; s++) {
        int band = (steps - s) * 14;
        unsigned char a = 10;
        // Top & bottom thin vignette bands near outer corners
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

// High-tier pulsing crimson pixel border during last 5s countdown urgency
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
        // Quantized 3-step alpha fade for crisp 16-bit pixel look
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

// Crisp quantized 16-bit pixel energy slash sweeping along winning 5-in-a-row
static void DrawPixelEnergySlash(float x1, float y1, float x2, float y2, float progress, float pulseSec, bool bossStyle) {
    const ThemeDef* th = CurTheme();
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float ux = dx / len;
    float uy = dy / len;

    // Slight overhang past the 1st and 5th pieces for dramatic anime slash feel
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

    // Rhythmic 2-state pixel shimmer once beam is fully extended
    bool shimmerHigh = (progress < 1.0f) || (((int)(pulseSec * 10.0f) & 1) == 0);
    int stepPx = 4;
    int steps = (int)(curLen / (float)stepPx) + 1;

    // Layer 1: Outer stepped pixel aura (12x12 snapped blocks)
    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        DrawRectangle(gx - 6, gy - 6, 12, 12, outerCol);
    }
    // Layer 2: Mid vivid theme beam (8x8 snapped blocks)
    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        DrawRectangle(gx - 4, gy - 4, 8, 8, midCol);
    }
    // Layer 3: Crisp white energy core (4x4 snapped blocks)
    for (int s = 0; s <= steps; s++) {
        float d = fminf((float)(s * stepPx), curLen);
        int gx = (((int)roundf(sx1 + ux * d)) / 4) * 4;
        int gy = (((int)roundf(sy1 + uy * d)) / 4) * 4;
        if (shimmerHigh || (s % 2 == 0)) {
            DrawRectangle(gx - 2, gy - 2, 4, 4, coreCol);
        }
    }

    // Leading anime slash flare cross while sweeping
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
// Centered Board Rendering (Themed Board + Themed X & O Pieces + Win Finisher)
// ============================================================================
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]) {
    const ThemeDef* th = CurTheme();
    const ThemeDef* pth = CurPieceTheme();
    bool isXmasPieces = (pth->styleId == 99);
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };

    // Board Opacity (80% / 90% / 100%) applied ONLY to board background fill; grid & pieces stay 100%!
    float boardAlpha = (BoardOpacityMode == 0) ? 0.80f : ((BoardOpacityMode == 1) ? 0.90f : 1.00f);
    if (GraphicsQuality > 0 && boardAlpha >= 0.99f) {
        DrawRectangleRounded((Rectangle){ boardBg.x + 3, boardBg.y + 4, boardBg.width, boardBg.height }, 0.02f, 8, (Color){ 0, 0, 0, 90 });
    }
    DrawRectangleRounded(boardBg, 0.02f, 8, Fade(th->boardBg, boardAlpha));
    DrawRectangleRoundedLinesEx(boardBg, 0.02f, 8, 2.5f, th->borderCol);

    // Optional crisp pixel board coordinates (A-O along top, 1-15 along left)
    if (ShowBoardCoords) {
        Color coordCol = th->titleCol;
        Color coordSh  = (Color){ 6, 10, 20, 230 };
        for (int j = 0; j < BOARD_SIZE; j++) {
            char colLbl[4] = { (char)('A' + j), '\0', 0, 0 };
            float tw = MeasureTextU(colLbl, 13.0f);
            float lx = roundf((float)(BOARD_ORIGIN_X + j * CELL_SIZE) + (CELL_SIZE - tw) * 0.5f);
            float ly = (float)(BOARD_ORIGIN_Y - 27);
            DrawTextU(colLbl, lx + 1.0f, ly + 1.0f, 13.0f, coordSh);
            DrawTextU(colLbl, lx, ly, 13.0f, coordCol);
        }
        for (int i = 0; i < BOARD_SIZE; i++) {
            char rowLbl[8];
            sprintf(rowLbl, "%d", i + 1);
            float tw = MeasureTextU(rowLbl, 13.0f);
            float lx = roundf((float)(BOARD_ORIGIN_X - 15) - tw);
            float ly = roundf((float)(BOARD_ORIGIN_Y + i * CELL_SIZE) + (CELL_SIZE - 13.0f) * 0.5f);
            DrawTextU(rowLbl, lx + 1.0f, ly + 1.0f, 13.0f, coordSh);
            DrawTextU(rowLbl, lx, ly, 13.0f, coordCol);
        }
    }

    // Advance placement pop/shockwave timer
    if (PlacedFxElapsedMs < 1000.0f) {
        float dt = GetFrameTime();
        if (dt > 0.0f && dt < 0.1f) PlacedFxElapsedMs += dt * 1000.0f;
    }

    bool seqWinActive = (VictorySeq.active && VictorySeq.hasLine);
    bool pastHitStop = seqWinActive && (VictorySeq.elapsedMs >= HIT_STOP_MS);
    bool inImpactFlash = seqWinActive && (VictorySeq.elapsedMs <= IMPACT_FLASH_MS);
    bool bossStyle = IsPvEDefeat();

    // Cells & highlights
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

    // Grid lines (always 100% crisp opacity)
    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, th->gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, th->gridCol);
    }

    // Medium/High: Translucent Ghost Piece (~35% alpha) on hovered empty cell during human turns
    if (!seqWinActive && GraphicsQuality >= 1 && hoverR >= 0 && hoverR < BOARD_SIZE &&
        hoverC >= 0 && hoverC < BOARD_SIZE && _A[hoverR][hoverC].c == 0 && !(GameMode == 2 && !_TURN)) {
        float gcx = BOARD_ORIGIN_X + hoverC * CELL_SIZE + CELL_SIZE * 0.5f;
        float gcy = BOARD_ORIGIN_Y + hoverR * CELL_SIZE + CELL_SIZE * 0.5f;
        bool ghostIsX = _TURN;
        float ghostSz = isXmasPieces ? (CELL_SIZE * 0.40f)
                      : (((ghostIsX && HasTexX) || (!ghostIsX && HasTexO)) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));
        DrawPieceIconTint(ghostIsX, gcx, gcy, ghostSz, true, (Color){ 255, 255, 255, 90 });
    }

    // Subtle board darkening over non-winning cells after hit-stop so the 5-in-a-row pops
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

    // Pass 1: Non-winning pieces (with Medium/High Piece Pop on newly placed piece!)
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
                          : (((isXPiece && HasTexX) || (!isXPiece && HasTexO)) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));

            // Medium & High: snappy Piece Pop (1.28 -> 1.0 over 120ms) on newly placed cell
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

    // High-tier only: crisp expanding 16-bit pixel shockwave outline + 6 pixel dust sparks on placement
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

        // 6 deterministic crisp square pixel dust sparks radially bursting outward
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

    // Pass 2: Winning 5-in-a-row energy slash & staggered domino pieces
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
                         : (((isXPiece && HasTexX) || (!isXPiece && HasTexO)) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f));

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

// ============================================================================
// Left / Right Framed Player Portrait Card with Individual Stats
// ============================================================================
void DrawPlayerSideCard(Rectangle r, const char* name, int avatarId, int score, int losses, int steps, int streak, int targetStreak, int totalRounds, bool isX, bool isActiveTurn) {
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
    Rectangle plaque = { r.x + 28, r.y - 18, r.width - 56, 38 };
    DrawRectangleRounded(plaque, 0.2f, 6, th->btnBg);
    DrawRectangleRoundedLinesEx(plaque, 0.2f, 6, 2.0f, th->borderCol);
    DrawTextCentered(name, plaque, 18, th->btnText);

    // Avatar Portrait Box (Bot untouched; human supports 12 Zodiacs + 75 Anime + Random Mix!)
    Rectangle avBox = { r.x + 24, r.y + 34, r.width - 48, 178 };
    DrawRectangleRounded(avBox, 0.06f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(avBox, 0.06f, 6, 2.0f, th->borderCol);
    if (!isX && GameMode == 2) {
        int bIdx = (BotMode >= 1 && BotMode <= 3) ? (BotMode - 1) : 1;
        float avRadius = HasTexBotForm[bIdx] ? 82.0f : 68.0f;
        DrawBotAvatar(BotMode, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, avRadius, accent);
    } else {
        DrawAvatar(avatarId, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, 82.0f, accent);
    }
    // High-tier periodic diagonal pixel glint across portrait frame
    DrawPortraitFrameGlint(avBox, isX ? 0.0f : 1.7f);

    // Piece icon + Turn badge (shows custom in-match piece emblem or Christmas pixel X/O!)
    bool hasCustomOrXmas = (pth->styleId == 99) || ((isX && HasTexX) || (!isX && HasTexO));
    float badgeSz = hasCustomOrXmas ? 13.0f : 10.0f;
    DrawPieceIcon(isX, r.x + 48, r.y + 232, badgeSz, true);
    const char* turnLbl = isActiveTurn ? Tr("ĐẾN LƯỢT", "YOUR TURN") : Tr("CHỜ LƯỢT", "WAITING");
    DrawTextFit(turnLbl, r.x + 72, r.y + 224, r.width - 88, 16, isActiveTurn ? th->titleCol : (Color){ 203, 213, 225, 220 });

    // Individual Player Stats Box
    Rectangle statBox = { r.x + 18, r.y + 256, r.width - 36, r.height - 274 };
    DrawRectangleRounded(statBox, 0.08f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(statBox, 0.08f, 6, 1.5f, Fade(th->borderCol, 0.75f));

    float sy = statBox.y + 14;
    float sx = statBox.x + 14;
    float maxStatW = statBox.width - 28;
    float lineGap = 30;

    char line1[64], line2[64], line3[64], line4[64], line5[64];
    sprintf(line1, "%s: %d", Tr("ĐIỂM", "SCORE"), score);
    sprintf(line2, "%s: %d / %s: %d", Tr("THẮNG", "W"), score, Tr("THUA", "L"), losses);
    float winPct = (totalRounds > 0) ? (100.0f * score / totalRounds) : 0.0f;
    sprintf(line3, "%s: %.0f%%", Tr("TỈ LỆ", "WIN%"), winPct);
    sprintf(line4, "%s: %d", Tr("BƯỚC ĐI", "STEPS"), steps);
    if (targetStreak > 0) sprintf(line5, "%s: %d/%d", Tr("CHUỖI", "STREAK"), streak, targetStreak);
    else sprintf(line5, "%s: %d", Tr("CHUỖI", "STREAK"), streak);

    DrawTextFit(line1, sx, sy, maxStatW, 16, th->titleCol);
    DrawTextFit(line2, sx, sy + lineGap, maxStatW, 15, (Color){ 241, 245, 249, 255 });
    DrawTextFit(line3, sx, sy + lineGap * 2, maxStatW, 15, (Color){ 134, 239, 172, 255 });
    DrawTextFit(line4, sx, sy + lineGap * 3, maxStatW, 15, (Color){ 203, 213, 225, 255 });
    DrawTextFit(line5, sx, sy + lineGap * 4, maxStatW, 15, (Color){ 253, 186, 116, 255 });
}

// ============================================================================
// Part 2: 16-Bit Retro Anime Pixel-Art Victory / Defeat Modal Helpers
// Strict hard-edged integer pixel geometry (no soft shadows or blurry gradients)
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

// Crisp 7x7 16-bit pixel star sprite (replaces missing Unicode U+2605 glyph)
static void DrawPixelStar(int cx, int cy, int px, Color fill, Color highlight, Color outline) {
    static const unsigned char starMap[7][7] = {
        {0,0,0,1,0,0,0},
        {0,0,1,2,1,0,0},
        {1,1,2,2,1,1,1},
        {0,1,2,1,1,1,0},
        {0,0,1,1,1,0,0},
        {0,1,1,0,1,1,0},
        {1,1,0,0,0,1,1}
    };
    int ox = cx - (7 * px) / 2;
    int oy = cy - (7 * px) / 2;
    // Hard 1-pixel outline pass
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (starMap[r][c] == 0) continue;
            DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
        }
    }
    // Star fill & crisp highlight pass
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (starMap[r][c] == 0) continue;
            DrawRectangle(ox + c * px, oy + r * px, px, px, (starMap[r][c] == 2) ? highlight : fill);
        }
    }
}

// Crisp 7x7 16-bit boss diamond/crest sprite for PvE Defeat ribbon
static void DrawPixelBossCrest(int cx, int cy, int px, Color fill, Color highlight, Color outline) {
    static const unsigned char crestMap[7][7] = {
        {0,0,0,1,0,0,0},
        {0,0,1,2,1,0,0},
        {0,1,2,2,1,1,0},
        {1,2,1,2,1,1,1},
        {0,1,1,1,1,1,0},
        {0,0,1,1,1,0,0},
        {0,0,0,1,0,0,0}
    };
    int ox = cx - (7 * px) / 2;
    int oy = cy - (7 * px) / 2;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (crestMap[r][c] == 0) continue;
            DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
        }
    }
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (crestMap[r][c] == 0) continue;
            DrawRectangle(ox + c * px, oy + r * px, px, px, (crestMap[r][c] == 2) ? highlight : fill);
        }
    }
}

// Fill a chamfered (45-degree stepped pixel corner) rectangle
static void DrawChamferFill(int x, int y, int w, int h, int cut, Color col) {
    if (w <= cut * 2 || h <= cut * 2) return;
    DrawRectangle(x + cut, y, w - cut * 2, h, col);
    DrawRectangle(x, y + cut, w, h - cut * 2, col);
}

// Double-layered 16-bit chamfered pixel frame (bright gold outer highlight + dark bronze inner bevel)
static void DrawPixelChamferFrame(int x, int y, int w, int h, int p,
                                  Color outline, Color outerLight, Color outerMid,
                                  Color innerDark, Color innerWarm,
                                  Color panelOuter, Color panelInner, Color rivetCol,
                                  bool drawShadow) {
    if (drawShadow) {
        DrawChamferFill(x + p * 2, y + p * 2, w, h, p * 2, (Color){ 4, 6, 14, 215 });
    }

    // 1. Crisp outer dark outline (chamfered)
    DrawChamferFill(x, y, w, h, p * 2, outline);

    // 2. Outer metallic layer (gold highlight top/left, rich gold right/bottom)
    DrawChamferFill(x + p, y + p, w - p * 2, h - p * 2, p * 2, outerMid);
    // Top & left bright highlight bars
    DrawRectangle(x + p * 3, y + p, w - p * 6, p, outerLight);
    DrawRectangle(x + p, y + p * 3, p, h - p * 6, outerLight);
    // Bright top-left chamfer step
    DrawRectangle(x + p * 2, y + p * 2, p, p, outerLight);

    // 3. Inner dark bronze bevel layer
    DrawChamferFill(x + p * 2, y + p * 2, w - p * 4, h - p * 4, p, innerDark);
    // Bottom & right inner warm bronze reflection
    DrawRectangle(x + p * 3, y + h - p * 3, w - p * 6, p, innerWarm);
    DrawRectangle(x + w - p * 3, y + p * 3, p, h - p * 6, innerWarm);

    // 4. Deep midnight-navy exterior rim + crisp inner content plate
    DrawRectangle(x + p * 3, y + p * 3, w - p * 6, h - p * 6, panelOuter);
    DrawRectangle(x + p * 4, y + p * 4, w - p * 8, h - p * 8, panelInner);

    // Subtle crisp inner pixel hairline separating outer rim & inner plate
    DrawRectangle(x + p * 4, y + p * 4, w - p * 8, 2, (Color){ 255, 255, 255, 22 });
    DrawRectangle(x + p * 4, y + h - p * 4 - 2, w - p * 8, 2, (Color){ 0, 0, 0, 80 });

    // 5. Four 16-bit corner rivets inside chamfer notches
    DrawRectangle(x + p * 3, y + p * 3, p, p, rivetCol);
    DrawRectangle(x + w - p * 4, y + p * 3, p, p, rivetCol);
    DrawRectangle(x + p * 3, y + h - p * 4, p, p, rivetCol);
    DrawRectangle(x + w - p * 4, y + h - p * 4, p, p, rivetCol);
}

// Protruding 16-bit top pixel ribbon banner with notched swallowtail ends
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

    // Left swallowtail wing (stepped V-notch built from crisp horizontal pixel strips)
    int lx = rx - tailW + 8;
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = (tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1);
        notch = (notch / p) * p;
        DrawRectangle(lx + notch - p, tailY + row - p, tailW - notch + p, p + p * 2, outline);
    }
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = (tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1);
        notch = (notch / p) * p;
        Color stripCol = (row < p) ? borderCol : ((row >= tailH - p) ? ribDark : ribDark);
        if (row >= p && row < tailH - p) stripCol = (Color){ (unsigned char)((ribMain.r * 3) / 4), (unsigned char)((ribMain.g * 3) / 4), (unsigned char)((ribMain.b * 3) / 4), 255 };
        DrawRectangle(lx + notch, tailY + row, tailW - notch, p, stripCol);
    }
    // Folded underside triangle shadow (left)
    DrawRectangle(rx, y + h, 14, 6, outline);
    DrawRectangle(rx + 4, y + h, 10, 4, foldShadow);

    // Right swallowtail wing
    int rtx = rx + w - 8;
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = (tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1);
        notch = (notch / p) * p;
        DrawRectangle(rtx, tailY + row - p, tailW - notch + p, p + p * 2, outline);
    }
    for (int row = 0; row < tailH; row += p) {
        int distFromMid = abs((row + p / 2) - tailH / 2);
        int notch = (tailH / 2 - distFromMid) * 14 / (tailH / 2 + 1);
        notch = (notch / p) * p;
        Color stripCol = (row < p) ? borderCol : ((row >= tailH - p) ? ribDark : ribDark);
        if (row >= p && row < tailH - p) stripCol = (Color){ (unsigned char)((ribMain.r * 3) / 4), (unsigned char)((ribMain.g * 3) / 4), (unsigned char)((ribMain.b * 3) / 4), 255 };
        DrawRectangle(rtx, tailY + row, tailW - notch, p, stripCol);
    }
    // Folded underside triangle shadow (right)
    DrawRectangle(rx + w - 14, y + h, 14, 6, outline);
    DrawRectangle(rx + w - 14, y + h, 10, 4, foldShadow);

    // Hard pixel drop shadow under center banner
    DrawRectangle(rx + p, y + p, w, h, (Color){ 4, 6, 14, 190 });

    // Main center banner box (stepped pixel bevel)
    DrawChamferFill(rx - p, y - p, w + p * 2, h + p * 2, p, outline);
    DrawChamferFill(rx, y, w, h, p, borderCol);
    DrawRectangle(rx + p, y + p, w - p * 2, h - p * 2, ribMain);
    // Crisp top shine & bottom shadow bevel inside ribbon
    DrawRectangle(rx + p, y + p, w - p * 2, p, ribLight);
    DrawRectangle(rx + p, y + h - p * 2, w - p * 2, p, ribDark);

    // Measure text so flanking pixel stars hug the label cleanly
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

    // Flanking crisp 16-bit pixel stars (or boss crests on PvE Defeat)
    int iconOffset = (int)(tw * 0.5f) + 22;
    if (iconOffset > w / 2 - 22) iconOffset = w / 2 - 22;
    int iconY = y + h / 2;
    if (isDefeat) {
        DrawPixelBossCrest(cx - iconOffset, iconY, 2, starCol, WHITE, outline);
        DrawPixelBossCrest(cx + iconOffset, iconY, 2, starCol, WHITE, outline);
    } else if (!isDraw) {
        DrawPixelStar(cx - iconOffset, iconY, 2, starCol, (Color){ 255, 253, 224, 255 }, outline);
        DrawPixelStar(cx + iconOffset, iconY, 2, starCol, (Color){ 255, 253, 224, 255 }, outline);
    } else {
        DrawPixelBossCrest(cx - iconOffset, iconY, 2, starCol, WHITE, outline);
        DrawPixelBossCrest(cx + iconOffset, iconY, 2, starCol, WHITE, outline);
    }
}

// Rotating crisp 16-bit quantized pixel sunburst rays / anime speedlines behind portrait
static void DrawPixelSunburst(int cx, int cy, float innerR, float outerR, float angleRad, Color rayA, Color rayB, Color sparkCol) {
    const int rayCount = 12;
    for (int i = 0; i < rayCount; i++) {
        float a = angleRad + (float)i * (6.283185f / (float)rayCount);
        float ca = cosf(a);
        float sa = sinf(a);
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

    // 4 orbiting crisp 4x4 pixel sparkles around the portrait halo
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

// Visual pixel slot for BO3 / BO-N Streak Tracker (lit golden star-orb vs dimmed socket)
static void DrawPixelStreakSlot(int cx, int cy, bool lit, bool isDefeat, float pulseSec) {
    Color outline = (Color){ 6, 10, 20, 255 };
    int r = 12;
    // Chamfered octagon socket outline
    DrawChamferFill(cx - r, cy - r, r * 2, r * 2, 4, outline);

    if (lit) {
        bool pulseBright = (((int)(pulseSec * 5.0f) & 1) == 0);
        Color rimCol  = isDefeat ? (Color){ 159, 18, 57, 255 }  : (Color){ 202, 118, 8, 255 };
        Color bodyCol = isDefeat ? (Color){ 244, 63, 94, 255 }  : (Color){ 250, 204, 21, 255 };
        Color coreCol = isDefeat ? (Color){ 253, 164, 175, 255 } : (pulseBright ? (Color){ 255, 252, 220, 255 } : (Color){ 254, 240, 138, 255 });

        DrawChamferFill(cx - r + 2, cy - r + 2, r * 2 - 4, r * 2 - 4, 3, rimCol);
        DrawChamferFill(cx - r + 4, cy - r + 4, r * 2 - 8, r * 2 - 8, 2, bodyCol);
        // Crisp 16-bit star gleam cross inside the glowing orb
        DrawRectangle(cx - 2, cy - 6, 4, 12, coreCol);
        DrawRectangle(cx - 6, cy - 2, 12, 4, coreCol);
        DrawRectangle(cx - 4, cy - 4, 4, 4, WHITE);
    } else {
        // Dimmed recessed socket for remaining rounds needed
        DrawChamferFill(cx - r + 2, cy - r + 2, r * 2 - 4, r * 2 - 4, 3, (Color){ 36, 49, 76, 255 });
        DrawChamferFill(cx - r + 4, cy - r + 4, r * 2 - 8, r * 2 - 8, 2, (Color){ 16, 24, 42, 255 });
        DrawRectangle(cx - 2, cy - 2, 4, 4, (Color){ 38, 52, 82, 255 });
    }
}

// Tactile 3D 16-bit Pixel Button (hover highlight + active +3px press-down bevel compression)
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

    int bx = (int)roundf(r.x);
    int by = (int)roundf(r.y);
    int bw = (int)roundf(r.width);
    int bh = (int)roundf(r.height);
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

    // Hard bottom shadow under the full 3D pixel keycap
    DrawChamferFill(bx + 3, by + 4, bw, bh, 4, (Color){ 4, 6, 14, 185 });

    // Outer pixel outline covering both depressed face and remaining 3D bevel
    DrawChamferFill(bx - 2, fy - 2, bw + 4, faceH + bevelH + 4, 4, outline);

    // Solid 3D bottom bevel block
    if (bevelH > 0) {
        DrawRectangle(bx + 2, fy + faceH - 2, bw - 4, bevelH + 2, bevelCol);
        if (!isPrimary) {
            // Subtle golden-bronze lip on navy button's bottom bevel
            DrawRectangle(bx + 2, fy + faceH + bevelH - 2, bw - 4, 2, (Color){ 146, 82, 12, 255 });
        }
    }

    // Golden/accent crisp pixel border around button face
    DrawChamferFill(bx, fy, bw, faceH, 3, borderTrim);

    // Main button face fill
    DrawRectangle(bx + 3, fy + 3, bw - 6, faceH - 6, faceCol);

    // Crisp bright top highlight edge (3px) + inner bottom shade (2px)
    DrawRectangle(bx + 4, fy + 3, bw - 8, 3, topHi);
    DrawRectangle(bx + 4, fy + faceH - 5, bw - 8, 2, (Color){ 0, 0, 0, 55 });

    // Subtle corner gleam pixel on hover
    if (hovered) {
        DrawRectangle(bx + 4, fy + 4, 4, 4, WHITE);
    }

    // Button label shifted down smoothly with the pressed keycap
    Rectangle labelRect = { (float)bx + 6, (float)fy + 2, (float)bw - 12, (float)faceH - 4 };
    DrawTextCenteredPixelShadow(label, labelRect, 19.0f, textCol, textShadow, 2, 2);

    if (clicked) PlayUiClickSfx();
    return clicked;
}

// ============================================================================
// Upgraded 16-Bit Pixel Art Victory / Defeat / Draw Modal
// Returns: 0 = keep open, 1 = Next Round / New Match, 2 = Main Menu
// ============================================================================
int DrawVictoryModal() {
    if (!IsVictoryModalVisible()) return 0;

    float modalElapsedMs = VictorySeq.elapsedMs - VictorySeq.modalDelayMs;
    if (modalElapsedMs < 0.0f) modalElapsedMs = 0.0f;
    float modalSec = modalElapsedMs * 0.001f;

    int winner = VictorySeq.winner;
    bool isDraw = (winner == 0);
    bool isDefeat = IsPvEDefeat();
    bool matchOver = VictorySeq.matchOver;

    // 1. Darkened backdrop overlay (covers entire 1280x760 canvas cleanly)
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 6, 10, 22, 190 });
    // Subtle crisp 16-bit horizontal scanline texture on backdrop
    for (int sy = 0; sy < SCREEN_H; sy += 4) {
        DrawRectangle(0, sy, SCREEN_W, 2, (Color){ 0, 0, 0, 24 });
    }

    // 2. Pop-in overshoot scale animation: 0.80 -> 1.05 -> 1.00 over MODAL_POPIN_MS (~300ms)
    float scale = 1.0f;
    if (modalElapsedMs < MODAL_POPIN_MS) {
        float u = modalElapsedMs / MODAL_POPIN_MS;
        if (u < 0.65f) {
            float k = u / 0.65f;
            float eased = 1.0f - (1.0f - k) * (1.0f - k);
            scale = 0.80f + 0.25f * eased; // 0.80 -> 1.05
        } else {
            float k = (u - 0.65f) / 0.35f;
            float eased = 1.0f - (1.0f - k) * (1.0f - k);
            scale = 1.05f - 0.05f * eased; // 1.05 -> 1.00
        }
    }

    Camera2D modalCam = {0};
    modalCam.target = (Vector2){ SCREEN_W * 0.5f, SCREEN_H * 0.5f };
    modalCam.offset = (Vector2){ SCREEN_W * 0.5f, SCREEN_H * 0.5f };
    modalCam.rotation = 0.0f;
    modalCam.zoom = scale;
    BeginMode2D(modalCam);

    // 3. Modal Palette (Gold Midnight-Navy Victory vs Boss Crimson-Purple Defeat vs Slate Draw)
    Color outline     = (Color){ 6, 10, 20, 255 };
    Color outerLight  = isDefeat ? (Color){ 251, 113, 133, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 254, 240, 138, 255 });
    Color outerMid    = isDefeat ? (Color){ 217, 38, 120, 255 }  : (isDraw ? (Color){ 148, 163, 184, 255 } : (Color){ 234, 179, 8, 255 });
    Color innerDark   = isDefeat ? (Color){ 96, 16, 54, 255 }    : (isDraw ? (Color){ 51, 65, 85, 255 }    : (Color){ 120, 73, 16, 255 });
    Color innerWarm   = isDefeat ? (Color){ 142, 24, 96, 255 }   : (isDraw ? (Color){ 71, 85, 105, 255 }   : (Color){ 161, 98, 7, 255 });
    Color panelOuter  = isDefeat ? (Color){ 20, 11, 30, 255 }    : (Color){ 14, 23, 42, 255 };   // #0E172A
    Color panelInner  = isDefeat ? (Color){ 28, 16, 43, 255 }    : (Color){ 19, 30, 54, 255 };   // #131E36
    Color rivetCol    = isDefeat ? (Color){ 244, 114, 182, 255 } : (isDraw ? (Color){ 248, 250, 252, 255 } : (Color){ 254, 240, 138, 255 });

    // Modal Geometry (centered, 4px grid aligned)
    const int mw = 584;
    const int mh = 468;
    const int mx = (SCREEN_W - mw) / 2;   // 348
    const int my = (SCREEN_H - mh) / 2 + 12; // 158
    const int mcx = mx + mw / 2;          // 640

    // 4. Double-Layered Chamfered 16-Bit Pixel Frame
    DrawPixelChamferFrame(mx, my, mw, mh, 4, outline, outerLight, outerMid, innerDark, innerWarm, panelOuter, panelInner, rivetCol, true);

    // Subtle decorative pixel corner brackets inside the inner navy plate
    Color bracketCol = isDefeat ? (Color){ 142, 24, 96, 160 } : (Color){ 180, 128, 24, 145 };
    DrawRectangle(mx + 22, my + 22, 16, 4, bracketCol); DrawRectangle(mx + 22, my + 22, 4, 16, bracketCol);
    DrawRectangle(mx + mw - 38, my + 22, 16, 4, bracketCol); DrawRectangle(mx + mw - 26, my + 22, 4, 16, bracketCol);
    DrawRectangle(mx + 22, my + mh - 26, 16, 4, bracketCol); DrawRectangle(mx + 22, my + mh - 38, 4, 16, bracketCol);
    DrawRectangle(mx + mw - 38, my + mh - 26, 16, 4, bracketCol); DrawRectangle(mx + mw - 26, my + mh - 38, 4, 16, bracketCol);

    // 5. Rotating 16-Bit Pixel Sunburst / Anime Speedlines behind Winner Avatar Showcase
    int avCx = mcx;
    int avCy = my + 100; // 258
    if (!isDraw) {
        Color rayA = isDefeat ? (Color){ 225, 29, 72, 120 }  : (Color){ 250, 204, 21, 115 };
        Color rayB = isDefeat ? (Color){ 168, 85, 247, 95 }  : (Color){ 249, 115, 22, 90 };
        Color spk  = isDefeat ? (Color){ 244, 114, 182, 220 } : (Color){ 254, 240, 138, 225 };
        DrawPixelSunburst(avCx, avCy, 44.0f, 88.0f, modalSec * 0.65f, rayA, rayB, spk);
    }

    // 6. Winner Avatar Showcase inside Matching Golden (or Crimson/Purple) Pixel Portrait Frame
    if (!isDraw) {
        int pfSize = 116;
        int pfX = avCx - pfSize / 2;
        int pfY = avCy - pfSize / 2;
        // Portrait frame backdrop
        DrawChamferFill(pfX + 4, pfY + 4, pfSize, pfSize, 6, (Color){ 4, 6, 14, 190 });
        DrawChamferFill(pfX, pfY, pfSize, pfSize, 6, outline);
        DrawRectangle(pfX + 10, pfY + 10, pfSize - 20, pfSize - 20, (Color){ 10, 15, 30, 255 });

        // Draw winning player's avatar OR winning Frieza Bot form's avatar
        Color avAccent = outerMid;
        if (winner == 1 && GameMode == 2) {
            DrawBotAvatar(BotMode, (float)avCx, (float)avCy, 48.0f, avAccent);
        } else if (winner == -1) {
            DrawAvatar(Player1_avatar, (float)avCx, (float)avCy, 48.0f, avAccent);
        } else {
            DrawAvatar(Player2_avatar, (float)avCx, (float)avCy, 48.0f, avAccent);
        }

        // Crisp 16-bit chamfered golden/boss portrait bezel overlaid cleanly around portrait edges
        int b = 4;
        // Outer outline rim
        DrawRectangle(pfX + b, pfY, pfSize - b * 2, b, outline);
        DrawRectangle(pfX + b, pfY + pfSize - b, pfSize - b * 2, b, outline);
        DrawRectangle(pfX, pfY + b, b, pfSize - b * 2, outline);
        DrawRectangle(pfX + pfSize - b, pfY + b, b, pfSize - b * 2, outline);
        // Bright gold / crimson outer highlight rim
        DrawRectangle(pfX + b, pfY + b, pfSize - b * 2, b, outerLight);
        DrawRectangle(pfX + b, pfY + b, b, pfSize - b * 2, outerLight);
        DrawRectangle(pfX + b, pfY + pfSize - b * 2, pfSize - b * 2, b, outerMid);
        DrawRectangle(pfX + pfSize - b * 2, pfY + b, b, pfSize - b * 2, outerMid);
        // Dark bronze / crimson inner bevel lip
        DrawRectangle(pfX + b * 2, pfY + b * 2, pfSize - b * 4, b, innerDark);
        DrawRectangle(pfX + b * 2, pfY + b * 2, b, pfSize - b * 4, innerDark);
        DrawRectangle(pfX + b * 2, pfY + pfSize - b * 3, pfSize - b * 4, b, innerWarm);
        DrawRectangle(pfX + pfSize - b * 3, pfY + b * 2, b, pfSize - b * 4, innerWarm);
        // Bright 4x4 corner studs
        DrawRectangle(pfX + b, pfY + b, b, b, WHITE);
        DrawRectangle(pfX + pfSize - b * 2, pfY + b, b, b, rivetCol);
        DrawRectangle(pfX + b, pfY + pfSize - b * 2, b, b, rivetCol);
        DrawRectangle(pfX + pfSize - b * 2, pfY + pfSize - b * 2, b, b, rivetCol);
        DrawPortraitFrameGlint((Rectangle){ (float)pfX, (float)pfY, (float)pfSize, (float)pfSize }, 0.6f);
    } else {
        // Draw mode: show both contenders side by side in matching compact pixel portrait frames
        int pSize = 84;
        int leftCx = avCx - 76;
        int rightCx = avCx + 76;
        int py = avCy - pSize / 2;

        // Left P1 frame
        DrawChamferFill(leftCx - pSize / 2, py, pSize, pSize, 4, outline);
        DrawRectangle(leftCx - pSize / 2 + 4, py + 4, pSize - 8, pSize - 8, outerMid);
        DrawAvatar(Player1_avatar, (float)leftCx, (float)avCy, 34.0f, outerLight);
        DrawRectangleLinesEx((Rectangle){ (float)(leftCx - 36), (float)(avCy - 36), 72, 72 }, 3.0f, outerLight);

        // Right P2/Bot frame
        DrawChamferFill(rightCx - pSize / 2, py, pSize, pSize, 4, outline);
        DrawRectangle(rightCx - pSize / 2 + 4, py + 4, pSize - 8, pSize - 8, outerMid);
        if (GameMode == 2) DrawBotAvatar(BotMode, (float)rightCx, (float)avCy, 34.0f, outerLight);
        else DrawAvatar(Player2_avatar, (float)rightCx, (float)avCy, 34.0f, outerLight);
        DrawRectangleLinesEx((Rectangle){ (float)(rightCx - 36), (float)(avCy - 36), 72, 72 }, 3.0f, outerLight);

        DrawTextCenteredPixelShadow("VS", (Rectangle){ (float)(avCx - 30), (float)(avCy - 14), 60, 28 }, 22.0f, outerLight, outline, 2, 2);
    }

    // 7. Protruding Top Pixel Ribbon Header (drawn AFTER sunburst so it cleanly overlaps top frame!)
    const char* ribbonTxt = isDraw ? Tr("HÒA NHAU!", "DRAW!")
                          : (isDefeat ? Tr("THẤT BẠI!", "DEFEAT!") : Tr("CHIẾN THẮNG!", "VICTORY!"));
    Color ribMain  = isDefeat ? (Color){ 159, 18, 57, 255 }  : (isDraw ? (Color){ 51, 65, 85, 255 }    : (Color){ 185, 28, 28, 255 });
    Color ribLight = isDefeat ? (Color){ 244, 63, 94, 255 }  : (isDraw ? (Color){ 148, 163, 184, 255 } : (Color){ 239, 68, 68, 255 });
    Color ribDark  = isDefeat ? (Color){ 88, 12, 42, 255 }   : (isDraw ? (Color){ 30, 41, 59, 255 }    : (Color){ 127, 29, 29, 255 });
    Color ribStar  = isDefeat ? (Color){ 232, 121, 249, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 250, 204, 21, 255 });
    Color ribText  = isDefeat ? (Color){ 255, 228, 230, 255 } : (Color){ 255, 250, 220, 255 };
    DrawPixelRibbon(mcx, my - 26, 344, 48, ribbonTxt, isDefeat, isDraw, ribMain, ribLight, ribDark, outerMid, ribStar, ribText);

    // 8. Bold Gold Winner Headline with Hard Dark Pixel Drop-Shadow (no soft blur)
    char winTitle[128];
    if (winner == -1) {
        snprintf(winTitle, sizeof(winTitle), "%s %s", Player1_name, Tr("THẮNG!!", "WINS!!"));
    } else if (winner == 1) {
        snprintf(winTitle, sizeof(winTitle), "%s %s", Player2_name, Tr("THẮNG!!", "WINS!!"));
    } else {
        snprintf(winTitle, sizeof(winTitle), "%s", Tr("HAI BÊN HÒA NHAU!", "IT'S A DRAW!"));
    }
    Color titleCol = isDefeat ? (Color){ 253, 164, 175, 255 } : (isDraw ? (Color){ 226, 232, 240, 255 } : (Color){ 250, 204, 21, 255 });
    DrawTextCenteredPixelShadow(winTitle, (Rectangle){ (float)(mx + 28), (float)(my + 168), (float)(mw - 56), 40 }, 28.0f, titleCol, outline, 3, 3);

    // Optional Match Champion / Boss Domination banner right beneath title
    if (matchOver) {
        char champ[128];
        if (isDefeat) {
            snprintf(champ, sizeof(champ), Tr("BOSS THỐNG TRỊ! (%d trận liên tiếp)", "BOSS DOMINATES! (%d wins in a row)"), BestOfMode);
        } else {
            snprintf(champ, sizeof(champ), Tr("CHIẾN THẮNG CHUNG CUỘC! (%d trận liên tiếp)", "MATCH CHAMPION! (%d wins in a row)"), BestOfMode);
        }
        Color champCol = isDefeat ? (Color){ 232, 121, 249, 255 } : (Color){ 134, 239, 172, 255 };
        DrawTextCenteredPixelShadow(champ, (Rectangle){ (float)(mx + 24), (float)(my + 206), (float)(mw - 48), 24 }, 15.0f, champCol, outline, 2, 2);
    }

    // 9. Sunken 16-Bit Pixel Stat Plate: "Tỉ số: X - Y" + "Chuỗi: X / N" with Visual Pixel Slots
    int sbX = mx + 44;
    int sbY = my + 236;
    int sbW = mw - 88; // 496
    int sbH = 112;
    Color sbBg = isDefeat ? (Color){ 14, 7, 22, 255 } : (Color){ 9, 15, 30, 255 };
    DrawRectangle(sbX - 2, sbY - 2, sbW + 4, sbH + 4, outline);
    DrawRectangle(sbX, sbY, sbW, sbH, innerDark);
    DrawRectangle(sbX + 2, sbY + 2, sbW - 4, sbH - 4, sbBg);
    // Subtle inner top recess shadow
    DrawRectangle(sbX + 2, sbY + 2, sbW - 4, 2, (Color){ 0, 0, 0, 120 });

    // Score row
    char scoreLine[96];
    snprintf(scoreLine, sizeof(scoreLine), "%s: %d - %d", Tr("Tỉ số", "Score"), Score1, Score2);
    DrawTextCenteredPixelShadow(scoreLine, (Rectangle){ (float)sbX, (float)(sbY + 12), (float)sbW, 34 }, 22.0f, (Color){ 248, 250, 252, 255 }, outline, 2, 2);

    // Crisp pixel horizontal divider inside stat plate
    DrawRectangle(sbX + 28, sbY + 52, sbW - 56, 2, innerDark);
    DrawRectangle(sbX + 28, sbY + 54, sbW - 56, 2, (Color){ 0, 0, 0, 110 });

    // Streak row + Visual Pixel Slots (lit glowing gold orbs/stars + dimmed slots)
    int activeStreak = (winner == -1) ? Streak1 : ((winner == 1) ? Streak2 : 0);
    int rowCenterY = sbY + 83;
    if (BestOfMode > 0) {
        char streakLbl[64];
        snprintf(streakLbl, sizeof(streakLbl), "%s: %d / %d", Tr("Chuỗi", "Streak"), activeStreak, BestOfMode);
        float lblFont = 19.0f;
        float lblW = MeasureTextU(streakLbl, lblFont);
        int slotCount = (BestOfMode <= 7) ? BestOfMode : 7;
        int slotSize = 24;
        int slotGap = 10;
        int slotsTotalW = slotCount * slotSize + (slotCount - 1) * slotGap;
        int combinedW = (int)roundf(lblW) + 20 + slotsTotalW;
        int startX = mcx - combinedW / 2;

        Color streakTxtCol = isDefeat ? (Color){ 251, 113, 133, 255 } : (Color){ 253, 224, 71, 255 };
        DrawTextPixelShadow(streakLbl, (float)startX, (float)(rowCenterY - 10), lblFont, streakTxtCol, outline, 2, 2);

        int slotStartX = startX + (int)roundf(lblW) + 20 + slotSize / 2;
        int litCount = activeStreak;
        if (BestOfMode > 7 && activeStreak > 0) {
            litCount = (activeStreak * slotCount + BestOfMode - 1) / BestOfMode;
        }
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
        int pipSize = 24;
        int pipGap = 8;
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

    // 10. Tactile 3D Pixel Buttons (Next Round / New Match + Main Menu)
    bool allowClick = (modalElapsedMs >= 200.0f);
    int action = 0;
    const char* nextLbl = matchOver ? Tr("Trận Mới", "New Match") : Tr("Ván Tiếp Theo", "Next Round");
    Rectangle nextBtn = { (float)(mx + 44), (float)(my + 372), 236.0f, 58.0f };
    Rectangle menuBtn = { (float)(mx + 304), (float)(my + 372), 236.0f, 58.0f };

    if (DrawPixel3DButton(nextBtn, nextLbl, true, isDefeat, allowClick, 1)) {
        action = 1;
    }
    if (DrawPixel3DButton(menuBtn, Tr("Menu Chính", "Main Menu"), false, isDefeat, allowClick, 2)) {
        action = 2;
    }

    // Keyboard shortcuts after modal finishes pop-in settle
    if (action == 0 && modalElapsedMs >= 280.0f) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) action = 1;
        else if (IsKeyPressed(KEY_ESCAPE)) action = 2;
    }

    EndMode2D();

    // 11. Crisp 2x2 / 4x4 Theme Pixel Particles floating around the modal perimeter
    DrawVictoryParticlesLayer(true);

    return action;
}
