#define _CRT_SECURE_NO_WARNINGS
#include "model/model.h"
#include <stdlib.h>
#include <limits.h>

#define MAX_DEPTH 3
#define MAX_CANDIDATES 12

static const int dx[4] = { 0, 1, 1, 1 };
static const int dy[4] = { 1, 0, 1, -1 };

typedef struct {
    int r, c;
    long score;
} MoveCandidate;

static inline bool InBoard(int r, int c) {
    return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE;
}

static long DanhGiaHuongTaiO(int r, int c, int player, int d, bool isAttack, int* outForcing4, int* outOpen3) {
    int dr = dx[d], dc = dy[d];
    int opp = -player;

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

    long gPosScore = 0;
    bool gPosF4 = false, gPosO3 = false;
    if (!blockedPos && afterGapPos > 0) {
        int gLen = 1 + contigNeg + contigPos + afterGapPos;
        int gBlocked = (blockedNeg ? 1 : 0) + (afterBlockedPos ? 1 : 0);
        if (gLen >= 4) {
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
    if (forcing4 >= 2 || (forcing4 >= 1 && open3 >= 1)) {
        tongDiem += isAttack ? 16000L : 13500L;
    } else if (open3 >= 2) {
        tongDiem += isAttack ? 9000L : 7500L;
    }
    return tongDiem;
}

static long TinhDiemPhongThu(int r, int c) {
    return TinhDiemTaiO(r, c, -1, false);
}

static long TinhDiemTanCong(int r, int c) {
    return TinhDiemTaiO(r, c, 1, true);
}

static bool KiemTraThangNhanh(int r, int c, int player) {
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

static bool CoQuanLanCan(int r, int c) {
    for (int dr = -2; dr <= 2; dr++) {
        for (int dc = -2; dc <= 2; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr, nc = c + dc;
            if (InBoard(nr, nc) && _A[nr][nc].c != 0) return true;
        }
    }
    return false;
}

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

        if (availSpan >= 5 && e + 2 < L && line[e + 1] == 0 && line[e + 2] == p) {
            int s2 = e + 2;
            int e2 = s2;
            while (e2 + 1 < L && line[e2 + 1] == p) e2++;
            int len2 = e2 - s2 + 1;
            int gLen = len + len2;
            bool gOpenR = (e2 + 1 < L && line[e2 + 1] == 0);
            int gOpenEnds = (openL ? 1 : 0) + (gOpenR ? 1 : 0);

            if (gLen >= 4) {
                if (gOpenEnds == 2) score += 13000L;
                else if (gOpenEnds == 1) score += 12000L;
                else score += 11500L;
            } else if (gLen == 3) {
                if (gOpenEnds == 2) score += 7200L;
                else if (gOpenEnds == 1) score += 850L;
            } else if (gLen == 2) {
                if (gOpenEnds == 2) score += 260L;
            }
        }

        if (p == 1) lineScore += score;
        else lineScore -= (score * 13) / 10;
    }
    return lineScore;
}

static long DanhGiaBanCo() {
    long totalScore = 0;
    for (int r = 0; r < BOARD_SIZE; r++) totalScore += DanhGiaMotDuong(r, 0, 0, 1);
    for (int c = 0; c < BOARD_SIZE; c++) totalScore += DanhGiaMotDuong(0, c, 1, 0);
    for (int r = 0; r <= BOARD_SIZE - 5; r++) totalScore += DanhGiaMotDuong(r, 0, 1, 1);
    for (int c = 1; c <= BOARD_SIZE - 5; c++) totalScore += DanhGiaMotDuong(0, c, 1, 1);
    for (int c = 4; c < BOARD_SIZE; c++) totalScore += DanhGiaMotDuong(0, c, 1, -1);
    for (int r = 1; r <= BOARD_SIZE - 5; r++) totalScore += DanhGiaMotDuong(r, BOARD_SIZE - 1, 1, -1);
    return totalScore;
}

static int SinhNuocDi(MoveCandidate list[]) {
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

static long MinimaxAlphaBeta(int depth, bool isMax, long alpha, long beta, int lastR, int lastC) {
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

void Bot(int playerX, int playerY, int* pRow, int* pCol, int mode) {
    (void)playerX;
    (void)playerY;
    int bestR = -1, bestC = -1;

    if (mode == 1) {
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
    } else if (mode == 2) {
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
    } else {
        bool decided = false;

        if (TimNuocThangNgayToanBan(1, &bestR, &bestC)) {
            decided = true;
        } else if (TimNuocThangNgayToanBan(-1, &bestR, &bestC)) {
            decided = true;
        }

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
        RecordMoveHistory(bestR, bestC, 1);
    }
}
