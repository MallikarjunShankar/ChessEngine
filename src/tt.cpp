#include "../include/chess.h"

enum TTFlag { EXACT, LOWER_BOUND, UPPER_BOUND };

struct TTEntry {
    uint64_t hash;
    int score;
    int depth;
    TTFlag flag;
    Move bestMove;
};

constexpr int TT_SIZE = 1 << 20; // 1M entries (~64 MB)
TTEntry TT[TT_SIZE];

void ttStore(uint64_t hash, int score, int depth,
             TTFlag flag, Move best) {
    TTEntry& e = TT[hash % TT_SIZE];
    if (depth >= e.depth || e.hash != hash || e.flag != EXACT) {
        e = { hash, score, depth, flag, best };
    }
}

bool ttProbe(uint64_t hash, int depth, int alpha, int beta,
             int& score, Move& bestMove) {
    TTEntry& e = TT[hash % TT_SIZE];
    if (e.hash != hash) return false;
    
    bestMove = e.bestMove;
    
    if (e.depth < depth) return false;

    if (e.flag == EXACT)       { score = e.score; return true; }
    if (e.flag == LOWER_BOUND && e.score >= beta)  { score = e.score; return true; }
    if (e.flag == UPPER_BOUND && e.score <= alpha) { score = e.score; return true; }
    return false;
}