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
int ResolutionMode = 0; // 0: HD (1280x720), 1: Full HD (1920x1080)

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
    fprintf(f, "%d %d %.2f %d %d %d %d\n", Language, MusicEnabled ? 1 : 0, MusicVolume, SelectedMusicIndex, SelectedFontIndex, SelectedThemeIndex, ResolutionMode);
    fclose(f);
}

//load setting ngôn ngữ, âm nhạc, font, chủ đề và độ phân giải từ settings.txt
void LoadSettings() {
    FILE* f = fopen("settings.txt", "r");
    if (f == NULL) return;
    int lang = 0, music = 1, mIdx = 0, fIdx = 0, tIdx = 0, resMode = 0;
    float vol = 0.7f;
    int readCount = fscanf(f, "%d %d %f %d %d %d %d", &lang, &music, &vol, &mIdx, &fIdx, &tIdx, &resMode);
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
    if (readCount >= 7) ResolutionMode = (resMode == 1) ? 1 : 0;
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
#define MAX_CANDIDATES 10

const long DiemTanCong[7] = { 0, 9, 54, 162, 1458, 13112, 118008 };
const long DiemPhongNgu[7] = { 0, 3, 27, 99,  729,  6561,  59049 };
const int dx[4] = { 0, 1, 1, 1 };
const int dy[4] = { 1, 0, 1, -1 };

typedef struct {
    int r, c;
    long score;
} MoveCandidate;

long TinhDiemPhongThu(int r, int c) {
    long tongDiem = 0;
    for (int d = 0; d < 4; d++) {
        int soQuanNguoi = 0, biChan = 0;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) { biChan++; break; }
            if (_A[nr][nc].c == -1) soQuanNguoi++;
            else if (_A[nr][nc].c == 1) { biChan++; break; }
            else break;
        }
        for (int k = 1; k <= 4; k++) {
            int nr = r - dx[d] * k, nc = c - dy[d] * k;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) { biChan++; break; }
            if (_A[nr][nc].c == -1) soQuanNguoi++;
            else if (_A[nr][nc].c == 1) { biChan++; break; }
            else break;
        }
        if (biChan == 2 && soQuanNguoi < 4) continue;
        long diemHuong = DiemPhongNgu[soQuanNguoi];
        if (biChan == 1 && soQuanNguoi < 4) diemHuong /= 2;
        if (soQuanNguoi >= 4) diemHuong *= 2;
        tongDiem += diemHuong;
    }
    return tongDiem;
}

long TinhDiemTanCong(int r, int c) {
    long tongDiem = 0;
    for (int d = 0; d < 4; d++) {
        int soQuanBot = 0, biChan = 0;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) { biChan++; break; }
            if (_A[nr][nc].c == 1) soQuanBot++;
            else if (_A[nr][nc].c == -1) { biChan++; break; }
            else break;
        }
        for (int k = 1; k <= 4; k++) {
            int nr = r - dx[d] * k, nc = c - dy[d] * k;
            if (nr < 0 || nr >= BOARD_SIZE || nc < 0 || nc >= BOARD_SIZE) { biChan++; break; }
            if (_A[nr][nc].c == 1) soQuanBot++;
            else if (_A[nr][nc].c == -1) { biChan++; break; }
            else break;
        }
        if (biChan == 2 && soQuanBot < 4) continue;
        long diemHuong = DiemTanCong[soQuanBot];
        if (biChan == 1 && soQuanBot < 4) diemHuong /= 2;
        if (soQuanBot >= 4) diemHuong *= 3;
        tongDiem += diemHuong;
    }
    return tongDiem;
}

bool KiemTraThangNhanh(int r, int c, int player) {
    for (int d = 0; d < 4; d++) {
        int count = 1;
        for (int k = 1; k <= 4; k++) {
            int nr = r + dx[d] * k, nc = c + dy[d] * k;
            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE && _A[nr][nc].c == player) count++;
            else break;
        }
        for (int k = 1; k <= 4; k++) {
            int nr = r - dx[d] * k, nc = c - dy[d] * k;
            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE && _A[nr][nc].c == player) count++;
            else break;
        }
        if (count >= 5) return true;
    }
    return false;
}

bool CoQuanLanCan(int r, int c) {
    for (int dr = -2; dr <= 2; dr++) {
        for (int dc = -2; dc <= 2; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr, nc = c + dc;
            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE) {
                if (_A[nr][nc].c != 0) return true;
            }
        }
    }
    return false;
}

long DanhGiaBanCo() {
    long totalScore = 0;
    const long BaseScore[6] = { 0, 10, 100, 1000, 10000, 1000000 };

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int p = _A[r][c].c;
            if (p == 0) continue;

            for (int d = 0; d < 4; d++) {
                int prevR = r - dx[d], prevC = c - dy[d];
                if (prevR >= 0 && prevR < BOARD_SIZE && prevC >= 0 && prevC < BOARD_SIZE && _A[prevR][prevC].c == p)
                    continue;

                int len = 0, curR = r, curC = c;
                while (curR >= 0 && curR < BOARD_SIZE && curC >= 0 && curC < BOARD_SIZE && _A[curR][curC].c == p) {
                    len++;
                    curR += dx[d];
                    curC += dy[d];
                }

                int biChan = 0;
                if (prevR < 0 || prevR >= BOARD_SIZE || prevC < 0 || prevC >= BOARD_SIZE || _A[prevR][prevC].c == -p) biChan++;
                if (curR < 0 || curR >= BOARD_SIZE || curC < 0 || curC >= BOARD_SIZE || _A[curR][curC].c == -p) biChan++;

                if (biChan == 2 && len < 5) continue;

                int idx = (len > 5) ? 5 : len;
                long score = BaseScore[idx];
                if (biChan == 0 && len < 5) score *= 3;

                if (p == 1) totalScore += score;
                else totalScore -= (score * 12) / 10;
            }
        }
    }
    return totalScore;
}

int SinhNuocDi(MoveCandidate list[]) {
    MoveCandidate temp[BOARD_SIZE * BOARD_SIZE];
    int count = 0;

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c == 0 && CoQuanLanCan(i, j)) {
                long aScore = TinhDiemTanCong(i, j);
                long dScore = TinhDiemPhongThu(i, j);
                temp[count].r = i;
                temp[count].c = j;
                temp[count].score = (aScore > dScore) ? (aScore + dScore / 2) : (dScore + aScore / 2);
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
    } else if (mode == 2) { // Trung bình: Heuristic Công/Thủ
        long maxScore = -1;
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                if (_A[i][j].c == 0) {
                    long aScore = TinhDiemTanCong(i, j);
                    long dScore = TinhDiemPhongThu(i, j);
                    long tempScore = (aScore > dScore) ? (aScore + dScore / 2) : (dScore + aScore / 2);
                    if (tempScore > maxScore) {
                        maxScore = tempScore;
                        bestR = i;
                        bestC = j;
                    }
                }
            }
        }
    } else { // Khó: Minimax Alpha-Beta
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
                if (KiemTraThangNhanh(r, c, 1)) {
                    bestR = r;
                    bestC = c;
                    _A[r][c].c = 0;
                    break;
                }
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

    if (bestR != -1 && bestC != -1) {
        *pRow = bestR;
        *pCol = bestC;
        _A[bestR][bestC].c = 1;
        LastMoveR = bestR;
        LastMoveC = bestC;
        Step2++;
    }
}