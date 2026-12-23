#ifndef TYPES_HPP
#define TYPES_HPP

enum class PlayerColor { None, Red, Black };
enum class PieceType { Empty, RedKing, BlackKing, Red, Black };
enum class GameStatus { Ongoing, RedWon, BlackWon, Draw };

class Position
{
public:
    int row = -1;
    int col = -1;

    bool operator==(const Position& other) const { return row == other.row && col == other.col; }
    bool operator!=(const Position& other) const { return !(*this == other); }
    bool isValid() const { return row >= 0 && row <= 7 && col >= 0 && col <= 7; }
};

struct CapturedPiece {
    Position pos;
    PieceType type;

    CapturedPiece(Position p = Position(), PieceType t = PieceType::Empty)
        : pos(p), type(t) {}
};

#endif
