#include "utils/square.hpp"

#include <stdexcept>

namespace chesslab {

Square squareFromAlgebraic(std::string_view algebraic) {
    if (algebraic.size() != 2 || algebraic[0] < 'a' || algebraic[0] > 'h' || algebraic[1] < '1' || algebraic[1] > '8') {
        throw std::invalid_argument("Invalid algebraic square: " + std::string(algebraic));
    }
    return makeSquare(algebraic[0] - 'a', algebraic[1] - '1');
}

std::string squareToAlgebraic(Square square) {
    if (!isValidSquare(square)) {
        throw std::invalid_argument("Invalid square index");
    }
    return {static_cast<char>('a' + fileOf(square)), static_cast<char>('1' + rankOf(square))};
}

} // namespace chesslab
