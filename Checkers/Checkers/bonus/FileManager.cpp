#include "FileManager.hpp"
#include <fstream>
#include <sstream>

FileManager::FileManager() : lastError("") {}

std::string FileManager::getLastError() const
{
    return lastError;
}

int FileManager::pieceToCode(PieceType type)
{
    switch (type)
    {
    case PieceType::Empty:     return 0;
    case PieceType::Red:       return 1;
    case PieceType::Black:     return 2;
    case PieceType::RedKing:   return 3;
    case PieceType::BlackKing: return 4;
    }
    return 0;
}

bool FileManager::codeToPiece(int code, PieceType& outType)
{
    switch (code)
    {
    case 0: outType = PieceType::Empty;     return true;
    case 1: outType = PieceType::Red;       return true;
    case 2: outType = PieceType::Black;     return true;
    case 3: outType = PieceType::RedKing;   return true;
    case 4: outType = PieceType::BlackKing; return true;
    default: return false;
    }
}

int FileManager::colorToCode(PlayerColor color)
{
    if (color == PlayerColor::Red) return 1;
    if (color == PlayerColor::Black) return 2;
    return 0;
}

bool FileManager::codeToColor(int code, PlayerColor& outColor)
{
    if (code == 1) { outColor = PlayerColor::Red; return true; }
    if (code == 2) { outColor = PlayerColor::Black; return true; }
    return false;
}

std::string FileManager::serializeMove(const Move& move)
{
    std::ostringstream oss;
    const sLinkedList<Position>& path = move.getPath();
    const sLinkedList<CapturedPiece>& caps = move.getCapturedPieces();

    oss << "MOVE " << colorToCode(move.getPlayer()) << " "
        << (move.getCausedPromotion() ? 1 : 0) << " "
        << path.size();

    for (int i = 0; i < path.size(); i++)
        oss << " " << path.at(i).row << " " << path.at(i).col;

    oss << " " << caps.size();
    for (int i = 0; i < caps.size(); i++)
    {
        CapturedPiece cap = caps.at(i);
        oss << " " << cap.pos.row << " " << cap.pos.col << " " << pieceToCode(cap.type);
    }

    return oss.str();
}

bool FileManager::deserializeMove(const std::string& line, Move& outMove)
{
    std::istringstream iss(line);
    std::string tag;
    int playerCode = 0, promotedFlag = 0, pathCount = 0;

    if (!(iss >> tag >> playerCode >> promotedFlag >> pathCount) || tag != "MOVE")
        return false;

    PlayerColor player = PlayerColor::None;
    if (!codeToColor(playerCode, player) || (promotedFlag != 0 && promotedFlag != 1) || pathCount < 2)
        return false;

    Move m;
    m.setPlayer(player);
    m.setCausedPromotion(promotedFlag == 1);

    for (int i = 0; i < pathCount; i++)
    {
        Position p{-1, -1};
        if (!(iss >> p.row >> p.col) || !p.isValid())
            return false;
        m.addStep(p);
    }

    int capCount = 0;
    if (!(iss >> capCount) || capCount < 0)
        return false;

    for (int i = 0; i < capCount; i++)
    {
        Position p{-1, -1};
        int pieceCode = -1;
        PieceType type = PieceType::Empty;
        if (!(iss >> p.row >> p.col >> pieceCode) || !p.isValid() || !codeToPiece(pieceCode, type) || type == PieceType::Empty)
            return false;
        m.addCapture(p, type);
    }

    outMove = m;
    return true;
}

bool FileManager::saveGame(const std::string& filePath, const Game& game)
{
    std::ofstream out(filePath);
    if (!out.is_open())
    {
        lastError = "Could not open file for writing: " + filePath;
        return false;
    }

    out << "CHECKERS_SAVE_V1\n";
    out << "TURN " << colorToCode(game.getCurrentTurn()) << "\n";
    out << "DRAW_COUNTER " << game.getMovesWithoutCapture() << "\n";
    out << "BOARD\n";

    const Board& board = game.getBoard();
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            out << pieceToCode(board.getPiece({r, c}).getType());
            if (c < 7) out << " ";
        }
        out << "\n";
    }

    // Reverse a copy of undoStack so history is saved oldest-to-newest
    Stack<Move> temp = game.getUndoStack();
    Stack<Move> ordered;
    while (!temp.empty())
        ordered.push(temp.pop());

    out << "HISTORY " << ordered.size() << "\n";
    while (!ordered.empty())
        out << serializeMove(ordered.pop()) << "\n";

    if (!out.good())
    {
        lastError = "Write error while saving game.";
        return false;
    }

    lastError.clear();
    return true;
}

bool FileManager::loadGame(const std::string& filePath, Game& outGame)
{
    std::ifstream in(filePath);
    if (!in.is_open())
    {
        lastError = "Could not open save file: " + filePath;
        return false;
    }

    std::string header;
    if (!std::getline(in, header) || header != "CHECKERS_SAVE_V1")
    {
        lastError = "Invalid or unsupported save file header.";
        return false;
    }

    std::string tag;
    int turnCode = 0;
    PlayerColor loadedTurn = PlayerColor::None;
    if (!(in >> tag >> turnCode) || tag != "TURN" || !codeToColor(turnCode, loadedTurn))
    {
        lastError = "Corrupted turn data in save file.";
        return false;
    }

    int drawCounter = -1;
    if (!(in >> tag >> drawCounter) || tag != "DRAW_COUNTER" || drawCounter < 0)
    {
        lastError = "Corrupted draw counter in save file.";
        return false;
    }

    if (!(in >> tag) || tag != "BOARD")
    {
        lastError = "Missing BOARD section in save file.";
        return false;
    }

    Board loadedBoard;
    for (int r = 0; r < 8; r++)
    {
        for (int c = 0; c < 8; c++)
        {
            int code = -1;
            PieceType type = PieceType::Empty;
            if (!(in >> code) || !codeToPiece(code, type))
            {
                lastError = "Invalid piece data on board grid.";
                return false;
            }
            loadedBoard.setPiece({r, c}, Piece(type));
        }
    }
    loadedBoard.recountPieces();

    int historyCount = -1;
    if (!(in >> tag >> historyCount) || tag != "HISTORY" || historyCount < 0)
    {
        lastError = "Missing or invalid HISTORY count.";
        return false;
    }

    std::string line;
    std::getline(in, line); // Consume trailing newline after HISTORY count

    Stack<Move> loadedHistory;
    for (int i = 0; i < historyCount; i++)
    {
        if (!std::getline(in, line))
        {
            lastError = "Unexpected end of file inside move history.";
            return false;
        }
        Move m;
        if (!deserializeMove(line, m))
        {
            lastError = "Corrupted move entry in history.";
            return false;
        }
        loadedHistory.push(m);
    }

    // All validation passed; safely mutate outGame now
    outGame.loadState(loadedBoard, loadedTurn, loadedHistory, drawCounter);
    lastError.clear();
    return true;
}

bool FileManager::exportMatchLog(const std::string& filePath, const Stack<Move>& history)
{
    std::ofstream out(filePath);
    if (!out.is_open())
    {
        lastError = "Could not open log file for writing: " + filePath;
        return false;
    }

    Stack<Move> temp = history;
    Stack<Move> ordered;
    while (!temp.empty())
        ordered.push(temp.pop());

    Stack<Move> replayCopy = ordered;

    out << "CHECKERS_MATCH_LOG_V1\n";
    int moveNum = 1;
    while (!ordered.empty())
    {
        Move m = ordered.pop();
        std::string who = (m.getPlayer() == PlayerColor::Red) ? "Red" : "Black";
        out << moveNum++ << ". " << who << ": " << m.toNotation() << "\n";
    }

    // Append machine-readable replay lines so loadMatchReplay() can replay exported logs too
    out << "REPLAY_DATA\n";
    while (!replayCopy.empty())
        out << serializeMove(replayCopy.pop()) << "\n";

    lastError.clear();
    return out.good();
}

bool FileManager::loadMatchReplay(const std::string& filePath, Queue<Move>& outReplayQueue)
{
    std::ifstream in(filePath);
    if (!in.is_open())
    {
        lastError = "Could not open replay file: " + filePath;
        return false;
    }

    Queue<Move> tempQueue;
    std::string line;
    while (std::getline(in, line))
    {
        if (line.rfind("MOVE ", 0) == 0)
        {
            Move m;
            if (!deserializeMove(line, m))
            {
                lastError = "Corrupted MOVE line in replay file.";
                return false;
            }
            tempQueue.push(m);
        }
    }

    outReplayQueue = tempQueue;
    lastError.clear();
    return true;
}