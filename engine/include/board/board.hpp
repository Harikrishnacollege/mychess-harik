#pragma once

#include "core/move.hpp"
#include "core/types.hpp"

#include <array>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace chesslab {

struct UndoState {
    std::array<Bitboard, pieceIndex(Piece::None)> pieceBitboards{};
    Bitboard whiteOccupancy{};
    Bitboard blackOccupancy{};
    Bitboard occupancy{};
    Color sideToMove{Color::White};
    CastlingRights castlingRights{CastlingRights::None};
    std::optional<Square> enPassantSquare{};
    std::uint32_t halfmoveClock{};
    std::uint32_t fullmoveNumber{1};
    std::size_t repetitionHistorySize{};
};

class Board {
public:
    static constexpr std::string_view StartingFen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    Board();
    explicit Board(std::string_view fen);

    void reset();
    void setFen(std::string_view fen);
    [[nodiscard]] std::string fen() const;

    [[nodiscard]] Piece pieceAt(Square square) const noexcept;
    [[nodiscard]] Bitboard pieceBitboard(Piece piece) const noexcept;
    [[nodiscard]] Bitboard whiteOccupancy() const noexcept;
    [[nodiscard]] Bitboard blackOccupancy() const noexcept;
    [[nodiscard]] Bitboard occupancy() const noexcept;

    [[nodiscard]] Color sideToMove() const noexcept;
    [[nodiscard]] CastlingRights castlingRights() const noexcept;
    [[nodiscard]] std::optional<Square> enPassantSquare() const noexcept;
    [[nodiscard]] std::uint32_t halfmoveClock() const noexcept;
    [[nodiscard]] std::uint32_t fullmoveNumber() const noexcept;
    [[nodiscard]] std::uint64_t positionKey() const noexcept;
    [[nodiscard]] bool isThreefoldRepetition() const noexcept;

    void makeMove(const Move& move);
    void makeMove(const Move& move, UndoState& undoState);
    void undoMove();
    void undoMove(const UndoState& undoState) noexcept;

    [[nodiscard]] bool operator==(const Board& other) const noexcept;
    [[nodiscard]] bool operator!=(const Board& other) const noexcept;

    void print(std::ostream& output) const;

private:
    std::array<Bitboard, pieceIndex(Piece::None)> pieceBitboards_{};
    Bitboard whiteOccupancy_{};
    Bitboard blackOccupancy_{};
    Bitboard occupancy_{};
    Color sideToMove_{Color::White};
    CastlingRights castlingRights_{CastlingRights::None};
    std::optional<Square> enPassantSquare_{};
    std::uint32_t halfmoveClock_{};
    std::uint32_t fullmoveNumber_{1};
    std::vector<std::uint64_t> repetitionHistory_{};
    std::vector<UndoState> undoStack_{};

    void calculateOccupancy() noexcept;
    [[nodiscard]] std::optional<Square> effectiveEnPassantSquare() const noexcept;
};

} // namespace chesslab
