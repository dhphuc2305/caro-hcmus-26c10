#ifndef CARO_MODEL_H
#define CARO_MODEL_H

#include <stdbool.h>
#include <stdint.h>

#define BOARD_SIZE 15
#define LEFT 3
#define TOP 1
#define OPTION_HIGH 2
#define OPTION_WIDTH 20
#define MAX_SAVES 10
#define MAX_REPLAYS 20
#define MAX_REPLAY_MOVES (BOARD_SIZE * BOARD_SIZE)

typedef struct _POINT {
    int x, y, c;
} _POINT;

struct MoveRecord {
    int8_t r;
    int8_t c;
    int8_t piece; // -1: X (Player 1), 1: O (Player 2 / Bot)
};

struct SaveMeta {
    char filename[100];
    int gameMode;
    int botMode;
    int bestOfMode;
    int score1;
    int score2;
    int draws;
    int streak1;
    int streak2;
    int step1;
    int step2;
    int moveCount;
    int totalMoves;
    int playtimeSec;
    int p1Avatar;
    int p2Avatar;
    int themeIndex;
    bool randomMixMode;
    int mixBgThemeIdx;
    int mixPieceThemeIdx;
    char saveDate[32];
    char p1Name[50];
    char p2Name[50];
};

struct GameStats {
    int totalGames;
    int pvpGames;
    int pveGames;
    int p1Wins;
    int p2Wins;
    int botWins;
    int draws;
    int totalMoves;
    int totalPlaytimeSec;
    int pveEasyWins;
    int pveMedWins;
    int pveHardWins;
};

struct GameConfig {
    int language;
    bool musicEnabled;
    float musicVolume;
    int selectedMusicIndex;
    int selectedFontIndex;
    int selectedThemeIndex;
    int resolutionMode;
    bool randomMixMode;
    int graphicsQuality;
    bool highUrgencyFx;
    int boardOpacityMode;
    bool sfxEnabled;
    float sfxVolume;
    bool muteOnUnfocus;
};

struct ReplayRecord {
    int gameMode;
    int botMode;
    int bestOfMode;
    int winner; // -1: P1, 1: P2/Bot, 0: Draw
    int durationSec;
    int p1Avatar;
    int p2Avatar;
    char p1Name[50];
    char p2Name[50];
    char matchDate[32];
    bool hasWinLine;
    int winLine[5][2];
    int moveCount;
    MoveRecord moves[MAX_REPLAY_MOVES];
};

// Shared game state (defined in board_logic.cpp)
extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int _COMMAND;
extern int _X, _Y;
extern int Score1, Score2, Step1, Step2;
extern int isLoadGame, GameMode, BotMode, BestOfMode;
extern int Streak1, Streak2, MatchDraws;
extern int Player1_avatar, Player2_avatar;
extern int MatchPlaytimeSec;
extern int MatchTotalMoves;
extern int LastMoveR, LastMoveC;
extern char Player1_name[50];
extern char Player2_name[50];
extern char FileName[MAX_SAVES][100];

// Move history for active round replay recording (defined in board_logic.cpp)
extern MoveRecord CurrentMoves[MAX_REPLAY_MOVES];
extern int CurrentMoveCount;

// Persistent settings & stats state (defined in storage.cpp)
extern int Language;
extern bool MusicEnabled;
extern float MusicVolume;
extern int SelectedMusicIndex;
extern int SelectedFontIndex;
extern int SelectedThemeIndex;
extern int MixBgThemeIdx;
extern int MixPieceThemeIdx;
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
extern GameStats Stats;

// board_logic.cpp
void ResetGame();
void ResetData();
void GabageCollect();
bool isfull();
bool CheckWin(int turn);
bool GetWinningLine(int turn, int outCoords[5][2]);
int WinTest();
int TestBoard();
void RecordMoveHistory(int r, int c, int piece);
int CheckBoard(int pX, int pY);
int MakeRandomMove(int* outRow, int* outCol);
int CheckTick(int pX, int pY);
void ReconstructReplayBoard(const ReplayRecord* rec, int stepCount, int outBoard[BOARD_SIZE][BOARD_SIZE], int* outLastR, int* outLastC, int* outStep1, int* outStep2);

// bot_ai.cpp
void Bot(int playerX, int playerY, int* pRow, int* pCol, int mode);

// storage.cpp (Binary persistence: settings.bin, stats.bin, gamelist.bin, replays.bin, *.dat)
void SaveSettings();
void LoadSettings();
void LoadStats();
void SaveStats();
void ResetStats();
void RecordMatchResult(int winner, int gameMode, int botMode, int moves, int durationSec);

bool Existence(const char* filename);
void BuildSaveFilePath(const char* saveName, char* outPath, int maxLen);
bool SaveNameExistsInList(const char* filepath, const char* ignoreFilepath);
int SaveData(const char* filename);
int LoadData(const char* filename);
bool GetSaveMetadata(const char* filename, SaveMeta* meta);
int GetSavedFileList(char list[][100], int maxFiles);
bool AddSaveToList(const char* filename);
int DeleteSaveFile(const char* filename);

bool SaveMatchReplay(int winner, bool hasWinLine, const int winLine[5][2], int durationSec);
int GetReplayCount();
bool GetReplayRecord(int index, ReplayRecord* outRec);
bool DeleteReplayRecord(int index);
void ClearAllReplays();

#endif // CARO_MODEL_H
