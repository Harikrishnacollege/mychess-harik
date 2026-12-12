#include "search/search.hpp"

#include "movegen/legal.hpp"
#include "utils/square.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <ostream>
#include <string>

namespace chesslab {
namespace {

using Clock = std::chrono::steady_clock;
constexpr int InfinityScore = 32000;
constexpr std::uint64_t TimeCheckInterval = 256;

std::string moveToText(const Move& move) {
    std::string result = squareToAlgebraic(move.from) + squareToAlgebraic(move.to);
    if (move.isPromotion()) {
        switch (pieceType(move.promotionPiece)) {
        case PieceType::Queen: result += 'q'; break;
        case PieceType::Rook: result += 'r'; break;
        case PieceType::Bishop: result += 'b'; break;
        case PieceType::Knight: result += 'n'; break;
        case PieceType::Pawn:
        case PieceType::King:
        case PieceType::None:
            break;
        }
    }
    return result;
}

struct SearchContext {
    const SearchConfig& config;
    SearchStats stats{};
    SearchTerminationReason terminationReason{SearchTerminationReason::Completed};
    Clock::time_point startTime{Clock::now()};
    std::uint64_t nextTimeCheckNode{};
};

bool shouldStop(SearchContext& context, bool forceTimeCheck = false) {
    if (context.config.nodeLimit != 0 && context.stats.nodes >= context.config.nodeLimit) {
        context.terminationReason = SearchTerminationReason::NodeLimit;
        return true;
    }
    if (context.config.cancellationFlag != nullptr && context.config.cancellationFlag->load()) {
        context.terminationReason = SearchTerminationReason::Cancelled;
        return true;
    }
    if (context.config.timeLimitMilliseconds > 0 &&
        (forceTimeCheck || context.stats.nodes >= context.nextTimeCheckNode)) {
        context.nextTimeCheckNode = context.stats.nodes + TimeCheckInterval;
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            Clock::now() - context.startTime);
        if (elapsed.count() >= context.config.timeLimitMilliseconds) {
            context.terminationReason = SearchTerminationReason::TimeLimit;
            return true;
        }
    }
    return false;
}

int negamax(Board& board, int depthRemaining, int alpha, int beta, int ply, SearchContext& context) {
    if (shouldStop(context)) {
        return 0;
    }

    ++context.stats.nodes;
    context.stats.maximumDepthReached = std::max(context.stats.maximumDepthReached, ply);
    const auto legalMoves = generateLegalMoves(board);

    if (legalMoves.empty()) {
        ++context.stats.leafNodes;
        if (isInCheck(board, board.sideToMove())) {
            return -MateScore + ply;
        }
        return 0;
    }
    if (depthRemaining <= 0) {
        ++context.stats.leafNodes;
        if (isInsufficientMaterial(board) || isFiftyMoveRule(board) || isThreefoldRepetition(board)) {
            return 0;
        }
        return evaluatePosition(board, board.sideToMove()).totalScore;
    }

    int bestScore = -InfinityScore;
    for (const Move& move : legalMoves) {
        if (shouldStop(context)) {
            break;
        }
        UndoState undoState;
        board.makeMove(move, undoState);
        const int score = -negamax(board, depthRemaining - 1, -beta, -alpha, ply + 1, context);
        board.undoMove(undoState);

        if (context.terminationReason != SearchTerminationReason::Completed) {
            break;
        }
        bestScore = std::max(bestScore, score);
        alpha = std::max(alpha, score);
        if (context.config.useAlphaBeta && alpha >= beta) {
            ++context.stats.alphaBetaCutoffs;
            break;
        }
    }
    return bestScore == -InfinityScore ? 0 : bestScore;
}

bool searchRootAtDepth(Board& board, const std::vector<Move>& rootMoves, int depth,
                       SearchContext& context, Move& bestMove, int& bestScore) {
    int alpha = -InfinityScore;
    constexpr int beta = InfinityScore;
    int localBestScore = -InfinityScore;
    std::optional<Move> localBestMove;

    for (const Move& move : rootMoves) {
        if (shouldStop(context, true)) {
            return false;
        }
        UndoState undoState;
        board.makeMove(move, undoState);
        const int score = -negamax(board, depth - 1, -beta, -alpha, 1, context);
        board.undoMove(undoState);
        if (context.terminationReason != SearchTerminationReason::Completed) {
            return false;
        }

        if (!localBestMove.has_value() || score > localBestScore) {
            localBestScore = score;
            localBestMove = move;
        }
        alpha = std::max(alpha, score);
        if (context.config.useAlphaBeta && alpha >= beta) {
            ++context.stats.alphaBetaCutoffs;
            break;
        }
    }

    if (!localBestMove.has_value()) {
        return false;
    }
    bestMove = *localBestMove;
    bestScore = localBestScore;
    return true;
}

void finishStats(SearchResult& result, SearchContext& context) {
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - context.startTime);
    result.stats = context.stats;
    result.stats.durationMilliseconds = elapsed.count();
    const double seconds = elapsed.count() / 1000.0;
    result.stats.nodesPerSecond = seconds > 0.0 ? static_cast<double>(result.stats.nodes) / seconds : 0.0;
}

} // namespace

const char* searchTerminationReasonName(SearchTerminationReason reason) noexcept {
    switch (reason) {
    case SearchTerminationReason::Completed: return "completed";
    case SearchTerminationReason::TimeLimit: return "time-limit";
    case SearchTerminationReason::NodeLimit: return "node-limit";
    case SearchTerminationReason::Cancelled: return "cancelled";
    }
    return "unknown";
}

SearchResult searchBestMove(Board& board, const SearchConfig& config) {
    SearchResult result;
    SearchContext context{config};
    const auto rootMoves = generateLegalMoves(board);
    const bool useIterativeDeepening = config.iterativeDeepening || config.timeLimitMilliseconds > 0;
    if (rootMoves.empty()) {
        result.score = isInCheck(board, board.sideToMove()) ? -MateScore : 0;
        finishStats(result, context);
        return result;
    }
    if (config.maxDepth <= 0) {
        result.score = evaluatePosition(board, board.sideToMove()).totalScore;
        result.completedDepth = 0;
        finishStats(result, context);
        return result;
    }

    if (shouldStop(context)) {
        if (useIterativeDeepening) {
            result.bestMove = rootMoves.front();
            result.score = evaluatePosition(board, board.sideToMove()).totalScore;
        } else {
            result.score = evaluatePosition(board, board.sideToMove()).totalScore;
        }
        result.terminationReason = context.terminationReason;
        finishStats(result, context);
        return result;
    }

    if (useIterativeDeepening) {
        result.bestMove = rootMoves.front();
        result.score = evaluatePosition(board, board.sideToMove()).totalScore;
        for (int depth = 1; depth <= config.maxDepth; ++depth) {
            Move iterationBestMove{};
            int iterationScore = 0;
            if (!searchRootAtDepth(board, rootMoves, depth, context, iterationBestMove, iterationScore)) {
                break;
            }
            result.bestMove = iterationBestMove;
            result.score = iterationScore;
            result.completedDepth = depth;
            if (config.diagnostics != nullptr) {
                *config.diagnostics << "Depth: " << depth
                                    << " | Best: " << moveToText(iterationBestMove)
                                    << " | Score: " << iterationScore
                                    << " | Nodes: " << context.stats.nodes << '\n';
            }
        }
    } else {
        Move fixedBestMove{};
        int fixedBestScore = 0;
        if (searchRootAtDepth(board, rootMoves, config.maxDepth, context, fixedBestMove, fixedBestScore)) {
            result.bestMove = fixedBestMove;
            result.score = fixedBestScore;
            result.completedDepth = config.maxDepth;
        } else {
            result.score = evaluatePosition(board, board.sideToMove()).totalScore;
            result.completedDepth = 0;
        }
    }

    result.terminationReason = context.terminationReason;
    finishStats(result, context);
    if (config.diagnostics != nullptr) {
        *config.diagnostics << (useIterativeDeepening ? "Final: " : "depth=")
                            << (useIterativeDeepening ? "depth=" : "") << result.completedDepth
                            << " score=" << result.score
                            << " nodes=" << result.stats.nodes
                            << " durationMs=" << result.stats.durationMilliseconds
                            << " cutoffs=" << result.stats.alphaBetaCutoffs
                            << " best=" << (result.bestMove.has_value() ? moveToText(*result.bestMove) : "none")
                            << " nps=" << result.stats.nodesPerSecond
                            << " reason=" << searchTerminationReasonName(result.terminationReason)
                            << '\n';
    }
    return result;
}

} // namespace chesslab
