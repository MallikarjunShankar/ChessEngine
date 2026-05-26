#pragma once
#include "chess.h"

extern const int ROOK_DIRS[4][2];
extern const int BISHOP_DIRS[4][2];
extern const int QUEEN_DIRS[8][2];
extern const int KNIGHT_MOVES[8][2];
extern const int KING_MOVES[8][2];

void generatePseudoLegal(const Board& b, MoveList& moves);
void generatePseudoLegalCaptures(const Board& b, MoveList& moves);