#define _CRT_SECURE_NO_WARNINGS
#include "view/view_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ============================================================================
// Multi-Theme System (16 Built-in Themes + Custom Folders in resources/images/themes/)
// ============================================================================
static ThemeDef Themes[MAX_THEMES];
int ThemeCount = 0;

static Texture2D TexBgMenu = {0};
static Texture2D TexBgGame = {0};
static Texture2D TexPieceX = {0};
static Texture2D TexPieceO = {0};
static Texture2D TexChars[MAX_THEME_CHARS] = {{0}};
static bool HasTexBgMenu = false, HasTexBgGame = false, HasTexX = false, HasTexO = false;
static bool BgMenuHasBuiltInSidebar = false, BgGameSharesSidebarImg = false;
static bool HasTexChar[MAX_THEME_CHARS] = {false};

// 2-slot on-demand VRAM cache for Random Mix character portraits
static Texture2D TexMixAvatar[2] = {{0}};
static bool HasTexMixAvatar[2] = {false};
static int CachedMixGlobalIdx[2] = { -1, -1 };
static unsigned int MixSlotStamp[2] = { 0, 0 };
static unsigned int MixStampCounter = 1;

// Bot difficulty portrait textures
static Texture2D TexBotForms[3] = {{0}};
static bool HasTexBotForm[3] = {false};

static const ThemeDef BUILTIN_THEMES[BUILTIN_THEME_COUNT] = {
    // 0. Default Theme: 16-Bit Pixel Christmas + 12 Zodiac Animals
    { "00_christmas", "resources/images/themes/00_christmas", "Giáng Sinh (Mặc Định)", "Christmas (Default)",
      {12,16,40,255}, {20,32,62,255}, {12,18,38,222}, {16,24,48,236}, {22,34,64,238},
      {245,196,68,255}, {254,240,138,255}, {185,28,28,255}, {220,38,38,255}, {255,252,240,255},
      {246,250,255,255}, {138,164,196,215}, {220,38,38,255}, {21,128,61,255}, 99, 12 },

    // 1. JoJo's Bizarre Adventure
    { "01_jojo", "resources/images/themes/01_jojo", "JoJo's Bizarre Adventure", "JoJo's Bizarre Adventure",
      {24,14,44,255}, {48,20,76,255}, {20,12,38,225}, {30,18,54,238}, {42,24,72,238},
      {245,196,68,255}, {255,224,96,255}, {126,34,158,255}, {168,48,206,255}, {255,248,220,255},
      {250,244,255,255}, {168,124,204,210}, {168,32,200,255}, {234,179,8,255}, 10, 5 },

    // 2. Doraemon
    { "02_doraemon", "resources/images/themes/02_doraemon", "Doraemon", "Doraemon",
      {14,27,46,255}, {24,52,88,255}, {14,27,46,225}, {16,32,58,236}, {22,44,78,236},
      {245,196,81,255}, {255,224,102,255}, {2,132,199,255}, {14,165,233,255}, {255,255,255,255},
      {248,252,255,255}, {125,182,224,215}, {225,38,52,255}, {234,179,8,255}, 12, 5 },

    // 3. One Piece
    { "03_one_piece", "resources/images/themes/03_one_piece", "One Piece", "One Piece",
      {10,36,64,255}, {16,64,106,255}, {10,32,58,225}, {16,42,74,238}, {22,56,94,238},
      {245,196,81,255}, {255,224,102,255}, {185,28,28,255}, {220,38,38,255}, {255,248,224,255},
      {248,252,255,255}, {96,165,215,210}, {220,38,38,255}, {14,116,184,255}, 3, 5 },

    // 4. Naruto
    { "04_naruto", "resources/images/themes/04_naruto", "Naruto", "Naruto",
      {34,20,14,255}, {64,34,18,255}, {28,16,12,225}, {44,24,16,238}, {58,32,20,238},
      {251,146,60,255}, {253,186,116,255}, {194,65,12,255}, {234,88,12,255}, {255,247,237,255},
      {255,248,236,255}, {204,142,88,210}, {234,88,12,255}, {37,99,235,255}, 5, 5 },

    // 5. Dragon Ball
    { "05_dragon_ball", "resources/images/themes/05_dragon_ball", "Dragon Ball", "Dragon Ball",
      {14,26,48,255}, {24,48,84,255}, {14,24,44,225}, {20,34,62,238}, {28,46,80,238},
      {251,146,60,255}, {253,224,71,255}, {217,104,16,255}, {245,130,24,255}, {255,250,235,255},
      {255,250,240,255}, {168,184,212,210}, {234,88,12,255}, {2,132,199,255}, 9, 5 },

    // 6. Demon Slayer
    { "06_demon_slayer", "resources/images/themes/06_demon_slayer", "Thanh Gươm Diệt Quỷ", "Demon Slayer",
      {26,14,26,255}, {48,24,52,255}, {22,12,18,225}, {36,20,40,238}, {48,28,54,238},
      {216,180,254,255}, {243,232,255,255}, {153,27,54,255}, {190,38,72,255}, {255,244,248,255},
      {250,244,252,255}, {168,136,192,210}, {22,163,74,255}, {225,29,72,255}, 5, 5 },

    // 7. Jujutsu Kaisen
    { "07_jujutsu_kaisen", "resources/images/themes/07_jujutsu_kaisen", "Jujutsu Kaisen", "Jujutsu Kaisen",
      {14,18,28,255}, {24,30,48,255}, {12,16,26,225}, {20,26,40,238}, {28,36,56,238},
      {248,113,113,255}, {125,211,252,255}, {153,27,27,255}, {185,28,28,255}, {248,250,252,255},
      {244,248,252,255}, {148,163,184,210}, {220,38,38,255}, {14,165,233,255}, 2, 5 },

    // 8. Bleach
    { "08_bleach", "resources/images/themes/08_bleach", "Bleach", "Bleach",
      {12,18,34,255}, {22,34,62,255}, {10,16,30,225}, {18,26,48,238}, {26,38,68,238},
      {125,211,252,255}, {224,242,254,255}, {234,88,12,255}, {249,115,22,255}, {255,255,255,255},
      {242,248,255,255}, {128,164,204,210}, {234,88,12,255}, {2,132,199,255}, 1, 5 },

    // 9. Detective Conan
    { "09_conan", "resources/images/themes/09_conan", "Thám Tử Conan", "Detective Conan",
      {16,24,42,255}, {32,42,68,255}, {14,22,38,225}, {22,32,56,238}, {30,44,74,238},
      {245,196,81,255}, {254,240,138,255}, {29,78,216,255}, {37,99,235,255}, {248,250,252,255},
      {250,248,242,255}, {156,163,175,210}, {220,38,38,255}, {29,78,216,255}, 1, 5 },

    // 10. One Punch Man
    { "10_one_punch_man", "resources/images/themes/10_one_punch_man", "One Punch Man", "One Punch Man",
      {20,22,30,255}, {44,24,22,255}, {18,20,28,225}, {32,26,34,238}, {44,34,42,238},
      {250,204,21,255}, {254,240,138,255}, {185,28,28,255}, {220,38,38,255}, {255,252,235,255},
      {255,250,240,255}, {192,160,128,210}, {220,38,38,255}, {202,138,4,255}, 9, 5 },

    // 11. Black Clover
    { "11_black_clover", "resources/images/themes/11_black_clover", "Black Clover", "Black Clover",
      {22,24,34,255}, {42,36,52,255}, {18,20,30,225}, {30,32,46,238}, {42,44,62,238},
      {234,179,68,255}, {253,224,112,255}, {127,29,29,255}, {165,36,36,255}, {248,250,252,255},
      {246,244,240,255}, {148,140,132,210}, {185,28,28,255}, {22,163,74,255}, 1, 5 },

    // 12. Fairy Tail
    { "12_fairy_tail", "resources/images/themes/12_fairy_tail", "Fairy Tail", "Fairy Tail",
      {28,32,52,255}, {48,46,72,255}, {24,28,46,225}, {36,40,64,238}, {48,54,82,238},
      {251,146,60,255}, {254,215,170,255}, {225,29,72,255}, {244,63,94,255}, {255,250,250,255},
      {255,248,242,255}, {196,154,124,210}, {225,29,72,255}, {2,132,199,255}, 9, 5 },

    // 13. Fate/Grand Order
    { "13_fate_grand_order", "resources/images/themes/13_fate_grand_order", "Fate/Grand Order", "Fate/Grand Order",
      {12,18,38,255}, {26,32,62,255}, {10,16,32,225}, {18,26,52,238}, {28,38,72,238},
      {234,179,68,255}, {253,224,112,255}, {30,64,175,255}, {37,99,235,255}, {248,250,252,255},
      {246,248,255,255}, {148,163,204,210}, {185,28,28,255}, {29,78,216,255}, 1, 5 },

    // 14. Overlord
    { "14_overlord", "resources/images/themes/14_overlord", "Overlord", "Overlord",
      {22,16,28,255}, {44,24,52,255}, {18,14,24,225}, {30,22,40,238}, {42,30,56,238},
      {217,167,68,255}, {250,204,21,255}, {107,33,168,255}, {147,51,234,255}, {250,245,255,255},
      {244,238,248,255}, {152,126,176,210}, {153,27,27,255}, {126,34,206,255}, 1, 5 },

    // 15. Seven Deadly Sins
    { "15_seven_deadly_sins", "resources/images/themes/15_seven_deadly_sins", "Thất Hình Đại Tội", "Seven Deadly Sins",
      {18,34,28,255}, {32,58,42,255}, {16,28,24,225}, {24,44,36,238}, {34,60,48,238},
      {245,196,81,255}, {254,240,138,255}, {21,128,61,255}, {22,163,74,255}, {240,253,244,255},
      {248,252,244,255}, {134,176,132,210}, {185,28,28,255}, {202,138,4,255}, 4, 5 }
};

static bool IsDefaultChristmasThemeIdx(int idx) {
    return (idx >= 0 && idx < ThemeCount && strcmp(Themes[idx].id, "00_christmas") == 0);
}

static int ClampRandomMixIdx(int idx) {
    if (ThemeCount <= 1) return 0;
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

bool TryLoadTexFromDir(const char* dir, const char* stem, Texture2D* outTex, char* outFoundPath) {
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

void LoadBotTextures() {
    const char* botStems[3] = { "bot_easy", "bot_medium", "bot_hard" };
    for (int i = 0; i < 3; i++) {
        HasTexBotForm[i] = TryLoadTexFromDir("resources/images/bots", botStems[i], &TexBotForms[i], NULL);
    }
}

void UnloadBotTextures() {
    for (int i = 0; i < 3; i++) {
        if (HasTexBotForm[i]) {
            UnloadTexture(TexBotForms[i]);
            HasTexBotForm[i] = false;
        }
    }
}

void UnloadMixAvatarCache() {
    for (int i = 0; i < 2; i++) {
        if (HasTexMixAvatar[i]) {
            UnloadTexture(TexMixAvatar[i]);
            HasTexMixAvatar[i] = false;
        }
        CachedMixGlobalIdx[i] = -1;
        MixSlotStamp[i] = 0;
    }
}

void UnloadThemeTextures() {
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

    if (DirectoryExists("resources/images/themes")) {
        FilePathList items = LoadDirectoryFiles("resources/images/themes");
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

const ThemeDef* CurTheme() {
    if (ThemeCount <= 0) return &BUILTIN_THEMES[0];
    int idx = RandomMixMode ? ClampRandomMixIdx(MixBgThemeIdx) : SelectedThemeIndex;
    if (idx < 0 || idx >= ThemeCount) idx = 0;
    return &Themes[idx];
}

const ThemeDef* CurPieceTheme() {
    if (ThemeCount <= 0) return &BUILTIN_THEMES[0];
    int idx = RandomMixMode ? ClampRandomMixIdx(MixPieceThemeIdx) : SelectedThemeIndex;
    if (idx < 0 || idx >= ThemeCount) idx = 0;
    return &Themes[idx];
}

bool HasCustomPieceTex(bool isX) {
    return isX ? HasTexX : HasTexO;
}

bool HasCustomBotTex(int botMode) {
    int idx = (botMode >= 1 && botMode <= 3) ? (botMode - 1) : 1;
    return HasTexBotForm[idx];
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

    if (strcmp(pieceTh->id, "00_christmas") == 0) {
        HasTexX = false;
        HasTexO = false;
    } else if (DirectoryExists(pieceTh->folder)) {
        HasTexX = TryLoadTexFromDir(pieceTh->folder, "x", &TexPieceX, NULL);
        HasTexO = TryLoadTexFromDir(pieceTh->folder, "o", &TexPieceO, NULL);
    }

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

static void ResolveGlobalChar(int globalIdx, int* outThemeIdx, int* outCharSlot) {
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

const char* GetThemeNameByIndex(int idx) {
    if (ThemeCount <= 0) return Tr(BUILTIN_THEMES[0].nameVi, BUILTIN_THEMES[0].nameEn);
    if (idx < 0 || idx >= ThemeCount) idx = 0;
    return Tr(Themes[idx].nameVi, Themes[idx].nameEn);
}

Color GetThemePanelBg()     { return CurTheme()->panelBg; }
Color GetThemeCardBg()      { return CurTheme()->cardBg; }
Color GetThemeBorderColor() { return CurTheme()->borderCol; }
Color GetThemeTitleColor()  { return CurTheme()->titleCol; }
Color GetThemePieceColor(bool isX) { return isX ? CurPieceTheme()->xCol : CurPieceTheme()->oCol; }

// ============================================================================
// Themed Piece Renderer (Procedural 16-Bit Christmas Pixel X/O + PNG override)
// ============================================================================
static Color MulTint(Color c, Color tint) {
    return (Color){
        (unsigned char)((c.r * tint.r) / 255),
        (unsigned char)((c.g * tint.g) / 255),
        (unsigned char)((c.b * tint.b) / 255),
        (unsigned char)((c.a * tint.a) / 255)
    };
}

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

    for (int r = 0; r < 11; r++) {
        for (int c = 0; c < 11; c++) {
            if (grid[r][c] == '.') continue;
            DrawRectangle(ox + c * px - 1, oy + r * px - 1, px + 2, px + 2, outline);
        }
    }
    for (int r = 0; r < 11; r++) {
        for (int c = 0; c < 11; c++) {
            char ch = grid[r][c];
            if (ch == '.') continue;
            Color fill;
            if (isX) {
                if (ch == '1') fill = (Color){ 220, 38, 38, 255 };
                else if (ch == '2') fill = (Color){ 248, 250, 252, 255 };
                else if (ch == '3') fill = (Color){ 217, 144, 12, 255 };
                else if (ch == '4') fill = (Color){ 250, 204, 21, 255 };
                else fill = (Color){ 255, 253, 224, 255 };
            } else {
                if (ch == '1') fill = (Color){ 21, 128, 61, 255 };
                else if (ch == '2') fill = (Color){ 34, 197, 94, 255 };
                else if (ch == '3') fill = (Color){ 225, 29, 72, 255 };
                else if (ch == '4') fill = (Color){ 250, 204, 21, 255 };
                else fill = (Color){ 254, 202, 202, 255 };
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
        if (st == 12) {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 5.0f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 5.0f, col);
            DrawCircleV((Vector2){ cx, cy }, 4.0f, (Color){ 250, 204, 21, tint.a });
            DrawCircleLines((int)cx, (int)cy, 4.0f, (Color){ 15, 23, 42, tint.a });
        } else if (st == 0) {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawRectangle((int)(cx - 3), (int)(cy - 3), 6, 6, (Color){ 255, 214, 96, tint.a });
        } else if (st == 1) {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.8f, col);
            DrawLineEx((Vector2){ cx - size*0.8f, cy + size*0.3f }, (Vector2){ cx - size*0.3f, cy + size*0.8f }, 2.5f, Fade(GOLD, tint.a / 255.0f));
            DrawLineEx((Vector2){ cx + size*0.8f, cy + size*0.3f }, (Vector2){ cx + size*0.3f, cy + size*0.8f }, 2.5f, Fade(GOLD, tint.a / 255.0f));
        } else if (st == 2) {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 6.5f, Fade(col, 0.35f));
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 3.0f, tint);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 3.0f, col);
        } else if (st == 5) {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.5f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.5f, col);
            DrawCircleV((Vector2){ cx, cy }, 3.2f, tint);
        } else {
            DrawLineEx((Vector2){ cx - size, cy - size }, (Vector2){ cx + size, cy + size }, 4.4f, col);
            DrawLineEx((Vector2){ cx + size, cy - size }, (Vector2){ cx - size, cy + size }, 4.4f, col);
        }
    } else {
        if (st == 12) {
            DrawCircleV((Vector2){ cx, cy }, size * 1.06f, (Color){ (unsigned char)(250*tint.r/255), (unsigned char)(204*tint.g/255), (unsigned char)(21*tint.b/255), tint.a });
            DrawCircleLines((int)cx, (int)cy, size * 1.06f, (Color){ 146, 64, 14, tint.a });
            DrawLineEx((Vector2){ cx - size * 1.02f, cy - size * 0.12f }, (Vector2){ cx + size * 1.02f, cy - size * 0.12f }, 2.4f, (Color){ 146, 64, 14, tint.a });
            DrawCircleV((Vector2){ cx, cy + size * 0.28f }, size * 0.24f, (Color){ 68, 32, 12, tint.a });
            DrawLineEx((Vector2){ cx, cy + size * 0.45f }, (Vector2){ cx, cy + size * 0.95f }, 2.0f, (Color){ 68, 32, 12, tint.a });
        } else if (st == 1) {
            DrawCircleV((Vector2){ cx, cy }, size * 1.05f, col);
            DrawRing((Vector2){ cx, cy }, size * 0.65f, size * 1.05f, 0, 360, 24, Fade(GOLD, tint.a / 255.0f));
        } else if (st == 2) {
            DrawRing((Vector2){ cx, cy }, size * 0.55f, size * 1.15f, 0, 360, 28, Fade(col, 0.35f));
            DrawRing((Vector2){ cx, cy }, size * 0.72f, size * 1.02f, 0, 360, 28, col);
        } else if (st == 3) {
            DrawRing((Vector2){ cx, cy }, size * 0.68f, size * 1.05f, 0, 360, 28, col);
            DrawCircleV((Vector2){ cx - size * 0.35f, cy - size * 0.35f }, size * 0.22f, tint);
        } else if (st == 10) {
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
// Procedural Christmas Fallback & Tiered Ambient Theme Particles
// ============================================================================
static void DrawPixelPineTree(int cx, int baseY, int scale, bool heroLights, double t) {
    int p = scale;
    DrawRectangle(cx - p * 2, baseY - p * 4, p * 4, p * 4, (Color){ 78, 42, 20, 255 });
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
                DrawRectangle(cx - hw, ry, p * 2, p, (Color){ 226, 240, 250, 235 });
                DrawRectangle(cx + hw - p * 2, ry, p * 2, p, (Color){ 226, 240, 250, 235 });
            }
        }
    }
    if (heroLights) {
        int topY = baseY - p * 20;
        DrawRectangle(cx - p, topY - p * 2, p * 2, p * 3, (Color){ 250, 204, 21, 255 });
        DrawRectangle(cx - p * 2, topY - p, p * 4, p, (Color){ 254, 240, 138, 255 });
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
    DrawRectangle(0, 0, SCREEN_W, 220, (Color){ 9, 19, 34, 255 });
    DrawRectangle(0, 220, SCREEN_W, 200, (Color){ 13, 30, 48, 255 });
    DrawRectangle(0, 420, SCREEN_W, 200, (Color){ 16, 42, 46, 255 });
    DrawRectangle(0, 620, SCREEN_W, SCREEN_H - 620, (Color){ 18, 52, 44, 255 });

    int moonX = isMenu ? 1080 : 1120;
    int moonY = 112;
    DrawRectangle(moonX - 36, moonY - 36, 72, 72, (Color){ 254, 240, 138, 28 });
    DrawRectangle(moonX - 24, moonY - 28, 48, 56, (Color){ 254, 249, 195, 235 });
    DrawRectangle(moonX - 28, moonY - 24, 56, 48, (Color){ 254, 249, 195, 235 });

    static const int treeXs[9] = { 76, 210, 344, 496, 660, 824, 968, 1110, 1224 };
    for (int i = 0; i < 9; i++) {
        if (isMenu && treeXs[i] > 420 && treeXs[i] < 1180) continue;
        DrawPixelPineTree(treeXs[i], 722, (i % 2 == 0) ? 4 : 3, (i % 2 == 0), t + i * 0.4);
    }
    DrawRectangle(0, 722, SCREEN_W, 38, (Color){ 214, 232, 245, 245 });
    DrawRectangle(0, 722, SCREEN_W, 6, (Color){ 248, 252, 255, 255 });
}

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
            float sx = fmodf(baseX + sinf((float)t * 2.0f + (float)i) * 14.0f + (float)SCREEN_W, (float)SCREEN_W);
            float sy = (float)SCREEN_H - fmodf(baseY + (float)(t * (42.0 + (i % 3) * 12.0)), (float)SCREEN_H);
            int ix = (((int)sx) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            Color emb = (i % 2 == 0) ? (Color){ 251, 146, 60, 210 } : (Color){ 250, 204, 21, 200 };
            DrawRectangle(ix, iy, (i % 3 == 0) ? 4 : 2, (i % 3 == 0) ? 4 : 2, emb);
            if (highTwinkle) DrawRectangle(ix, iy, 2, 2, WHITE);
        } else if (st == 5) {
            float sx = fmodf(baseX + (float)(t * 22.0) + sinf((float)t * 1.8f + (float)i) * 16.0f, (float)SCREEN_W);
            float sy = fmodf(baseY + (float)(t * 30.0), (float)SCREEN_H);
            int ix = (((int)sx) / 2) * 2;
            int iy = (((int)sy) / 2) * 2;
            Color petal = (i % 2 == 0) ? (Color){ 251, 113, 133, 205 } : Fade(th->titleCol, 0.78f);
            DrawRectangle(ix, iy, 4, 2, petal);
            DrawRectangle(ix + 2, iy + 2, 2, 2, petal);
        } else {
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

    DrawAmbientThemeParticles();

    if (isMenu) {
        if (!HasTexBgMenu || !BgMenuHasBuiltInSidebar) {
            DrawRectangle(0, 0, 390, SCREEN_H, th->sidebarBg);
            DrawLineEx((Vector2){ 390, 0 }, (Vector2){ 390, SCREEN_H }, 3.0f, th->borderCol);
        }
    }
}

// ============================================================================
// Avatar Rendering (12 Zodiacs + 75 Anime + Random Mix LRU Cache + Bot Forms)
// ============================================================================
static void DrawArchetypeFallbackAvatar(const ThemeDef* th, int id, float cx, float cy, float radius, Color accent) {
    Color bgDisc = { (unsigned char)fminf(255, th->panelBg.r + 35), (unsigned char)fminf(255, th->panelBg.g + 35), (unsigned char)fminf(255, th->panelBg.b + 35), 255 };
    DrawCircleV((Vector2){ cx, cy }, radius, bgDisc);
    DrawRing((Vector2){ cx, cy }, radius - 3.0f, radius, 0, 360, 36, accent);
    float r = radius;
    DrawCircleV((Vector2){ cx, cy + r * 0.14f }, r * 0.50f, (Color){ 254, 215, 170, 255 });
    DrawRectangleRounded((Rectangle){ cx - r * 0.55f, cy - r * 0.52f, r * 1.1f, r * 0.34f }, 0.3f, 6, th->btnBg);
    DrawCircleV((Vector2){ cx - r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    DrawCircleV((Vector2){ cx + r * 0.18f, cy + r * 0.08f }, r * 0.07f, (Color){ 30, 41, 59, 255 });
    (void)id;
}

void DrawAvatar(int avatarId, float cx, float cy, float radius, Color accent) {
    if (RandomMixMode && ThemeCount > 0) {
        int total = GetTotalGlobalCharCount();
        int normGlobal = ((avatarId % total) + total) % total;
        int tIdx = 0, cSlot = 0;
        ResolveGlobalChar(normGlobal, &tIdx, &cSlot);
        const ThemeDef* cTh = &Themes[tIdx];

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

    DrawArchetypeFallbackAvatar(selTh, id, cx, cy, radius, accent);
}

const char* GetBotFormName(int botMode) {
    if (botMode == 1) return Tr("Dễ", "Easy");
    if (botMode == 3) return Tr("Khó", "Hard");
    return Tr("Trung Bình", "Medium");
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
    Rectangle frame = { cx - r, cy - r, r * 2.0f, r * 2.0f };
    DrawRectangleRounded(frame, 0.12f, 6, (Color){ 16, 20, 32, 255 });
    DrawRectangleRoundedLinesEx(frame, 0.12f, 6, 3.0f, glowCol);
    DrawRectangleRounded((Rectangle){ cx - r * 0.54f, cy - r * 0.45f, r * 1.08f, r * 0.90f }, 0.24f, 6, bodyCol);
    DrawCircleV((Vector2){ cx - r * 0.18f, cy - r * 0.07f }, r * 0.09f, glowCol);
    DrawCircleV((Vector2){ cx + r * 0.18f, cy - r * 0.07f }, r * 0.09f, glowCol);
}
