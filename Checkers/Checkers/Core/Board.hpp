#ifndef BOARD_H
#define BOARD_H

#include "Piece.hpp"
#include "Move.hpp"

class Board {
private:
    Piece grid[8][8];
    int redCount;
    int blackCount;

public:
    Board();

    void reset();

    Piece getPiece(Position pos) const;
    void setPiece(Position pos, Piece piece);

    bool isInsideBoard(int row, int col) const;
    bool isDarkSquare(int row, int col) const;
    bool isEmptySquare(Position pos) const;
    bool isPromotionRow(Position pos, PlayerColor color) const;

    int getPieceCount(PlayerColor color) const;

    void applyMove(const Move& move);
    void revertMove(const Move& move);
    void recountPieces();
};

#endif