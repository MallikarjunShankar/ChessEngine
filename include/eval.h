#pragma once
#include "chess.h"

extern const int PST_PAWN[8][8];
extern const int PST_KNIGHT[8][8];
extern const int PST_BISHOP[8][8];
extern const int PST_ROOK[8][8];
extern const int PST_QUEEN[8][8];
extern const int PST_KING[8][8];

int evaluate(const Board& b);