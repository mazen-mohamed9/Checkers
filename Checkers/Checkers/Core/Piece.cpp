#include "Piece.hpp"

Piece::Piece(PieceType type) : type(type) {}

PieceType Piece::getType() const {
    return type;
}

void Piece::setType(PieceType type) {
    this->type = type;
}

PlayerColor Piece::getColor() const {
    switch (type) {
        case PieceType::Red:
        case PieceType::RedKing:
            return PlayerColor::Red;
        case PieceType::Black:
        case PieceType::BlackKing:
            return PlayerColor::Black;
        case PieceType::Empty:
        default:
            return PlayerColor::None;
    }
}

bool Piece::isEmpty() const {
    return type == PieceType::Empty;
}

bool Piece::isKing() const {
    return type == PieceType::RedKing || type == PieceType::BlackKing;
}

bool Piece::isOpponentOf(PlayerColor color) const {
    if (isEmpty() || color == PlayerColor::None) {
        return false;
    }
    return getColor() != color;
}

void Piece::promote() {
    if (type == PieceType::Red) {
        type = PieceType::RedKing;
    } else if (type == PieceType::Black) {
        type = PieceType::BlackKing;
    }
}

void Piece::demote() {
    if (type == PieceType::RedKing) {
        type = PieceType::Red;
    } else if (type == PieceType::BlackKing) {
        type = PieceType::Black;
    }
}