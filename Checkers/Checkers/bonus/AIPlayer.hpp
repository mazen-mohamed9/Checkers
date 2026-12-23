#ifndef AIPLAYER_HPP
#define AIPLAYER_HPP

#include "../core/Types.hpp"
#include "../core/Board.hpp"
#include "../core/Move.hpp"
#include "../core/MoveGenerator.hpp"
#include "../data_structures/LinkedList.hpp"

class AIPlayer
{
public:
    enum class Difficulty { EasyRandom, MediumMinimax, HardMinimax };

private:
    Difficulty difficulty;
    int maxDepth;

    Move chooseRandomMove(const sLinkedList<Move>& legalMoves);
    int minimax(Board& board, int depth, int alpha, int beta,
                bool maximizingPlayer, PlayerColor aiColor);
    int evaluateBoard(const Board& board, PlayerColor aiColor) const;

public:
    AIPlayer(Difficulty diff = Difficulty::MediumMinimax);

    void setDifficulty(Difficulty diff);
    Difficulty getDifficulty() const;
    Move chooseBestMove(const Board& board, PlayerColor aiColor);
};

#endif // AIPLAYER_HPP