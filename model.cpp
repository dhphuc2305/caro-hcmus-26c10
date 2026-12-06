#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>
#include <time.h>

#define BOARD_SIZE 15 //Kích thước ma trận bàn cờ
#define LEFT 3 //Tọa độ trái màn hình bàn cờ
#define TOP 1 //Tọa độ trên màn hình bàn cờ
#define OPTION_HIGH 2
#define OPTION_WIDTH  20
#define MAX_SAVES 20

typedef struct _POINT { int x, y, c; } _POINT; //x: tọa độ dòng, y: tọa độ cột, c: đánh dấu
_POINT _A[BOARD_SIZE][BOARD_SIZE]; //Ma trận bàn cờ
bool _TURN; //true là lượt người thứ nhất và false là lượt người thứ hai
int _COMMAND; //Biến nhận giá trị phím người dùng nhập
int _X, _Y;

int Score1 = 0;
int Score2 = 0;
int Step1 = 0;
int Step2 = 0;
int isLoadGame = 0;
int GameMode = 1; // 1: PvP, 2: PvE
int BotMode = 2;  // 1: Dễ, 2: Trung bình, 3: Khó
int BestOfMode = 0; // 0: Tự do, N > 0: số trận thắng liên tiếp để thắng hoàn toàn
int Streak1 = 0;
int Streak2 = 0;
int MatchDraws = 0;
int Player1_avatar = 0;
int Player2_avatar = 1;
int MatchPlaytimeSec = 0;
int LastMoveR = -1;
int LastMoveC = -1;

char Player1_name[50] = "";
char Player2_name[50] = "";
char FileName[MAX_SAVES][100]; // Lưu danh sách tối đa 20 file save

int Language = 0;// 0: vietnamese, 1: eng-us
bool MusicEnabled = true;
float MusicVolume = 0.7f;
int SelectedMusicIndex = 0;
int SelectedFontIndex = 0;
int SelectedThemeIndex = 0;
int ResolutionMode = 0;     // 0: HD (1280x720), 1: Full HD (1920x1080), 2: Borderless
bool RandomMixMode = false;
int GraphicsQuality = 1;    // 0: Low, 1: Medium, 2: High
bool HighUrgencyFx = true;  // High-tier toggle: 5s countdown urgency FX
bool HighCrtFx = false;     // High-tier toggle: subtle retro CRT scanlines
int BoardOpacityMode = 1;   // 0: 80%, 1: 90%, 2: 100%
bool ShowBoardCoords = false;
bool ShowFpsCounter = false;
bool SfxEnabled = true;
float SfxVolume = 0.80f;
bool MuteOnUnfocus = true;

struct SaveMeta {
    char filename[100];
    int gameMode;
    int botMode;
    int bestOfMode;
    int score1;
    int score2;
    int playtimeSec;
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

GameStats Stats = {0};

//hàm lưu cài đặt
void SaveSettings() {
    FILE* f = fopen("settings.txt", "w");
    if (f == NULL) return;
    fprintf(f, "%d %d %.2f %d %d %d %d %d %d %d %d %d %d %d %d %.2f %d\n",
            Language, MusicEnabled ? 1 : 0, MusicVolume,
            SelectedMusicIndex, SelectedFontIndex, SelectedThemeIndex, ResolutionMode,
            RandomMixMode ? 1 : 0, GraphicsQuality, HighUrgencyFx ? 1 : 0, HighCrtFx ? 1 : 0,
            BoardOpacityMode, ShowBoardCoords ? 1 : 0, ShowFpsCounter ? 1 : 0,
            SfxEnabled ? 1 : 0, SfxVolume, MuteOnUnfocus ? 1 : 0);
    fclose(f);
}

//load setting ngôn ngữ, âm nhạc, font, chủ đề, đồ họa và SFX từ settings.txt (tương thích ngược)
void LoadSettings() {
    FILE* f = fopen("settings.txt", "r");
    if (f == NULL) return;
    int lang = 0, music = 1, mIdx = 0, fIdx = 0, tIdx = 0, resMode = 0;
    int rndMix = 0, gfxQ = 1, urgFx = 1, crtFx = 0, bOpac = 1, bCoords = 0, showFps = 0, sfxEn = 1, muteUnf = 1;
    float vol = 0.7f, sfxVol = 0.80f;
    int readCount = fscanf(f, "%d %d %f %d %d %d %d %d %d %d %d %d %d %d %d %f %d",
                           &lang, &music, &vol, &mIdx, &fIdx, &tIdx, &resMode,
                           &rndMix, &gfxQ, &urgFx, &crtFx, &bOpac, &bCoords, &showFps,
                           &sfxEn, &sfxVol, &muteUnf);
    if (readCount >= 2) {
        Language = (lang == 1) ? 1 : 0;
        MusicEnabled = (music != 0);
    }
    if (readCount >= 3) {
        if (vol < 0.0f) vol = 0.0f;
        if (vol > 1.0f) vol = 1.0f;
        MusicVolume = vol;
    }
    if (readCount >= 4) SelectedMusicIndex = (mIdx >= 0) ? mIdx : 0;
    if (readCount >= 5) SelectedFontIndex = (fIdx >= 0) ? fIdx : 0;
    if (readCount >= 6) SelectedThemeIndex = (tIdx >= 0) ? tIdx : 0;
    if (readCount >= 7) ResolutionMode = (resMode >= 0 && resMode <= 2) ? resMode : 0;
    if (readCount >= 8) RandomMixMode = (rndMix != 0);
    if (readCount >= 9) GraphicsQuality = (gfxQ >= 0 && gfxQ <= 2) ? gfxQ : 1;
    if (readCount >= 10) HighUrgencyFx = (urgFx != 0);
    if (readCount >= 11) HighCrtFx = (crtFx != 0);
    if (readCount >= 12) BoardOpacityMode = (bOpac >= 0 && bOpac <= 2) ? bOpac : 1;
    if (readCount >= 13) ShowBoardCoords = (bCoords != 0);
    if (readCount >= 14) ShowFpsCounter = (showFps != 0);
    if (readCount >= 15) SfxEnabled = (sfxEn != 0);
    if (readCount >= 16) {
        if (sfxVol < 0.0f) sfxVol = 0.0f;
        if (sfxVol > 1.0f) sfxVol = 1.0f;
        SfxVolume = sfxVol;
    }
    if (readCount >= 17) MuteOnUnfocus = (muteUnf != 0);
    fclose(f);
}

void LoadStats() {
    FILE* f = fopen("stats.txt", "r");
    if (f == NULL) return;
    fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d",
           &Stats.totalGames, &Stats.pvpGames, &Stats.pveGames,
           &Stats.p1Wins, &Stats.p2Wins, &Stats.botWins, &Stats.draws,
           &Stats.totalMoves, &Stats.totalPlaytimeSec,
           &Stats.pveEasyWins, &Stats.pveMedWins, &Stats.pveHardWins);
    fclose(f);
}

void SaveStats() {
    FILE* f = fopen("stats.txt", "w");
    if (f == NULL) return;
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d\n",
            Stats.totalGames, Stats.pvpGames, Stats.pveGames,
            Stats.p1Wins, Stats.p2Wins, Stats.botWins, Stats.draws,
            Stats.totalMoves, Stats.totalPlaytimeSec,
            Stats.pveEasyWins, Stats.pveMedWins, Stats.pveHardWins);
    fclose(f);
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

//Khởi tạo dữ liệu mặc định cho bàn cờ
void ResetGame() {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            _A[i][j].x = 4 * j + LEFT + 2;
            _A[i][j].y = 2 * i + TOP + 1;
            _A[i][j].c = 0;
        }
    }
    _TURN = true;
    _COMMAND = -1;
    Step1 = 0;
    Step2 = 0;
    LastMoveR = -1;
    LastMoveC = -1;
    int mid = BOARD_SIZE / 2;
    _X = _A[mid][mid].x;
    _Y = _A[mid][mid].y;
}

// Khởi tạo lại toàn bộ dữ liệu khi bắt đầu New Game mới hoàn toàn
void ResetData() {
    ResetGame();
    Score1 = 0;
    Score2 = 0;
    Streak1 = 0;
    Streak2 = 0;
    MatchDraws = 0;
    MatchPlaytimeSec = 0;
    isLoadGame = 0;
}

void GabageCollect(){
}

//Hàm xét đã đủ 80% quân chưa
bool isfull()
{
    int dem = 0;
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            if (_A[i][j].c != 0)
                dem++;
        }
    }
    float phan_tram = (1.0 * dem) / (BOARD_SIZE * BOARD_SIZE);
    if (phan_tram >= 0.8)
        return 1;
    return 0;
}

bool CheckWin(int turn){
    for (int i = 0; i < BOARD_SIZE; i++) {
		for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != turn) continue;
            // kiểm tra hàng ngang
			if (j <= BOARD_SIZE - 5) {
				if (_A[i][j + 1].c == turn && _A[i][j + 2].c == turn && _A[i][j + 3].c == turn && _A[i][j + 4].c == turn) {
					return true;
				}
            // kiểm tra hàng dọc    
			}
            if (i <= BOARD_SIZE - 5) {
				if (_A[i + 1][j].c == turn && _A[i + 2][j].c == turn && _A[i + 3][j].c == turn && _A[i + 4][j].c == turn) {
					return true;
				}
            }
            // kiểm tra hàng chéo chính xuống dưới phải (\)
			if (i <= BOARD_SIZE - 5 && j <= BOARD_SIZE - 5) {
				if (_A[i + 1][j + 1].c == turn && _A[i + 2][j + 2].c == turn && _A[i + 3][j + 3].c == turn && _A[i + 4][j + 4].c == turn) {
					return true;
				}
		    }
			// kiểm tra hàng chéo phụ xuống dưới trái (/)
			if (i <= BOARD_SIZE - 5 && j >= 4) {    
				if (_A[i + 1][j - 1].c == turn && _A[i + 2][j - 2].c == turn && _A[i + 3][j - 3].c == turn && _A[i + 4][j - 4].c == turn) {
					return true;
				}
			}
        }
     }
     return 0;
}

bool GetWinningLine(int turn, int outCoords[5][2]) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != turn) continue;
            if (j <= BOARD_SIZE - 5 &&
                _A[i][j + 1].c == turn && _A[i][j + 2].c == turn && _A[i][j + 3].c == turn && _A[i][j + 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i; outCoords[k][1] = j + k; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 &&
                _A[i + 1][j].c == turn && _A[i + 2][j].c == turn && _A[i + 3][j].c == turn && _A[i + 4][j].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j <= BOARD_SIZE - 5 &&
                _A[i + 1][j + 1].c == turn && _A[i + 2][j + 2].c == turn && _A[i + 3][j + 3].c == turn && _A[i + 4][j + 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j + k; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j >= 4 &&
                _A[i + 1][j - 1].c == turn && _A[i + 2][j - 2].c == turn && _A[i + 3][j - 3].c == turn && _A[i + 4][j - 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j - k; }
                return true;
            }
        }
    }
    return false;
}

int WinTest() {
	if (CheckWin(-1) == true) return -1; // Người chơi 1 thắng
	else if (CheckWin(1) == true) return 1; // Người chơi 2 thắng
	else return 0; // Chưa có ai thắng
}
    
int TestBoard()
{
    int w = WinTest();
    if (w != 0) return w;
    if (isfull() == true) return 0; //hòa
    return 2;
}

int CheckBoard(int pX, int pY)
{
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            if (_A[i][j].x == pX && _A[i][j].y == pY && _A[i][j].c == 0)
            {
                if (_TURN == true) //Lượt của người 1
                {
                    _A[i][j].c = -1;
                    Step1++;
                }
                else // Lượt của người 2
                {
                    _A[i][j].c = 1;
                    Step2++;
                }
                LastMoveR = i;
                LastMoveC = j;
                return _A[i][j].c;
            }
        }
    }
    return 0;
}

// Đánh một nước đi ngẫu nhiên khi hết thời gian lượt (30s)
int MakeRandomMove(int* outRow, int* outCol) {
    int emptyR[BOARD_SIZE * BOARD_SIZE];
    int emptyC[BOARD_SIZE * BOARD_SIZE];
    int count = 0;
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c == 0) {
                emptyR[count] = i;
                emptyC[count] = j;
                count++;
            }
        }
    }
    if (count == 0) return 0;
    int idx = rand() % count;
    int r = emptyR[idx], c = emptyC[idx];
    if (outRow) *outRow = r;
    if (outCol) *outCol = c;
    _X = _A[r][c].x;
    _Y = _A[r][c].y;
    return CheckBoard(_X, _Y);
}

int CheckTick(int pX, int pY)
{
    for (int i = 0; i < BOARD_SIZE; i++)
    {
        for (int j = 0; j < BOARD_SIZE; j++)
        {
            if (_A[i][j].x == pX && _A[i][j].y == pY)
            {
                return _A[i][j].c;
            }
        }
    }
    return 0;
}

// Kiểm tra file đã tồn tại hay chưa
bool Existence(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f != NULL) {
        fclose(f);
        return true;
    }
    return false;
}

// Lưu trạng thái bàn cờ và thông tin trận đấu ra file
int SaveData(const char* filename) {
    FILE* f = fopen(filename, "w");
    if (f == NULL) return 0;

    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char dateBuf[32] = "N/A";
    if (t != NULL) {
        strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d %H:%M", t);
    }

    fprintf(f, "%d %d %d\n", GameMode, BotMode, _TURN ? 1 : 0);
    fprintf(f, "%d %d %d %d\n", Score1, Score2, Step1, Step2);
    fprintf(f, "%s\n", Player1_name);
    fprintf(f, "%s\n", Player2_name);

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            fprintf(f, "%d ", _A[i][j].c);
        }
        fprintf(f, "\n");
    }

    // Metadata mở rộng (tương thích ngược)
    fprintf(f, "%d %d %d %d\n", BestOfMode, Player1_avatar, Player2_avatar, MatchPlaytimeSec);
    fprintf(f, "%s\n", dateBuf);
    fprintf(f, "%d %d %d\n", Streak1, Streak2, MatchDraws);
    fclose(f);
    return 1;
}

int LoadData(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) return 0;

    ResetGame(); // Thiết lập tọa độ màn hình chuẩn cho từng ô trước

    int turnInt = 1;
    if (fscanf(f, "%d %d %d\n", &GameMode, &BotMode, &turnInt) != 3) {
        fclose(f);
        return 0;
    }
    _TURN = (turnInt != 0);

    fscanf(f, "%d %d %d %d\n", &Score1, &Score2, &Step1, &Step2);

    if (fgets(Player1_name, sizeof(Player1_name), f) != NULL) {
        size_t len = strlen(Player1_name);
        while (len > 0 && (Player1_name[len - 1] == '\n' || Player1_name[len - 1] == '\r'))
            Player1_name[--len] = '\0';
    }
    if (fgets(Player2_name, sizeof(Player2_name), f) != NULL) {
        size_t len = strlen(Player2_name);
        while (len > 0 && (Player2_name[len - 1] == '\n' || Player2_name[len - 1] == '\r'))
            Player2_name[--len] = '\0';
    }

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            fscanf(f, "%d", &_A[i][j].c);
        }
    }

    BestOfMode = 0;
    Player1_avatar = 0;
    Player2_avatar = 1;
    MatchPlaytimeSec = 0;
    Streak1 = 0;
    Streak2 = 0;
    MatchDraws = 0;
    if (fscanf(f, "%d %d %d %d", &BestOfMode, &Player1_avatar, &Player2_avatar, &MatchPlaytimeSec) >= 1) {
        int ch = fgetc(f);
        while (ch != '\n' && ch != EOF) ch = fgetc(f);
        char dateLine[64];
        if (fgets(dateLine, sizeof(dateLine), f) != NULL) {
            int s1 = 0, s2 = 0, dr = 0;
            if (fscanf(f, "%d %d %d", &s1, &s2, &dr) == 3) {
                Streak1 = (s1 >= 0) ? s1 : 0;
                Streak2 = (s2 >= 0) ? s2 : 0;
                MatchDraws = (dr >= 0) ? dr : 0;
            }
        }
    }

    fclose(f);
    isLoadGame = 1;
    return 1;
}

bool GetSaveMetadata(const char* filename, SaveMeta* meta) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) return false;
    memset(meta, 0, sizeof(SaveMeta));
    strncpy(meta->filename, filename, sizeof(meta->filename) - 1);
    strcpy(meta->saveDate, "N/A");

    int turnInt = 1, s1 = 0, s2 = 0;
    if (fscanf(f, "%d %d %d\n", &meta->gameMode, &meta->botMode, &turnInt) != 3) {
        fclose(f);
        return false;
    }
    fscanf(f, "%d %d %d %d\n", &meta->score1, &meta->score2, &s1, &s2);

    if (fgets(meta->p1Name, sizeof(meta->p1Name), f) != NULL) {
        size_t len = strlen(meta->p1Name);
        while (len > 0 && (meta->p1Name[len - 1] == '\n' || meta->p1Name[len - 1] == '\r'))
            meta->p1Name[--len] = '\0';
    }
    if (fgets(meta->p2Name, sizeof(meta->p2Name), f) != NULL) {
        size_t len = strlen(meta->p2Name);
        while (len > 0 && (meta->p2Name[len - 1] == '\n' || meta->p2Name[len - 1] == '\r'))
            meta->p2Name[--len] = '\0';
    }

    int dummy = 0;
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        fscanf(f, "%d", &dummy);
    }
    int av1 = 0, av2 = 1;
    if (fscanf(f, "%d %d %d %d\n", &meta->bestOfMode, &av1, &av2, &meta->playtimeSec) >= 1) {
        if (fgets(meta->saveDate, sizeof(meta->saveDate), f) != NULL) {
            size_t len = strlen(meta->saveDate);
            while (len > 0 && (meta->saveDate[len - 1] == '\n' || meta->saveDate[len - 1] == '\r'))
                meta->saveDate[--len] = '\0';
        }
    }
    fclose(f);
    return true;
}

int GetSavedFileList(char list[][100], int maxFiles);

int DeleteSaveFile(const char* filename) {
    remove(filename);
    char list[MAX_SAVES][100];
    int count = GetSavedFileList(list, MAX_SAVES);
    FILE* f = fopen("gamelist.txt", "w");
    if (f != NULL) {
        for (int i = 0; i < count; i++) {
            if (strcmp(list[i], filename) != 0) {
                fprintf(f, "%s\n", list[i]);
            }
        }
        fclose(f);
    }
    return 1;
}

int GetSavedFileList(char list[][100], int maxFiles) {
    FILE* f = fopen("gamelist.txt", "r");
    if (f == NULL) return 0;
    int count = 0;
    char line[100];
    while (count < maxFiles && fgets(line, sizeof(line), f) != NULL) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len > 0 && Existence(line)) {
            strcpy(list[count], line);
            count++;
        }
    }
    fclose(f);
    return count;
}

#define MAX_DEPTH 3
#define MAX_CANDIDATES 12

const int dx[4] = { 0, 1, 1, 1 };
const int dy[4] = { 1, 0, 1, -1 };

typedef struct {
    int r, c;
    long score;
} MoveCandidate;

static inline bool InBoard(int r, int c) {
    return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE;
}

// Đánh giá 1 trục (d) tại ô trống (r, c) cho `player`, nhận diện cả chuỗi liền mạch lẫn chuỗi có 1 ô trống (XX_XX, X_XXX, _X_XX_, _XX_X_)
static long DanhGiaHuongTaiO(int r, int c, int player, int d, bool isAttack, int* outForcing4, int* outOpen3) {
    int dr = dx[d], dc = dy[d];
    int opp = -player;

    // Kiểm tra tổng không gian khả dụng trên trục d (nếu < 5 ô không bị chặn bởi đối thủ thì không thể tạo 5)
    int spanPos = 0, spanNeg = 0;
    for (int k = 1; k <= 4; k++) {
        int nr = r + dr * k, nc = c + dc * k;
        if (!InBoard(nr, nc) || _A[nr][nc].c == opp) break;
        spanPos++;
    }
    for (int k = 1; k <= 4; k++) {
        int nr = r - dr * k, nc = c - dc * k;
        if (!InBoard(nr, nc) || _A[nr][nc].c == opp) break;
        spanNeg++;
    }
    if (1 + spanPos + spanNeg < 5) return 0;

    // Quét hướng dương (+dr, +dc): số quân liền mạch + nhìn xuyên qua 1 ô trống
    int contigPos = 0;
    for (int k = 1; k <= 4; k++) {
        int nr = r + dr * k, nc = c + dc * k;
        if (InBoard(nr, nc) && _A[nr][nc].c == player) contigPos++;
        else break;
    }
    bool blockedPos = true;
    int afterGapPos = 0;
    bool afterBlockedPos = true;
    int pEnd = contigPos + 1;
    int pr = r + dr * pEnd, pc = c + dc * pEnd;
    if (InBoard(pr, pc) && _A[pr][pc].c == 0) {
        blockedPos = false;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dr * (pEnd + k), nc = c + dc * (pEnd + k);
            if (InBoard(nr, nc) && _A[nr][nc].c == player) afterGapPos++;
            else break;
        }
        int ar = r + dr * (pEnd + afterGapPos + 1), ac = c + dc * (pEnd + afterGapPos + 1);
        if (InBoard(ar, ac) && _A[ar][ac].c == 0) afterBlockedPos = false;
    }

    // Quét hướng âm (-dr, -dc): số quân liền mạch + nhìn xuyên qua 1 ô trống
    int contigNeg = 0;
    for (int k = 1; k <= 4; k++) {
        int nr = r - dr * k, nc = c - dc * k;
        if (InBoard(nr, nc) && _A[nr][nc].c == player) contigNeg++;
        else break;
    }
    bool blockedNeg = true;
    int afterGapNeg = 0;
    bool afterBlockedNeg = true;
    int nEnd = contigNeg + 1;
    int nrEnd = r - dr * nEnd, ncEnd = c - dc * nEnd;
    if (InBoard(nrEnd, ncEnd) && _A[nrEnd][ncEnd].c == 0) {
        blockedNeg = false;
        for (int k = 1; k <= 4; k++) {
            int nr = r - dr * (nEnd + k), nc = c - dc * (nEnd + k);
            if (InBoard(nr, nc) && _A[nr][nc].c == player) afterGapNeg++;
            else break;
        }
        int ar = r - dr * (nEnd + afterGapNeg + 1), ac = c - dc * (nEnd + afterGapNeg + 1);
        if (InBoard(ar, ac) && _A[ar][ac].c == 0) afterBlockedNeg = false;
    }

    // 1. Điểm chuỗi liền mạch tạo thành nếu đánh vào (r, c)
    int cLen = 1 + contigPos + contigNeg;
    int cBlocked = (blockedPos ? 1 : 0) + (blockedNeg ? 1 : 0);
    long contigScore = 0;
    bool contigF4 = false, contigO3 = false;

    if (cLen >= 5) {
        return isAttack ? 120000L : 95000L;
    } else if (cLen == 4) {
        if (cBlocked == 0) {
            contigScore = isAttack ? 28000L : 22000L;
            (*outForcing4) += 2;
            contigF4 = true;
        } else if (cBlocked == 1) {
            contigScore = isAttack ? 3800L : 3100L;
            (*outForcing4)++;
            contigF4 = true;
        }
    } else if (cLen == 3) {
        if (cBlocked == 0) {
            contigScore = isAttack ? 2800L : 2300L;
            (*outOpen3)++;
            contigO3 = true;
        } else if (cBlocked == 1) {
            contigScore = isAttack ? 360L : 290L;
        }
    } else if (cLen == 2) {
        if (cBlocked == 0) contigScore = isAttack ? 160L : 120L;
        else if (cBlocked == 1) contigScore = isAttack ? 32L : 24L;
    }

    // 2. Điểm mẫu gãy 1 ô trống hướng dương (ví dụ: XX_XX, X_XXX, _X_XX_, _XX_X_)
    long gPosScore = 0;
    bool gPosF4 = false, gPosO3 = false;
    if (!blockedPos && afterGapPos > 0) {
        int gLen = 1 + contigNeg + contigPos + afterGapPos;
        int gBlocked = (blockedNeg ? 1 : 0) + (afterBlockedPos ? 1 : 0);
        if (gLen >= 4) {
            // 4 quân gãy 1 ô trống luôn là nước ép thắng 1 bước khi điền vào khe trống
            if (gBlocked == 0) gPosScore = isAttack ? 3300L : 2750L;
            else if (gBlocked == 1) gPosScore = isAttack ? 3000L : 2500L;
            else gPosScore = isAttack ? 2700L : 2250L;
            gPosF4 = true;
        } else if (gLen == 3) {
            if (gBlocked == 0) { gPosScore = isAttack ? 2250L : 1900L; gPosO3 = true; }
            else if (gBlocked == 1) gPosScore = isAttack ? 260L : 210L;
        } else if (gLen == 2) {
            if (gBlocked == 0) gPosScore = isAttack ? 105L : 80L;
            else if (gBlocked == 1) gPosScore = isAttack ? 20L : 15L;
        }
    }

    // 3. Điểm mẫu gãy 1 ô trống hướng âm
    long gNegScore = 0;
    bool gNegF4 = false, gNegO3 = false;
    if (!blockedNeg && afterGapNeg > 0) {
        int gLen = 1 + contigPos + contigNeg + afterGapNeg;
        int gBlocked = (blockedPos ? 1 : 0) + (afterBlockedNeg ? 1 : 0);
        if (gLen >= 4) {
            if (gBlocked == 0) gNegScore = isAttack ? 3300L : 2750L;
            else if (gBlocked == 1) gNegScore = isAttack ? 3000L : 2500L;
            else gNegScore = isAttack ? 2700L : 2250L;
            gNegF4 = true;
        } else if (gLen == 3) {
            if (gBlocked == 0) { gNegScore = isAttack ? 2250L : 1900L; gNegO3 = true; }
            else if (gBlocked == 1) gNegScore = isAttack ? 260L : 210L;
        } else if (gLen == 2) {
            if (gBlocked == 0) gNegScore = isAttack ? 105L : 80L;
            else if (gBlocked == 1) gNegScore = isAttack ? 20L : 15L;
        }
    }

    // Nếu tạo cùng lúc 2 mẫu 4 gãy trên cùng 1 trục (vd: XX_X_XX), đó là nước kép không thể đỡ
    if (gPosF4 && gNegF4) {
        if (!contigF4) (*outForcing4) += 2;
        long dbl = gPosScore + gNegScore;
        return (dbl > contigScore) ? dbl : contigScore;
    }

    long bestGapScore = (gPosScore >= gNegScore) ? gPosScore : gNegScore;
    bool bestGapF4 = (gPosScore >= gNegScore) ? gPosF4 : gNegF4;
    bool bestGapO3 = (gPosScore >= gNegScore) ? gPosO3 : gNegO3;

    if (bestGapScore > contigScore) {
        if (bestGapF4 && !contigF4) (*outForcing4)++;
        else if (bestGapO3 && !contigO3 && !contigF4) (*outOpen3)++;
        return bestGapScore;
    }
    return contigScore;
}

static long TinhDiemTaiO(int r, int c, int player, bool isAttack) {
    long tongDiem = 0;
    int forcing4 = 0, open3 = 0;
    for (int d = 0; d < 4; d++) {
        tongDiem += DanhGiaHuongTaiO(r, c, player, d, isAttack, &forcing4, &open3);
    }
    // Thưởng chiến thuật cho nước kép (Double-4, 4+3, Double-3)
    if (forcing4 >= 2 || (forcing4 >= 1 && open3 >= 1)) {
        tongDiem += isAttack ? 16000L : 13500L;
    } else if (open3 >= 2) {
        tongDiem += isAttack ? 9000L : 7500L;
    }
    return tongDiem;
}

long TinhDiemPhongThu(int r, int c) {
    return TinhDiemTaiO(r, c, -1, false);
}

long TinhDiemTanCong(int r, int c) {
    return TinhDiemTaiO(r, c, 1, true);
}

bool KiemTraThangNhanh(int r, int c, int player) {
    for (int d = 0; d < 4; d++) {
        int count = 1;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (InBoard(nr, nc) && _A[nr][nc].c == player) count++;
            else break;
        }
        for (int k = 1; k <= 4; k++) {
            int nr = r - dx[d] * k, nc = c - dy[d] * k;
            if (InBoard(nr, nc) && _A[nr][nc].c == player) count++;
            else break;
        }
        if (count >= 5) return true;
    }
    return false;
}

// Kiểm tra nước đánh tại (r, c) có tạo ra chuỗi 4 mở 2 đầu (_XXXX_) không thể đỡ hay không
static bool TaoBonMo(int r, int c, int player) {
    for (int d = 0; d < 4; d++) {
        int pos = 0, neg = 0;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (InBoard(nr, nc) && _A[nr][nc].c == player) pos++;
            else break;
        }
        for (int k = 1; k <= 4; k++) {
            int nr = r - dx[d] * k, nc = c - dy[d] * k;
            if (InBoard(nr, nc) && _A[nr][nc].c == player) neg++;
            else break;
        }
        if (1 + pos + neg == 4) {
            int pr = r + dx[d] * (pos + 1), pc = c + dy[d] * (pos + 1);
            int nr = r - dx[d] * (neg + 1), nc = c - dy[d] * (neg + 1);
            if (InBoard(pr, pc) && _A[pr][pc].c == 0 && InBoard(nr, nc) && _A[nr][nc].c == 0) {
                return true;
            }
        }
    }
    return false;
}

// Đếm số ô trống sẽ giúp `player` thắng ngay ở lượt sau nếu hiện tại `player` đánh vào (r, c)
// >= 2: đe dọa bất khả kháng (4 mở 2 đầu, đôi 4, hoặc 4 gãy kép); == 1: nước ép 4 bắt buộc chặn
static int DemNuocThangKeTiep(int r, int c, int player) {
    _A[r][c].c = player;
    int winSpots = 0;
    for (int d = 0; d < 4; d++) {
        for (int k = -4; k <= 4; k++) {
            if (k == 0) continue;
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (InBoard(nr, nc) && _A[nr][nc].c == 0) {
                if (KiemTraThangNhanh(nr, nc, player)) {
                    winSpots++;
                    if (winSpots >= 2) {
                        _A[r][c].c = 0;
                        return winSpots;
                    }
                }
            }
        }
    }
    _A[r][c].c = 0;
    return winSpots;
}

bool CoQuanLanCan(int r, int c) {
    for (int dr = -2; dr <= 2; dr++) {
        for (int dc = -2; dc <= 2; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr, nc = c + dc;
            if (InBoard(nr, nc) && _A[nr][nc].c != 0) return true;
        }
    }
    return false;
}

// Quét 1 đường thẳng (hàng/cột/chéo) đánh giá cả chuỗi liền mạch lẫn mẫu gãy 1 ô trống không đếm trùng
static long DanhGiaMotDuong(int startR, int startC, int dr, int dc) {
    int line[BOARD_SIZE];
    int L = 0;
    int r = startR, c = startC;
    while (InBoard(r, c)) {
        line[L++] = _A[r][c].c;
        r += dr;
        c += dc;
    }
    if (L < 5) return 0;

    long lineScore = 0;
    int i = 0;
    while (i < L) {
        int p = line[i];
        if (p == 0) { i++; continue; }

        int s = i;
        while (i < L && line[i] == p) i++;
        int e = i - 1;
        int len = e - s + 1;

        bool openL = (s > 0 && line[s - 1] == 0);
        bool openR = (e + 1 < L && line[e + 1] == 0);
        int openEnds = (openL ? 1 : 0) + (openR ? 1 : 0);

        // Kiểm tra tổng khoảng trống không bị quân đối thủ chặn để loại trừ chuỗi chết
        int spanL = s;
        while (spanL > 0 && line[spanL - 1] != -p) spanL--;
        int spanR = e;
        while (spanR + 1 < L && line[spanR + 1] != -p) spanR++;
        int availSpan = spanR - spanL + 1;

        long score = 0;
        if (len >= 5) {
            score = 1000000L;
        } else if (availSpan >= 5) {
            if (len == 4) score = (openEnds == 2) ? 120000L : ((openEnds == 1) ? 14000L : 0L);
            else if (len == 3) score = (openEnds == 2) ? 9000L : ((openEnds == 1) ? 1200L : 0L);
            else if (len == 2) score = (openEnds == 2) ? 450L : ((openEnds == 1) ? 90L : 0L);
            else score = (openEnds == 2) ? 25L : ((openEnds == 1) ? 5L : 0L);
        }

        // Nhận diện mẫu gãy đúng 1 ô trống sang phải (run1 _ run2) — mỗi cặp chỉ duyệt đúng 1 lần
        if (availSpan >= 5 && e + 2 < L && line[e + 1] == 0 && line[e + 2] == p) {
            int s2 = e + 2;
            int e2 = s2;
            while (e2 + 1 < L && line[e2 + 1] == p) e2++;
            int len2 = e2 - s2 + 1;
            int gLen = len + len2;
            bool gOpenR = (e2 + 1 < L && line[e2 + 1] == 0);
            int gOpenEnds = (openL ? 1 : 0) + (gOpenR ? 1 : 0);

            if (gLen >= 4) {
                // XX_XX, X_XXX, XXX_X: nguy hiểm gần bằng 4 liền kề (cả khi 2 đầu ngoài bị chặn vẫn thắng ngay ở khe trống!)
                if (gOpenEnds == 2) score += 13000L;
                else if (gOpenEnds == 1) score += 12000L;
                else score += 11500L;
            } else if (gLen == 3) {
                // _X_XX_, _XX_X_: 3 mở gãy nguy hiểm gần bằng 3 mở liền mạch
                if (gOpenEnds == 2) score += 7200L;
                else if (gOpenEnds == 1) score += 850L;
            } else if (gLen == 2) {
                if (gOpenEnds == 2) score += 260L;
            }
        }

        if (p == 1) lineScore += score;
        else lineScore -= (score * 13) / 10; // Phạt nặng đe dọa của đối thủ vì tới lượt người chơi phản công
    }
    return lineScore;
}

long DanhGiaBanCo() {
    long totalScore = 0;
    // 15 hàng ngang
    for (int r = 0; r < BOARD_SIZE; r++) totalScore += DanhGiaMotDuong(r, 0, 0, 1);
    // 15 cột dọc
    for (int c = 0; c < BOARD_SIZE; c++) totalScore += DanhGiaMotDuong(0, c, 1, 0);
    // Đường chéo chính (\) có độ dài >= 5
    for (int r = 0; r <= BOARD_SIZE - 5; r++) totalScore += DanhGiaMotDuong(r, 0, 1, 1);
    for (int c = 1; c <= BOARD_SIZE - 5; c++) totalScore += DanhGiaMotDuong(0, c, 1, 1);
    // Đường chéo phụ (/) có độ dài >= 5
    for (int c = 4; c < BOARD_SIZE; c++) totalScore += DanhGiaMotDuong(0, c, 1, -1);
    for (int r = 1; r <= BOARD_SIZE - 5; r++) totalScore += DanhGiaMotDuong(r, BOARD_SIZE - 1, 1, -1);
    return totalScore;
}

int SinhNuocDi(MoveCandidate list[]) {
    MoveCandidate temp[BOARD_SIZE * BOARD_SIZE];
    int count = 0;
    int mid = BOARD_SIZE / 2;

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c == 0 && CoQuanLanCan(i, j)) {
                long aScore = TinhDiemTanCong(i, j);
                long dScore = TinhDiemPhongThu(i, j);
                long centerBonus = (long)(BOARD_SIZE - abs(i - mid) - abs(j - mid));
                temp[count].r = i;
                temp[count].c = j;
                temp[count].score = ((aScore > dScore) ? (aScore + dScore / 2) : (dScore + aScore / 2)) + centerBonus;
                count++;
            }
        }
    }

    int limit = (count < MAX_CANDIDATES) ? count : MAX_CANDIDATES;
    for (int i = 0; i < limit; i++) {
        int maxIdx = i;
        for (int j = i + 1; j < count; j++) {
            if (temp[j].score > temp[maxIdx].score) maxIdx = j;
        }
        MoveCandidate swap = temp[i];
        temp[i] = temp[maxIdx];
        temp[maxIdx] = swap;
        list[i] = temp[i];
    }
    return limit;
}

long MinimaxAlphaBeta(int depth, bool isMax, long alpha, long beta, int lastR, int lastC) {
    if (lastR != -1 && lastC != -1) {
        int lastPlayer = isMax ? -1 : 1;
        if (KiemTraThangNhanh(lastR, lastC, lastPlayer)) {
            if (lastPlayer == 1) return 10000000L + depth * 1000;
            else return -10000000L - depth * 1000;
        }
    }

    if (depth == 0) return DanhGiaBanCo();

    MoveCandidate candidates[MAX_CANDIDATES];
    int numMoves = SinhNuocDi(candidates);
    if (numMoves == 0) return 0;

    if (isMax) {
        long maxEval = LONG_MIN;
        for (int i = 0; i < numMoves; i++) {
            int r = candidates[i].r, c = candidates[i].c;
            _A[r][c].c = 1;
            long eval = MinimaxAlphaBeta(depth - 1, false, alpha, beta, r, c);
            _A[r][c].c = 0;

            if (eval > maxEval) maxEval = eval;
            if (eval > alpha) alpha = eval;
            if (beta <= alpha) break;
        }
        return maxEval;
    } else {
        long minEval = LONG_MAX;
        for (int i = 0; i < numMoves; i++) {
            int r = candidates[i].r, c = candidates[i].c;
            _A[r][c].c = -1;
            long eval = MinimaxAlphaBeta(depth - 1, true, alpha, beta, r, c);
            _A[r][c].c = 0;

            if (eval < minEval) minEval = eval;
            if (eval < beta) beta = eval;
            if (beta <= alpha) break;
        }
        return minEval;
    }
}

// Quét toàn bàn cờ tìm nước thắng ngay trong 1 bước cho `player` (ưu tiên ô có điểm tổng hợp cao nhất nếu có nhiều)
static bool TimNuocThangNgayToanBan(int player, int* outR, int* outC) {
    bool found = false;
    long bestTie = -1;
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != 0) continue;
            if (KiemTraThangNhanh(i, j, player)) {
                long tie = TinhDiemTanCong(i, j) + TinhDiemPhongThu(i, j);
                if (!found || tie > bestTie) {
                    found = true;
                    bestTie = tie;
                    *outR = i;
                    *outC = j;
                }
            }
        }
    }
    return found;
}

// Hàm Bot điều khiển nước đi của máy (Lưu dòng/cột vừa đi vào *pRow, *pCol)
void Bot(int playerX, int playerY, int* pRow, int* pCol, int mode) {
    int bestR = -1, bestC = -1;

    if (mode == 1) { // Dễ: Đánh ngẫu nhiên quanh các quân đã đánh hoặc ô trống
        MoveCandidate candidates[MAX_CANDIDATES];
        int numMoves = SinhNuocDi(candidates);
        if (numMoves > 0) {
            int idx = rand() % numMoves;
            bestR = candidates[idx].r;
            bestC = candidates[idx].c;
        } else {
            bestR = BOARD_SIZE / 2;
            bestC = BOARD_SIZE / 2;
        }
    } else if (mode == 2) { // Trung bình: Kiểm tra thắng/chặn ngay 1 nước + Heuristic Công/Thủ nâng cấp
        if (!TimNuocThangNgayToanBan(1, &bestR, &bestC) &&
            !TimNuocThangNgayToanBan(-1, &bestR, &bestC)) {
            long maxScore = -1;
            int mid = BOARD_SIZE / 2;
            for (int i = 0; i < BOARD_SIZE; i++) {
                for (int j = 0; j < BOARD_SIZE; j++) {
                    if (_A[i][j].c == 0) {
                        long aScore = TinhDiemTanCong(i, j);
                        long dScore = TinhDiemPhongThu(i, j);
                        long centerBonus = (long)(BOARD_SIZE - abs(i - mid) - abs(j - mid));
                        long tempScore = ((aScore > dScore) ? (aScore + dScore / 2) : (dScore + aScore / 2)) + centerBonus;
                        if (tempScore > maxScore) {
                            maxScore = tempScore;
                            bestR = i;
                            bestC = j;
                        }
                    }
                }
            }
        }
    } else { // Khó (Black Frieza): Quét chiến thuật toàn bàn cờ + Minimax Alpha-Beta có nhận diện mẫu gãy 1 ô
        bool decided = false;

        // 1. Bắt buộc thắng ngay trong 1 nước nếu có (toàn bàn cờ)
        if (TimNuocThangNgayToanBan(1, &bestR, &bestC)) {
            decided = true;
        }
        // 2. Bắt buộc chặn ngay nước thắng 1 bước của người chơi (toàn bàn cờ: XXXX_, XX_XX, X_XXX...)
        else if (TimNuocThangNgayToanBan(-1, &bestR, &bestC)) {
            decided = true;
        }
        // 3. Kiểm tra nước tạo 4 mở 2 đầu / đôi-4 không thể đỡ của Bot (toàn bàn cờ)
        if (!decided) {
            long bestOpen4Score = -1;
            for (int i = 0; i < BOARD_SIZE; i++) {
                for (int j = 0; j < BOARD_SIZE; j++) {
                    if (_A[i][j].c != 0 || !CoQuanLanCan(i, j)) continue;
                    if (TaoBonMo(i, j, 1) || DemNuocThangKeTiep(i, j, 1) >= 2) {
                        long sc = TinhDiemTanCong(i, j) + TinhDiemPhongThu(i, j);
                        if (!decided || sc > bestOpen4Score) {
                            decided = true;
                            bestOpen4Score = sc;
                            bestR = i;
                            bestC = j;
                        }
                    }
                }
            }
        }

        // 4. Kiểm tra mối đe dọa 4 mở 2 đầu / đôi-4 sắp thành của Người chơi (_XXX_, _X_XX_, _XX_X_...)
        //    Nếu người chơi có nước tạo 4 mở/đôi-4 ở lượt sau, chỉ chọn giữa các ô chặn đe dọa hoặc phản công ép 4 của Bot
        if (!decided) {
            MoveCandidate urgentMoves[BOARD_SIZE * BOARD_SIZE];
            int urgentCount = 0;
            bool hasPlayerCritical = false;

            for (int i = 0; i < BOARD_SIZE; i++) {
                for (int j = 0; j < BOARD_SIZE; j++) {
                    if (_A[i][j].c != 0 || !CoQuanLanCan(i, j)) continue;
                    if (TaoBonMo(i, j, -1) || DemNuocThangKeTiep(i, j, -1) >= 2) {
                        hasPlayerCritical = true;
                        urgentMoves[urgentCount].r = i;
                        urgentMoves[urgentCount].c = j;
                        urgentMoves[urgentCount].score = TinhDiemPhongThu(i, j) + TinhDiemTanCong(i, j);
                        urgentCount++;
                    }
                }
            }

            if (hasPlayerCritical) {
                // Bổ sung các nước ép 4 phản công của Bot (nếu Bot có thể phản công thắng trước bằng chuỗi ép 4)
                for (int i = 0; i < BOARD_SIZE; i++) {
                    for (int j = 0; j < BOARD_SIZE; j++) {
                        if (_A[i][j].c != 0 || !CoQuanLanCan(i, j)) continue;
                        if (DemNuocThangKeTiep(i, j, 1) >= 1) {
                            bool dup = false;
                            for (int u = 0; u < urgentCount; u++) {
                                if (urgentMoves[u].r == i && urgentMoves[u].c == j) { dup = true; break; }
                            }
                            if (!dup && urgentCount < BOARD_SIZE * BOARD_SIZE) {
                                urgentMoves[urgentCount].r = i;
                                urgentMoves[urgentCount].c = j;
                                urgentMoves[urgentCount].score = TinhDiemTanCong(i, j) + TinhDiemPhongThu(i, j);
                                urgentCount++;
                            }
                        }
                    }
                }

                if (urgentCount == 1) {
                    bestR = urgentMoves[0].r;
                    bestC = urgentMoves[0].c;
                    decided = true;
                } else {
                    // Sắp xếp ưu tiên và chọn bằng Minimax trên tập nước khẩn cấp (chặn tốt nhất hoặc phản công thắng)
                    int limit = (urgentCount < MAX_CANDIDATES) ? urgentCount : MAX_CANDIDATES;
                    for (int i = 0; i < limit; i++) {
                        int maxIdx = i;
                        for (int j = i + 1; j < urgentCount; j++) {
                            if (urgentMoves[j].score > urgentMoves[maxIdx].score) maxIdx = j;
                        }
                        MoveCandidate tmp = urgentMoves[i];
                        urgentMoves[i] = urgentMoves[maxIdx];
                        urgentMoves[maxIdx] = tmp;
                    }
                    long bestVal = LONG_MIN, alpha = LONG_MIN, beta = LONG_MAX;
                    bestR = urgentMoves[0].r;
                    bestC = urgentMoves[0].c;
                    for (int i = 0; i < limit; i++) {
                        int r = urgentMoves[i].r, c = urgentMoves[i].c;
                        _A[r][c].c = 1;
                        long moveVal = MinimaxAlphaBeta(MAX_DEPTH - 1, false, alpha, beta, r, c);
                        _A[r][c].c = 0;
                        if (moveVal > bestVal) {
                            bestVal = moveVal;
                            bestR = r;
                            bestC = c;
                        }
                        if (moveVal > alpha) alpha = moveVal;
                    }
                    decided = true;
                }
            }
        }

        // 5. Minimax Alpha-Beta trên danh sách ứng viên đã sắp xếp tốt (MAX_CANDIDATES = 12)
        if (!decided) {
            MoveCandidate candidates[MAX_CANDIDATES];
            int numMoves = SinhNuocDi(candidates);
            if (numMoves == 0) {
                bestR = BOARD_SIZE / 2;
                bestC = BOARD_SIZE / 2;
            } else {
                long bestVal = LONG_MIN, alpha = LONG_MIN, beta = LONG_MAX;
                bestR = candidates[0].r;
                bestC = candidates[0].c;

                for (int i = 0; i < numMoves; i++) {
                    int r = candidates[i].r, c = candidates[i].c;
                    _A[r][c].c = 1;
                    long moveVal = MinimaxAlphaBeta(MAX_DEPTH - 1, false, alpha, beta, r, c);
                    _A[r][c].c = 0;
                    if (moveVal > bestVal) {
                        bestVal = moveVal;
                        bestR = r;
                        bestC = c;
                    }
                    if (moveVal > alpha) alpha = moveVal;
                }
            }
        }
    }

    if (bestR != -1 && bestC != -1) {
        *pRow = bestR;
        *pCol = bestC;
        _A[bestR][bestC].c = 1;
        LastMoveR = bestR;
        LastMoveC = bestC;
        Step2++;
    }
}