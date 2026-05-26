#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <string>

enum PieceType : uint8_t {
    EMPTY  = 0x00,
    PAWN   = 0x01,
    KNIGHT = 0x02,
    BISHOP = 0x03,
    ROOK   = 0x04,
    QUEEN  = 0x05,
    KING   = 0x06
};

enum Color : uint8_t {
    WHITE = 0x10,
    BLACK = 0x20
};

constexpr uint8_t PIECE_TYPE  = 0x0F;
constexpr uint8_t PIECE_COLOR = 0xF0;

inline uint8_t pieceType(uint8_t sq) {
    return sq & PIECE_TYPE;
}

inline uint8_t pieceColor(uint8_t sq) {
    return sq & PIECE_COLOR;
}

inline bool isEmpty(uint8_t sq) {
    return sq == EMPTY;
}

inline uint8_t makePiece(uint8_t type, uint8_t color) {
    return type | color;
}

inline uint8_t enemyColor(uint8_t c) {
    return (c == WHITE) ? BLACK : WHITE;
}

struct UndoInfo {
    bool castleWK, castleWQ, castleBK, castleBQ;
    int enPassantFile, enPassantRow;
    int halfmoveClock;
    uint8_t capturedPiece;
    uint64_t hashKey;
};

struct Board {
    uint8_t squares[8][8];

    uint8_t sideToMove;
    bool castleWK;
    bool castleWQ;
    bool castleBK;
    bool castleBQ;
    int enPassantFile;
    int enPassantRow;
    int halfmoveClock;
    int fullMoveNumber;
    uint64_t hashKey;

    UndoInfo history[2048];
    int historyPly;

    void init();

    static inline bool inBounds(int row, int col) {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }
};

struct Move {
    int8_t fromRow, fromCol, toRow, toCol;
    int8_t captured, promotion;
    bool isCastle;
    bool isEnPassant;
    bool isDoublePush;

    Move() : fromRow(-1), fromCol(-1), toRow(-1), toCol(-1),
             captured(EMPTY), promotion(EMPTY), isCastle(false), isEnPassant(false), isDoublePush(false) {}

    bool isNull() const {return fromRow == -1;}
};

struct MoveList {
    Move moves[256];
    int count = 0;
    
    inline void push_back(const Move& m) { moves[count++] = m; }
    inline bool empty() const { return count == 0; }
    inline int size() const { return count; }
    inline Move& operator[](int i) { return moves[i]; }
    inline const Move& operator[](int i) const { return moves[i]; }
    inline Move* begin() { return &moves[0]; }
    inline Move* end() { return &moves[count]; }
    inline const Move* begin() const { return &moves[0]; }
    inline const Move* end() const { return &moves[count]; }
};

void makeMove(Board& b, Move& m);
void unmakeMove(Board& b, const Move& m);
bool isInCheck(const Board& b, uint8_t color);
bool isSquareAttacked(const Board& b, int r, int c, uint8_t byColor);
void generateLegalMoves(Board& b, MoveList& list);
void generateCaptures(Board& b, MoveList& list);
void printBoard(const Board& board);
bool isCheckmate(Board& b);
bool isStalemate(Board& b);

constexpr int PIECE_VALUE[] = {
    0,
    100,
    320,
    330,
    500,
    900,
    20000,
};
