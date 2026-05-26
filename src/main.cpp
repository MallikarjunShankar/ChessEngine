#include "../include/chess.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include "../include/search.h"
#include "../include/zobrist.h"
#include <iostream>
#include <string>
#include <chrono>
#include <sstream>

Move parseMove(const std::string& s, Board& b) {
    if (s.length() < 4) return Move();
    int fc = s[0] - 'a';  int fr = 8 - (s[1] - '0');
    int tc = s[2] - 'a';  int tr = 8 - (s[3] - '0');
    uint8_t promo = EMPTY;
    if (s.size() == 5) {
        switch (s[4]) {
            case 'q': promo = QUEEN;  break;
            case 'r': promo = ROOK;   break;
            case 'b': promo = BISHOP; break;
            case 'n': promo = KNIGHT; break;
        }
    }

    MoveList legal;
    generateLegalMoves(b, legal);
    for (int i = 0; i < legal.size(); i++) {
        Move m = legal[i];
        if (m.fromRow==fr && m.fromCol==fc &&
            m.toRow==tr   && m.toCol==tc   &&
            m.promotion==promo)
            return m;
    }
    return Move();
}

int main() {
    zobrist.init();
    Board board;
    board.init();

    std::cout << "Chess Engine v1.0 - type 'help' for commands\n";
    printBoard(board);

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "quit") break;
        if (line == "help") {
            std::cout << "  <move>  e.g. e2e4 - make a move\n"
                      << "  go      - engine plays\n"
                      << "  new     - new game\n"
                      << "  print   - show board\n"
                      << "  quit    - exit\n";
            continue;
        }
        if (line == "new")   { board.init(); printBoard(board); continue; }
        if (line == "print") { printBoard(board); continue; }

        bool engineShouldPlay = false;

        if (line == "go") {
            engineShouldPlay = true;
        } else if (line.size() >= 4) {
            Move m = parseMove(line, board);
            if (!m.isNull()) {
                makeMove(board, m);
                printBoard(board);

                if (isCheckmate(board))
                    std::cout << "Checkmate!\n";
                else if (isStalemate(board))
                    std::cout << "Stalemate.\n";
                else
                    engineShouldPlay = true; // Engine replies automatically
            } else {
                std::cout << "Illegal move: " << line << "\n";
            }
        }

        if (engineShouldPlay) {
            std::cout << "Thinking...\n";
            Move m = iterativeDeepening(board, 7, std::chrono::milliseconds(5000));
            if (m.isNull()) {
                std::cout << "No legal moves - game over\n";
            } else {
                makeMove(board, m);
                printBoard(board);
                
                if (isCheckmate(board))
                    std::cout << "Checkmate!\n";
                else if (isStalemate(board))
                    std::cout << "Stalemate.\n";
            }
        }
    }
    return 0;
}