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

static unsigned short ReadU16BE(const unsigned char* p) {
    return (unsigned short)((p[0] << 8) | p[1]);
}
static unsigned int ReadU32BE(const unsigned char* p) {
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
}

// Check if TTF cmap format 4 maps a codepoint to a non-zero glyph
static bool TtfHasCodepoint(const unsigned char* data, int dataSize, int cp) {
    if (!data || dataSize < 12 || cp > 0xFFFF) return false;
    unsigned short numTables = ReadU16BE(data + 4);
    if (12 + numTables * 16 > dataSize) return false;
    unsigned int cmapOff = 0;
    for (int i = 0; i < numTables; i++) {
        const unsigned char* t = data + 12 + i * 16;
        if (t[0] == 'c' && t[1] == 'm' && t[2] == 'a' && t[3] == 'p') {
            cmapOff = ReadU32BE(t + 8);
            break;
        }
    }
    if (cmapOff == 0 || (int)cmapOff + 4 > dataSize) return false;
    unsigned short numSub = ReadU16BE(data + cmapOff + 2);
    for (int s = 0; s < numSub; s++) {
        int so = (int)cmapOff + 4 + s * 8;
        if (so + 8 > dataSize) break;
        unsigned int subOff = cmapOff + ReadU32BE(data + so + 4);
        if ((int)subOff + 14 > dataSize) continue;
        unsigned short fmt = ReadU16BE(data + subOff);
        if (fmt == 4) {
            unsigned short segCountX2 = ReadU16BE(data + subOff + 6);
            int segCount = segCountX2 / 2;
            int endOff = (int)subOff + 14;
            int startOff = endOff + segCountX2 + 2;
            int deltaOff = startOff + segCountX2;
            int rangeOff = deltaOff + segCountX2;
            if (rangeOff + segCountX2 > dataSize) continue;
            for (int k = 0; k < segCount; k++) {
                unsigned short endC = ReadU16BE(data + endOff + k * 2);
                unsigned short startC = ReadU16BE(data + startOff + k * 2);
                if (cp >= startC && cp <= endC) {
                    if (endC == 0xFFFF) return false;
                    short idDelta = (short)ReadU16BE(data + deltaOff + k * 2);
                    unsigned short idRange = ReadU16BE(data + rangeOff + k * 2);
                    if (idRange == 0) {
                        unsigned short gid = (unsigned short)((cp + idDelta) & 0xFFFF);
                        if (gid != 0) return true;
                    } else {
                        int gOff = rangeOff + k * 2 + idRange + (cp - startC) * 2;
                        if (gOff + 2 <= dataSize) {
                            unsigned short gid = ReadU16BE(data + gOff);
                            if (gid != 0) return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

static void PutBlock(Image* img, int x, int y, int w, int h) {
    ImageDrawRectangle(img, x, y, w, h, WHITE);
}

static void SynthesizeVietGlyph(GlyphInfo* dstGlyph, const GlyphInfo* baseGlyph, const VietCharSpec* spec) {
    int bw = baseGlyph->image.width;
    int bh = baseGlyph->image.height;
    if (bw <= 0 || bh <= 0 || baseGlyph->image.data == NULL) return;

    const int padTop = 16;
    const int padBot = 8;
    const int padRight = 6;
    int nw = bw + padRight;
    int nh = bh + padTop + padBot;

    Image canvas = GenImageColor(nw, nh, BLANK);

    // Copy base glyph pixels (converting grayscale/alpha cleanly to RGBA)
    Image srcRgba = ImageCopy(baseGlyph->image);
    ImageFormat(&srcRgba, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color* srcPx = (Color*)srcRgba.data;
    Color* dstPx = (Color*)canvas.data;

    // For lowercase 'i' with upper tone mark, find dot separator row so tone replaces dot
    int eraseAboveRow = -1;
    if (spec->base == 'i' && spec->tone >= 1 && spec->tone <= 4) {
        bool seenInk = false;
        for (int y = 0; y < bh * 2 / 3; y++) {
            bool rowHasInk = false;
            for (int x = 0; x < bw; x++) {
                if (srcPx[y * bw + x].a > 32) { rowHasInk = true; break; }
            }
            if (rowHasInk) seenInk = true;
            else if (seenInk) { eraseAboveRow = y; break; }
        }
    }

    int inkMinX = bw, inkMaxX = 0, inkMinY = bh, inkMaxY = 0;
    for (int y = 0; y < bh; y++) {
        if (eraseAboveRow >= 0 && y < eraseAboveRow) continue;
        for (int x = 0; x < bw; x++) {
            Color c = srcPx[y * bw + x];
            if (c.a > 0) {
                dstPx[(y + padTop) * nw + x] = c;
                if (x < inkMinX) inkMinX = x;
                if (x > inkMaxX) inkMaxX = x;
                if (y < inkMinY) inkMinY = y;
                if (y > inkMaxY) inkMaxY = y;
            }
        }
    }
    UnloadImage(srcRgba);

    if (inkMinX > inkMaxX) { inkMinX = 0; inkMaxX = bw - 1; inkMinY = 0; inkMaxY = bh - 1; }
    int cx = (inkMinX + inkMaxX + 1) / 2;
    int topY = padTop + inkMinY;
    int botY = padTop + inkMaxY;
    int t = 3; // crisp 3px pixel-art stroke at baseSize=36

    // 1. Draw Modifier
    int toneAnchorY = topY - 2;
    int toneAnchorX = cx;

    if (spec->mod == VMOD_CIRC) { // ^
        PutBlock(&canvas, cx - 5, topY - 5, 3, 3);
        PutBlock(&canvas, cx - 3, topY - 7, 6, 3);
        PutBlock(&canvas, cx + 2, topY - 5, 3, 3);
        toneAnchorY = topY - 9;
        if (spec->tone == VTONE_ACUTE) toneAnchorX = cx + 5;
        else if (spec->tone == VTONE_GRAVE) toneAnchorX = cx - 5;
    } else if (spec->mod == VMOD_BREVE) { // u-cup
        PutBlock(&canvas, cx - 6, topY - 7, 3, 3);
        PutBlock(&canvas, cx - 3, topY - 5, 6, 3);
        PutBlock(&canvas, cx + 3, topY - 7, 3, 3);
        toneAnchorY = topY - 8;
    } else if (spec->mod == VMOD_HORN) { // right horn for O/o, U/u
        int hx = inkMaxX;
        int hy = topY + 1;
        PutBlock(&canvas, hx, hy - 3, 3, 4);
        PutBlock(&canvas, hx + 2, hy - 5, 3, 4);
        PutBlock(&canvas, hx + 1, hy - 1, 3, 3);
    } else if (spec->mod == VMOD_STROKE) { // D/d crossbar
        int barW = (inkMaxX - inkMinX) * 2 / 3 + 3;
        int barY = (spec->base == 'D') ? (topY + (botY - topY) / 2 - 1) : (topY + (botY - topY) / 3 - 1);
        int barX = (spec->base == 'D') ? inkMinX : (inkMaxX - barW + 1);
        if (barX < 0) barX = 0;
        PutBlock(&canvas, barX, barY, barW, t);
    }

    // 2. Draw Tone Mark
    if (spec->tone == VTONE_ACUTE) { // sac (/)
        PutBlock(&canvas, toneAnchorX - 2, toneAnchorY - 2, 3, 3);
        PutBlock(&canvas, toneAnchorX + 1, toneAnchorY - 5, 3, 3);
    } else if (spec->tone == VTONE_GRAVE) { // huyen (\)
        PutBlock(&canvas, toneAnchorX - 4, toneAnchorY - 5, 3, 3);
        PutBlock(&canvas, toneAnchorX - 1, toneAnchorY - 2, 3, 3);
    } else if (spec->tone == VTONE_HOOK) { // hoi (?)
        PutBlock(&canvas, toneAnchorX - 2, toneAnchorY - 7, 5, 2);
        PutBlock(&canvas, toneAnchorX + 1, toneAnchorY - 5, 2, 3);
        PutBlock(&canvas, toneAnchorX - 1, toneAnchorY - 3, 3, 2);
    } else if (spec->tone == VTONE_TILDE) { // nga (~)
        PutBlock(&canvas, toneAnchorX - 5, toneAnchorY - 4, 3, 3);
        PutBlock(&canvas, toneAnchorX - 2, toneAnchorY - 6, 3, 3);
        PutBlock(&canvas, toneAnchorX + 1, toneAnchorY - 3, 3, 3);
        PutBlock(&canvas, toneAnchorX + 3, toneAnchorY - 5, 3, 3);
    } else if (spec->tone == VTONE_DOT) { // nang (.)
        PutBlock(&canvas, cx - 2, botY + 3, 4, 4);
    }

    UnloadImage(dstGlyph->image);
    dstGlyph->image = canvas;
    dstGlyph->value = spec->cp;
    dstGlyph->offsetX = baseGlyph->offsetX;
    dstGlyph->offsetY = baseGlyph->offsetY - padTop;
    dstGlyph->advanceX = baseGlyph->advanceX + (spec->mod == VMOD_HORN ? 2 : 0);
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
            const int padding = 2;
            GlyphInfo* glyphs = LoadFontData(fileData, dataSize, baseSize, codepoints, cpCount, FONT_DEFAULT);
            if (glyphs != NULL) {
                for (int i = 0; i < VIET_SPEC_COUNT; i++) {
                    int gIdx = 95 + i;
                    if (!TtfHasCodepoint(fileData, dataSize, VIET_SPECS[i].cp)) {
                        int baseIdx = (int)VIET_SPECS[i].base - 32;
                        if (baseIdx >= 0 && baseIdx < 95) {
                            SynthesizeVietGlyph(&glyphs[gIdx], &glyphs[baseIdx], &VIET_SPECS[i]);
                        }
                    }
                }
                Rectangle* recs = NULL;
                Image atlas = GenImageFontAtlas(glyphs, &recs, cpCount, baseSize, padding, 0);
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
    }
}

void DrawTextU(const char* text, float x, float y, float fontSize, Color color) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    DrawTextEx(f, text, (Vector2){ roundf(x), roundf(y) }, fontSize, 1.0f, color);
}

float MeasureTextU(const char* text, float fontSize) {
    Font f = HasCustomFont ? ActiveFont : GetFontDefault();
    return MeasureTextEx(f, text, fontSize, 1.0f).x;
}

void DrawTextCentered(const char* text, Rectangle rect, float fontSize, Color color) {
    float tw = MeasureTextU(text, fontSize);
    float tx = rect.x + (rect.width - tw) * 0.5f;
    float ty = rect.y + (rect.height - fontSize) * 0.5f;
    DrawTextU(text, tx, ty, fontSize, color);
}

// ============================================================================
// Multi-Theme System (12 Built-in Themes + Custom Folders in themes/)
// Each theme defines: Background, X-O Pieces, UI Palette, and 6 Characters!
// ============================================================================
#define MAX_THEMES 32
#define BUILTIN_THEME_COUNT 12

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
    int styleId; // 0..11 procedural style for BG particles, X-O pieces, and characters
    char charVi[6][32];
    char charEn[6][32];
};

static ThemeDef Themes[MAX_THEMES];
int ThemeCount = 0;

// Optional custom PNG overrides per active theme (from themes/<folder>/)
static Texture2D TexBgMenu = {0};
static Texture2D TexBgGame = {0};
static Texture2D TexPieceX = {0};
static Texture2D TexPieceO = {0};
static Texture2D TexChars[6] = {{0}};
static bool HasTexBgMenu = false, HasTexBgGame = false, HasTexX = false, HasTexO = false;
static bool HasTexChar[6] = {false};

static const ThemeDef BUILTIN_THEMES[BUILTIN_THEME_COUNT] = {
    { "01_tet", "themes/01_tet", "Tết Cổ Truyền", "Lunar New Year",
      {32,18,28,255}, {64,22,20,255}, {18,10,14,215}, {44,22,24,242}, {58,30,32,238},
      {217,167,68,255}, {255,208,82,255}, {142,24,24,255}, {188,38,34,255}, {255,244,214,255},
      {255,234,238,255}, {217,167,68,215}, {210,32,32,255}, {217,140,16,255}, 0,
      {"Ông Đồ","Múa Lân","Thần Tài","Cô Tấm","Trạng Tí","Táo Quân"},
      {"Calligrapher","Lion Dancer","God of Wealth","Lady Tam","Scholar Ti","Kitchen God"} },

    { "02_knight", "themes/02_knight", "Hiệp Sĩ Hoàng Gia", "Royal Kingdom",
      {20,26,38,255}, {38,46,64,255}, {14,18,28,220}, {30,38,54,242}, {40,50,70,238},
      {196,164,100,255}, {245,214,128,255}, {52,72,110,255}, {72,98,148,255}, {248,250,252,255},
      {238,234,224,255}, {148,136,116,220}, {190,36,44,255}, {37,99,235,255}, 1,
      {"Hiệp Sĩ","Pháp Sư","Cung Thủ","Quốc Vương","Rồng Lửa","Thánh Nữ"},
      {"Knight","Wizard","Archer","King","Fire Dragon","Paladin"} },

    { "03_cyber", "themes/03_cyber", "Vũ Trụ Neon", "Cyber Neon",
      {12,10,32,255}, {28,12,48,255}, {8,6,22,225}, {20,16,44,242}, {28,22,58,238},
      {34,211,238,255}, {56,232,255,255}, {88,28,135,255}, {126,34,206,255}, {240,253,255,255},
      {18,20,42,255}, {56,189,248,145}, {244,63,160,255}, {34,211,238,255}, 2,
      {"Cyborg","Phi Hành Gia","AI Core","Chiến Binh Sao","Mecha","Hacker"},
      {"Cyborg","Astronaut","AI Core","Star Trooper","Mecha","Netrunner"} },

    { "04_ocean", "themes/04_ocean", "Đại Dương Sâu", "Deep Ocean",
      {8,32,52,255}, {14,62,88,255}, {6,22,38,220}, {12,44,68,242}, {18,58,86,238},
      {94,234,212,255}, {153,246,228,255}, {15,118,138,255}, {20,152,176,255}, {240,253,250,255},
      {224,247,250,255}, {56,168,188,200}, {244,82,72,255}, {14,116,184,255}, 3,
      {"Thủy Thủ","Tiên Cá","Cá Mập","Hải Tặc","Bạch Tuộc","Vua Biển"},
      {"Sailor","Mermaid","Shark","Pirate","Octopus","Sea King"} },

    { "05_forest", "themes/05_forest", "Rừng Nguyên Sinh", "Mystic Forest",
      {14,34,22,255}, {26,56,34,255}, {10,24,16,220}, {22,46,30,242}, {30,60,38,238},
      {163,230,112,255}, {217,249,157,255}, {38,96,52,255}, {52,128,70,255}, {247,254,231,255},
      {242,248,232,255}, {120,162,98,210}, {180,83,24,255}, {22,163,74,255}, 4,
      {"Tinh Linh","Gấu Trúc","Cáo Đỏ","Cú Đêm","Thợ Săn","Thần Rừng"},
      {"Forest Elf","Panda","Red Fox","Night Owl","Ranger","Forest Spirit"} },

    { "06_ninja", "themes/06_ninja", "Nhẫn Giả", "Shinobi Night",
      {18,18,24,255}, {38,20,28,255}, {12,12,16,225}, {28,24,32,242}, {38,32,42,238},
      {239,68,68,255}, {252,165,165,255}, {112,24,32,255}, {156,32,44,255}, {254,242,242,255},
      {238,232,228,255}, {140,124,124,210}, {30,41,59,255}, {220,38,38,255}, 5,
      {"Hắc Nhẫn","Ảnh Nhẫn","Y Nhẫn","Kiếm Khách","Hồ Ly","Đại Sư"},
      {"Black Ninja","Shadow","Medic Ninja","Samurai","Kitsune","Grandmaster"} },

    { "07_school", "themes/07_school", "Tuổi Học Trò", "School Chalkboard",
      {24,52,38,255}, {32,68,48,255}, {18,40,30,220}, {28,60,44,242}, {36,74,54,238},
      {234,196,120,255}, {254,249,195,255}, {52,98,72,255}, {68,124,92,255}, {255,255,255,255},
      {34,68,50,255}, {190,220,200,140}, {253,164,175,255}, {125,211,252,255}, 6,
      {"Lớp Trưởng","Học Bá","Sao Đỏ","Thủ Khoa","Nghệ Sĩ","Tuyển Thủ"},
      {"Class Rep","Bookworm","Prefect","Valedictorian","Artist","Varsity"} },

    { "08_candy", "themes/08_candy", "Vương Quốc Kẹo", "Candy Land",
      {68,28,62,255}, {102,42,84,255}, {52,20,48,220}, {84,36,76,242}, {104,46,92,238},
      {251,182,206,255}, {253,224,235,255}, {190,58,128,255}, {219,78,152,255}, {255,250,252,255},
      {255,245,250,255}, {244,162,198,210}, {225,29,116,255}, {234,138,28,255}, 7,
      {"Bánh Kem","Thỏ Hồng","Mèo Dâu","Gấu Kẹo","Tiên Kẹo","Hoàng Tử Bánh"},
      {"Cupcake","Pink Bunny","Berry Cat","Gummy Bear","Candy Fairy","Cake Prince"} },

    { "09_ice", "themes/09_ice", "Băng Giá Bắc Cực", "Frozen Tundra",
      {14,28,54,255}, {28,58,98,255}, {10,20,40,220}, {20,42,76,242}, {28,56,96,238},
      {147,218,255,255}, {224,242,254,255}, {36,88,148,255}, {52,116,188,255}, {240,249,255,255},
      {238,248,255,255}, {136,192,232,210}, {2,132,199,255}, {99,102,241,255}, 8,
      {"Chúa Tuyết","Cánh Cụt","Sói Trắng","Gấu Bắc Cực","Kỵ Sĩ Băng","Tinh Linh Tuyết"},
      {"Snow Queen","Penguin","White Wolf","Polar Bear","Frost Knight","Ice Spirit"} },

    { "10_lava", "themes/10_lava", "Hỏa Ngục Dung Nham", "Molten Lava",
      {28,12,10,255}, {64,20,12,255}, {18,8,8,225}, {44,16,14,242}, {58,22,18,238},
      {251,146,60,255}, {253,186,116,255}, {154,52,18,255}, {194,65,12,255}, {255,247,237,255},
      {42,24,22,255}, {180,82,42,180}, {251,146,60,255}, {250,204,21,255}, 9,
      {"Quỷ Lửa","Phượng Hoàng","Kỵ Sĩ Đen","Thợ Rèn","Rồng Lửa","Chúa Tể Lửa"},
      {"Fire Demon","Phoenix","Dark Knight","Blacksmith","Magma Dragon","Fire Lord"} },

    { "11_egypt", "themes/11_egypt", "Ai Cập Cổ Đại", "Ancient Egypt",
      {44,30,16,255}, {78,52,24,255}, {30,20,10,220}, {56,38,20,242}, {72,48,26,238},
      {234,179,68,255}, {253,224,112,255}, {146,92,28,255}, {180,116,38,255}, {254,252,232,255},
      {250,240,214,255}, {196,154,84,220}, {180,83,9,255}, {13,148,136,255}, 10,
      {"Pharaoh","Nữ Hoàng","Anubis","Nhân Sư","Tư Tế","Chiến Binh Cát"},
      {"Pharaoh","Cleopatra","Anubis","Sphinx","High Priest","Sand Warrior"} },

    { "12_retro", "themes/12_retro", "Điện Tử 4 Nút", "Retro 8-Bit",
      {16,16,28,255}, {28,24,48,255}, {10,10,18,225}, {24,24,42,242}, {34,34,58,238},
      {74,222,128,255}, {134,239,172,255}, {46,64,112,255}, {64,92,158,255}, {240,253,244,255},
      {20,24,36,255}, {74,222,128,150}, {248,113,113,255}, {250,204,21,255}, 11,
      {"Pac-Hero","Slime","Bóng Ma","Phi Công","Thợ Sửa Ống","Trùm Cuối"},
      {"Pac-Hero","Slime","Pixel Ghost","Star Pilot","Plumber","Final Boss"} }
};

static bool TryLoadTexFromDir(const char* dir, const char* stem, Texture2D* outTex) {
    char p1[300], p2[300];
    sprintf(p1, "%s/%s.png", dir, stem);
    sprintf(p2, "%s/%s.jpg", dir, stem);
    const char* found = FileExists(p1) ? p1 : (FileExists(p2) ? p2 : NULL);
    if (!found) return false;
    *outTex = LoadTexture(found);
    return (outTex->id != 0);
}

static void UnloadThemeTextures() {
    if (HasTexBgMenu) { UnloadTexture(TexBgMenu); HasTexBgMenu = false; }
    if (HasTexBgGame) { UnloadTexture(TexBgGame); HasTexBgGame = false; }
    if (HasTexX)      { UnloadTexture(TexPieceX); HasTexX = false; }
    if (HasTexO)      { UnloadTexture(TexPieceO); HasTexO = false; }
    for (int i = 0; i < 6; i++) {
        if (HasTexChar[i]) { UnloadTexture(TexChars[i]); HasTexChar[i] = false; }
    }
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
    const char* dir = Themes[SelectedThemeIndex].folder;
    if (!DirectoryExists(dir)) return;

    HasTexBgMenu = TryLoadTexFromDir(dir, "bg_menu", &TexBgMenu) || TryLoadTexFromDir(dir, "bg", &TexBgMenu);
    HasTexBgGame = TryLoadTexFromDir(dir, "bg_game", &TexBgGame) || TryLoadTexFromDir(dir, "bg", &TexBgGame);
    HasTexX = TryLoadTexFromDir(dir, "x", &TexPieceX);
    HasTexO = TryLoadTexFromDir(dir, "o", &TexPieceO);
    for (int i = 0; i < 6; i++) {
        char s1[16], s2[16];
        sprintf(s1, "char%d", i + 1);
        sprintf(s2, "av%d", i);
        HasTexChar[i] = TryLoadTexFromDir(dir, s1, &TexChars[i]) || TryLoadTexFromDir(dir, s2, &TexChars[i]);
    }
}

static const ThemeDef* CurTheme() {
    int idx = (SelectedThemeIndex >= 0 && SelectedThemeIndex < ThemeCount) ? SelectedThemeIndex : 0;
    return &Themes[idx];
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
// Window Lifecycle
// ============================================================================
void InitRaylibView() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "CARO");
    SetTargetFPS(60);
    SetExitKey(0);
    InitAudioDevice();
    ScanThemes();
    LoadSelectedTheme();
    ScanFonts();
    LoadSelectedFont();
    ScanMusic();
    if (MusicEnabled) StartBackgroundMusic();
}

void CloseRaylibView() {
    StopBackgroundMusic();
    UnloadThemeTextures();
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
void DrawPieceIcon(bool isX, float cx, float cy, float size) {
    const ThemeDef* th = CurTheme();
    if (isX && HasTexX) {
        Rectangle src = { 0, 0, (float)TexPieceX.width, (float)TexPieceX.height };
        Rectangle dst = { cx - size, cy - size, size * 2, size * 2 };
        DrawTexturePro(TexPieceX, src, dst, (Vector2){0,0}, 0.0f, WHITE);
        return;
    }
    if (!isX && HasTexO) {
        Rectangle src = { 0, 0, (float)TexPieceO.width, (float)TexPieceO.height };
        Rectangle dst = { cx - size, cy - size, size * 2, size * 2 };
        DrawTexturePro(TexPieceO, src, dst, (Vector2){0,0}, 0.0f, WHITE);
        return;
    }

    Color col = isX ? th->xCol : th->oCol;
    int st = th->styleId % 12;

    if (isX) {
        if (st == 0) { // Tet: Crossed red/bamboo seal
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawRectangle((int)(cx - 3), (int)(cy - 3), 6, 6, (Color){ 255, 214, 96, 255 });
        } else if (st == 1) { // Knight: Crossed swords with hilts
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx - size*0.8f, cy + size*0.3f }, (Vector2){ cx - size*0.3f, cy + size*0.8f }, 2.5f, GOLD);
            DrawLineEx((Vector2){ cx + size*0.8f, cy + size*0.3f }, (Vector2){ cx + size*0.3f, cy + size*0.8f }, 2.5f, GOLD);
        } else if (st == 2) { // Cyber: Neon glow X
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.0f, WHITE);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.0f, col);
        } else if (st == 5) { // Ninja: 4-blade Shuriken
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawCircleV((Vector2){ cx, cy }, 3.2f, WHITE);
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
        if (st == 0) { // Tet: Golden lucky coin (circle + square hole)
            DrawCircleV((Vector2){ cx, cy }, size * 1.05f, col);
            DrawRectangle((int)(cx - size * 0.38f), (int)(cy - size * 0.38f), (int)(size * 0.76f), (int)(size * 0.76f), th->boardBg);
            DrawRectangleLines((int)(cx - size * 0.38f), (int)(cy - size * 0.38f), (int)(size * 0.76f), (int)(size * 0.76f), (Color){ 140, 82, 10, 255 });
        } else if (st == 1) { // Knight: Royal Shield O
            DrawCircleV((Vector2){ cx, cy }, size * 1.05f, col);
            DrawRing((Vector2){ cx, cy }, size * 0.65f, size * 1.05f, 0, 360, 24, GOLD);
        } else if (st == 2) { // Cyber: Plasma ring
            DrawRing((Vector2){ cx, cy }, size * 0.55f, size * 1.15f, 0, 360, 28, Fade(col, 0.35f));
            DrawRing((Vector2){ cx, cy }, size * 0.72f, size * 1.02f, 0, 360, 28, col);
        } else if (st == 3) { // Ocean: Pearl bubble
            DrawRing((Vector2){ cx, cy }, size * 0.68f, size * 1.05f, 0, 360, 28, col);
            DrawCircleV((Vector2){ cx - size * 0.35f, cy - size * 0.35f }, size * 0.22f, WHITE);
        } else if (st == 7) { // Candy: Frosted Donut
            DrawRing((Vector2){ cx, cy }, size * 0.48f, size * 1.08f, 0, 360, 28, col);
            DrawRing((Vector2){ cx, cy }, size * 0.58f, size * 0.92f, 0, 360, 28, (Color){ 251, 113, 133, 255 });
        } else if (st == 10) { // Egypt: Sun disc of Ra
            DrawCircleV((Vector2){ cx, cy }, size * 0.52f, GOLD);
            DrawRing((Vector2){ cx, cy }, size * 0.72f, size * 1.05f, 0, 360, 28, col);
        } else {
            DrawRing((Vector2){ cx, cy }, size * 0.68f, size * 1.06f, 0, 360, 32, col);
        }
    }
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
        DrawTexturePro(TexBgGame, (Rectangle){0,0,(float)TexBgGame.width,(float)TexBgGame.height},
                       (Rectangle){0,0,SCREEN_W,SCREEN_H}, (Vector2){0,0}, 0.0f, WHITE);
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
        DrawRectangle(0, 0, 390, SCREEN_H, th->sidebarBg);
        DrawLineEx((Vector2){ 390, 0 }, (Vector2){ 390, SCREEN_H }, 3.0f, th->borderCol);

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
                DrawPieceIcon(true, bx + demoX[k][1] * cs + cs * 0.5f, by + demoX[k][0] * cs + cs * 0.5f, 9.5f);
            }
            for (int k = 0; k < 4; k++) {
                DrawPieceIcon(false, bx + demoO[k][1] * cs + cs * 0.5f, by + demoO[k][0] * cs + cs * 0.5f, 9.5f);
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
    Vector2 mp = GetMousePosition();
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
    int idx = ((id % 6) + 6) % 6;
    const ThemeDef* th = CurTheme();
    return (Language == 0) ? th->charVi[idx] : th->charEn[idx];
}

void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent) {
    int id = ((avatarId % 6) + 6) % 6;
    const ThemeDef* th = CurTheme();

    if (HasTexChar[id]) {
        DrawCircleV((Vector2){ cx, cy }, radius, th->cardBg);
        Rectangle src = { 0, 0, (float)TexChars[id].width, (float)TexChars[id].height };
        Rectangle dst = { cx - radius * 0.9f, cy - radius * 0.9f, radius * 1.8f, radius * 1.8f };
        DrawTexturePro(TexChars[id], src, dst, (Vector2){0,0}, 0.0f, WHITE);
        DrawCircleLinesV((Vector2){ cx, cy }, radius, accent);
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

// ============================================================================
// Centered Board Rendering (Themed Board + Themed X & O Pieces)
// ============================================================================
void DrawBoardRaylib(int cursorR, int cursorC, int hoverR, int hoverC, bool showWinLine, int winCoords[5][2]) {
    const ThemeDef* th = CurTheme();
    float boardPx = (float)BOARD_PX;
    Rectangle boardBg = { (float)BOARD_ORIGIN_X - 10, (float)BOARD_ORIGIN_Y - 10, boardPx + 20, boardPx + 20 };
    DrawCard(boardBg, th->boardBg, th->borderCol, 0.02f);

    // Cells & highlights
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            float x = (float)(BOARD_ORIGIN_X + j * CELL_SIZE);
            float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
            Rectangle cell = { x, y, (float)CELL_SIZE, (float)CELL_SIZE };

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

    // Grid lines
    for (int i = 0; i <= BOARD_SIZE; i++) {
        float x = (float)(BOARD_ORIGIN_X + i * CELL_SIZE);
        float y = (float)(BOARD_ORIGIN_Y + i * CELL_SIZE);
        DrawLineEx((Vector2){ x, (float)BOARD_ORIGIN_Y }, (Vector2){ x, BOARD_ORIGIN_Y + boardPx }, 1.4f, th->gridCol);
        DrawLineEx((Vector2){ (float)BOARD_ORIGIN_X, y }, (Vector2){ BOARD_ORIGIN_X + boardPx, y }, 1.4f, th->gridCol);
    }

    // Themed Pieces X and O
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c == 0) continue;
            float cx = BOARD_ORIGIN_X + j * CELL_SIZE + CELL_SIZE * 0.5f;
            float cy = BOARD_ORIGIN_Y + i * CELL_SIZE + CELL_SIZE * 0.5f;
            DrawPieceIcon(_A[i][j].c == -1, cx, cy, CELL_SIZE * 0.29f);
        }
    }

    // Winning 5-in-a-row line
    if (showWinLine) {
        float x1 = BOARD_ORIGIN_X + winCoords[0][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y1 = BOARD_ORIGIN_Y + winCoords[0][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        float x2 = BOARD_ORIGIN_X + winCoords[4][1] * CELL_SIZE + CELL_SIZE * 0.5f;
        float y2 = BOARD_ORIGIN_Y + winCoords[4][0] * CELL_SIZE + CELL_SIZE * 0.5f;
        DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x2, y2 }, 6.0f, (Color){ 16, 185, 129, 235 });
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
    Rectangle avBox = { r.x + 24, r.y + 34, r.width - 48, 175 };
    DrawRectangleRounded(avBox, 0.06f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(avBox, 0.06f, 6, 2.0f, th->borderCol);
    DrawAvatar(avatarId, avBox.x + avBox.width * 0.5f, avBox.y + avBox.height * 0.5f, 64, accent);

    // Piece icon + Turn badge
    DrawPieceIcon(isX, r.x + 48, r.y + 232, 10.0f);
    const char* turnLbl = isActiveTurn ? Tr("ĐẾN LƯỢT", "YOUR TURN") : Tr("CHỜ LƯỢT", "WAITING");
    DrawTextU(turnLbl, r.x + 72, r.y + 224, 16, isActiveTurn ? th->titleCol : (Color){ 203, 213, 225, 220 });

    // Individual Player Stats Box
    Rectangle statBox = { r.x + 18, r.y + 256, r.width - 36, r.height - 274 };
    DrawRectangleRounded(statBox, 0.08f, 6, th->cardBg);
    DrawRectangleRoundedLinesEx(statBox, 0.08f, 6, 1.5f, Fade(th->borderCol, 0.75f));

    float sy = statBox.y + 14;
    float sx = statBox.x + 14;
    float lineGap = 30;

    char line1[64], line2[64], line3[64], line4[64], line5[64];
    sprintf(line1, "%s: %d", Tr("ĐIỂM", "SCORE"), score);
    sprintf(line2, "%s: %d / %s: %d", Tr("THẮNG", "W"), score, Tr("THUA", "L"), losses);
    float winPct = (totalRounds > 0) ? (100.0f * score / totalRounds) : 0.0f;
    sprintf(line3, "%s: %.0f%%", Tr("TỈ LỆ", "WIN%"), winPct);
    sprintf(line4, "%s: %d", Tr("BƯỚC ĐI", "STEPS"), steps);
    if (targetStreak > 0) sprintf(line5, "%s: %d/%d", Tr("CHUỖI", "STREAK"), streak, targetStreak);
    else sprintf(line5, "%s: %d", Tr("CHUỖI", "STREAK"), streak);

    DrawTextU(line1, sx, sy, 16, th->titleCol);
    DrawTextU(line2, sx, sy + lineGap, 15, (Color){ 241, 245, 249, 255 });
    DrawTextU(line3, sx, sy + lineGap * 2, 15, (Color){ 134, 239, 172, 255 });
    DrawTextU(line4, sx, sy + lineGap * 3, 15, (Color){ 203, 213, 225, 255 });
    DrawTextU(line5, sx, sy + lineGap * 4, 15, (Color){ 253, 186, 116, 255 });
}
