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
// Multi-Theme System (12 Built-in Themes + Custom Folders in themes/)
// Each theme defines: Background, X-O Pieces, UI Palette, and 6 Characters!
// ============================================================================
#define MAX_THEMES 32
#define BUILTIN_THEME_COUNT 15
#define MAX_THEME_CHARS 8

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
    char charVi[MAX_THEME_CHARS][32];
    char charEn[MAX_THEME_CHARS][32];
};

static ThemeDef Themes[MAX_THEMES];
int ThemeCount = 0;

// Optional custom PNG overrides per active theme (from themes/<folder>/)
static Texture2D TexBgMenu = {0};
static Texture2D TexBgGame = {0};
static Texture2D TexPieceX = {0};
static Texture2D TexPieceO = {0};
static Texture2D TexChars[MAX_THEME_CHARS] = {{0}};
static bool HasTexBgMenu = false, HasTexBgGame = false, HasTexX = false, HasTexO = false;
static bool BgMenuHasBuiltInSidebar = false, BgGameSharesSidebarImg = false;
static bool HasTexChar[MAX_THEME_CHARS] = {false};

static const ThemeDef BUILTIN_THEMES[BUILTIN_THEME_COUNT] = {
    // 1. JoJo's Bizarre Adventure (Default First Theme!)
    { "01_jojo", "themes/01_jojo", "JoJo's Bizarre Adventure", "JoJo's Bizarre Adventure",
      {24,14,44,255}, {48,20,76,255}, {20,12,38,225}, {30,18,54,238}, {42,24,72,238},
      {245,196,68,255}, {255,224,96,255}, {126,34,158,255}, {168,48,206,255}, {255,248,220,255},
      {250,244,255,255}, {168,124,204,210}, {168,32,200,255}, {234,179,8,255}, 10, 5,
      {"Jotaro","DIO","Joseph","Caesar","Giorno","","",""},
      {"Jotaro","DIO","Joseph","Caesar","Giorno","","",""} },

    // 2. Doraemon
    { "02_doraemon", "themes/02_doraemon", "Doraemon", "Doraemon",
      {14,27,46,255}, {24,52,88,255}, {14,27,46,225}, {16,32,58,236}, {22,44,78,236},
      {245,196,81,255}, {255,224,102,255}, {2,132,199,255}, {14,165,233,255}, {255,255,255,255},
      {248,252,255,255}, {125,182,224,215}, {225,38,52,255}, {234,179,8,255}, 12, 5,
      {"Nobita","Doraemon","Xêkô","Chai-en","Xuka","","",""},
      {"Nobita","Doraemon","Suneo","Jaian","Shizuka","","",""} },

    // 3. One Piece
    { "03_one_piece", "themes/03_one_piece", "One Piece", "One Piece",
      {10,36,64,255}, {16,64,106,255}, {10,32,58,225}, {16,42,74,238}, {22,56,94,238},
      {245,196,81,255}, {255,224,102,255}, {185,28,28,255}, {220,38,38,255}, {255,248,224,255},
      {248,252,255,255}, {96,165,215,210}, {220,38,38,255}, {14,116,184,255}, 3, 5,
      {"Luffy","Nami","Zoro","Sanji","Robin","","",""},
      {"Luffy","Nami","Zoro","Sanji","Robin","","",""} },

    // 4. Naruto
    { "04_naruto", "themes/04_naruto", "Naruto", "Naruto",
      {34,20,14,255}, {64,34,18,255}, {28,16,12,225}, {44,24,16,238}, {58,32,20,238},
      {251,146,60,255}, {253,186,116,255}, {194,65,12,255}, {234,88,12,255}, {255,247,237,255},
      {255,248,236,255}, {204,142,88,210}, {234,88,12,255}, {37,99,235,255}, 5, 5,
      {"Naruto","Sasuke","Kakashi","Sakura","Madara","","",""},
      {"Naruto","Sasuke","Kakashi","Sakura","Madara","","",""} },

    // 5. Dragon Ball
    { "05_dragon_ball", "themes/05_dragon_ball", "Dragon Ball", "Dragon Ball",
      {14,26,48,255}, {24,48,84,255}, {14,24,44,225}, {20,34,62,238}, {28,46,80,238},
      {251,146,60,255}, {253,224,71,255}, {217,104,16,255}, {245,130,24,255}, {255,250,235,255},
      {255,250,240,255}, {168,184,212,210}, {234,88,12,255}, {2,132,199,255}, 9, 5,
      {"Goku","Vegeta","Gohan","Piccolo","Trunks","","",""},
      {"Goku","Vegeta","Gohan","Piccolo","Trunks","","",""} },

    // 6. Demon Slayer
    { "06_demon_slayer", "themes/06_demon_slayer", "Thanh Gươm Diệt Quỷ", "Demon Slayer",
      {26,14,26,255}, {48,24,52,255}, {22,12,18,225}, {36,20,40,238}, {48,28,54,238},
      {216,180,254,255}, {243,232,255,255}, {153,27,54,255}, {190,38,72,255}, {255,244,248,255},
      {250,244,252,255}, {168,136,192,210}, {22,163,74,255}, {225,29,72,255}, 5, 5,
      {"Tanjiro","Nezuko","Muzan","Sanemi","Yoriichi","","",""},
      {"Tanjiro","Nezuko","Muzan","Sanemi","Yoriichi","","",""} },

    // 7. Jujutsu Kaisen
    { "07_jujutsu_kaisen", "themes/07_jujutsu_kaisen", "Jujutsu Kaisen", "Jujutsu Kaisen",
      {14,18,28,255}, {24,30,48,255}, {12,16,26,225}, {20,26,40,238}, {28,36,56,238},
      {248,113,113,255}, {125,211,252,255}, {153,27,27,255}, {185,28,28,255}, {248,250,252,255},
      {244,248,252,255}, {148,163,184,210}, {220,38,38,255}, {14,165,233,255}, 2, 5,
      {"Yuji","Gojo","Megumi","Nobara","Sukuna","","",""},
      {"Yuji","Gojo","Megumi","Nobara","Sukuna","","",""} },

    // 8. Bleach
    { "08_bleach", "themes/08_bleach", "Bleach", "Bleach",
      {12,18,34,255}, {22,34,62,255}, {10,16,30,225}, {18,26,48,238}, {26,38,68,238},
      {125,211,252,255}, {224,242,254,255}, {234,88,12,255}, {249,115,22,255}, {255,255,255,255},
      {242,248,255,255}, {128,164,204,210}, {234,88,12,255}, {2,132,199,255}, 1, 5,
      {"Ichigo","Aizen","Yamamoto","Kenpachi","Yhwach","","",""},
      {"Ichigo","Aizen","Yamamoto","Kenpachi","Yhwach","","",""} },

    // 9. Detective Conan
    { "09_conan", "themes/09_conan", "Thám Tử Conan", "Detective Conan",
      {16,24,42,255}, {32,42,68,255}, {14,22,38,225}, {22,32,56,238}, {30,44,74,238},
      {245,196,81,255}, {254,240,138,255}, {29,78,216,255}, {37,99,235,255}, {248,250,252,255},
      {250,248,242,255}, {156,163,175,210}, {220,38,38,255}, {29,78,216,255}, 1, 5,
      {"Conan","Ran","Haibara","Mori","Agasa","","",""},
      {"Conan","Ran","Haibara","Mori","Agasa","","",""} },

    // 10. One Punch Man
    { "10_one_punch_man", "themes/10_one_punch_man", "One Punch Man", "One Punch Man",
      {20,22,30,255}, {44,24,22,255}, {18,20,28,225}, {32,26,34,238}, {44,34,42,238},
      {250,204,21,255}, {254,240,138,255}, {185,28,28,255}, {220,38,38,255}, {255,252,235,255},
      {255,250,240,255}, {192,160,128,210}, {220,38,38,255}, {202,138,4,255}, 9, 5,
      {"Saitama","Tatsumaki","Fubuki","Genos","Garou","","",""},
      {"Saitama","Tatsumaki","Fubuki","Genos","Garou","","",""} },

    // 11. Black Clover
    { "11_black_clover", "themes/11_black_clover", "Black Clover", "Black Clover",
      {22,24,34,255}, {42,36,52,255}, {18,20,30,225}, {30,32,46,238}, {42,44,62,238},
      {234,179,68,255}, {253,224,112,255}, {127,29,29,255}, {165,36,36,255}, {248,250,252,255},
      {246,244,240,255}, {148,140,132,210}, {185,28,28,255}, {22,163,74,255}, 1, 5,
      {"Asta","Yami","Yuno","Nacht","Lucius","","",""},
      {"Asta","Yami","Yuno","Nacht","Lucius","","",""} },

    // 12. Fairy Tail
    { "12_fairy_tail", "themes/12_fairy_tail", "Fairy Tail", "Fairy Tail",
      {28,32,52,255}, {48,46,72,255}, {24,28,46,225}, {36,40,64,238}, {48,54,82,238},
      {251,146,60,255}, {254,215,170,255}, {225,29,72,255}, {244,63,94,255}, {255,250,250,255},
      {255,248,242,255}, {196,154,124,210}, {225,29,72,255}, {2,132,199,255}, 9, 5,
      {"Natsu","Gray","Lucy","Erza","Laxus","","",""},
      {"Natsu","Gray","Lucy","Erza","Laxus","","",""} },

    // 13. Fate/Grand Order
    { "13_fate_grand_order", "themes/13_fate_grand_order", "Fate/Grand Order", "Fate/Grand Order",
      {12,18,38,255}, {26,32,62,255}, {10,16,32,225}, {18,26,52,238}, {28,38,72,238},
      {234,179,68,255}, {253,224,112,255}, {30,64,175,255}, {37,99,235,255}, {248,250,252,255},
      {246,248,255,255}, {148,163,204,210}, {185,28,28,255}, {29,78,216,255}, 1, 5,
      {"Shirou","Rin","Saber","Lancer","Gilgamesh","","",""},
      {"Shirou","Rin","Saber","Lancer","Gilgamesh","","",""} },

    // 14. Overlord
    { "14_overlord", "themes/14_overlord", "Overlord", "Overlord",
      {22,16,28,255}, {44,24,52,255}, {18,14,24,225}, {30,22,40,238}, {42,30,56,238},
      {217,167,68,255}, {250,204,21,255}, {107,33,168,255}, {147,51,234,255}, {250,245,255,255},
      {244,238,248,255}, {152,126,176,210}, {153,27,27,255}, {126,34,206,255}, 1, 5,
      {"Ainz","Albedo","Shalltear","Demiurge","Cocytus","","",""},
      {"Ainz","Albedo","Shalltear","Demiurge","Cocytus","","",""} },

    // 15. Seven Deadly Sins
    { "15_seven_deadly_sins", "themes/15_seven_deadly_sins", "Thất Hình Đại Tội", "Seven Deadly Sins",
      {18,34,28,255}, {32,58,42,255}, {16,28,24,225}, {24,44,36,238}, {34,60,48,238},
      {245,196,81,255}, {254,240,138,255}, {21,128,61,255}, {22,163,74,255}, {240,253,244,255},
      {248,252,244,255}, {134,176,132,210}, {185,28,28,255}, {202,138,4,255}, 4, 5,
      {"Meliodas","Elizabeth","Ban","Escanor","Estarossa","","",""},
      {"Meliodas","Elizabeth","Ban","Escanor","Estarossa","","",""} }
};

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

    // Also scan themes/ directory for any extra custom theme folders beyond the 12 built-ins!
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
                ThemeDef td = BUILTIN_THEMES[ThemeCount % BUILTIN_THEME_COUNT];
                strncpy(td.id, folderName, sizeof(td.id) - 1);
                strncpy(td.folder, items.paths[i], sizeof(td.folder) - 1);
                strncpy(td.nameVi, folderName, sizeof(td.nameVi) - 1);
                strncpy(td.nameEn, folderName, sizeof(td.nameEn) - 1);

                // Optional themes/<folder>/theme.txt override (line 1: VI name, line 2: EN name)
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
}

void LoadSelectedTheme() {
    UnloadThemeTextures();
    if (SelectedThemeIndex < 0 || SelectedThemeIndex >= ThemeCount) SelectedThemeIndex = 0;
    ThemeDef* th = &Themes[SelectedThemeIndex];
    const char* dir = th->folder;
    if (!DirectoryExists(dir)) return;

    char menuBgPath[300] = "";
    if (TryLoadTexFromDir(dir, "bg_menu", &TexBgMenu, menuBgPath) ||
        TryLoadTexFromDir(dir, "background", &TexBgMenu, menuBgPath) ||
        TryLoadTexFromDir(dir, "bg", &TexBgMenu, menuBgPath)) {
        HasTexBgMenu = true;
        BgMenuHasBuiltInSidebar = DetectLeftSidebarInImage(menuBgPath);
    }

    char gameBgPath[300] = "";
    if (TryLoadTexFromDir(dir, "bg_game", &TexBgGame, gameBgPath)) {
        HasTexBgGame = true;
        BgGameSharesSidebarImg = false;
    } else if (HasTexBgMenu) {
        TexBgGame = TexBgMenu; // Share GPU texture without loading twice!
        HasTexBgGame = true;
        BgGameSharesSidebarImg = BgMenuHasBuiltInSidebar;
    }

    HasTexX = TryLoadTexFromDir(dir, "x", &TexPieceX, NULL);
    HasTexO = TryLoadTexFromDir(dir, "o", &TexPieceO, NULL);

    int loadedChars = 0;
    for (int i = 0; i < MAX_THEME_CHARS; i++) {
        char s1[16], s2[16];
        sprintf(s1, "char%d", i + 1);
        sprintf(s2, "av%d", i);
        HasTexChar[i] = TryLoadTexFromDir(dir, s1, &TexChars[i], NULL) ||
                        TryLoadTexFromDir(dir, s2, &TexChars[i], NULL);
        if (HasTexChar[i]) loadedChars = i + 1;
    }
    // If custom theme folder provides N char images (e.g. 5), sync charCount!
    if (loadedChars > 0) th->charCount = loadedChars;
}

static const ThemeDef* CurTheme() {
    int idx = (SelectedThemeIndex >= 0 && SelectedThemeIndex < ThemeCount) ? SelectedThemeIndex : 0;
    return &Themes[idx];
}

int GetThemeCharCount() {
    int c = CurTheme()->charCount;
    return (c > 0 && c <= MAX_THEME_CHARS) ? c : 6;
}

const char* GetCurrentThemeName() {
    const ThemeDef* th = CurTheme();
    return Tr(th->nameVi, th->nameEn);
}

Color GetThemePanelBg()     { return CurTheme()->panelBg; }
Color GetThemeCardBg()      { return CurTheme()->cardBg; }
Color GetThemeBorderColor() { return CurTheme()->borderCol; }
Color GetThemeTitleColor()  { return CurTheme()->titleCol; }
Color GetThemePieceColor(bool isX) { return isX ? CurTheme()->xCol : CurTheme()->oCol; }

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
// Procedural 16-Bit Retro SFX Synthesizer (Impact Slash, Victory, Defeat)
// Runs on Raylib AudioDevice alongside BGM without interrupting MusicStream
// ============================================================================
static Sound SfxImpactSlash = {0};
static Sound SfxVictoryFanfare = {0};
static Sound SfxDefeatFanfare = {0};
static bool HasVictorySfx = false;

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

    HasVictorySfx = true;
}

static void UnloadVictorySfx() {
    if (!HasVictorySfx) return;
    StopSound(SfxImpactSlash);
    StopSound(SfxVictoryFanfare);
    StopSound(SfxDefeatFanfare);
    UnloadSound(SfxImpactSlash);
    UnloadSound(SfxVictoryFanfare);
    UnloadSound(SfxDefeatFanfare);
    HasVictorySfx = false;
}

static void PlaySfxScaled(Sound sfx, float gain) {
    if (!HasVictorySfx || MusicVolume <= 0.01f) return;
    float vol = MusicVolume * gain;
    if (vol > 1.0f) vol = 1.0f;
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
    ResolutionMode = (mode == 1) ? 1 : 0;
    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon);
    int mh = GetMonitorHeight(mon);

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

    const char* botStems[3] = { "bot_easy", "bot_medium", "bot_hard" };
    for (int i = 0; i < 3; i++) {
        HasTexBotForm[i] = TryLoadTexFromDir("bots", botStems[i], &TexBotForms[i], NULL);
    }

    ScanThemes();
    LoadSelectedTheme();
    ScanFonts();
    LoadSelectedFont();
    ScanMusic();
    if (MusicEnabled) StartBackgroundMusic();
}

void CloseRaylibView() {
    StopBackgroundMusic();
    UnloadVictorySfx();
    UnloadThemeTextures();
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

// ============================================================================
// Themed Piece Renderer (Unique X & O designs per theme + PNG override!)
// ============================================================================
void DrawPieceIconTint(bool isX, float cx, float cy, float size, bool useCustomTex, Color tint) {
    const ThemeDef* th = CurTheme();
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

    Color baseCol = isX ? th->xCol : th->oCol;
    Color col = {
        (unsigned char)((baseCol.r * tint.r) / 255),
        (unsigned char)((baseCol.g * tint.g) / 255),
        (unsigned char)((baseCol.b * tint.b) / 255),
        (unsigned char)((baseCol.a * tint.a) / 255)
    };
    int st = th->styleId;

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
            DrawRectangle((int)(cx - size * 0.38f), (int)(cy - size * 0.38f), (int)(size * 0.76f), (int)(size * 0.76f), th->boardBg);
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
// Themed Background & UI Components
// ============================================================================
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
    } else {
        DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, th->bgTop, th->bgBot);

        double t = GetTime();
        int st = th->styleId % 12;

        // Cyber grid for cyber/retro themes
        if (st == 2 || st == 11) {
            for (int x = 0; x < SCREEN_W; x += 64) DrawLine(x, 0, x, SCREEN_H, Fade(th->borderCol, 0.08f));
            for (int y = 0; y < SCREEN_H; y += 64) DrawLine(0, y, SCREEN_W, y, Fade(th->borderCol, 0.08f));
        }

        // Ambient animated particles per theme
        for (int i = 0; i < 28; i++) {
            float sx = (float)((i * 197 + 43) % SCREEN_W);
            float baseY = (float)((i * 89 + 25) % SCREEN_H);
            if (st == 8) { // Falling snow
                float sy = fmodf(baseY + (float)(t * 38.0 + i * 19), (float)SCREEN_H);
                DrawCircleV((Vector2){ sx, sy }, (i % 2 == 0) ? 3.0f : 2.0f, (Color){ 224, 242, 254, 180 });
            } else if (st == 3 || st == 9) { // Rising bubbles (ocean) or embers (lava)
                float sy = (float)SCREEN_H - fmodf(baseY + (float)(t * 42.0 + i * 23), (float)SCREEN_H);
                Color pCol = (st == 3) ? (Color){ 165, 243, 252, 130 } : (Color){ 251, 146, 60, 190 };
                DrawCircleLines((int)sx, (int)sy, (st == 3) ? 5.0f : 2.5f, pCol);
            } else { // Twinkling stars / fireflies / chalk dust
                float sy = (float)((i * 89 + 25) % 300);
                unsigned char alpha = (unsigned char)(95 + 85 * sin(t * 2.2 + i));
                DrawRectangle((int)sx, (int)sy, 4, 4, Fade(th->titleCol, alpha / 255.0f));
            }
        }

        // Hanging lanterns specifically for Tet theme
        if (st == 0) {
            int lanternXs[4] = { 120, 420, 860, 1160 };
            for (int i = 0; i < 4; i++) {
                int lx = lanternXs[i];
                DrawLineEx((Vector2){ (float)lx, 0 }, (Vector2){ (float)lx, 26 }, 2.0f, (Color){ 230, 184, 76, 180 });
                DrawRectangleRounded((Rectangle){ (float)(lx - 18), 24, 36, 30 }, 0.45f, 6, (Color){ 185, 28, 28, 210 });
                DrawRectangleRoundedLinesEx((Rectangle){ (float)(lx - 18), 24, 36, 30 }, 0.45f, 6, 2.0f, (Color){ 245, 196, 81, 220 });
            }
        }
    }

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

            // Theme badge at top of showcase
            char badge[96];
            sprintf(badge, "%s: %s", Tr("Chủ Đề", "Theme"), GetCurrentThemeName());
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
            for (int k = 0; k < 5; k++) {
                DrawPieceIcon(true, bx + demoX[k][1] * cs + cs * 0.5f, by + demoX[k][0] * cs + cs * 0.5f, 9.5f, false);
            }
            for (int k = 0; k < 4; k++) {
                DrawPieceIcon(false, bx + demoO[k][1] * cs + cs * 0.5f, by + demoO[k][0] * cs + cs * 0.5f, 9.5f, false);
            }
            DrawLineEx((Vector2){ bx + 3 * cs + 18, by + 3 * cs + 18 }, (Vector2){ bx + 7 * cs + 18, by + 7 * cs + 18 }, 4.5f, th->titleCol);

            const char* quote = Tr("XẾP 5 QUÂN LIÊN TIẾP ĐỂ CHIẾN THẮNG!", "CONNECT 5 IN A ROW TO WIN!");
            DrawTextCentered(quote, (Rectangle){ rightFrame.x, 585, rightFrame.width, 40 }, 20, th->titleCol);
        }
    }
}

void DrawCard(Rectangle r, Color bg, Color border, float roundness) {
    DrawRectangleRounded((Rectangle){ r.x + 3, r.y + 4, r.width, r.height }, roundness, 8, (Color){ 0, 0, 0, 90 });
    DrawRectangleRounded(r, roundness, 8, bg);
    DrawRectangleRoundedLinesEx(r, roundness, 8, 2.5f, border);
}

bool DrawButton(Rectangle r, const char* label, Color bg, Color hoverBg, Color textCol, float fontSize, bool active) {
    const ThemeDef* th = CurTheme();
    Vector2 mp = GetVirtualMouse();
    bool hovered = CheckCollisionPointRec(mp, r);
    Color fill = active ? hoverBg : (hovered ? hoverBg : bg);
    Color border = active ? th->titleCol : (hovered ? th->titleCol : th->borderCol);

    DrawRectangleRounded((Rectangle){ r.x + 2, r.y + 3, r.width, r.height }, 0.16f, 6, (Color){ 0, 0, 0, 110 });
    DrawRectangleRounded(r, 0.16f, 6, fill);
    DrawRectangleRoundedLinesEx(r, 0.16f, 6, active ? 3.0f : 2.0f, border);
    DrawTextCentered(label, r, fontSize, textCol);
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool DrawCrimsonButton(Rectangle r, const char* label, float fontSize, bool active) {
    const ThemeDef* th = CurTheme();
    return DrawButton(r, label, active ? th->btnHover : th->btnBg, th->btnHover, th->btnText, fontSize, active);
}

// ============================================================================
// Theme-Aware Characters / Avatars (6 per theme + PNG override!)
// ============================================================================
const char* GetAvatarName(int id) {
    int cnt = GetThemeCharCount();
    int idx = ((id % cnt) + cnt) % cnt;
    const ThemeDef* th = CurTheme();
    return (Language == 0) ? th->charVi[idx] : th->charEn[idx];
}

void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent) {
    int cnt = GetThemeCharCount();
    int id = ((avatarId % cnt) + cnt) % cnt;
    const ThemeDef* th = CurTheme();

    if (HasTexChar[id]) {
        Rectangle src = { 0, 0, (float)TexChars[id].width, (float)TexChars[id].height };
        Rectangle dst = { cx - radius, cy - radius, radius * 2.0f, radius * 2.0f };
        DrawTexturePro(TexChars[id], src, dst, (Vector2){0,0}, 0.0f, WHITE);
        DrawRectangleLinesEx(dst, 2.0f, accent);
        return;
    }

    // Distinct portrait backdrop tinted by theme!
    Color bgDisc = { (unsigned char)fminf(255, th->panelBg.r + 35), (unsigned char)fminf(255, th->panelBg.g + 35), (unsigned char)fminf(255, th->panelBg.b + 35), 255 };
    DrawCircleV((Vector2){ cx, cy }, radius, bgDisc);
    DrawRing((Vector2){ cx, cy }, radius - 3.0f, radius, 0, 360, 36, accent);

    // Mix character archetype by (id + theme style offset) so each theme has its own visual cast & colors!
    int arch = (id + th->styleId) % 8;
    float r = radius;
    Color helmCol = th->btnBg;
    Color trimCol = th->titleCol;

    if (arch == 0) { // Crowned / Festivity Scholar
        DrawCircleV((Vector2){ cx, cy + r * 0.14f }, r * 0.50f, (Color){ 254, 215, 170, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.55f, cy - r * 0.52f, r * 1.1f, r * 0.34f }, 0.3f, 6, helmCol);
        DrawRectangle((int)(cx - r * 0.72f), (int)(cy - r * 0.38f), (int)(r * 1.44f), (int)(r * 0.10f), trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.35f }, r * 0.10f, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    } else if (arch == 1) { // Armored Visor Knight / Mecha
        DrawCircleV((Vector2){ cx, cy + r * 0.08f }, r * 0.60f, (Color){ 148, 163, 184, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.46f, cy - r * 0.14f, r * 0.92f, r * 0.25f }, 0.4f, 4, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.02f }, r * 0.08f, trimCol);
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.02f }, r * 0.08f, trimCol);
        DrawTriangle((Vector2){ cx, cy - r * 0.86f }, (Vector2){ cx - r * 0.24f, cy - r * 0.46f }, (Vector2){ cx + r * 0.24f, cy - r * 0.46f }, accent);
    } else if (arch == 2) { // Cyber / Robot Unit
        DrawLineEx((Vector2){ cx, cy - r * 0.54f }, (Vector2){ cx, cy - r * 0.82f }, 3.0f, trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.82f }, r * 0.10f, accent);
        DrawRectangleRounded((Rectangle){ cx - r * 0.52f, cy - r * 0.50f, r * 1.04f, r * 0.94f }, 0.25f, 6, helmCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.38f, cy - r * 0.22f, r * 0.76f, r * 0.26f }, 0.3f, 4, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx - r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 56, 232, 255, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy - r * 0.09f }, r * 0.08f, (Color){ 56, 232, 255, 255 });
    } else if (arch == 3) { // Cute Beast / Fox / Cat / Lion
        DrawTriangle((Vector2){ cx - r * 0.54f, cy - r * 0.68f }, (Vector2){ cx - r * 0.52f, cy - r * 0.08f }, (Vector2){ cx - r * 0.08f, cy - r * 0.38f }, accent);
        DrawTriangle((Vector2){ cx + r * 0.54f, cy - r * 0.68f }, (Vector2){ cx + r * 0.08f, cy - r * 0.38f }, (Vector2){ cx + r * 0.52f, cy - r * 0.08f }, accent);
        DrawCircleV((Vector2){ cx, cy + r * 0.06f }, r * 0.54f, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.20f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.20f, cy - r * 0.02f }, r * 0.08f, (Color){ 30, 41, 59, 255 });
        DrawTriangle((Vector2){ cx, cy + r * 0.18f }, (Vector2){ cx - r * 0.10f, cy + r * 0.08f }, (Vector2){ cx + r * 0.10f, cy + r * 0.08f }, helmCol);
    } else if (arch == 4) { // Mystic Mage / Spirit
        DrawCircleV((Vector2){ cx, cy + r * 0.18f }, r * 0.48f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx, cy - r * 0.88f }, (Vector2){ cx - r * 0.60f, cy - r * 0.08f }, (Vector2){ cx + r * 0.60f, cy - r * 0.08f }, helmCol);
        DrawRectangleRounded((Rectangle){ cx - r * 0.66f, cy - r * 0.15f, r * 1.32f, r * 0.14f }, 0.5f, 4, trimCol);
        DrawCircleV((Vector2){ cx - r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.16f, cy + r * 0.12f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx, cy - r * 0.42f }, r * 0.09f, trimCol);
    } else if (arch == 5) { // Masked Ninja / Assassin
        DrawCircleV((Vector2){ cx, cy + r * 0.04f }, r * 0.56f, (Color){ 30, 41, 59, 255 });
        DrawRectangleRounded((Rectangle){ cx - r * 0.44f, cy - r * 0.14f, r * 0.88f, r * 0.24f }, 0.35f, 4, (Color){ 254, 215, 170, 255 });
        DrawRectangle((int)(cx - r * 0.56f), (int)(cy - r * 0.34f), (int)(r * 1.12f), (int)(r * 0.16f), accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.02f }, r * 0.07f, (Color){ 15, 23, 42, 255 });
    } else if (arch == 6) { // Royal Monarch / Pharaoh
        DrawCircleV((Vector2){ cx, cy + r * 0.12f }, r * 0.52f, (Color){ 254, 215, 170, 255 });
        DrawTriangle((Vector2){ cx - r * 0.42f, cy - r * 0.64f }, (Vector2){ cx - r * 0.48f, cy - r * 0.20f }, (Vector2){ cx - r * 0.10f, cy - r * 0.20f }, trimCol);
        DrawTriangle((Vector2){ cx, cy - r * 0.74f }, (Vector2){ cx - r * 0.22f, cy - r * 0.20f }, (Vector2){ cx + r * 0.22f, cy - r * 0.20f }, trimCol);
        DrawTriangle((Vector2){ cx + r * 0.42f, cy - r * 0.64f }, (Vector2){ cx + r * 0.10f, cy - r * 0.20f }, (Vector2){ cx + r * 0.48f, cy - r * 0.20f }, trimCol);
        DrawCircleV((Vector2){ cx, cy - r * 0.34f }, r * 0.08f, accent);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    } else { // Horned / Dragon / Viking Champion
        DrawTriangle((Vector2){ cx - r * 0.72f, cy - r * 0.62f }, (Vector2){ cx - r * 0.44f, cy - r * 0.14f }, (Vector2){ cx - r * 0.24f, cy - r * 0.42f }, trimCol);
        DrawTriangle((Vector2){ cx + r * 0.72f, cy - r * 0.62f }, (Vector2){ cx + r * 0.24f, cy - r * 0.42f }, (Vector2){ cx + r * 0.44f, cy - r * 0.14f }, trimCol);
        DrawCircleV((Vector2){ cx, cy + r * 0.08f }, r * 0.52f, helmCol);
        DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.02f }, r * 0.09f, trimCol);
        DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.02f }, r * 0.09f, trimCol);
    }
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
    int slot = -1;
    float lowestRatio = 2.0f;
    for (int i = 0; i < MAX_VICTORY_PARTICLES; i++) {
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

void ResetVictorySequence() {
    if (HasVictorySfx) {
        StopSound(SfxImpactSlash);
        StopSound(SfxVictoryFanfare);
        StopSound(SfxDefeatFanfare);
    }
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

    // 2. Trailing pixel sparks during the energy slash sweep
    if (VictorySeq.hasLine && ms >= SLASH_START_MS && ms <= SLASH_START_MS + SLASH_SWEEP_MS) {
        float t = (ms - SLASH_START_MS) / SLASH_SWEEP_MS;
        float eased = 1.0f - (1.0f - t) * (1.0f - t);
        float x1 = BOARD_ORIGIN_X + VictorySeq.winCells[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + VictorySeq.winCells[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + VictorySeq.winCells[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + VictorySeq.winCells[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float hx = x1 + (x2 - x1) * eased;
        float hy = y1 + (y2 - y1) * eased;

        VictorySeq.slashSparkAccum += dt * 110.0f;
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
        for (int k = 0; k < 5; k++) {
            float triggerMs = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (!VictorySeq.cellBurstDone[k] && ms >= triggerMs) {
                VictorySeq.cellBurstDone[k] = true;
                float cx = BOARD_ORIGIN_X + VictorySeq.winCells[k][1] * CELL_SIZE + CELL_SIZE * 0.5f;
                float cy = BOARD_ORIGIN_Y + VictorySeq.winCells[k][0] * CELL_SIZE + CELL_SIZE * 0.5f;
                for (int p = 0; p < 14; p++) {
                    float ang = (p / 14.0f) * 6.28318f + (VSeqRand01() - 0.5f) * 0.35f;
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
            for (int i = 0; i < 28; i++) SpawnModalAmbientParticle(true);
        }
        VictorySeq.modalParticleAccum += dt * 24.0f;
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
    return VictorySeq.active ? VictorySeq.shakeOffset : (Vector2){ 0.0f, 0.0f };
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
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };
    DrawCard(boardBg, th->boardBg, th->borderCol, 0.02f);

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
                    DrawRectangleLinesEx((Rectangle){ x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4 }, 2.5f, th->xCol);
                }
            }
        }
    }

    // Grid lines
    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, th->gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, th->gridCol);
    }

    // Subtle board darkening over non-winning cells after hit-stop so the 5-in-a-row pops
    if (pastHitStop) {
        DrawRectangle(BOARD_ORIGIN_X, BOARD_ORIGIN_Y, BOARD_PX, BOARD_PX, (Color){ 8, 12, 24, 96 });
        for (int k = 0; k < 5; k++) {
            int r = VictorySeq.winCells[k][0];
            int c = VictorySeq.winCells[k][1];
            int cx = BOARD_ORIGIN_X + c * CELL_SIZE;
            int cy = BOARD_ORIGIN_Y + r * CELL_SIZE;
            DrawRectangle(cx + 1, cy + 1, CELL_SIZE - 2, CELL_SIZE - 2, th->boardBg);
            float pulseStart = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (VictorySeq.elapsedMs >= pulseStart) {
                Color hiBg = bossStyle ? (Color){ 190, 24, 93, 90 } : Fade(th->titleCol, 0.34f);
                Color hiEdge = bossStyle ? (Color){ 244, 63, 94, 245 } : th->titleCol;
                DrawRectangle(cx + 1, cy + 1, CELL_SIZE - 2, CELL_SIZE - 2, hiBg);
                DrawRectangleLinesEx((Rectangle){ (float)cx + 1, (float)cy + 1, CELL_SIZE - 2, CELL_SIZE - 2 }, 2.0f, hiEdge);
            }
        }
    }

    // Pass 1: Non-winning pieces (dimmed to ~40% brightness/opacity after hit-stop)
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
            float pieceSz = ((isXPiece && HasTexX) || (!isXPiece && HasTexO)) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f);
            Color pieceTint = pastHitStop ? (Color){ 104, 104, 118, 108 } : WHITE;
            DrawPieceIconTint(isXPiece, cx, cy, pieceSz, true, pieceTint);
        }
    }

    // Pass 2: Winning 5-in-a-row energy slash & staggered domino pieces
    if (seqWinActive) {
        // Draw pixel energy slash behind/across the winning pieces starting after SLASH_START_MS
        if (VictorySeq.elapsedMs >= SLASH_START_MS) {
            float x1 = BOARD_ORIGIN_X + VictorySeq.winCells[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
            float y1 = BOARD_ORIGIN_Y + VictorySeq.winCells[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
            float x2 = BOARD_ORIGIN_X + VictorySeq.winCells[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
            float y2 = BOARD_ORIGIN_Y + VictorySeq.winCells[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
            float slashT = (VictorySeq.elapsedMs - SLASH_START_MS) / SLASH_SWEEP_MS;
            if (slashT > 1.0f) slashT = 1.0f;
            DrawPixelEnergySlash(x1, y1, x2, y2, slashT, VictorySeq.elapsedMs * 0.001f, bossStyle);
        }

        // Draw the 5 winning pieces with staggered domino pulse (1.0 -> 1.2 -> 1.0)
        for (int k = 0; k < 5; k++) {
            int r = VictorySeq.winCells[k][0];
            int c = VictorySeq.winCells[k][1];
            if (_A[r][c].c == 0) continue;
            float cx = BOARD_ORIGIN_X + c * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + r * CELL_SIZE + CELL_SIZE * 0.5f;
            bool isXPiece = (_A[r][c].c == -1);
            float baseSz = ((isXPiece && HasTexX) || (!isXPiece && HasTexO)) ? (CELL_SIZE * 0.44f) : (CELL_SIZE * 0.29f);

            float scale = 1.0f;
            float pulseStart = DOMINO_START_MS + k * DOMINO_STAGGER_MS;
            if (VictorySeq.elapsedMs >= pulseStart) {
                float localMs = VictorySeq.elapsedMs - pulseStart;
                if (localMs < DOMINO_PULSE_MS) {
                    float u = localMs / DOMINO_PULSE_MS;
                    if (u < 0.45f) scale = 1.0f + 0.22f * (u / 0.45f);
                    else scale = 1.22f - 0.22f * ((u - 0.45f) / 0.55f);
                } else {
                    // Subtle celebratory breathing pulse after domino settles
                    scale = 1.0f + 0.04f * sinf((localMs - DOMINO_PULSE_MS) * 0.007f + k * 0.6f);
                }
            }
            DrawPieceIconTint(isXPiece, cx, cy, baseSz * scale, true, WHITE);
        }

        // Crisp 1-2 frame white impact flash over the exact 5th placed piece during Hit-Stop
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
    Color accent = isX ? th->xCol : th->oCol;
    Color borderCol = isActiveTurn ? th->titleCol : th->borderCol;

    DrawCard(r, th->panelBg, borderCol, 0.06f);
    if (isActiveTurn) {
        DrawRectangleRoundedLinesEx(r, 0.06f, 8, 3.5f, th->titleCol);
    }

    // Top name plaque
    Rectangle plaque = { r.x + 28, r.y - 18, r.width - 56, 38 };
    DrawRectangleRounded(plaque, 0.2f, 6, th->btnBg);
    DrawRectangleRoundedLinesEx(plaque, 0.2f, 6, 2.0f, th->borderCol);
    DrawTextCentered(name, plaque, 18, th->btnText);

    // Avatar Portrait Box
    Rectangle avBox = { r.x + 24, r.y + 34, r.width - 48, 178 };
    DrawRectangleRounded(avBox, 0.06f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(avBox, 0.06f, 6, 2.0f, th->borderCol);
    if (!isX && GameMode == 2) {
        int bIdx = (BotMode >= 1 && BotMode <= 3) ? (BotMode - 1) : 1;
        float avRadius = HasTexBotForm[bIdx] ? 82.0f : 68.0f;
        DrawBotAvatar(BotMode, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, avRadius, accent);
    } else {
        int cnt = GetThemeCharCount();
        int normId = ((avatarId % cnt) + cnt) % cnt;
        float avRadius = HasTexChar[normId] ? 82.0f : 64.0f;
        DrawAvatar(normId, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, avRadius, accent);
    }

    // Piece icon + Turn badge (shows custom in-match piece emblem!)
    float badgeSz = ((isX && HasTexX) || (!isX && HasTexO)) ? 14.0f : 10.0f;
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

