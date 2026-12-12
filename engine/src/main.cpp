#include "board/board.hpp"

#include <iostream>

int main() {
    const chesslab::Board board;
    std::cout << board.fen() << "\n\n";
    board.print(std::cout);
    return 0;
}
