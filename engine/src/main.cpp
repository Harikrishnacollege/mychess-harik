#include "board/board.hpp"
#include "search/search.hpp"
#include "utils/square.hpp"

#include <iostream>
#include <limits>
#include <string>

namespace {

std::string moveToUci(const chesslab::Move& move) {
    std::string result = chesslab::squareToAlgebraic(move.from) + chesslab::squareToAlgebraic(move.to);
    if (move.isPromotion()) {
        switch (chesslab::pieceType(move.promotionPiece)) {
        case chesslab::PieceType::Queen: result += 'q'; break;
        case chesslab::PieceType::Rook: result += 'r'; break;
        case chesslab::PieceType::Bishop: result += 'b'; break;
        case chesslab::PieceType::Knight: result += 'n'; break;
        case chesslab::PieceType::Pawn:
        case chesslab::PieceType::King:
        case chesslab::PieceType::None:
            break;
        }
    }
    return result;
}

bool parsePositiveMilliseconds(const std::string& text, std::int64_t& milliseconds) {
    try {
        const long long parsed = std::stoll(text);
        if (parsed <= 0) return false;
        milliseconds = static_cast<std::int64_t>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

int runTimedSearch(chesslab::Board board, std::int64_t milliseconds) {
    chesslab::SearchConfig config;
    config.maxDepth = 64;
    config.iterativeDeepening = true;
    config.timeLimitMilliseconds = milliseconds;
    config.diagnostics = &std::cout;
    const chesslab::SearchResult result = chesslab::searchBestMove(board, config);
    std::cout << "completedDepth=" << result.completedDepth
              << " best=" << (result.bestMove.has_value() ? moveToUci(*result.bestMove) : "none")
              << " score=" << result.score
              << " nodes=" << result.stats.nodes
              << " durationMs=" << result.stats.durationMilliseconds
              << " nps=" << result.stats.nodesPerSecond
              << " reason=" << chesslab::searchTerminationReasonName(result.terminationReason)
              << '\n';
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 3 && std::string(argv[1]) == "--evaluate-fen") {
        const chesslab::Board board(argv[2]);
        const chesslab::EvaluationBreakdown breakdown = chesslab::evaluatePosition(board, chesslab::Color::White);
        std::cout << "Material: " << breakdown.materialScore << '\n'
                  << "Pawn PST: " << breakdown.pawnPositionalScore << '\n'
                  << "Knight PST: " << breakdown.knightPositionalScore << '\n'
                  << "Bishop PST: " << breakdown.bishopPositionalScore << '\n'
                  << "Rook PST: " << breakdown.rookPositionalScore << '\n'
                  << "Queen PST: " << breakdown.queenPositionalScore << '\n'
                  << "King PST: " << breakdown.kingPositionalScore << '\n'
                  << "Mobility: " << breakdown.mobilityScore << '\n'
                  << "Centre control: " << breakdown.centreControlScore << '\n'
                  << "Pawn structure: " << breakdown.pawnStructureScore << '\n'
                  << "King safety: " << breakdown.kingSafetyScore << '\n'
                  << "Bishop pair: " << breakdown.bishopPairScore << '\n'
                  << "Rook activity: " << breakdown.rookActivityScore << '\n'
                  << "Total evaluation: " << breakdown.totalScore << '\n';
        return 0;
    }
    if (argc == 3 && std::string(argv[1]) == "--search") {
        const int depth = std::stoi(argv[2]);
        chesslab::Board board;
        chesslab::SearchConfig config;
        config.maxDepth = depth;
        config.diagnostics = &std::cout;
        const chesslab::SearchResult result = chesslab::searchBestMove(board, config);
        std::cout << "completedDepth=" << result.completedDepth
                  << " durationMs=" << result.stats.durationMilliseconds
                  << " nps=" << result.stats.nodesPerSecond << '\n';
        return 0;
    }
    if (argc == 4 && std::string(argv[1]) == "--search-fen") {
        const chesslab::Board board(argv[2]);
        const int depth = std::stoi(argv[3]);
        chesslab::Board searchableBoard = board;
        chesslab::SearchConfig config;
        config.maxDepth = depth;
        config.diagnostics = &std::cout;
        const chesslab::SearchResult result = chesslab::searchBestMove(searchableBoard, config);
        std::cout << "completedDepth=" << result.completedDepth
                  << " leafNodes=" << result.stats.leafNodes
                  << " maximumDepth=" << result.stats.maximumDepthReached
                  << " durationMs=" << result.stats.durationMilliseconds
                  << " nps=" << result.stats.nodesPerSecond << '\n';
        return 0;
    }
    if (argc == 3 && std::string(argv[1]) == "--search-time") {
        std::int64_t milliseconds = 0;
        if (!parsePositiveMilliseconds(argv[2], milliseconds)) {
            std::cerr << "Time limit must be a positive integer number of milliseconds.\n";
            return 2;
        }
        return runTimedSearch(chesslab::Board{}, milliseconds);
    }
    if (argc == 4 && std::string(argv[1]) == "--search-time-fen") {
        std::int64_t milliseconds = 0;
        if (!parsePositiveMilliseconds(argv[3], milliseconds)) {
            std::cerr << "Time limit must be a positive integer number of milliseconds.\n";
            return 2;
        }
        return runTimedSearch(chesslab::Board(argv[2]), milliseconds);
    }

    const chesslab::Board board;
    std::cout << board.fen() << "\n\n";
    board.print(std::cout);
    return 0;
}
