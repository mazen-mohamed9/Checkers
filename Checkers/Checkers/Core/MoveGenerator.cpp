#include "MoveGenerator.hpp"

void MoveGenerator::getMoveDirections(const Piece& piece, int outDirs[4][2], int& outDirCount)
{
    if (piece.isKing())
    {
        outDirs[0][0] = -1; outDirs[0][1] = -1; // Up left
        outDirs[1][0] = -1; outDirs[1][1] = 1; // Up right
        outDirs[2][0] = 1; outDirs[2][1] = -1; // Down left
        outDirs[3][0] = 1; outDirs[3][1] = 1; // Down right
        outDirCount = 4;
    }
    else if (piece.getColor() == PlayerColor::Red)
    {
        outDirs[0][0] = -1; outDirs[0][1] = -1; // Up left
        outDirs[1][0] = -1; outDirs[1][1] = 1; // Up right
        outDirCount = 2;
    }
    else if (piece.getColor() == PlayerColor::Black)
    {
        outDirs[0][0] = 1; outDirs[0][1] = -1; // Down left
        outDirs[1][0] = 1; outDirs[1][1] = 1; // Down right
        outDirCount = 2;
    }
    else
        outDirCount = 0;
}

void MoveGenerator::findSimpleMoves(const Board& board, Position pos, sLinkedList<Move>& outMoves)
{
    Piece piece = board.getPiece(pos);
    int dirs[4][2];
    int dirCount = 0;
    getMoveDirections(piece, dirs, dirCount);

    for (int i = 0; i < dirCount; i++)
    {
        int dr = dirs[i][0];
        int dc = dirs[i][1];
        Position dest{pos.row + dr, pos.col + dc};

        if (board.isEmptySquare(dest))
        {
            Move m(pos, dest, piece.getColor());
            if (!piece.isKing() && board.isPromotionRow(dest, piece.getColor()))
                m.setCausedPromotion(true);
            outMoves.push_back(m);
        }
    }
}

void MoveGenerator::findCapturesDFS(const Board& tempBoard, Position currentPos, const Move& currentMove, sLinkedList<Move>& outMoves)
{
    Piece piece = tempBoard.getPiece(currentPos);
    int dirs[4][2];
    int dirCount = 0;
    getMoveDirections(piece, dirs, dirCount);

    bool foundFurtherJump = false;
    for (int i = 0; i < dirCount; i++)
    {
        int dr = dirs[i][0];
        int dc = dirs[i][1];
        Position mid{currentPos.row + dr, currentPos.col + dc};
        Position land{currentPos.row + 2 * dr, currentPos.col + 2 * dc};

        if (mid.isValid() && tempBoard.getPiece(mid).isOpponentOf(piece.getColor()) && tempBoard.isEmptySquare(land))
        {
            foundFurtherJump = true;

            Move nextMove = currentMove;
            nextMove.addStep(land);
            nextMove.addCapture(mid, tempBoard.getPiece(mid).getType());

            Board nextBoard = tempBoard;
            nextBoard.setPiece(currentPos, Piece(PieceType::Empty));
            nextBoard.setPiece(mid, Piece(PieceType::Empty));
            if (!piece.isKing() && nextBoard.isPromotionRow(land, piece.getColor()))
            {
                nextMove.setCausedPromotion(true);
                outMoves.push_back(nextMove);
            }
            else
            {
                nextBoard.setPiece(land, piece);
                findCapturesDFS(nextBoard, land, nextMove, outMoves);
            }
        }
    }
    if (!foundFurtherJump && currentMove.getIsCapture())
        outMoves.push_back(currentMove);
}

sLinkedList<Move> MoveGenerator::getAllLegalMoves(const Board& board, PlayerColor player)
{
    sLinkedList<Move> captures;
    for (int row = 0; row < 8; row++)
    {
        for (int col = 0; col < 8; col++)
        {
            Position pos{row, col};
            if (board.getPiece(pos).getColor() == player)
            {
                Move startMove;
                startMove.setPlayer(player);
                startMove.addStep(pos);
                findCapturesDFS(board, pos, startMove, captures);
            }
        }
    }
    if (!captures.empty())
        return captures;

    sLinkedList<Move> simpleMoves;
    for (int row = 0; row < 8; row++)
    {
        for (int col = 0; col < 8; col++)
        {
            Position pos{row, col};
            if (board.getPiece(pos).getColor() == player)
                findSimpleMoves(board, pos, simpleMoves);
        }
    }
    return simpleMoves;
}

sLinkedList<Move> MoveGenerator::getLegalMovesForPiece(const Board& board, Position pos, PlayerColor player)
{
    sLinkedList<Move> allMoves = getAllLegalMoves(board, player);
    sLinkedList<Move> pieceMoves;

    for (int i = 0; i < allMoves.size(); i++)
    {
        const Move& m = allMoves.at(i);
        if (m.getStart() == pos)
            pieceMoves.push_back(m);
    }
    return pieceMoves;
}

bool MoveGenerator::hasAnyCapture(const Board& board, PlayerColor player)
{
    sLinkedList<Move> moves = getAllLegalMoves(board, player);
    return !moves.empty() && moves.front().getIsCapture();
}