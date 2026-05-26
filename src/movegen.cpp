#include "../include/movegen.h"

const int ROOK_DIRS[4][2]   = { {-1,0},{1,0},{0,-1},{0,1} };
const int BISHOP_DIRS[4][2] = { {-1,-1},{-1,1},{1,-1},{1,1} };
const int QUEEN_DIRS[8][2]  = { {-1,0},{1,0},{0,-1},{0,1}, {-1,-1},{-1,1},{1,-1},{1,1} };
const int KNIGHT_MOVES[8][2] = { {-2,-1},{-2,1},{-1,-2},{-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1} };
const int KING_MOVES[8][2]  = { {-1,-1},{-1,0},{-1,1},{0,-1}, {0,1}, {1,-1},{1,0}, {1,1} };

inline Move makeMove(int fr, int fc, int tr, int tc) {
    Move m;
    m.fromRow = fr; m.fromCol = fc;
    m.toRow   = tr; m.toCol   = tc;
    return m;
}

inline Move makeCaptureMove(int fr, int fc, int tr, int tc, uint8_t cap) {
    Move m = makeMove(fr, fc, tr, tc);
    m.captured = cap;
    return m;
}

inline void genSlidingMoves(const Board& b, int r, int c, const int dirs[][2], int nDirs, MoveList& moves, bool capturesOnly) {
    uint8_t myColor = pieceColor(b.squares[r][c]);
    for (int d = 0; d < nDirs; d++) {
        int nr = r + dirs[d][0];
        int nc = c + dirs[d][1];
        while (Board::inBounds(nr, nc)) {
            uint8_t target = b.squares[nr][nc];
            if (isEmpty(target)) {
                if (!capturesOnly) moves.push_back(makeMove(r, c, nr, nc));
            } else if (pieceColor(target) != myColor) {
                moves.push_back(makeCaptureMove(r, c, nr, nc, target));
                break;
            } else {
                break;
            }
            nr += dirs[d][0];
            nc += dirs[d][1];
        }
    }
}

inline void genPawnMoves(const Board& b, int r, int c, MoveList& moves, bool capturesOnly) {
    uint8_t color = pieceColor(b.squares[r][c]);
    int     dir   = (color == WHITE) ? -1 : 1;
    int     start = (color == WHITE) ? 6 : 1;
    int     promo = (color == WHITE) ? 0 : 7;

    int nr = r + dir;
    if (!capturesOnly && Board::inBounds(nr, c) && isEmpty(b.squares[nr][c])) {
        if (nr == promo) {
            for (uint8_t pt : {QUEEN, ROOK, BISHOP, KNIGHT}) {
                Move m = makeMove(r, c, nr, c);
                m.promotion = pt;
                moves.push_back(m);
            }
        } else {
            moves.push_back(makeMove(r, c, nr, c));
        }

        if (r == start) {
            int nr2 = r + 2 * dir;
            if (isEmpty(b.squares[nr2][c])) {
                Move m = makeMove(r, c, nr2, c);
                m.isDoublePush = true;
                moves.push_back(m);
            }
        }
    }

    for (int dc : {-1, 1}) {
        int nc = c + dc;
        if (!Board::inBounds(nr, nc)) continue;

        uint8_t target = b.squares[nr][nc];
        if (!isEmpty(target) && pieceColor(target) != color) {
            if (nr == promo) {
                for (uint8_t pt : {QUEEN, ROOK, BISHOP, KNIGHT}) {
                    Move m = makeCaptureMove(r, c, nr, nc, target);
                    m.promotion = pt;
                    moves.push_back(m);
                }
            } else {
                moves.push_back(makeCaptureMove(r, c, nr, nc, target));
            }
        }

        if (nc == b.enPassantFile && nr == b.enPassantRow) {
            Move m = makeMove(r, c, nr, nc);
            m.isEnPassant = true;
            m.captured = makePiece(PAWN, enemyColor(color));
            moves.push_back(m);
        }
    }
}

inline void genCastlingMoves(const Board& b, uint8_t color, MoveList& moves) {
    int row = (color == WHITE) ? 7 : 0;
    auto canCastleKS = (color == WHITE) ? b.castleWK : b.castleBK;
    auto canCastleQS = (color == WHITE) ? b.castleWQ : b.castleBQ;

    if (canCastleKS
        && isEmpty(b.squares[row][5])
        && isEmpty(b.squares[row][6])
        && !isSquareAttacked(b, row, 4, enemyColor(color))
        && !isSquareAttacked(b, row, 5, enemyColor(color)))
    {
        Move m = makeMove(row, 4, row, 6);
        m.isCastle = true;
        moves.push_back(m);
    }

    if (canCastleQS
        && isEmpty(b.squares[row][1])
        && isEmpty(b.squares[row][2])
        && isEmpty(b.squares[row][3])
        && !isSquareAttacked(b, row, 4, enemyColor(color))
        && !isSquareAttacked(b, row, 3, enemyColor(color)))
    {
        Move m = makeMove(row, 4, row, 2);
        m.isCastle = true;
        moves.push_back(m);
    }
}

void generatePseudoLegalInternal(const Board& b, MoveList& moves, bool capturesOnly) {
    uint8_t color = b.sideToMove;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            uint8_t sq = b.squares[r][c];
            if (isEmpty(sq) || pieceColor(sq) != color) continue;

            switch (pieceType(sq)) {
            case PAWN:
                genPawnMoves(b, r, c, moves, capturesOnly);
                break;
            case KNIGHT:
                for (auto& d : KNIGHT_MOVES) {
                    int nr = r+d[0], nc = c+d[1];
                    if (!Board::inBounds(nr,nc)) continue;
                    uint8_t t = b.squares[nr][nc];
                    if (isEmpty(t)) {
                        if (!capturesOnly) moves.push_back(makeMove(r,c,nr,nc));
                    } else if (pieceColor(t) != color) {
                        moves.push_back(makeCaptureMove(r,c,nr,nc,t));
                    }
                } break;
            case BISHOP:
                genSlidingMoves(b, r, c, BISHOP_DIRS, 4, moves, capturesOnly); break;
            case ROOK:
                genSlidingMoves(b, r, c, ROOK_DIRS, 4, moves, capturesOnly); break;
            case QUEEN:
                genSlidingMoves(b, r, c, QUEEN_DIRS, 8, moves, capturesOnly); break;
            case KING:
                for (auto& d : KING_MOVES) {
                    int nr = r+d[0], nc = c+d[1];
                    if (!Board::inBounds(nr,nc)) continue;
                    uint8_t t = b.squares[nr][nc];
                    if (isEmpty(t)) {
                        if (!capturesOnly) moves.push_back(makeMove(r,c,nr,nc));
                    } else if (pieceColor(t) != color) {
                        moves.push_back(makeCaptureMove(r,c,nr,nc,t));
                    }
                }
                if (!capturesOnly) genCastlingMoves(b, color, moves);
                break;
            }
        }
    }
}

void generatePseudoLegal(const Board& b, MoveList& moves) {
    generatePseudoLegalInternal(b, moves, false);
}

void generatePseudoLegalCaptures(const Board& b, MoveList& moves) {
    generatePseudoLegalInternal(b, moves, true);
}
