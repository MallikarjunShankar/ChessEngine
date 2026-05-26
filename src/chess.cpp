#include <iostream>
#include <windows.h>
#include "../include/chess.h"
#include "../include/movegen.h"

const char* PIECE_SYMBOLS[7] = {".", "\u2659", "\u2658", "\u2657", "\u2656", "\u2655", "\u2654"};
const char* BLACK_SYMBOLS[7] = {".", "\u265F", "\u265E", "\u265D", "\u265C", "\u265B", "\u265A"};

void printBoard(const Board& board) {
    SetConsoleOutputCP(CP_UTF8);
    std::cout << "\n  a b c d e f g h\n";
    for (int row = 0; row < 8; row++) {
        std::cout << 8 - row << " ";
        for (int col = 0; col < 8; col++) {
            uint8_t sq = board.squares[row][col];
            uint8_t pt = pieceType(sq);
            if (sq == EMPTY) {
                std::cout << ". ";
            } else if (pieceColor(sq) == WHITE) {
                std::cout << PIECE_SYMBOLS[pt] << " ";
            } else {
                std::cout << BLACK_SYMBOLS[pt] << " ";
            }
        }
        std::cout << 8 - row << "\n";
    }
    std::cout << "  a b c d e f g h\n";
    std::cout << "Side to move: "
              << (board.sideToMove == WHITE ? "White" : "Black") << std::endl;
}

bool isSquareAttacked(const Board& b, int r, int c, uint8_t byColor) {
    int pawnDir = (byColor == WHITE) ? 1 : -1; 
    for (int dc : {-1, 1}) {
        int pr = r + pawnDir, pc = c + dc;
        if (Board::inBounds(pr, pc)) {
            uint8_t sq = b.squares[pr][pc];
            if (pieceType(sq) == PAWN && pieceColor(sq) == byColor)
                return true;
        }
    }

    for (auto& d : KNIGHT_MOVES) {
        int nr = r + d[0], nc = c + d[1];
        if (Board::inBounds(nr, nc)) {
            uint8_t sq = b.squares[nr][nc];
            if (pieceType(sq) == KNIGHT && pieceColor(sq) == byColor)
                return true;
        }
    }

    for (auto& d : BISHOP_DIRS) {
        int nr = r + d[0], nc = c + d[1];
        while (Board::inBounds(nr, nc)) {
            uint8_t sq = b.squares[nr][nc];
            if (!isEmpty(sq)) {
                if (pieceColor(sq) == byColor &&
                    (pieceType(sq) == BISHOP || pieceType(sq) == QUEEN))
                    return true;
                break;
            }
            nr += d[0]; nc += d[1];
        }
    }

    for (auto& d : ROOK_DIRS) {
        int nr = r + d[0], nc = c + d[1];
        while (Board::inBounds(nr, nc)) {
            uint8_t sq = b.squares[nr][nc];
            if (!isEmpty(sq)) {
                if (pieceColor(sq) == byColor &&
                    (pieceType(sq) == ROOK || pieceType(sq) == QUEEN))
                    return true;
                break; 
            }
            nr += d[0]; nc += d[1];
        }
    }

    for (auto& d : KING_MOVES) {
        int nr = r + d[0], nc = c + d[1];
        if (Board::inBounds(nr, nc)) {
            uint8_t sq = b.squares[nr][nc];
            if (pieceType(sq) == KING && pieceColor(sq) == byColor)
                return true;
        }
    }
    return false;
}

bool isInCheck(const Board& b, uint8_t color) {
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (b.squares[r][c] == makePiece(KING, color))
                return isSquareAttacked(b, r, c, enemyColor(color));
    return false;
}

void generateLegalMoves(Board& b, MoveList& legal) {
    MoveList pseudo;
    generatePseudoLegal(b, pseudo);

    for (int i = 0; i < pseudo.size(); i++) {
        Move m = pseudo[i];
        makeMove(b, m);
        if (!isInCheck(b, enemyColor(b.sideToMove))) {
            legal.push_back(m);
        }
        unmakeMove(b, m);
    }
}

void generateCaptures(Board& b, MoveList& legal) {
    MoveList pseudo;
    generatePseudoLegalCaptures(b, pseudo);

    for (int i = 0; i < pseudo.size(); i++) {
        Move m = pseudo[i];
        makeMove(b, m);
        if (!isInCheck(b, enemyColor(b.sideToMove))) {
            legal.push_back(m);
        }
        unmakeMove(b, m);
    }
}

bool isCheckmate(Board& b) {
    MoveList list;
    generateLegalMoves(b, list);
    return isInCheck(b, b.sideToMove) && list.empty();
}

bool isStalemate(Board& b) {
    MoveList list;
    generateLegalMoves(b, list);
    return !isInCheck(b, b.sideToMove) && list.empty();
}