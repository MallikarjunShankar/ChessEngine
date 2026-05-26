#include "../include/chess.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include "../include/search.h"
#include <chrono>
#include <climits>
#include <algorithm>

enum TTFlag { EXACT, LOWER_BOUND, UPPER_BOUND };

void ttStore(uint64_t hash, int score, int depth, TTFlag flag, Move best);
bool ttProbe(uint64_t hash, int depth, int alpha, int beta, int& score, Move& bestMove);
void orderMoves(MoveList& moves, const Board& b, const Move killers[2], const int history[2][8][8]);

Move killers[100][2];
int history_table[2][8][8] = {0};

inline bool isRepetition(const Board& b) {
    int start = std::max(0, b.historyPly - b.halfmoveClock);
    for (int i = start; i < b.historyPly - 1; i += 2) {
        if (b.history[i].hashKey == b.hashKey) return true;
    }
    return false;
}

int quiesce(Board& b, int alpha, int beta) {
    int standPat = evaluate(b);
    if (standPat >= beta) return beta;
    if (alpha < standPat) alpha = standPat;

    MoveList moves;
    generateCaptures(b, moves);

    Move emptyKillers[2] = {Move(), Move()};
    orderMoves(moves, b, emptyKillers, history_table);

    for (int i = 0; i < moves.size(); i++) {
        Move m = moves[i];
        makeMove(b, m);
        int score = -quiesce(b, -beta, -alpha);
        unmakeMove(b, m);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

int negamax(Board& b, int depth, int ply, int alpha, int beta) {
    if (isRepetition(b) || b.halfmoveClock >= 100) return 0; // Draw
    
    int origAlpha = alpha;
    Move ttBestMove;
    int ttScore;
    if (ttProbe(b.hashKey, depth, alpha, beta, ttScore, ttBestMove)) {
        return ttScore;
    }

    if (depth <= 0) return quiesce(b, alpha, beta);

    MoveList moves;
    generateLegalMoves(b, moves);

    if (moves.empty()) {
        if (isInCheck(b, b.sideToMove))
            return -99999 + ply; // Mate
        return 0; // Stalemate
    }

    Move currentKillers[2] = { killers[ply][0], killers[ply][1] };
    if (!ttBestMove.isNull()) {
        currentKillers[0] = ttBestMove; 
    }
    orderMoves(moves, b, currentKillers, history_table);

    int bestScore = -1000000;
    Move bestMove = moves[0];

    for (int i = 0; i < moves.size(); i++) {
        Move m = moves[i];
        makeMove(b, m);
        int score = -negamax(b, depth - 1, ply + 1, -beta, -alpha);
        unmakeMove(b, m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
        }

        if (bestScore > alpha) {
            alpha = bestScore;
        }

        if (alpha >= beta) {
            if (m.captured == EMPTY) {
                killers[ply][1] = killers[ply][0];
                killers[ply][0] = m;
                int colorIdx = (b.sideToMove == WHITE) ? 0 : 1;
                history_table[colorIdx][m.toRow][m.toCol] += depth * depth;
            }
            break;
        }
    }

    TTFlag flag = EXACT;
    if (bestScore <= origAlpha) flag = UPPER_BOUND;
    else if (bestScore >= beta) flag = LOWER_BOUND;
    
    ttStore(b.hashKey, bestScore, depth, flag, bestMove);

    return bestScore;
}

Move findBestMoveAB(Board& b, int depth) {
    MoveList moves;
    generateLegalMoves(b, moves);
    
    Move bestMove;
    int bestScore = -1000000;
    int alpha = -1000000;
    int beta = 1000000;
    
    for (int i=0; i<100; i++) { killers[i][0] = Move(); killers[i][1] = Move(); }
    for (int c=0; c<2; c++) for(int i=0; i<8; i++) for(int j=0; j<8; j++) history_table[c][i][j] = 0;

    for (int i = 0; i < moves.size(); i++) {
        Move m = moves[i];
        makeMove(b, m);
        int score = -negamax(b, depth - 1, 1, -beta, -alpha);
        unmakeMove(b, m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = m;
            if (score > alpha) alpha = score;
        }
    }
    return bestMove;
}

Move iterativeDeepening(Board& b, int maxDepth, std::chrono::milliseconds timeLimit) {
    Move bestMove;
    auto start = std::chrono::steady_clock::now();

    for (int depth = 1; depth <= maxDepth; depth++) {
        Move m = findBestMoveAB(b, depth);

        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);

        if (!m.isNull()) bestMove = m;

        if (elapsed > timeLimit / 2) break; 
    }
    return bestMove;
}