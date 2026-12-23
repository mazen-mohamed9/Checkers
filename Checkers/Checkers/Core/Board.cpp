#include "Board.hpp"

Board::Board() : redCount(0), blackCount(0) {
    reset();
}

void Board::reset() {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (isDarkSquare(row, col)) {
                if (row <= 2) {
                    grid[row][col] = Piece(PieceType::Black);
                } else if (row >= 5) {
                    grid[row][col] = Piece(PieceType::Red);
                } else {
                    grid[row][col] = Piece(PieceType::Empty);
                }
            } else {
                grid[row][col] = Piece(PieceType::Empty);
            }
        }
    }
    recountPieces();
}

Piece Board::getPiece(Position pos) const {
    if (!isInsideBoard(pos.row, pos.col)) {
        return Piece(PieceType::Empty);
    }
    return grid[pos.row][pos.col];
}

void Board::setPiece(Position pos, Piece piece) {
    if (!isInsideBoard(pos.row, pos.col)) {
        return;
    }
    grid[pos.row][pos.col] = piece;
}

bool Board::isInsideBoard(int row, int col) const {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

bool Board::isDarkSquare(int row, int col) const {
    return isInsideBoard(row, col) && ((row + col) % 2 == 1);
}

bool Board::isEmptySquare(Position pos) const {
    if (!isInsideBoard(pos.row, pos.col)) {
        return false;
    }
    return grid[pos.row][pos.col].isEmpty();
}

bool Board::isPromotionRow(Position pos, PlayerColor color) const {
    if (color == PlayerColor::Red) {
        return pos.row == 0;
    }
    if (color == PlayerColor::Black) {
        return pos.row == 7;
    }
    return false;
}

int Board::getPieceCount(PlayerColor color) const {
    if (color == PlayerColor::Red) {
        return redCount;
    }
    if (color == PlayerColor::Black) {
        return blackCount;
    }
    return 0;
}

void Board::applyMove(const Move& move) {
    Position start = move.getStart();
    Position end = move.getEnd();

    if (!isInsideBoard(start.row, start.col) || !isInsideBoard(end.row, end.col)) {
        return;
    }

    Piece movingPiece = grid[start.row][start.col];
    // Reject moves starting on an empty square or landing on an occupied square
    // (allow end == start for closed-loop multi-jumps)
    if (movingPiece.isEmpty() || (end != start && !grid[end.row][end.col].isEmpty())) {
        return;
    }

    grid[start.row][start.col] = Piece(PieceType::Empty);

    const sLinkedList<CapturedPiece>& captures = move.getCapturedPieces();
    for (int i = 0; i < captures.size(); ++i) {
        CapturedPiece cap = captures.at(i);
        if (isInsideBoard(cap.pos.row, cap.pos.col)) {
            // Decrement based on what is actually on the board, not cap.type
            PlayerColor actualColor = grid[cap.pos.row][cap.pos.col].getColor();
            if (actualColor == PlayerColor::Red) {
                --redCount;
            } else if (actualColor == PlayerColor::Black) {
                --blackCount;
            }
            grid[cap.pos.row][cap.pos.col] = Piece(PieceType::Empty);
        }
    }

    if (move.getCausedPromotion()) {
        movingPiece.promote();
    }

    grid[end.row][end.col] = movingPiece;
}

void Board::revertMove(const Move& move) {
    Position start = move.getStart();
    Position end = move.getEnd();

    if (!isInsideBoard(start.row, start.col) || !isInsideBoard(end.row, end.col)) {
        return;
    }

    Piece movingPiece = grid[end.row][end.col];
    if (movingPiece.isEmpty()) {
        return;
    }

    grid[end.row][end.col] = Piece(PieceType::Empty);

    if (move.getCausedPromotion()) {
        movingPiece.demote();
    }

    grid[start.row][start.col] = movingPiece;

    const sLinkedList<CapturedPiece>& captures = move.getCapturedPieces();
    for (int i = 0; i < captures.size(); ++i) {
        CapturedPiece cap = captures.at(i);
        if (isInsideBoard(cap.pos.row, cap.pos.col) && grid[cap.pos.row][cap.pos.col].isEmpty()) {
            Piece restoredPiece(cap.type);
            grid[cap.pos.row][cap.pos.col] = restoredPiece;

            PlayerColor capColor = restoredPiece.getColor();
            if (capColor == PlayerColor::Red) {
                ++redCount;
            } else if (capColor == PlayerColor::Black) {
                ++blackCount;
            }
        }
    }
}

void Board::recountPieces() {
    redCount = 0;
    blackCount = 0;

    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            PlayerColor color = grid[row][col].getColor();
            if (color == PlayerColor::Red) {
                ++redCount;
            } else if (color == PlayerColor::Black) {
                ++blackCount;
            }
        }
    }
}