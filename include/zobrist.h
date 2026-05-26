#pragma once

#include <random>
#include <cstdint>
#include "chess.h"

struct Zobrist {
    uint64_t pieces[12][64]; 
    uint64_t sideToMove;      
    uint64_t castling[4];      
    uint64_t enPassant[8];     

    Zobrist() { init(); }

    void init() {
        std::mt19937_64 rng(0xDEADBEEFCAFEBABEull);
        for (auto& row : pieces)
            for (auto& v : row)   v = rng();
        sideToMove = rng();
        for (auto& v : castling)  v = rng();
        for (auto& v : enPassant) v = rng();
    }
};

inline Zobrist zobrist;

inline int pieceIndex(uint8_t sq) {
    int type  = pieceType(sq)  - 1;  // 0-5
    int color = (pieceColor(sq) == WHITE) ? 0 : 6;
    return color + type;
}

inline uint64_t hashBoard(const Board& b) {
    uint64_t h = 0;
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (!isEmpty(b.squares[r][c]))
                h ^= zobrist.pieces[pieceIndex(b.squares[r][c])][r*8+c];
    if (b.sideToMove == BLACK) h ^= zobrist.sideToMove;
    if (b.enPassantFile >= 0)    h ^= zobrist.enPassant[b.enPassantFile];
    return h;
}