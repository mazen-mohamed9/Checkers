#include "Game.hpp"

Game::Game() { newGame(); }

void Game::newGame()
{
    board.reset();
    currentTurn = PlayerColor::Red;
    status = GameStatus::Ongoing;
    undoStack.clear();
    redoStack.clear();
    selectedSquare = Position{-1, -1};
    inMultiJump = false;
    currentStepIndex = 0;
    activeTurnMove = Move();
    movesWithoutCapture = 0;
    capturedByRed.clear();
    capturedByBlack.clear();

    refreshLegalMoves();
}

void Game::switchTurn()
{
    if (currentTurn == PlayerColor::Red)
        currentTurn = PlayerColor::Black;
    else
        currentTurn = PlayerColor::Red;
}

void Game::refreshLegalMoves()
{
    currentLegalMoves = MoveGenerator::getAllLegalMoves(board, currentTurn);
    checkGameOver();
}

void Game::checkGameOver()
{
    if (board.getPieceCount(PlayerColor::Red) == 0)
        status = GameStatus::BlackWon;
    else if (board.getPieceCount(PlayerColor::Black) == 0)
        status = GameStatus::RedWon;
    else if (currentLegalMoves.empty())
    {
        if (currentTurn == PlayerColor::Red)
            status = GameStatus::BlackWon;
        else
            status = GameStatus::RedWon;
    }
    else if (movesWithoutCapture >= 40)
        status = GameStatus::Draw;
    else
        status = GameStatus::Ongoing;
}

sLinkedList<Position> Game::getHighlightedDestinations() const
{
    sLinkedList<Position> destinations;

    if (status != GameStatus::Ongoing || !selectedSquare.isValid())
        return destinations;

    for (int i = 0; i < currentLegalMoves.size(); i++)
    {
        const sLinkedList<Position>& path = currentLegalMoves.at(i).getPath();

        if (path.size() > currentStepIndex + 1)
        {
            if (path.at(currentStepIndex) == selectedSquare)
            {
                Position nextSquare = path.at(currentStepIndex + 1);

                if (!destinations.contains(nextSquare))
                    destinations.push_back(nextSquare);
            }
        }
    }

    return destinations;
}

void Game::recordCapturedPieces(const Move& move)
{
    const sLinkedList<CapturedPiece>& capturedPieces = move.getCapturedPieces();
    PlayerColor player = move.getPlayer();
    for (int i = 0; i < capturedPieces.size(); i++)
    {
        CapturedPiece cap = capturedPieces.at(i);
        if (player == PlayerColor::Red)
            capturedByRed.push_front(cap.type);
        else if (player == PlayerColor::Black)
            capturedByBlack.push_front(cap.type);
    }
}

void Game::finalizeTurn()
{
    undoStack.push(activeTurnMove);
    redoStack.clear();

    if (activeTurnMove.getIsCapture() == true)
    {
        movesWithoutCapture = 0;
        recordCapturedPieces(activeTurnMove);
    }
    else
        movesWithoutCapture++;

    activeTurnMove = Move();
    selectedSquare = Position{-1, -1};
    inMultiJump = false;
    currentStepIndex = 0;

    switchTurn();
    refreshLegalMoves();
}

bool Game::selectSquare(Position pos)
{
    if (status != GameStatus::Ongoing || !pos.isValid())
        return false;

    if (selectedSquare.isValid() && getHighlightedDestinations().contains(pos)) // Case 1: The player clicked a green dot (executing a move or hop)
    {
        sLinkedList<Move> matchingMoves;

        for (int i = 0; i < currentLegalMoves.size(); i++)
        {
            const sLinkedList<Position>& path = currentLegalMoves.at(i).getPath();

            if (path.size() > currentStepIndex + 1 && path.at(currentStepIndex) == selectedSquare && path.at(currentStepIndex + 1) == pos)
                    matchingMoves.push_back(currentLegalMoves.at(i));
        }

        const Move& sample = matchingMoves.front();
        bool isFinalHop = (sample.getPath().size() == currentStepIndex + 2);

        Move hop(selectedSquare, pos, currentTurn);

        if (currentStepIndex == 0)
        {
            activeTurnMove = Move();
            activeTurnMove.setPlayer(currentTurn);
            activeTurnMove.addStep(selectedSquare);
        }
        activeTurnMove.addStep(pos);

        if (sample.getIsCapture())
        {
            CapturedPiece cap = sample.getCapturedPieces().at(currentStepIndex);
            hop.addCapture(cap.pos, cap.type);
            activeTurnMove.addCapture(cap.pos, cap.type);
        }

        if (isFinalHop && sample.getCausedPromotion())
        {
            hop.setCausedPromotion(true);
            activeTurnMove.setCausedPromotion(true);
        }

        board.applyMove(hop);

        if (!isFinalHop)
        {
            currentLegalMoves = matchingMoves; // Only these moves are allowed in the next turn (finish the remaining capture/captures) for this piece
            currentStepIndex++;
            inMultiJump = true;
            selectedSquare = pos;
        }
        else
            finalizeTurn(); // No more jumps: record the full activeTurnMove, reset flags and switch turn

        return true;
    }

    // Case 2: Locked in a multi-jump, so ignore clicks on any other square
    if (inMultiJump)
        return false;

    // Case 3: Pick one of the current player's movable pieces
    for (int i = 0; i < currentLegalMoves.size(); i++)
    {
        if (currentLegalMoves.at(i).getStart() == pos)
        {
            selectedSquare = pos;
            return true;
        }
    }

    bool wasSelected = selectedSquare.isValid();
    selectedSquare = Position{-1, -1}; // Clicking on empty square or opponent piece removes the highlight from the last selected player's piece
    return wasSelected;
}

void Game::unrecordCapturedPieces(const Move& move)
{
    const sLinkedList<CapturedPiece>& capturedPieces = move.getCapturedPieces();
    PlayerColor player = move.getPlayer();
    if (player == PlayerColor::Red)
    {
        for (int i = 0; i < capturedPieces.size() && !capturedByRed.empty(); i++)
            capturedByRed.pop_front();
    }
    else if (player == PlayerColor::Black)
    {
        for (int i = 0; i < capturedPieces.size() && !capturedByBlack.empty(); i++)
            capturedByBlack.pop_front();
    }
}

bool Game::undoTurn()
{
    // Case 1: Undo pressed mid-multi-jump — rewind only the hops made so far
    // and stay on the same player's turn
    if (inMultiJump)
    {
        board.revertMove(activeTurnMove);
        activeTurnMove = Move();
        inMultiJump = false;
        currentStepIndex = 0;
        selectedSquare = Position{-1, -1};
        refreshLegalMoves();
        return true;
    }

    // Case 2: Nothing left to undo
    if (undoStack.empty())
        return false;

    // Case 3: Normal completed turn undo
    Move lastMove = undoStack.pop();
    board.revertMove(lastMove);
    redoStack.push(lastMove);

    if (lastMove.getIsCapture())
    {
        unrecordCapturedPieces(lastMove);

        movesWithoutCapture = 0;
        Stack<Move> temp = undoStack;
        while (!temp.empty() && !temp.pop().getIsCapture())
            movesWithoutCapture++;
    }
    else if (movesWithoutCapture > 0)
        movesWithoutCapture--;

    selectedSquare = Position{-1, -1};
    switchTurn();
    refreshLegalMoves();
    return true;
}

bool Game::redoTurn()
{
    if (inMultiJump || redoStack.empty())
        return false;

    Move nextMove = redoStack.pop();
    board.applyMove(nextMove);
    undoStack.push(nextMove);

    if (nextMove.getIsCapture())
    {
        movesWithoutCapture = 0;
        recordCapturedPieces(nextMove);
    }
    else
        movesWithoutCapture++;

    selectedSquare = Position{-1, -1};
    switchTurn();
    refreshLegalMoves();
    return true;
}

bool Game::executeCompleteMove(const Move& move)
{
    if (status != GameStatus::Ongoing || inMultiJump)
        return false;

    board.applyMove(move);
    activeTurnMove = move;
    if (activeTurnMove.getPlayer() == PlayerColor::None)
        activeTurnMove.setPlayer(currentTurn);

    finalizeTurn();
    return true;
}

void Game::loadState(const Board& loadedBoard, PlayerColor turn, const Stack<Move>& loadedHistory, int drawCounter)
{
    board = loadedBoard;
    currentTurn = turn;
    undoStack = loadedHistory;
    redoStack.clear();
    movesWithoutCapture = drawCounter;
    selectedSquare = Position{-1, -1};
    inMultiJump = false;
    currentStepIndex = 0;
    activeTurnMove = Move();

    // Rebuilding the captured pieces from the start of the match till the current game state
    capturedByRed.clear();
    capturedByBlack.clear();
    Stack<Move> temp = loadedHistory;
    Stack<Move> ordered;
    while (!temp.empty())
        ordered.push(temp.pop());
    while (!ordered.empty())
        recordCapturedPieces(ordered.pop());

    refreshLegalMoves(); // This will decide the GameStatus
}

// Read only getters
const Board& Game::getBoard() const { return board; }
PlayerColor Game::getCurrentTurn() const { return currentTurn; }
GameStatus Game::getStatus() const { return status; }
Position Game::getSelectedSquare() const { return selectedSquare; }
bool Game::isInMultiJump() const { return inMultiJump; }
int Game::getMovesWithoutCapture() const { return movesWithoutCapture; }
const sLinkedList<Move>& Game::getCurrentLegalMoves() const { return currentLegalMoves; }
const Stack<Move>& Game::getUndoStack() const { return undoStack; }
const sLinkedList<PieceType>& Game::getCapturedPieces(PlayerColor byPlayer) const
{
    static const sLinkedList<PieceType> emptyList;
    if (byPlayer == PlayerColor::Red)
        return capturedByRed;
    if (byPlayer == PlayerColor::Black)
        return capturedByBlack;
    return emptyList; // Safe return
}