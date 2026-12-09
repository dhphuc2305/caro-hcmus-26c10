#define _CRT_SECURE_NO_WARNINGS
#include "view/view_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

// ============================================================================
// Localization & Path Helpers
// ============================================================================
const char* Tr(const char* vi, const char* en) {
    return (Language == 0) ? vi : en;
}

void ExtractFileNameOnly(const char* path, char* out, int maxLen) {
    const char* slash1 = strrchr(path, '/');
    const char* slash2 = strrchr(path, '\\');
    const char* base = path;
    if (slash1 && slash1 + 1 > base) base = slash1 + 1;
    if (slash2 && slash2 + 1 > base) base = slash2 + 1;
    strncpy(out, base, maxLen - 1);
    out[maxLen - 1] = '\0';
}

void StripFileExtension(char* name) {
    char* dot = strrchr(name, '.');
    if (dot && dot != name) *dot = '\0';
}

bool HasExtIgnoreCase(const char* path, const char* ext) {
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
static char FontPaths[MAX_FONTS][260];
char FontNames[MAX_FONTS][64];
int FontCount = 0;
static Font ActiveFont = {0};
static bool HasCustomFont = false;
static float ActiveFontScale = 1.0f;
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
    {0x00C0,'A',0,2}, {0x00C1,'A',0,1}, {0x1EA2,'A',0,3}, {0x00C3,'A',0,4}, {0x1EA0,'A',0,5},
    {0x00E0,'a',0,2}, {0x00E1,'a',0,1}, {0x1EA3,'a',0,3}, {0x00E3,'a',0,4}, {0x1EA1,'a',0,5},
    {0x0102,'A',2,0}, {0x1EB0,'A',2,2}, {0x1EAE,'A',2,1}, {0x1EB2,'A',2,3}, {0x1EB4,'A',2,4}, {0x1EB6,'A',2,5},
    {0x0103,'a',2,0}, {0x1EB1,'a',2,2}, {0x1EAF,'a',2,1}, {0x1EB3,'a',2,3}, {0x1EB5,'a',2,4}, {0x1EB7,'a',2,5},
    {0x00C2,'A',1,0}, {0x1EA6,'A',1,2}, {0x1EA4,'A',1,1}, {0x1EA8,'A',1,3}, {0x1EAA,'A',1,4}, {0x1EAC,'A',1,5},
    {0x00E2,'a',1,0}, {0x1EA7,'a',1,2}, {0x1EA5,'a',1,1}, {0x1EA9,'a',1,3}, {0x1EAB,'a',1,4}, {0x1EAD,'a',1,5},
    {0x0110,'D',4,0}, {0x0111,'d',4,0},
    {0x00C8,'E',0,2}, {0x00C9,'E',0,1}, {0x1EBA,'E',0,3}, {0x1EBC,'E',0,4}, {0x1EB8,'E',0,5},
    {0x00E8,'e',0,2}, {0x00E9,'e',0,1}, {0x1EBB,'e',0,3}, {0x1EBD,'e',0,4}, {0x1EB9,'e',0,5},
    {0x00CA,'E',1,0}, {0x1EC0,'E',1,2}, {0x1EBE,'E',1,1}, {0x1EC2,'E',1,3}, {0x1EC4,'E',1,4}, {0x1EC6,'E',1,5},
    {0x00EA,'e',1,0}, {0x1EC1,'e',1,2}, {0x1EBF,'e',1,1}, {0x1EC3,'e',1,3}, {0x1EC5,'e',1,4}, {0x1EC7,'e',1,5},
    {0x00CC,'I',0,2}, {0x00CD,'I',0,1}, {0x1EC8,'I',0,3}, {0x0128,'I',0,4}, {0x1ECA,'I',0,5},
    {0x00EC,'i',0,2}, {0x00ED,'i',0,1}, {0x1EC9,'i',0,3}, {0x0129,'i',0,4}, {0x1ECB,'i',0,5},
    {0x00D2,'O',0,2}, {0x00D3,'O',0,1}, {0x1ECE,'O',0,3}, {0x00D5,'O',0,4}, {0x1ECC,'O',0,5},
    {0x00F2,'o',0,2}, {0x00F3,'o',0,1}, {0x1ECF,'o',0,3}, {0x00F5,'o',0,4}, {0x1ECD,'o',0,5},
    {0x00D4,'O',1,0}, {0x1ED2,'O',1,2}, {0x1ED0,'O',1,1}, {0x1ED4,'O',1,3}, {0x1ED6,'O',1,4}, {0x1ED8,'O',1,5},
    {0x00F4,'o',1,0}, {0x1ED3,'o',1,2}, {0x1ED1,'o',1,1}, {0x1ED5,'o',1,3}, {0x1ED7,'o',1,4}, {0x1ED9,'o',1,5},
    {0x01A0,'O',3,0}, {0x1EDC,'O',3,2}, {0x1EDA,'O',3,1}, {0x1EDE,'O',3,3}, {0x1EE0,'O',3,4}, {0x1EE2,'O',3,5},
    {0x01A1,'o',3,0}, {0x1EDD,'o',3,2}, {0x1EDB,'o',3,1}, {0x1EDF,'o',3,3}, {0x1EE1,'o',3,4}, {0x1EE3,'o',3,5},
    {0x00D9,'U',0,2}, {0x00DA,'U',0,1}, {0x1EE6,'U',0,3}, {0x0168,'U',0,4}, {0x1EE4,'U',0,5},
    {0x00F9,'u',0,2}, {0x00FA,'u',0,1}, {0x1EE7,'u',0,3}, {0x0169,'u',0,4}, {0x1EE5,'u',0,5},
    {0x01AF,'U',3,0}, {0x1EEA,'U',3,2}, {0x1EE8,'U',3,1}, {0x1EEC,'U',3,3}, {0x1EEE,'U',3,4}, {0x1EF0,'U',3,5},
    {0x01B0,'u',3,0}, {0x1EEB,'u',3,2}, {0x1EE9,'u',3,1}, {0x1EED,'u',3,3}, {0x1EEF,'u',3,4}, {0x1EF1,'u',3,5},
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

static void SynthesizeVietGlyph(GlyphInfo* dstGlyph, const GlyphInfo* baseGlyph, const VietCharSpec* spec) {
    int bw = baseGlyph->image.width;
    int bh = baseGlyph->image.height;
    if (bw <= 0 || bh <= 0 || baseGlyph->image.data == NULL) return;

    int padTop = 14;
    int padBot = (spec->tone == VTONE_DOT) ? 9 : 2;
    int padLeft = (spec->mod == VMOD_STROKE) ? 3 : 2;
    int padRight = (spec->mod == VMOD_HORN) ? 7 : 3;

    int nw = bw + padLeft + padRight;
    int nh = bh + padTop + padBot;
    unsigned char* dst = (unsigned char*)MemAlloc(nw * nh);
    memset(dst, 0, nw * nh);

    const unsigned char* src = (const unsigned char*)baseGlyph->image.data;
    int topSolid = bh, botSolid = 0;
    for (int y = 0; y < bh; y++) {
        for (int x = 0; x < bw; x++) {
            unsigned char v = src[y * bw + x];
            dst[(y + padTop) * nw + (x + padLeft)] = v;
            if (v > 80) {
                if (y < topSolid) topSolid = y;
                if (y > botSolid) botSolid = y;
            }
        }
    }
    if (topSolid > botSolid) { topSolid = 0; botSolid = bh - 1; }

    int cx = padLeft + bw / 2;
    int topY = padTop + topSolid;
    int botY = padTop + botSolid;

    if (spec->base == 'i' && (spec->tone >= 1 && spec->tone <= 4)) {
        int cutH = (bh / 3 > 4) ? (bh / 3) : 4;
        for (int y = padTop; y < padTop + cutH && y < nh; y++) {
            for (int x = padLeft; x < padLeft + bw; x++) dst[y * nw + x] = 0;
        }
        topY = padTop + cutH + 2;
    }

    int markBaseY = topY - 2;
    if (spec->mod == VMOD_STROKE) {
        int midY = (spec->base == 'D') ? (padTop + bh / 2) : (padTop + bh / 3);
        PutGray(dst, nw, nh, 0, midY - 1, padLeft + bw / 2 + 4, 3);
    } else if (spec->mod == VMOD_CIRC) {
        PutGray(dst, nw, nh, cx - 5, markBaseY - 2, 3, 2);
        PutGray(dst, nw, nh, cx - 3, markBaseY - 4, 3, 2);
        PutGray(dst, nw, nh, cx - 1, markBaseY - 5, 3, 2);
        PutGray(dst, nw, nh, cx + 1, markBaseY - 4, 3, 2);
        PutGray(dst, nw, nh, cx + 3, markBaseY - 2, 3, 2);
        markBaseY -= 6;
    } else if (spec->mod == VMOD_BREVE) {
        PutGray(dst, nw, nh, cx - 5, markBaseY - 5, 2, 3);
        PutGray(dst, nw, nh, cx - 3, markBaseY - 3, 7, 2);
        PutGray(dst, nw, nh, cx + 4, markBaseY - 5, 2, 3);
        markBaseY -= 6;
    } else if (spec->mod == VMOD_HORN) {
        int hx = padLeft + bw - 1;
        int hy = topY;
        PutGray(dst, nw, nh, hx, hy - 1, 5, 2);
        PutGray(dst, nw, nh, hx + 3, hy, 2, 5);
        PutGray(dst, nw, nh, hx + 1, hy + 4, 3, 2);
    }

    int toneAnchorX = cx;
    int toneAnchorY = markBaseY;
    if (spec->mod == VMOD_CIRC && (spec->tone == VTONE_ACUTE || spec->tone == VTONE_GRAVE || spec->tone == VTONE_HOOK)) {
        toneAnchorY = topY - 4;
        if (spec->tone == VTONE_ACUTE) toneAnchorX = cx + 5;
        else if (spec->tone == VTONE_GRAVE) toneAnchorX = cx - 5;
        else toneAnchorX = cx + 4;
    }

    if (spec->tone == VTONE_ACUTE) {
        PutGray(dst, nw, nh, toneAnchorX - 2, toneAnchorY - 2, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 4, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX + 2, toneAnchorY - 6, 3, 2);
    } else if (spec->tone == VTONE_GRAVE) {
        PutGray(dst, nw, nh, toneAnchorX - 4, toneAnchorY - 6, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX - 2, toneAnchorY - 4, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 2, 3, 2);
    } else if (spec->tone == VTONE_HOOK) {
        PutGray(dst, nw, nh, toneAnchorX - 2, toneAnchorY - 7, 5, 2);
        PutGray(dst, nw, nh, toneAnchorX + 2, toneAnchorY - 5, 2, 2);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 3, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 1, 2, 2);
    } else if (spec->tone == VTONE_TILDE) {
        PutGray(dst, nw, nh, toneAnchorX - 5, toneAnchorY - 3, 3, 2);
        PutGray(dst, nw, nh, toneAnchorX - 3, toneAnchorY - 5, 4, 2);
        PutGray(dst, nw, nh, toneAnchorX,     toneAnchorY - 4, 4, 2);
        PutGray(dst, nw, nh, toneAnchorX + 3, toneAnchorY - 6, 3, 2);
    } else if (spec->tone == VTONE_DOT) {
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
    StripFileExtension(FontNames[FontCount]);
    FontCount++;
}

void ScanFonts() {
    FontCount = 0;
    if (DirectoryExists("resources/fonts")) {
        FilePathList allFiles = LoadDirectoryFiles("resources/fonts");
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
            for (int c = 32; c <= 126; c++) codepoints[cpCount++] = c;
            for (int i = 0; i < VIET_SPEC_COUNT; i++) codepoints[cpCount++] = VIET_SPECS[i].cp;

            const int baseSize = 36;
            const int atlasRowHeight = 68;
            const int padding = 4;
            GlyphInfo* glyphs = LoadFontData(fileData, dataSize, baseSize, codepoints, cpCount, FONT_DEFAULT);
            if (glyphs != NULL) {
                bool isNativeVietFont = (strncmp(FontNames[SelectedFontIndex], "Fz", 2) == 0 ||
                                         strncmp(FontNames[SelectedFontIndex], "FZ", 2) == 0);
                if (!isNativeVietFont) {
                    for (int i = 0; i < VIET_SPEC_COUNT; i++) {
                        int gIdx = 95 + i;
                        int baseIdx = (int)VIET_SPECS[i].base - 32;
                        if (baseIdx >= 0 && baseIdx < 95) {
                            SynthesizeVietGlyph(&glyphs[gIdx], &glyphs[baseIdx], &VIET_SPECS[i]);
                        }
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
// Window Lifecycle, Virtual Canvas & CARO Logo
// ============================================================================
static RenderTexture2D VirtualCanvas = {0};
static Texture2D TexCaroLogo = {0};
static bool HasTexCaroLogo = false;

Vector2 GetVirtualMouse() {
    Vector2 m = GetMousePosition();
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    if (sw <= 0) sw = (float)SCREEN_W;
    if (sh <= 0) sh = (float)SCREEN_H;
    return (Vector2){ m.x * (float)SCREEN_W / sw, m.y * (float)SCREEN_H / sh };
}

void ApplyResolution(int mode) {
    if (mode < 0 || mode > 2) mode = 0;
    ResolutionMode = mode;
    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon);
    int mh = GetMonitorHeight(mon);
    if (mw <= 0) mw = 1920;
    if (mh <= 0) mh = 1080;

    if (mode == 2) {
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(mw, mh);
        SetWindowPosition(0, 0);
        return;
    }

    ClearWindowState(FLAG_WINDOW_UNDECORATED);
    int targetW = (mode == 1) ? 1920 : 1280;
    int targetH = (mode == 1) ? 1080 : 720;
    int maxW = mw - 16;
    int maxH = mh - 76;
    if (targetW > maxW || targetH > maxH) {
        float scale = fminf((float)maxW / targetW, (float)maxH / targetH);
        targetW = (int)(targetW * scale);
        targetH = (int)(targetH * scale);
    }
    SetWindowSize(targetW, targetH);
    int px = (mw - targetW) / 2;
    int py = (mh - 48 - targetH) / 2;
    if (px < 0) px = 0;
    if (py < 24) py = 24;
    SetWindowPosition(px, py);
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

    if (FileExists("resources/images/asset/logo_caro.png")) {
        TexCaroLogo = LoadTexture("resources/images/asset/logo_caro.png");
        if (TexCaroLogo.id != 0) {
            SetTextureFilter(TexCaroLogo, TEXTURE_FILTER_POINT);
            HasTexCaroLogo = true;
        }
    }

    LoadBotTextures();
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
    UnloadBotTextures();
    if (HasTexCaroLogo) {
        UnloadTexture(TexCaroLogo);
        HasTexCaroLogo = false;
    }
    if (VirtualCanvas.id != 0) {
        UnloadRenderTexture(VirtualCanvas);
        VirtualCanvas.id = 0;
    }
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
// Shared UI Primitives
// ============================================================================
static bool HasButtonClipRect = false;
static Rectangle ButtonClipRect = { 0, 0, 0, 0 };

void SetButtonClipRect(Rectangle clip) {
    ButtonClipRect = clip;
    HasButtonClipRect = true;
}

void ClearButtonClipRect() {
    HasButtonClipRect = false;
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
    bool inClip = (!HasButtonClipRect || CheckCollisionPointRec(mp, ButtonClipRect));
    bool hovered = inClip && CheckCollisionPointRec(mp, r);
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

void DrawPortraitFrameGlint(Rectangle box, float phaseOffset) {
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
