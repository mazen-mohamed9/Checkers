#include "Move.hpp"
#include <sstream>

Move::Move()
    : isCapture(false), causedPromotion(false), player(PlayerColor::None) {}

Move::Move(Position from, Position to, PlayerColor player)
    : isCapture(false), causedPromotion(false), player(player) {
    path.push_back(from);
    path.push_back(to);
}

void Move::addStep(Position landingSquare) {
    path.push_back(landingSquare);
}

void Move::addCapture(Position capturedPos, PieceType capturedType) {
    capturedPieces.push_back(CapturedPiece(capturedPos, capturedType));
    isCapture = true;
}

Position Move::getStart() const {
    if (path.empty()) {
        return Position{-1, -1};
    }
    return path.at(0);
}

Position Move::getEnd() const {
    if (path.empty()) {
        return Position{-1, -1};
    }
    return path.at(path.size() - 1);
}

int Move::getJumpCount() const {
    return capturedPieces.size();
}

bool Move::isMultiJump() const {
    return capturedPieces.size() > 1;
}

const sLinkedList<Position>& Move::getPath() const {
    return path;
}

const sLinkedList<CapturedPiece>& Move::getCapturedPieces() const {
    return capturedPieces;
}

void Move::setCausedPromotion(bool promoted) {
    causedPromotion = promoted;
}

bool Move::getCausedPromotion() const {
    return causedPromotion;
}

bool Move::getIsCapture() const {
    return isCapture;
}

PlayerColor Move::getPlayer() const {
    return player;
}

void Move::setPlayer(PlayerColor p) {
    player = p;
}

std::string Move::posToString(const Position& pos) {
    // Converts (row, col) to standard algebraic notation (e.g., (5, 0) -> "a3" on an 8x8 board)
    char colChar = static_cast<char>('a' + pos.col);
    int rowNum = 8 - pos.row;
    return std::string(1, colChar) + std::to_string(rowNum);
}

std::string Move::toNotation() const {
    if (path.empty()) {
        return "";
    }

    std::ostringstream oss;
    std::string separator = isCapture ? "x" : "-";

    for (int i = 0; i < path.size(); ++i) {
        if (i > 0) {
            oss << separator;
        }
        oss << posToString(path.at(i));
    }

    if (causedPromotion) {
        oss << "(K)";
    }

    return oss.str();
}