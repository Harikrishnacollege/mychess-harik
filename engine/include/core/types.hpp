#pragma once

#include <cstddef>
#include <cstdint>

namespace chesslab {

using Bitboard = std::uint64_t;
using Square = std::uint8_t;

enum class Color : std::uint8_t {
    White,
    Black,
};

enum class PieceType : std::uint8_t {
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King,
    None,
};

enum class Piece : std::uint8_t {
    WhitePawn = 0,
    WhiteKnight,
    WhiteBishop,
    WhiteRook,
    WhiteQueen,
    WhiteKing,
    BlackPawn,
    BlackKnight,
    BlackBishop,
    BlackRook,
    BlackQueen,
    BlackKing,
    None,
};

enum class CastlingRights : std::uint8_t {
    None = 0,
    WhiteKingSide = 1U << 0U,
    WhiteQueenSide = 1U << 1U,
    BlackKingSide = 1U << 2U,
    BlackQueenSide = 1U << 3U,
};

constexpr CastlingRights operator|(CastlingRights lhs, CastlingRights rhs) noexcept {
    return static_cast<CastlingRights>(static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

constexpr CastlingRights operator&(CastlingRights lhs, CastlingRights rhs) noexcept {
    return static_cast<CastlingRights>(static_cast<std::uint8_t>(lhs) & static_cast<std::uint8_t>(rhs));
}

constexpr CastlingRights& operator|=(CastlingRights& lhs, CastlingRights rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

constexpr bool hasCastlingRight(CastlingRights rights, CastlingRights right) noexcept {
    return (rights & right) != CastlingRights::None;
}

constexpr std::size_t pieceIndex(Piece piece) noexcept {
    return static_cast<std::size_t>(piece);
}

constexpr bool isWhitePiece(Piece piece) noexcept {
    return piece != Piece::None && pieceIndex(piece) < pieceIndex(Piece::BlackPawn);
}

constexpr bool isBlackPiece(Piece piece) noexcept {
    return piece != Piece::None && pieceIndex(piece) >= pieceIndex(Piece::BlackPawn);
}

constexpr PieceType pieceType(Piece piece) noexcept {
    switch (piece) {
    case Piece::WhitePawn:
    case Piece::BlackPawn:
        return PieceType::Pawn;
    case Piece::WhiteKnight:
    case Piece::BlackKnight:
        return PieceType::Knight;
    case Piece::WhiteBishop:
    case Piece::BlackBishop:
        return PieceType::Bishop;
    case Piece::WhiteRook:
    case Piece::BlackRook:
        return PieceType::Rook;
    case Piece::WhiteQueen:
    case Piece::BlackQueen:
        return PieceType::Queen;
    case Piece::WhiteKing:
    case Piece::BlackKing:
        return PieceType::King;
    case Piece::None:
        return PieceType::None;
    }
    return PieceType::None;
}

} // namespace chesslab
