#ifndef MOVE_H
#define MOVE_H

#include <string>
#include "Piece.hpp"
#include "../data_structures/LinkedList.hpp"

class Move {
private:
    sLinkedList<Position> path;
    sLinkedList<CapturedPiece> capturedPieces;
    bool isCapture;
    bool causedPromotion;
    PlayerColor player;

    static std::string posToString(const Position& pos);

public:
    Move();
    Move(Position from, Position to, PlayerColor player);

    void addStep(Position landingSquare);
    void addCapture(Position capturedPos, PieceType capturedType);

    Position getStart() const;
    Position getEnd() const;
    int getJumpCount() const;
    bool isMultiJump() const;

    const sLinkedList<Position>& getPath() const;
    const sLinkedList<CapturedPiece>& getCapturedPieces() const;

    void setCausedPromotion(bool promoted);
    bool getCausedPromotion() const;

    bool getIsCapture() const;
    PlayerColor getPlayer() const;
    void setPlayer(PlayerColor p);

    std::string toNotation() const;
};

#endif