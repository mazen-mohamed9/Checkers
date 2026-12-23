#ifndef MOVEGENERATOR_HPP
#define MOVEGENERATOR_HPP

#include "Types.hpp"
#include "Piece.hpp"
#include "Move.hpp"
#include "Board.hpp"
#include "../data_structures/LinkedList.hpp"

class MoveGenerator
{
private:
    static void getMoveDirections(const Piece& piece, int outDirs[4][2], int& outDirCount);
    static void findSimpleMoves(const Board& board, Position pos, sLinkedList<Move>& outMoves);
    static void findCapturesDFS(const Board& tempBoard, Position currentPos, const Move& currentMove, sLinkedList<Move>& outMoves);
public:
    static sLinkedList<Move> getAllLegalMoves(const Board& board, PlayerColor player);
    static sLinkedList<Move> getLegalMovesForPiece(const Board& board, Position pos, PlayerColor player);
    static bool hasAnyCapture(const Board& board, PlayerColor player);
};

#endif