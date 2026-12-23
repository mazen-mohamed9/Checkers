#include "AIPlayer.hpp"
#include <cstdlib>
#include <ctime>

AIPlayer::AIPlayer(Difficulty diff)
{
    static bool seeded = false;
    if (!seeded)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }
    setDifficulty(diff);
}

void AIPlayer::setDifficulty(Difficulty diff)
{
    difficulty = diff;
    if (diff == Difficulty::EasyRandom)
        maxDepth = 1;
    else if (diff == Difficulty::MediumMinimax)
        maxDepth = 3;
    else
        maxDepth = 5;
}

AIPlayer::Difficulty AIPlayer::getDifficulty() const
{
    return difficulty;
}

Move AIPlayer::chooseRandomMove(const sLinkedList<Move>& legalMoves)
{
    if (legalMoves.empty())
        return Move();
    int index = std::rand() % legalMoves.size();
    return legalMoves.at(index);
}

int AIPlayer::evaluateBoard(const Board& board, PlayerColor aiColor) const
{
    int totalScore = 0;

    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            Piece piece = board.getPiece({r, c});
            if (piece.isEmpty())
                continue;

            int value = piece.isKing() ? 180 : 100;

            // Center control bonus
            if (r >= 2 && r <= 5 && c >= 2 && c <= 5)
                value += 15;

            // Advancement & back-row defense bonuses for non-Kings
            if (!piece.isKing())
            {
                if (piece.getColor() == PlayerColor::Red)
                {
                    value += (7 - r) * 3;
                    if (r == 7) value += 12;
                }
                else
                {
                    value += r * 3;
                    if (r == 0) value += 12;
                }
            }

            if (piece.getColor() == aiColor)
                totalScore += value;
            else
                totalScore -= value;
        }
    }

    return totalScore;
}

int AIPlayer::minimax(Board& board, int depth, int alpha, int beta,
                      bool maximizingPlayer, PlayerColor aiColor)
{
    PlayerColor opponent = (aiColor == PlayerColor::Red) ? PlayerColor::Black : PlayerColor::Red;
    PlayerColor activePlayer = maximizingPlayer ? aiColor : opponent;

    if (board.getPieceCount(aiColor) == 0)
        return -10000 - depth; // Delay losses
    if (board.getPieceCount(opponent) == 0)
        return 10000 + depth;  // Prefer faster wins

    if (depth == 0)
        return evaluateBoard(board, aiColor);

    sLinkedList<Move> legalMoves = MoveGenerator::getAllLegalMoves(board, activePlayer);
    if (legalMoves.empty())
        return maximizingPlayer ? (-10000 - depth) : (10000 + depth);

    if (maximizingPlayer)
    {
        int best = -1000000;
        for (int i = 0; i < legalMoves.size(); i++)
        {
            const Move& m = legalMoves.at(i);
            board.applyMove(m);
            int score = minimax(board, depth - 1, alpha, beta, false, aiColor);
            board.revertMove(m);

            if (score > best) best = score;
            if (best > alpha) alpha = best;
            if (beta <= alpha) break; // Alpha-Beta prune
        }
        return best;
    }
    else
    {
        int best = 1000000;
        for (int i = 0; i < legalMoves.size(); i++)
        {
            const Move& m = legalMoves.at(i);
            board.applyMove(m);
            int score = minimax(board, depth - 1, alpha, beta, true, aiColor);
            board.revertMove(m);

            if (score < best) best = score;
            if (best < beta) beta = best;
            if (beta <= alpha) break; // Alpha-Beta prune
        }
        return best;
    }
}

Move AIPlayer::chooseBestMove(const Board& board, PlayerColor aiColor)
{
    sLinkedList<Move> legalMoves = MoveGenerator::getAllLegalMoves(board, aiColor);
    if (legalMoves.empty())
        return Move();
    if (legalMoves.size() == 1)
        return legalMoves.front(); // Forced move: no need to search
    if (difficulty == Difficulty::EasyRandom)
        return chooseRandomMove(legalMoves);

    Board simBoard = board;
    Move bestMove = legalMoves.front();
    int bestScore = -1000000;
    int alpha = -1000000;
    int beta = 1000000;

    for (int i = 0; i < legalMoves.size(); i++)
    {
        const Move& m = legalMoves.at(i);
        simBoard.applyMove(m);
        int score = minimax(simBoard, maxDepth - 1, alpha, beta, false, aiColor);
        simBoard.revertMove(m);

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = m;
        }
        if (bestScore > alpha)
            alpha = bestScore;
    }

    return bestMove;
}