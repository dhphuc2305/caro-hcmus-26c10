#define _CRT_SECURE_NO_WARNINGS
#include "model/model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

// Global settings & stats
int Language = 0;
bool MusicEnabled = true;
float MusicVolume = 0.7f;
int SelectedMusicIndex = 0;
int SelectedFontIndex = 0;
int SelectedThemeIndex = 0;
int MixBgThemeIdx = 1;
int MixPieceThemeIdx = 1;
int ResolutionMode = 0;     // 0: HD (1280x720), 1: Full HD (1920x1080), 2: Borderless
bool RandomMixMode = false;
int GraphicsQuality = 1;    // 0: Low, 1: Medium, 2: High
bool HighUrgencyFx = true;
bool HighCrtFx = false;
int BoardOpacityMode = 1;   // 0: 80%, 1: 90%, 2: 100%
bool ShowBoardCoords = false;
bool ShowFpsCounter = false;
bool SfxEnabled = true;
float SfxVolume = 0.80f;
bool MuteOnUnfocus = true;

GameStats Stats = {0};

// Binary file paths & format headers
static const char* SAVES_DIR         = "saves";
static const char* SETTINGS_BIN_FILE = "settings.bin";
static const char* STATS_BIN_FILE    = "stats.bin";
static const char* GAMELIST_BIN_FILE = "saves/gamelist.bin";
static const char* REPLAYS_BIN_FILE  = "replays.bin";

static const uint32_t MAGIC_SETTINGS = 0x54455343u; // "CSET"
static const uint32_t MAGIC_STATS    = 0x41545343u; // "CSTA"
static const uint32_t MAGIC_GAMELIST = 0x534C4743u; // "CGLS"
static const uint32_t MAGIC_SAVE     = 0x56415343u; // "CSAV"
static const uint32_t MAGIC_REPLAYS  = 0x4C505243u; // "CRPL"
static const uint32_t BIN_VERSION    = 1u;
static const uint32_t SAVE_VERSION   = 3u;

static bool EqualsIgnoreCase(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

static void EnsureSavesDir() {
#ifdef _WIN32
    _mkdir(SAVES_DIR);
#else
    mkdir(SAVES_DIR, 0755);
#endif
}

void BuildSaveFilePath(const char* saveName, char* outPath, int maxLen) {
    if (!saveName || !outPath || maxLen <= 0) return;
    while (*saveName && (unsigned char)*saveName <= ' ') saveName++;
    size_t len = strlen(saveName);
    while (len > 0 && (unsigned char)saveName[len - 1] <= ' ') len--;
    snprintf(outPath, (size_t)maxLen, "%s/%.*s.dat", SAVES_DIR, (int)len, saveName);
    outPath[maxLen - 1] = '\0';
}

struct SettingsBinFile {
    uint32_t magic;
    uint32_t version;
    GameConfig cfg;
};

struct StatsBinFile {
    uint32_t magic;
    uint32_t version;
    GameStats stats;
};

struct GameListBinFile {
    uint32_t magic;
    uint32_t version;
    int32_t count;
    char names[MAX_SAVES][100];
};

struct SaveBinFile {
    uint32_t magic;
    uint32_t version;
    int32_t gameMode;
    int32_t botMode;
    int32_t turnInt;
    int32_t score1;
    int32_t score2;
    int32_t step1;
    int32_t step2;
    int32_t bestOfMode;
    int32_t p1Avatar;
    int32_t p2Avatar;
    int32_t themeIndex;
    int32_t randomMixMode;
    int32_t mixBgThemeIdx;
    int32_t mixPieceThemeIdx;
    int32_t playtimeSec;
    int32_t totalMoves;
    int32_t streak1;
    int32_t streak2;
    int32_t matchDraws;
    int32_t lastMoveR;
    int32_t lastMoveC;
    char p1Name[50];
    char p2Name[50];
    char saveDate[32];
    int8_t board[BOARD_SIZE][BOARD_SIZE];
    int32_t moveCount;
    MoveRecord moves[MAX_REPLAY_MOVES];
};

struct ReplaysBinFile {
    uint32_t magic;
    uint32_t version;
    int32_t count;
    ReplayRecord items[MAX_REPLAYS];
};

static void FormatCurrentDate(char* buf, size_t bufSize) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    if (t != NULL) {
        strftime(buf, bufSize, "%Y-%m-%d %H:%M", t);
    } else {
        strncpy(buf, "N/A", bufSize - 1);
        buf[bufSize - 1] = '\0';
    }
}

// ============================================================================
// Settings Binary Storage (settings.bin)
// ============================================================================
void SaveSettings() {
    SettingsBinFile blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = MAGIC_SETTINGS;
    blob.version = BIN_VERSION;
    blob.cfg.language = Language;
    blob.cfg.musicEnabled = MusicEnabled;
    blob.cfg.musicVolume = MusicVolume;
    blob.cfg.selectedMusicIndex = SelectedMusicIndex;
    blob.cfg.selectedFontIndex = SelectedFontIndex;
    blob.cfg.selectedThemeIndex = SelectedThemeIndex;
    blob.cfg.resolutionMode = ResolutionMode;
    blob.cfg.randomMixMode = RandomMixMode;
    blob.cfg.graphicsQuality = GraphicsQuality;
    blob.cfg.highUrgencyFx = HighUrgencyFx;
    blob.cfg.boardOpacityMode = BoardOpacityMode;
    blob.cfg.sfxEnabled = SfxEnabled;
    blob.cfg.sfxVolume = SfxVolume;
    blob.cfg.muteOnUnfocus = MuteOnUnfocus;

    FILE* f = fopen(SETTINGS_BIN_FILE, "wb");
    if (f == NULL) return;
    fwrite(&blob, sizeof(blob), 1, f);
    fclose(f);
}

void LoadSettings() {
    FILE* f = fopen(SETTINGS_BIN_FILE, "rb");
    if (f != NULL) {
        SettingsBinFile blob;
        if (fread(&blob, sizeof(blob), 1, f) == 1 && blob.magic == MAGIC_SETTINGS && blob.version == BIN_VERSION) {
            Language = (blob.cfg.language == 1) ? 1 : 0;
            MusicEnabled = blob.cfg.musicEnabled;
            MusicVolume = (blob.cfg.musicVolume < 0.0f) ? 0.0f : ((blob.cfg.musicVolume > 1.0f) ? 1.0f : blob.cfg.musicVolume);
            SelectedMusicIndex = (blob.cfg.selectedMusicIndex >= 0) ? blob.cfg.selectedMusicIndex : 0;
            SelectedFontIndex = (blob.cfg.selectedFontIndex >= 0) ? blob.cfg.selectedFontIndex : 0;
            SelectedThemeIndex = (blob.cfg.selectedThemeIndex >= 0) ? blob.cfg.selectedThemeIndex : 0;
            ResolutionMode = (blob.cfg.resolutionMode >= 0 && blob.cfg.resolutionMode <= 2) ? blob.cfg.resolutionMode : 0;
            RandomMixMode = blob.cfg.randomMixMode;
            GraphicsQuality = (blob.cfg.graphicsQuality >= 0 && blob.cfg.graphicsQuality <= 2) ? blob.cfg.graphicsQuality : 1;
            HighUrgencyFx = blob.cfg.highUrgencyFx;
            BoardOpacityMode = (blob.cfg.boardOpacityMode >= 0 && blob.cfg.boardOpacityMode <= 2) ? blob.cfg.boardOpacityMode : 1;
            SfxEnabled = blob.cfg.sfxEnabled;
            SfxVolume = (blob.cfg.sfxVolume < 0.0f) ? 0.0f : ((blob.cfg.sfxVolume > 1.0f) ? 1.0f : blob.cfg.sfxVolume);
            MuteOnUnfocus = blob.cfg.muteOnUnfocus;
            HighCrtFx = false;
            ShowBoardCoords = false;
            ShowFpsCounter = false;
        }
        fclose(f);
        return;
    }

    // Optional one-time seamless migration from legacy settings.txt if present
    FILE* leg = fopen("settings.txt", "r");
    if (leg != NULL) {
        int lang = 0, music = 1, mIdx = 0, fIdx = 0, tIdx = 0, resMode = 0;
        int rndMix = 0, gfxQ = 1, urgFx = 1, crtFx = 0, bOpac = 1, bCoords = 0, showFps = 0, sfxEn = 1, muteUnf = 1;
        float vol = 0.7f, sfxVol = 0.80f;
        int readCount = fscanf(leg, "%d %d %f %d %d %d %d %d %d %d %d %d %d %d %d %f %d",
                               &lang, &music, &vol, &mIdx, &fIdx, &tIdx, &resMode,
                               &rndMix, &gfxQ, &urgFx, &crtFx, &bOpac, &bCoords, &showFps,
                               &sfxEn, &sfxVol, &muteUnf);
        fclose(leg);
        if (readCount >= 2) {
            Language = (lang == 1) ? 1 : 0;
            MusicEnabled = (music != 0);
        }
        if (readCount >= 3) MusicVolume = (vol < 0.0f) ? 0.0f : ((vol > 1.0f) ? 1.0f : vol);
        if (readCount >= 4) SelectedMusicIndex = (mIdx >= 0) ? mIdx : 0;
        if (readCount >= 5) SelectedFontIndex = (fIdx >= 0) ? fIdx : 0;
        if (readCount >= 6) SelectedThemeIndex = (tIdx >= 0) ? tIdx : 0;
        if (readCount >= 7) ResolutionMode = (resMode >= 0 && resMode <= 2) ? resMode : 0;
        if (readCount >= 8) RandomMixMode = (rndMix != 0);
        if (readCount >= 9) GraphicsQuality = (gfxQ >= 0 && gfxQ <= 2) ? gfxQ : 1;
        if (readCount >= 10) HighUrgencyFx = (urgFx != 0);
        if (readCount >= 12) BoardOpacityMode = (bOpac >= 0 && bOpac <= 2) ? bOpac : 1;
        if (readCount >= 15) SfxEnabled = (sfxEn != 0);
        if (readCount >= 16) SfxVolume = (sfxVol < 0.0f) ? 0.0f : ((sfxVol > 1.0f) ? 1.0f : sfxVol);
        if (readCount >= 17) MuteOnUnfocus = (muteUnf != 0);
        HighCrtFx = false;
        ShowBoardCoords = false;
        ShowFpsCounter = false;
        SaveSettings();
    }
}

// ============================================================================
// Statistics Binary Storage (stats.bin)
// ============================================================================
void SaveStats() {
    StatsBinFile blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = MAGIC_STATS;
    blob.version = BIN_VERSION;
    blob.stats = Stats;

    FILE* f = fopen(STATS_BIN_FILE, "wb");
    if (f == NULL) return;
    fwrite(&blob, sizeof(blob), 1, f);
    fclose(f);
}

void LoadStats() {
    FILE* f = fopen(STATS_BIN_FILE, "rb");
    if (f != NULL) {
        StatsBinFile blob;
        if (fread(&blob, sizeof(blob), 1, f) == 1 && blob.magic == MAGIC_STATS && blob.version == BIN_VERSION) {
            Stats = blob.stats;
        }
        fclose(f);
        return;
    }

    // Optional one-time migration from legacy stats.txt if present
    FILE* leg = fopen("stats.txt", "r");
    if (leg != NULL) {
        if (fscanf(leg, "%d %d %d %d %d %d %d %d %d %d %d %d",
                   &Stats.totalGames, &Stats.pvpGames, &Stats.pveGames,
                   &Stats.p1Wins, &Stats.p2Wins, &Stats.botWins, &Stats.draws,
                   &Stats.totalMoves, &Stats.totalPlaytimeSec,
                   &Stats.pveEasyWins, &Stats.pveMedWins, &Stats.pveHardWins) >= 1) {
            SaveStats();
        }
        fclose(leg);
    }
}

void ResetStats() {
    memset(&Stats, 0, sizeof(Stats));
    SaveStats();
}

void RecordMatchResult(int winner, int gameMode, int botMode, int moves, int durationSec) {
    Stats.totalGames++;
    if (gameMode == 1) Stats.pvpGames++;
    else Stats.pveGames++;

    if (winner == -1) {
        Stats.p1Wins++;
        if (gameMode == 2) {
            if (botMode == 1) Stats.pveEasyWins++;
            else if (botMode == 2) Stats.pveMedWins++;
            else Stats.pveHardWins++;
        }
    } else if (winner == 1) {
        if (gameMode == 1) Stats.p2Wins++;
        else Stats.botWins++;
    } else if (winner == 0) {
        Stats.draws++;
    }
    Stats.totalMoves += moves;
    Stats.totalPlaytimeSec += durationSec;
    SaveStats();
}

// ============================================================================
// Saved Games Binary Storage (*.dat + gamelist.bin, Max 10 Saves)
// ============================================================================
bool Existence(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (f != NULL) {
        fclose(f);
        return true;
    }
    return false;
}

static void WriteGameListBin(char list[][100], int count) {
    EnsureSavesDir();
    GameListBinFile blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = MAGIC_GAMELIST;
    blob.version = BIN_VERSION;
    if (count < 0) count = 0;
    if (count > MAX_SAVES) count = MAX_SAVES;
    blob.count = count;
    for (int i = 0; i < count; i++) {
        strncpy(blob.names[i], list[i], 99);
        blob.names[i][99] = '\0';
    }
    FILE* f = fopen(GAMELIST_BIN_FILE, "wb");
    if (f != NULL) {
        fwrite(&blob, sizeof(blob), 1, f);
        fclose(f);
    }
}

int GetSavedFileList(char list[][100], int maxFiles) {
    FILE* f = fopen(GAMELIST_BIN_FILE, "rb");
    if (f == NULL) return 0;

    GameListBinFile blob;
    int validCount = 0;
    if (fread(&blob, sizeof(blob), 1, f) == 1 && blob.magic == MAGIC_GAMELIST && blob.version == BIN_VERSION) {
        int lim = blob.count;
        if (lim > MAX_SAVES) lim = MAX_SAVES;
        if (lim > maxFiles) lim = maxFiles;
        for (int i = 0; i < lim; i++) {
            blob.names[i][99] = '\0';
            if (strlen(blob.names[i]) > 0 && Existence(blob.names[i])) {
                strncpy(list[validCount], blob.names[i], 99);
                list[validCount][99] = '\0';
                validCount++;
            }
        }
    }
    fclose(f);
    return validCount;
}

bool SaveNameExistsInList(const char* filepath, const char* ignoreFilepath) {
    char list[MAX_SAVES][100];
    int count = GetSavedFileList(list, MAX_SAVES);
    for (int i = 0; i < count; i++) {
        if (EqualsIgnoreCase(list[i], filepath)) {
            if (ignoreFilepath && strlen(ignoreFilepath) > 0 && EqualsIgnoreCase(list[i], ignoreFilepath)) {
                continue;
            }
            return true;
        }
    }
    return false;
}

bool AddSaveToList(const char* filename) {
    char list[MAX_SAVES][100];
    int count = GetSavedFileList(list, MAX_SAVES);
    for (int i = 0; i < count; i++) {
        if (EqualsIgnoreCase(list[i], filename)) {
            return true; // already registered (prevent duplicates across case variants)
        }
    }
    if (count >= MAX_SAVES) return false;
    strncpy(list[count], filename, 99);
    list[count][99] = '\0';
    count++;
    WriteGameListBin(list, count);
    return true;
}

int DeleteSaveFile(const char* filename) {
    remove(filename);
    char list[MAX_SAVES][100];
    int count = GetSavedFileList(list, MAX_SAVES);
    char kept[MAX_SAVES][100];
    int keptCount = 0;
    for (int i = 0; i < count; i++) {
        if (!EqualsIgnoreCase(list[i], filename)) {
            strncpy(kept[keptCount], list[i], 99);
            kept[keptCount][99] = '\0';
            keptCount++;
        }
    }
    WriteGameListBin(kept, keptCount);
    return 1;
}

int SaveData(const char* filename) {
    EnsureSavesDir();
    SaveBinFile blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = MAGIC_SAVE;
    blob.version = SAVE_VERSION;
    blob.gameMode = GameMode;
    blob.botMode = BotMode;
    blob.turnInt = _TURN ? 1 : 0;
    blob.score1 = Score1;
    blob.score2 = Score2;
    blob.step1 = Step1;
    blob.step2 = Step2;
    blob.bestOfMode = BestOfMode;
    blob.p1Avatar = Player1_avatar;
    blob.p2Avatar = Player2_avatar;
    blob.themeIndex = SelectedThemeIndex;
    blob.randomMixMode = RandomMixMode ? 1 : 0;
    blob.mixBgThemeIdx = MixBgThemeIdx;
    blob.mixPieceThemeIdx = MixPieceThemeIdx;
    blob.playtimeSec = MatchPlaytimeSec;
    blob.totalMoves = MatchTotalMoves;
    blob.streak1 = Streak1;
    blob.streak2 = Streak2;
    blob.matchDraws = MatchDraws;
    blob.lastMoveR = LastMoveR;
    blob.lastMoveC = LastMoveC;

    strncpy(blob.p1Name, Player1_name, sizeof(blob.p1Name) - 1);
    strncpy(blob.p2Name, Player2_name, sizeof(blob.p2Name) - 1);
    FormatCurrentDate(blob.saveDate, sizeof(blob.saveDate));

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            blob.board[i][j] = (int8_t)_A[i][j].c;
        }
    }

    int mc = CurrentMoveCount;
    if (mc < 0) mc = 0;
    if (mc > MAX_REPLAY_MOVES) mc = MAX_REPLAY_MOVES;
    blob.moveCount = mc;
    for (int k = 0; k < mc; k++) {
        blob.moves[k] = CurrentMoves[k];
    }

    FILE* f = fopen(filename, "wb");
    if (f == NULL) return 0;
    size_t written = fwrite(&blob, sizeof(blob), 1, f);
    fclose(f);
    return (written == 1) ? 1 : 0;
}

int LoadData(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (f == NULL) return 0;

    SaveBinFile blob;
    if (fread(&blob, sizeof(blob), 1, f) != 1 || blob.magic != MAGIC_SAVE || blob.version != SAVE_VERSION) {
        fclose(f);
        return 0;
    }
    fclose(f);

    ResetGame();
    GameMode = blob.gameMode;
    BotMode = blob.botMode;
    _TURN = (blob.turnInt != 0);
    Score1 = blob.score1;
    Score2 = blob.score2;
    Step1 = blob.step1;
    Step2 = blob.step2;
    BestOfMode = (blob.bestOfMode >= 0) ? blob.bestOfMode : 0;
    Player1_avatar = blob.p1Avatar;
    Player2_avatar = blob.p2Avatar;
    SelectedThemeIndex = (blob.themeIndex >= 0) ? blob.themeIndex : 0;
    RandomMixMode = (blob.randomMixMode != 0);
    MixBgThemeIdx = (blob.mixBgThemeIdx >= 0) ? blob.mixBgThemeIdx : 1;
    MixPieceThemeIdx = (blob.mixPieceThemeIdx >= 0) ? blob.mixPieceThemeIdx : 1;
    MatchPlaytimeSec = (blob.playtimeSec >= 0) ? blob.playtimeSec : 0;
    MatchTotalMoves = (blob.totalMoves >= 0) ? blob.totalMoves : (Step1 + Step2);
    Streak1 = (blob.streak1 >= 0) ? blob.streak1 : 0;
    Streak2 = (blob.streak2 >= 0) ? blob.streak2 : 0;
    MatchDraws = (blob.matchDraws >= 0) ? blob.matchDraws : 0;
    LastMoveR = blob.lastMoveR;
    LastMoveC = blob.lastMoveC;

    strncpy(Player1_name, blob.p1Name, sizeof(Player1_name) - 1);
    Player1_name[sizeof(Player1_name) - 1] = '\0';
    strncpy(Player2_name, blob.p2Name, sizeof(Player2_name) - 1);
    Player2_name[sizeof(Player2_name) - 1] = '\0';

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            _A[i][j].c = blob.board[i][j];
        }
    }

    int mc = blob.moveCount;
    if (mc < 0) mc = 0;
    if (mc > MAX_REPLAY_MOVES) mc = MAX_REPLAY_MOVES;
    CurrentMoveCount = mc;
    for (int k = 0; k < mc; k++) {
        CurrentMoves[k] = blob.moves[k];
    }

    isLoadGame = 1;
    return 1;
}

bool GetSaveMetadata(const char* filename, SaveMeta* meta) {
    if (meta == NULL) return false;
    FILE* f = fopen(filename, "rb");
    if (f == NULL) return false;

    SaveBinFile blob;
    bool ok = (fread(&blob, sizeof(blob), 1, f) == 1 && blob.magic == MAGIC_SAVE && blob.version == SAVE_VERSION);
    fclose(f);
    if (!ok) return false;

    memset(meta, 0, sizeof(SaveMeta));
    strncpy(meta->filename, filename, sizeof(meta->filename) - 1);
    meta->gameMode = blob.gameMode;
    meta->botMode = blob.botMode;
    meta->bestOfMode = blob.bestOfMode;
    meta->score1 = blob.score1;
    meta->score2 = blob.score2;
    meta->draws = (blob.matchDraws >= 0) ? blob.matchDraws : 0;
    meta->streak1 = (blob.streak1 >= 0) ? blob.streak1 : 0;
    meta->streak2 = (blob.streak2 >= 0) ? blob.streak2 : 0;
    meta->step1 = (blob.step1 >= 0) ? blob.step1 : 0;
    meta->step2 = (blob.step2 >= 0) ? blob.step2 : 0;
    meta->moveCount = (blob.moveCount >= 0) ? blob.moveCount : (meta->step1 + meta->step2);
    meta->totalMoves = (blob.totalMoves >= meta->moveCount) ? blob.totalMoves : meta->moveCount;
    meta->playtimeSec = blob.playtimeSec;
    meta->p1Avatar = blob.p1Avatar;
    meta->p2Avatar = blob.p2Avatar;
    meta->themeIndex = (blob.themeIndex >= 0) ? blob.themeIndex : 0;
    meta->randomMixMode = (blob.randomMixMode != 0);
    meta->mixBgThemeIdx = (blob.mixBgThemeIdx >= 0) ? blob.mixBgThemeIdx : 1;
    meta->mixPieceThemeIdx = (blob.mixPieceThemeIdx >= 0) ? blob.mixPieceThemeIdx : 1;
    strncpy(meta->saveDate, blob.saveDate, sizeof(meta->saveDate) - 1);
    strncpy(meta->p1Name, blob.p1Name, sizeof(meta->p1Name) - 1);
    strncpy(meta->p2Name, blob.p2Name, sizeof(meta->p2Name) - 1);
    return true;
}

// ============================================================================
// Match Replays Binary Storage (replays.bin, newest first, up to MAX_REPLAYS)
// ============================================================================
static void LoadReplaysBlob(ReplaysBinFile* outBlob) {
    memset(outBlob, 0, sizeof(*outBlob));
    outBlob->magic = MAGIC_REPLAYS;
    outBlob->version = BIN_VERSION;
    outBlob->count = 0;

    FILE* f = fopen(REPLAYS_BIN_FILE, "rb");
    if (f == NULL) return;
    ReplaysBinFile tmp;
    if (fread(&tmp, sizeof(tmp), 1, f) == 1 && tmp.magic == MAGIC_REPLAYS && tmp.version == BIN_VERSION) {
        if (tmp.count < 0) tmp.count = 0;
        if (tmp.count > MAX_REPLAYS) tmp.count = MAX_REPLAYS;
        *outBlob = tmp;
    }
    fclose(f);
}

static bool WriteReplaysBlob(const ReplaysBinFile* blob) {
    FILE* f = fopen(REPLAYS_BIN_FILE, "wb");
    if (f == NULL) return false;
    size_t w = fwrite(blob, sizeof(*blob), 1, f);
    fclose(f);
    return (w == 1);
}

bool SaveMatchReplay(int winner, bool hasWinLine, const int winLine[5][2], int durationSec) {
    if (CurrentMoveCount <= 0) return false;

    ReplaysBinFile blob;
    LoadReplaysBlob(&blob);

    // Shift existing replays down by 1 (newest always at index 0)
    int newCount = blob.count + 1;
    if (newCount > MAX_REPLAYS) newCount = MAX_REPLAYS;
    for (int i = newCount - 1; i >= 1; i--) {
        blob.items[i] = blob.items[i - 1];
    }
    blob.count = newCount;

    ReplayRecord* rec = &blob.items[0];
    memset(rec, 0, sizeof(*rec));
    rec->gameMode = GameMode;
    rec->botMode = BotMode;
    rec->bestOfMode = BestOfMode;
    rec->winner = winner;
    rec->durationSec = (durationSec >= 0) ? durationSec : 0;
    rec->p1Avatar = Player1_avatar;
    rec->p2Avatar = Player2_avatar;
    strncpy(rec->p1Name, Player1_name, sizeof(rec->p1Name) - 1);
    strncpy(rec->p2Name, Player2_name, sizeof(rec->p2Name) - 1);
    FormatCurrentDate(rec->matchDate, sizeof(rec->matchDate));
    rec->hasWinLine = (winner != 0 && hasWinLine && winLine != NULL);
    if (rec->hasWinLine) {
        for (int k = 0; k < 5; k++) {
            rec->winLine[k][0] = winLine[k][0];
            rec->winLine[k][1] = winLine[k][1];
        }
    }
    int mc = CurrentMoveCount;
    if (mc > MAX_REPLAY_MOVES) mc = MAX_REPLAY_MOVES;
    rec->moveCount = mc;
    for (int k = 0; k < mc; k++) {
        rec->moves[k] = CurrentMoves[k];
    }

    return WriteReplaysBlob(&blob);
}

int GetReplayCount() {
    ReplaysBinFile blob;
    LoadReplaysBlob(&blob);
    return blob.count;
}

bool GetReplayRecord(int index, ReplayRecord* outRec) {
    if (outRec == NULL || index < 0) return false;
    ReplaysBinFile blob;
    LoadReplaysBlob(&blob);
    if (index >= blob.count) return false;
    *outRec = blob.items[index];
    return true;
}

bool DeleteReplayRecord(int index) {
    if (index < 0) return false;
    ReplaysBinFile blob;
    LoadReplaysBlob(&blob);
    if (index >= blob.count) return false;
    for (int i = index; i < blob.count - 1; i++) {
        blob.items[i] = blob.items[i + 1];
    }
    blob.count--;
    return WriteReplaysBlob(&blob);
}

void ClearAllReplays() {
    ReplaysBinFile blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = MAGIC_REPLAYS;
    blob.version = BIN_VERSION;
    blob.count = 0;
    WriteReplaysBlob(&blob);
}
