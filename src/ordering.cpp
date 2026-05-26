#include "../include/chess.h"
#include <algorithm>

int scoreMove(const Move& m, const Board& b,
              const Move killers[2],
              const int  history[2][8][8]) {
    if (m.captured != EMPTY) {
        int victim   = PIECE_VALUE[pieceType(m.captured)];
        int attacker = PIECE_VALUE[pieceType(b.squares[m.fromRow][m.fromCol])];
        return 10000 + victim - attacker / 10;
    }

    if (m.promotion != EMPTY)
        return 9000 + PIECE_VALUE[m.promotion];
        
    if (m.fromRow == killers[0].fromRow && m.fromCol == killers[0].fromCol
     && m.toRow   == killers[0].toRow   && m.toCol   == killers[0].toCol)
        return 8000;
        
    if (m.fromRow == killers[1].fromRow && m.fromCol == killers[1].fromCol
     && m.toRow   == killers[1].toRow   && m.toCol   == killers[1].toCol)
        return 7000;

    int colorIdx = (b.sideToMove == WHITE) ? 0 : 1;
    return history[colorIdx][m.toRow][m.toCol];
}

void orderMoves(MoveList& moves, const Board& b,
                const Move killers[2],
                const int  history[2][8][8])
{
    std::sort(moves.begin(), moves.end(),
        [&](const Move& a, const Move& b_) {
            return scoreMove(a, b, killers, history) >
                   scoreMove(b_, b, killers, history);
        });
}