#include "../include/chess.h"
#include "../include/zobrist.h"

void Board::init() {
    for (auto& row : squares) {
        for (auto& sq : row) {
            sq = EMPTY;
        }
    }

    uint8_t backRank[] = {
        ROOK, KNIGHT, BISHOP, QUEEN,
        KING, BISHOP, KNIGHT, ROOK
    };

    for (int i = 0; i < 8; i++) {
        squares[0][i] = makePiece(backRank[i], BLACK);
        squares[1][i] = makePiece(PAWN, BLACK);
        squares[6][i] = makePiece(PAWN, WHITE);
        squares[7][i] = makePiece(backRank[i], WHITE);
    }

    sideToMove = WHITE;
    castleWK = castleWQ = castleBK = castleBQ = true;
    enPassantFile = -1;
    enPassantRow  = -1;
    halfmoveClock = 0;
    fullMoveNumber = 1;
    historyPly = 0;
    hashKey = hashBoard(*this);
}

void makeMove(Board& b, Move& m) {
    UndoInfo& ui = b.history[b.historyPly++];
    ui.castleWK = b.castleWK;
    ui.castleWQ = b.castleWQ;
    ui.castleBK = b.castleBK;
    ui.castleBQ = b.castleBQ;
    ui.enPassantFile = b.enPassantFile;
    ui.enPassantRow = b.enPassantRow;
    ui.halfmoveClock = b.halfmoveClock;
    ui.capturedPiece = m.captured;
    ui.hashKey = b.hashKey;

    uint8_t piece = b.squares[m.fromRow][m.fromCol];
    uint8_t color = pieceColor(piece);

    b.hashKey ^= zobrist.pieces[pieceIndex(piece)][m.fromRow * 8 + m.fromCol];
    b.squares[m.fromRow][m.fromCol] = EMPTY;

    if (m.captured != EMPTY && !m.isEnPassant) {
        b.hashKey ^= zobrist.pieces[pieceIndex(m.captured)][m.toRow * 8 + m.toCol];
    }

    b.squares[m.toRow][m.toCol] = piece;
    b.hashKey ^= zobrist.pieces[pieceIndex(piece)][m.toRow * 8 + m.toCol];

    if (m.promotion != EMPTY) {
        b.hashKey ^= zobrist.pieces[pieceIndex(piece)][m.toRow * 8 + m.toCol];
        b.squares[m.toRow][m.toCol] = makePiece(m.promotion, color);
        b.hashKey ^= zobrist.pieces[pieceIndex(b.squares[m.toRow][m.toCol])][m.toRow * 8 + m.toCol];
    }

    if (m.isEnPassant) {
        int capRow = m.fromRow;
        uint8_t capPiece = b.squares[capRow][m.toCol];
        b.hashKey ^= zobrist.pieces[pieceIndex(capPiece)][capRow * 8 + m.toCol];
        b.squares[capRow][m.toCol] = EMPTY;
    }

    if (m.isCastle) {
        if (m.toCol == 6) {
            b.hashKey ^= zobrist.pieces[pieceIndex(b.squares[m.toRow][7])][m.toRow * 8 + 7];
            b.squares[m.toRow][5] = b.squares[m.toRow][7];
            b.squares[m.toRow][7] = EMPTY;
            b.hashKey ^= zobrist.pieces[pieceIndex(b.squares[m.toRow][5])][m.toRow * 8 + 5];
        } else {
            b.hashKey ^= zobrist.pieces[pieceIndex(b.squares[m.toRow][0])][m.toRow * 8 + 0];
            b.squares[m.toRow][3] = b.squares[m.toRow][0];
            b.squares[m.toRow][0] = EMPTY;
            b.hashKey ^= zobrist.pieces[pieceIndex(b.squares[m.toRow][3])][m.toRow * 8 + 3];
        }
    }

    if (b.enPassantFile >= 0) {
        b.hashKey ^= zobrist.enPassant[b.enPassantFile];
    }
    b.enPassantFile = -1;

    if (m.isDoublePush) {
        b.enPassantFile = m.toCol;
        b.enPassantRow = (m.fromRow + m.toRow) / 2;
        b.hashKey ^= zobrist.enPassant[b.enPassantFile];
    }

    if (pieceType(piece) == KING) {
        if (color == WHITE) b.castleWK = b.castleWQ = false;
        else                 b.castleBK = b.castleBQ = false;
    }
    if (pieceType(piece) == ROOK) {
        if (m.fromRow == 7 && m.fromCol == 0) b.castleWQ = false;
        if (m.fromRow == 7 && m.fromCol == 7) b.castleWK = false;
        if (m.fromRow == 0 && m.fromCol == 0) b.castleBQ = false;
        if (m.fromRow == 0 && m.fromCol == 7) b.castleBK = false;
    }

    if (pieceType(piece) == PAWN || m.captured != EMPTY)
        b.halfmoveClock = 0;
    else
        b.halfmoveClock++;

    if (color == BLACK) b.fullMoveNumber++;

    b.sideToMove = enemyColor(color);
    b.hashKey ^= zobrist.sideToMove;
}

void unmakeMove(Board& b, const Move& m) {
    b.historyPly--;
    UndoInfo& ui = b.history[b.historyPly];

    uint8_t movedPiece = b.squares[m.toRow][m.toCol];
    uint8_t color      = pieceColor(movedPiece);

    uint8_t origPiece  = (m.promotion != EMPTY)
                         ? makePiece(PAWN, color)
                         : movedPiece;
    b.squares[m.fromRow][m.fromCol] = origPiece;
    b.squares[m.toRow][m.toCol]     = m.captured;

    if (m.isEnPassant) {
        b.squares[m.toRow][m.toCol] = EMPTY;
        b.squares[m.fromRow][m.toCol] =
            makePiece(PAWN, enemyColor(color));
    }

    if (m.isCastle) {
        if (m.toCol == 6) {
            b.squares[m.toRow][7] = b.squares[m.toRow][5];
            b.squares[m.toRow][5] = EMPTY;
        } else {
            b.squares[m.toRow][0] = b.squares[m.toRow][3];
            b.squares[m.toRow][3] = EMPTY;
        }
    }

    b.castleWK = ui.castleWK;
    b.castleWQ = ui.castleWQ;
    b.castleBK = ui.castleBK;
    b.castleBQ = ui.castleBQ;
    b.enPassantFile = ui.enPassantFile;
    b.enPassantRow  = ui.enPassantRow;
    b.halfmoveClock = ui.halfmoveClock;
    b.hashKey = ui.hashKey;

    if (color == BLACK) b.fullMoveNumber--;
    b.sideToMove = color;
}