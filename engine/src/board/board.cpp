#include "board/board.hpp"

#include "utils/square.hpp"

#include <array>
#include <bit>
#include <charconv>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace chesslab {
namespace {

constexpr Square WhiteQueenRookSquare = makeSquare(0, 0);
constexpr Square WhiteKingRookSquare = makeSquare(7, 0);
constexpr Square BlackQueenRookSquare = makeSquare(0, 7);
constexpr Square BlackKingRookSquare = makeSquare(7, 7);

Piece pieceFromFenChar(char symbol) {
    switch (symbol) {
    case 'P': return Piece::WhitePawn;
    case 'N': return Piece::WhiteKnight;
    case 'B': return Piece::WhiteBishop;
    case 'R': return Piece::WhiteRook;
    case 'Q': return Piece::WhiteQueen;
    case 'K': return Piece::WhiteKing;
    case 'p': return Piece::BlackPawn;
    case 'n': return Piece::BlackKnight;
    case 'b': return Piece::BlackBishop;
    case 'r': return Piece::BlackRook;
    case 'q': return Piece::BlackQueen;
    case 'k': return Piece::BlackKing;
    default: return Piece::None;
    }
}

char fenCharFromPiece(Piece piece) {
    switch (piece) {
    case Piece::WhitePawn: return 'P';
    case Piece::WhiteKnight: return 'N';
    case Piece::WhiteBishop: return 'B';
    case Piece::WhiteRook: return 'R';
    case Piece::WhiteQueen: return 'Q';
    case Piece::WhiteKing: return 'K';
    case Piece::BlackPawn: return 'p';
    case Piece::BlackKnight: return 'n';
    case Piece::BlackBishop: return 'b';
    case Piece::BlackRook: return 'r';
    case Piece::BlackQueen: return 'q';
    case Piece::BlackKing: return 'k';
    case Piece::None: return ' ';
    }
    return ' ';
}

Color oppositeColor(Color color) noexcept {
    return color == Color::White ? Color::Black : Color::White;
}

bool isValidPromotionPiece(Piece piece, Color color) noexcept {
    if (piece == Piece::None || (isWhitePiece(piece) ? Color::White : Color::Black) != color) {
        return false;
    }
    const PieceType type = pieceType(piece);
    return type == PieceType::Knight || type == PieceType::Bishop ||
           type == PieceType::Rook || type == PieceType::Queen;
}

std::uint32_t parseCounter(std::string_view value, std::string_view fieldName, bool mustBePositive) {
    if (value.empty()) {
        throw std::invalid_argument("Empty " + std::string(fieldName) + " field");
    }

    std::uint32_t result{};
    const char* begin = value.data();
    const char* end = value.data() + value.size();
    const auto [parsedEnd, error] = std::from_chars(begin, end, result);
    if (error != std::errc{} || parsedEnd != end || (mustBePositive && result == 0)) {
        throw std::invalid_argument("Invalid " + std::string(fieldName) + " field");
    }
    return result;
}

CastlingRights parseCastlingRights(std::string_view field) {
    if (field == "-") {
        return CastlingRights::None;
    }
    if (field.empty()) {
        throw std::invalid_argument("Empty castling rights field");
    }

    CastlingRights rights = CastlingRights::None;
    for (char symbol : field) {
        CastlingRights right;
        switch (symbol) {
        case 'K': right = CastlingRights::WhiteKingSide; break;
        case 'Q': right = CastlingRights::WhiteQueenSide; break;
        case 'k': right = CastlingRights::BlackKingSide; break;
        case 'q': right = CastlingRights::BlackQueenSide; break;
        default: throw std::invalid_argument("Invalid castling rights field");
        }
        if (hasCastlingRight(rights, right)) {
            throw std::invalid_argument("Duplicate castling right");
        }
        rights |= right;
    }
    return rights;
}

std::optional<Square> parseEnPassantSquare(std::string_view field) {
    if (field == "-") {
        return std::nullopt;
    }
    const Square square = squareFromAlgebraic(field);
    if (rankOf(square) != 2 && rankOf(square) != 5) {
        throw std::invalid_argument("En passant target must be on rank 3 or 6");
    }
    return square;
}

std::array<std::string, 6> splitFen(std::string_view fen) {
    std::istringstream stream{std::string(fen)};
    std::array<std::string, 6> fields{};
    for (std::string& field : fields) {
        if (!(stream >> field)) {
            throw std::invalid_argument("FEN must contain exactly six fields");
        }
    }
    std::string extra;
    if (stream >> extra) {
        throw std::invalid_argument("FEN must contain exactly six fields");
    }
    return fields;
}

} // namespace

Board::Board() {
    reset();
}

Board::Board(std::string_view fenString) {
    setFen(fenString);
}

void Board::reset() {
    setFen(StartingFen);
}

void Board::setFen(std::string_view fenString) {
    const auto fields = splitFen(fenString);
    std::array<Bitboard, pieceIndex(Piece::None)> newPieceBitboards{};

    const std::string& placement = fields[0];
    std::size_t rank = 7;
    std::size_t file = 0;
    std::size_t whiteKingCount = 0;
    std::size_t blackKingCount = 0;

    for (char symbol : placement) {
        if (symbol == '/') {
            if (file != 8 || rank == 0) {
                throw std::invalid_argument("Malformed FEN board placement");
            }
            --rank;
            file = 0;
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(symbol)) != 0) {
            const int emptySquares = symbol - '0';
            if (emptySquares < 1 || emptySquares > 8 || file + static_cast<std::size_t>(emptySquares) > 8) {
                throw std::invalid_argument("Malformed FEN board placement");
            }
            file += static_cast<std::size_t>(emptySquares);
            continue;
        }

        const Piece piece = pieceFromFenChar(symbol);
        if (piece == Piece::None || file >= 8 || rank >= 8) {
            throw std::invalid_argument("Malformed FEN board placement");
        }
        const Square square = makeSquare(static_cast<int>(file), static_cast<int>(rank));
        newPieceBitboards[pieceIndex(piece)] |= bitAt(square);
        if (piece == Piece::WhiteKing) {
            ++whiteKingCount;
        } else if (piece == Piece::BlackKing) {
            ++blackKingCount;
        }
        ++file;
    }

    if (rank != 0 || file != 8 || whiteKingCount != 1 || blackKingCount != 1) {
        throw std::invalid_argument("Malformed FEN board placement");
    }

    Color newSideToMove;
    if (fields[1] == "w") {
        newSideToMove = Color::White;
    } else if (fields[1] == "b") {
        newSideToMove = Color::Black;
    } else {
        throw std::invalid_argument("Invalid side-to-move field");
    }

    const CastlingRights newCastlingRights = parseCastlingRights(fields[2]);
    const std::optional<Square> newEnPassantSquare = parseEnPassantSquare(fields[3]);
    const std::uint32_t newHalfmoveClock = parseCounter(fields[4], "halfmove clock", false);
    const std::uint32_t newFullmoveNumber = parseCounter(fields[5], "fullmove number", true);

    pieceBitboards_ = newPieceBitboards;
    sideToMove_ = newSideToMove;
    castlingRights_ = newCastlingRights;
    enPassantSquare_ = newEnPassantSquare;
    halfmoveClock_ = newHalfmoveClock;
    fullmoveNumber_ = newFullmoveNumber;
    calculateOccupancy();
    repetitionHistory_.clear();
    repetitionHistory_.push_back(positionKey());
    undoStack_.clear();
}

std::string Board::fen() const {
    std::ostringstream output;

    for (int rank = 7; rank >= 0; --rank) {
        int emptySquares = 0;
        for (int file = 0; file < 8; ++file) {
            const Piece piece = pieceAt(makeSquare(file, rank));
            if (piece == Piece::None) {
                ++emptySquares;
                continue;
            }
            if (emptySquares > 0) {
                output << emptySquares;
                emptySquares = 0;
            }
            output << fenCharFromPiece(piece);
        }
        if (emptySquares > 0) {
            output << emptySquares;
        }
        if (rank > 0) {
            output << '/';
        }
    }

    output << (sideToMove_ == Color::White ? " w " : " b ");
    std::string castling;
    if (hasCastlingRight(castlingRights_, CastlingRights::WhiteKingSide)) castling += 'K';
    if (hasCastlingRight(castlingRights_, CastlingRights::WhiteQueenSide)) castling += 'Q';
    if (hasCastlingRight(castlingRights_, CastlingRights::BlackKingSide)) castling += 'k';
    if (hasCastlingRight(castlingRights_, CastlingRights::BlackQueenSide)) castling += 'q';
    output << (castling.empty() ? "-" : castling) << ' ';
    output << (enPassantSquare_.has_value() ? squareToAlgebraic(*enPassantSquare_) : "-") << ' ';
    output << halfmoveClock_ << ' ' << fullmoveNumber_;
    return output.str();
}

Piece Board::pieceAt(Square square) const noexcept {
    if (!isValidSquare(square)) {
        return Piece::None;
    }
    const Bitboard squareBit = bitAt(square);
    for (std::size_t index = 0; index < pieceBitboards_.size(); ++index) {
        if ((pieceBitboards_[index] & squareBit) != 0) {
            return static_cast<Piece>(index);
        }
    }
    return Piece::None;
}

Bitboard Board::pieceBitboard(Piece piece) const noexcept {
    if (piece == Piece::None || pieceIndex(piece) >= pieceIndex(Piece::None)) {
        return 0;
    }
    return pieceBitboards_[pieceIndex(piece)];
}

Bitboard Board::whiteOccupancy() const noexcept {
    return whiteOccupancy_;
}

Bitboard Board::blackOccupancy() const noexcept {
    return blackOccupancy_;
}

Bitboard Board::occupancy() const noexcept {
    return occupancy_;
}

Color Board::sideToMove() const noexcept {
    return sideToMove_;
}

CastlingRights Board::castlingRights() const noexcept {
    return castlingRights_;
}

std::optional<Square> Board::enPassantSquare() const noexcept {
    return enPassantSquare_;
}

std::uint32_t Board::halfmoveClock() const noexcept {
    return halfmoveClock_;
}

std::uint32_t Board::fullmoveNumber() const noexcept {
    return fullmoveNumber_;
}

std::optional<Square> Board::effectiveEnPassantSquare() const noexcept {
    if (!enPassantSquare_.has_value() || pieceAt(*enPassantSquare_) != Piece::None) {
        return std::nullopt;
    }

    const Square target = *enPassantSquare_;
    const int direction = sideToMove_ == Color::White ? 1 : -1;
    const int capturedRank = rankOf(target) - direction;
    if (capturedRank < 0 || capturedRank >= BoardWidth) {
        return std::nullopt;
    }

    const Piece pawn = sideToMove_ == Color::White ? Piece::WhitePawn : Piece::BlackPawn;
    const Piece opposingPawn = sideToMove_ == Color::White ? Piece::BlackPawn : Piece::WhitePawn;
    const Square capturedSquare = makeSquare(fileOf(target), capturedRank);
    if (pieceAt(capturedSquare) != opposingPawn) {
        return std::nullopt;
    }

    for (const int fileDelta : {-1, 1}) {
        const int sourceFile = fileOf(target) + fileDelta;
        if (sourceFile >= 0 && sourceFile < BoardWidth && pieceAt(makeSquare(sourceFile, capturedRank)) == pawn) {
            return target;
        }
    }
    return std::nullopt;
}

std::uint64_t Board::positionKey() const noexcept {
    std::uint64_t hash = 1469598103934665603ULL;
    const auto mix = [&hash](std::uint64_t value) {
        hash ^= value + 0x9e3779b97f4a7c15ULL + (hash << 6U) + (hash >> 2U);
    };

    for (std::size_t index = 0; index < pieceBitboards_.size(); ++index) {
        Bitboard pieces = pieceBitboards_[index];
        while (pieces != 0) {
            const Square square = static_cast<Square>(std::countr_zero(pieces));
            pieces &= pieces - 1;
            mix((static_cast<std::uint64_t>(index) << 8U) | square);
        }
    }
    mix(sideToMove_ == Color::White ? 1ULL : 2ULL);
    mix(static_cast<std::uint8_t>(castlingRights_));
    if (const auto effectiveEnPassant = effectiveEnPassantSquare(); effectiveEnPassant.has_value()) {
        mix(0x100ULL | *effectiveEnPassant);
    }
    return hash;
}

bool Board::isThreefoldRepetition() const noexcept {
    if (repetitionHistory_.empty()) {
        return false;
    }
    const std::uint64_t current = repetitionHistory_.back();
    std::size_t occurrences = 0;
    for (const std::uint64_t key : repetitionHistory_) {
        if (key == current) {
            ++occurrences;
        }
    }
    return occurrences >= 3;
}

void Board::makeMove(const Move& move) {
    UndoState undoState;
    makeMove(move, undoState);
    undoStack_.push_back(std::move(undoState));
}

void Board::makeMove(const Move& move, UndoState& undoState) {
    if (!isValidSquare(move.from) || !isValidSquare(move.to)) {
        throw std::invalid_argument("Move contains an invalid square");
    }

    const Piece movingPiece = pieceAt(move.from);
    if (movingPiece == Piece::None || movingPiece != move.movingPiece) {
        throw std::invalid_argument("Move source does not contain the moving piece");
    }
    const Color movingColor = isWhitePiece(movingPiece) ? Color::White : Color::Black;
    if (movingColor != sideToMove_) {
        throw std::invalid_argument("Move is not for the side to move");
    }
    const Piece targetPiece = pieceAt(move.to);
    const bool enPassant = hasMoveFlag(move.flags, MoveFlag::EnPassant);
    const bool kingSideCastle = hasMoveFlag(move.flags, MoveFlag::KingSideCastle);
    const bool queenSideCastle = hasMoveFlag(move.flags, MoveFlag::QueenSideCastle);

    if (targetPiece != Piece::None && !move.isCapture()) {
        throw std::invalid_argument("Quiet move cannot land on an occupied square");
    }
    if (move.isCapture() && !enPassant && targetPiece != move.capturedPiece) {
        throw std::invalid_argument("Move capture does not match the board");
    }
    if (enPassant && (!move.isCapture() || targetPiece != Piece::None || pieceType(movingPiece) != PieceType::Pawn)) {
        throw std::invalid_argument("Invalid en passant move");
    }
    if (move.isPromotion() && (pieceType(movingPiece) != PieceType::Pawn || !isValidPromotionPiece(move.promotionPiece, movingColor))) {
        throw std::invalid_argument("Invalid promotion move");
    }
    if ((kingSideCastle || queenSideCastle) &&
        (pieceType(movingPiece) != PieceType::King || move.isCapture() || move.isPromotion() || kingSideCastle == queenSideCastle)) {
        throw std::invalid_argument("Invalid castling move");
    }

    Square capturedSquare = move.to;
    if (enPassant) {
        const int direction = movingColor == Color::White ? 1 : -1;
        const int capturedRank = rankOf(move.to) - direction;
        if (capturedRank < 0 || capturedRank >= BoardWidth) {
            throw std::invalid_argument("Invalid en passant target square");
        }
        capturedSquare = makeSquare(fileOf(move.to), capturedRank);
        const Piece expectedPawn = movingColor == Color::White ? Piece::BlackPawn : Piece::WhitePawn;
        if (pieceAt(capturedSquare) != expectedPawn || move.capturedPiece != expectedPawn) {
            throw std::invalid_argument("En passant captured piece does not match the board");
        }
    }

    Square rookFrom = 0;
    Square rookTo = 0;
    if (kingSideCastle || queenSideCastle) {
        const int homeRank = movingColor == Color::White ? 0 : 7;
        rookFrom = makeSquare(kingSideCastle ? 7 : 0, homeRank);
        rookTo = makeSquare(kingSideCastle ? 5 : 3, homeRank);
        const Piece rook = movingColor == Color::White ? Piece::WhiteRook : Piece::BlackRook;
        if (pieceAt(rookFrom) != rook || targetPiece != Piece::None) {
            throw std::invalid_argument("Castling rook or destination is invalid");
        }
    }

    undoState.pieceBitboards = pieceBitboards_;
    undoState.whiteOccupancy = whiteOccupancy_;
    undoState.blackOccupancy = blackOccupancy_;
    undoState.occupancy = occupancy_;
    undoState.sideToMove = sideToMove_;
    undoState.castlingRights = castlingRights_;
    undoState.enPassantSquare = enPassantSquare_;
    undoState.halfmoveClock = halfmoveClock_;
    undoState.fullmoveNumber = fullmoveNumber_;
    undoState.repetitionHistorySize = repetitionHistory_.size();

    pieceBitboards_[pieceIndex(movingPiece)] &= ~bitAt(move.from);
    if (move.isCapture()) {
        pieceBitboards_[pieceIndex(move.capturedPiece)] &= ~bitAt(capturedSquare);
    }
    if (move.isPromotion()) {
        pieceBitboards_[pieceIndex(move.promotionPiece)] |= bitAt(move.to);
    } else {
        pieceBitboards_[pieceIndex(movingPiece)] |= bitAt(move.to);
    }
    if (kingSideCastle || queenSideCastle) {
        const Piece rook = movingColor == Color::White ? Piece::WhiteRook : Piece::BlackRook;
        pieceBitboards_[pieceIndex(rook)] &= ~bitAt(rookFrom);
        pieceBitboards_[pieceIndex(rook)] |= bitAt(rookTo);
    }

    const auto clearCastlingRight = [this](CastlingRights right) {
        castlingRights_ = static_cast<CastlingRights>(static_cast<std::uint8_t>(castlingRights_) &
                                                       ~static_cast<std::uint8_t>(right));
    };
    if (pieceType(movingPiece) == PieceType::King) {
        if (movingColor == Color::White) {
            clearCastlingRight(CastlingRights::WhiteKingSide);
            clearCastlingRight(CastlingRights::WhiteQueenSide);
        } else {
            clearCastlingRight(CastlingRights::BlackKingSide);
            clearCastlingRight(CastlingRights::BlackQueenSide);
        }
    }
    if (movingPiece == Piece::WhiteRook) {
        if (move.from == WhiteKingRookSquare) clearCastlingRight(CastlingRights::WhiteKingSide);
        if (move.from == WhiteQueenRookSquare) clearCastlingRight(CastlingRights::WhiteQueenSide);
    } else if (movingPiece == Piece::BlackRook) {
        if (move.from == BlackKingRookSquare) clearCastlingRight(CastlingRights::BlackKingSide);
        if (move.from == BlackQueenRookSquare) clearCastlingRight(CastlingRights::BlackQueenSide);
    }
    if (move.capturedPiece == Piece::WhiteRook) {
        if (capturedSquare == WhiteKingRookSquare) clearCastlingRight(CastlingRights::WhiteKingSide);
        if (capturedSquare == WhiteQueenRookSquare) clearCastlingRight(CastlingRights::WhiteQueenSide);
    } else if (move.capturedPiece == Piece::BlackRook) {
        if (capturedSquare == BlackKingRookSquare) clearCastlingRight(CastlingRights::BlackKingSide);
        if (capturedSquare == BlackQueenRookSquare) clearCastlingRight(CastlingRights::BlackQueenSide);
    }

    enPassantSquare_.reset();
    if (hasMoveFlag(move.flags, MoveFlag::DoublePawnPush)) {
        enPassantSquare_ = makeSquare(fileOf(move.from), (rankOf(move.from) + rankOf(move.to)) / 2);
    }
    halfmoveClock_ = pieceType(movingPiece) == PieceType::Pawn || move.isCapture() ? 0 : halfmoveClock_ + 1;
    if (movingColor == Color::Black) {
        ++fullmoveNumber_;
    }
    sideToMove_ = oppositeColor(sideToMove_);
    calculateOccupancy();
    repetitionHistory_.push_back(positionKey());
}

void Board::undoMove() {
    if (undoStack_.empty()) {
        throw std::logic_error("No move available to undo");
    }
    UndoState undoState = std::move(undoStack_.back());
    undoStack_.pop_back();
    undoMove(undoState);
}

void Board::undoMove(const UndoState& undoState) noexcept {
    pieceBitboards_ = undoState.pieceBitboards;
    whiteOccupancy_ = undoState.whiteOccupancy;
    blackOccupancy_ = undoState.blackOccupancy;
    occupancy_ = undoState.occupancy;
    sideToMove_ = undoState.sideToMove;
    castlingRights_ = undoState.castlingRights;
    enPassantSquare_ = undoState.enPassantSquare;
    halfmoveClock_ = undoState.halfmoveClock;
    fullmoveNumber_ = undoState.fullmoveNumber;
    if (repetitionHistory_.size() >= undoState.repetitionHistorySize) {
        repetitionHistory_.resize(undoState.repetitionHistorySize);
    } else {
        repetitionHistory_.clear();
        repetitionHistory_.push_back(positionKey());
    }
}

bool Board::operator==(const Board& other) const noexcept {
    return pieceBitboards_ == other.pieceBitboards_ &&
           whiteOccupancy_ == other.whiteOccupancy_ &&
           blackOccupancy_ == other.blackOccupancy_ &&
           occupancy_ == other.occupancy_ &&
           sideToMove_ == other.sideToMove_ &&
           castlingRights_ == other.castlingRights_ &&
           enPassantSquare_ == other.enPassantSquare_ &&
           halfmoveClock_ == other.halfmoveClock_ &&
           fullmoveNumber_ == other.fullmoveNumber_;
}

bool Board::operator!=(const Board& other) const noexcept {
    return !(*this == other);
}

void Board::print(std::ostream& output) const {
    for (int rank = 7; rank >= 0; --rank) {
        output << rank + 1 << " ";
        for (int file = 0; file < 8; ++file) {
            const Piece piece = pieceAt(makeSquare(file, rank));
            output << (piece == Piece::None ? '.' : fenCharFromPiece(piece)) << ' ';
        }
        output << '\n';
    }
    output << "  a b c d e f g h\n";
}

void Board::calculateOccupancy() noexcept {
    whiteOccupancy_ = 0;
    blackOccupancy_ = 0;

    for (std::size_t index = 0; index < pieceBitboards_.size(); ++index) {
        const Piece piece = static_cast<Piece>(index);
        if (isWhitePiece(piece)) {
            whiteOccupancy_ |= pieceBitboards_[index];
        } else {
            blackOccupancy_ |= pieceBitboards_[index];
        }
    }
    occupancy_ = whiteOccupancy_ | blackOccupancy_;
}

} // namespace chesslab
