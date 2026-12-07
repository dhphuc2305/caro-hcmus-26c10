#define _CRT_SECURE_NO_WARNINGS
#include "model/model.h"
#include <stdlib.h>
#include <string.h>

_POINT _A[BOARD_SIZE][BOARD_SIZE];
bool _TURN = true; // true: Player 1 (X), false: Player 2 / Bot (O)
int _COMMAND = -1;
int _X = 0, _Y = 0;

int Score1 = 0, Score2 = 0, Step1 = 0, Step2 = 0;
int isLoadGame = 0;
int GameMode = 1;       // 1: 2 Players, 2: Vs Bot
int BotMode = 2;        // 1: Easy, 2: Medium, 3: Hard
int BestOfMode = 0;     // 0: Free play, N > 0: consecutive wins to win match
int Streak1 = 0;
int Streak2 = 0;
int MatchDraws = 0;
int Player1_avatar = 0;
int Player2_avatar = 1;
int MatchPlaytimeSec = 0;
int MatchTotalMoves = 0;
int LastMoveR = -1, LastMoveC = -1;
char Player1_name[50] = "";
char Player2_name[50] = "";
char FileName[MAX_SAVES][100];

MoveRecord CurrentMoves[MAX_REPLAY_MOVES];
int CurrentMoveCount = 0;

void RecordMoveHistory(int r, int c, int piece) {
    MatchTotalMoves++;
    if (CurrentMoveCount >= 0 && CurrentMoveCount < MAX_REPLAY_MOVES) {
        CurrentMoves[CurrentMoveCount].r = (int8_t)r;
        CurrentMoves[CurrentMoveCount].c = (int8_t)c;
        CurrentMoves[CurrentMoveCount].piece = (int8_t)piece;
        CurrentMoveCount++;
    }
}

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
    CurrentMoveCount = 0;
    int mid = BOARD_SIZE / 2;
    _X = _A[mid][mid].x;
    _Y = _A[mid][mid].y;
}

void ResetData() {
    ResetGame();
    Score1 = 0;
    Score2 = 0;
    Streak1 = 0;
    Streak2 = 0;
    MatchDraws = 0;
    MatchPlaytimeSec = 0;
    MatchTotalMoves = 0;
    isLoadGame = 0;
}

void GabageCollect() {
}

bool isfull() {
    int dem = 0;
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != 0) dem++;
        }
    }
    float phan_tram = (1.0f * dem) / (BOARD_SIZE * BOARD_SIZE);
    return (phan_tram >= 0.8f);
}

bool CheckWin(int turn) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != turn) continue;
            if (j <= BOARD_SIZE - 5 &&
                _A[i][j + 1].c == turn && _A[i][j + 2].c == turn &&
                _A[i][j + 3].c == turn && _A[i][j + 4].c == turn) {
                return true;
            }
            if (i <= BOARD_SIZE - 5 &&
                _A[i + 1][j].c == turn && _A[i + 2][j].c == turn &&
                _A[i + 3][j].c == turn && _A[i + 4][j].c == turn) {
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j <= BOARD_SIZE - 5 &&
                _A[i + 1][j + 1].c == turn && _A[i + 2][j + 2].c == turn &&
                _A[i + 3][j + 3].c == turn && _A[i + 4][j + 4].c == turn) {
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j >= 4 &&
                _A[i + 1][j - 1].c == turn && _A[i + 2][j - 2].c == turn &&
                _A[i + 3][j - 3].c == turn && _A[i + 4][j - 4].c == turn) {
                return true;
            }
        }
    }
    return false;
}

bool GetWinningLine(int turn, int outCoords[5][2]) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].c != turn) continue;
            if (j <= BOARD_SIZE - 5 &&
                _A[i][j + 1].c == turn && _A[i][j + 2].c == turn &&
                _A[i][j + 3].c == turn && _A[i][j + 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i; outCoords[k][1] = j + k; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 &&
                _A[i + 1][j].c == turn && _A[i + 2][j].c == turn &&
                _A[i + 3][j].c == turn && _A[i + 4][j].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j <= BOARD_SIZE - 5 &&
                _A[i + 1][j + 1].c == turn && _A[i + 2][j + 2].c == turn &&
                _A[i + 3][j + 3].c == turn && _A[i + 4][j + 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j + k; }
                return true;
            }
            if (i <= BOARD_SIZE - 5 && j >= 4 &&
                _A[i + 1][j - 1].c == turn && _A[i + 2][j - 2].c == turn &&
                _A[i + 3][j - 3].c == turn && _A[i + 4][j - 4].c == turn) {
                for (int k = 0; k < 5; k++) { outCoords[k][0] = i + k; outCoords[k][1] = j - k; }
                return true;
            }
        }
    }
    return false;
}

int WinTest() {
    if (CheckWin(-1)) return -1;
    if (CheckWin(1)) return 1;
    return 0;
}

int TestBoard() {
    int w = WinTest();
    if (w != 0) return w;
    if (isfull()) return 0;
    return 2;
}

int CheckBoard(int pX, int pY) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].x == pX && _A[i][j].y == pY && _A[i][j].c == 0) {
                if (_TURN) {
                    _A[i][j].c = -1;
                    Step1++;
                } else {
                    _A[i][j].c = 1;
                    Step2++;
                }
                LastMoveR = i;
                LastMoveC = j;
                RecordMoveHistory(i, j, _A[i][j].c);
                return _A[i][j].c;
            }
        }
    }
    return 0;
}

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

int CheckTick(int pX, int pY) {
    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (_A[i][j].x == pX && _A[i][j].y == pY) {
                return _A[i][j].c;
            }
        }
    }
    return 0;
}

void ReconstructReplayBoard(const ReplayRecord* rec, int stepCount,
                            int outBoard[BOARD_SIZE][BOARD_SIZE],
                            int* outLastR, int* outLastC,
                            int* outStep1, int* outStep2) {
    memset(outBoard, 0, sizeof(int) * BOARD_SIZE * BOARD_SIZE);
    int lr = -1, lc = -1, s1 = 0, s2 = 0;
    if (rec != NULL) {
        int limit = stepCount;
        if (limit < 0) limit = 0;
        if (limit > rec->moveCount) limit = rec->moveCount;
        if (limit > MAX_REPLAY_MOVES) limit = MAX_REPLAY_MOVES;
        for (int k = 0; k < limit; k++) {
            int r = rec->moves[k].r;
            int c = rec->moves[k].c;
            int p = rec->moves[k].piece;
            if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && (p == -1 || p == 1)) {
                outBoard[r][c] = p;
                lr = r;
                lc = c;
                if (p == -1) s1++;
                else s2++;
            }
        }
    }
    if (outLastR) *outLastR = lr;
    if (outLastC) *outLastC = lc;
    if (outStep1) *outStep1 = s1;
    if (outStep2) *outStep2 = s2;
}
