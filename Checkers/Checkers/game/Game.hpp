#ifndef GAME_HPP
#define GAME_HPP

#include "../core/Types.hpp"
#include "../core/Board.hpp"
#include "../core/Move.hpp"
#include "../core/MoveGenerator.hpp"
#include "../data_structures/LinkedList.hpp"
#include "../data_structures/Stack.hpp"

class Game
{
private:
    Board board;
    PlayerColor currentTurn;
    GameStatus status;

    sLinkedList<Move> currentLegalMoves;
    Stack<Move> undoStack;
    Stack<Move> redoStack;

    Position selectedSquare;
    bool inMultiJump;
    int currentStepIndex; // Which hop of a multi-jump we are currently on (0, 1, 2...)
    Move activeTurnMove; // Accumulates hops into ONE receipt before pushing to undoStack

    // Bonus feature tracking
    int movesWithoutCapture; // 40-move draw counter
    sLinkedList<PieceType> capturedByRed;
    sLinkedList<PieceType> capturedByBlack;

    // Private helper methods
    void refreshLegalMoves();
    void checkGameOver();
    void finalizeTurn();
    void switchTurn();
    void recordCapturedPieces(const Move& move);
    void unrecordCapturedPieces(const Move& move);
public:
    Game();

    void newGame();
    bool selectSquare(Position pos);
    bool executeCompleteMove(const Move& move); // Used by AI and Match Replay
    bool undoTurn();
    bool redoTurn();

    sLinkedList<Position> getHighlightedDestinations() const;

    // Read-only getters for the GUI, AI and FileManager
    const Board& getBoard() const;
    PlayerColor getCurrentTurn() const;
    GameStatus getStatus() const;
    Position getSelectedSquare() const;
    bool isInMultiJump() const;
    int getMovesWithoutCapture() const;
    const sLinkedList<Move>& getCurrentLegalMoves() const;
    const Stack<Move>& getUndoStack() const;
    const sLinkedList<PieceType>& getCapturedPieces(PlayerColor byPlayer) const;

    void loadState(const Board& loadedBoard, PlayerColor turn, const Stack<Move>& loadedHistory, int drawCounter); // Used by FileManager
};

#endif // GAME_HPP
