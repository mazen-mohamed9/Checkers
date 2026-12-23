#ifndef FILEMANAGER_HPP
#define FILEMANAGER_HPP

#include <string>
#include "../game/Game.hpp"
#include "../data_structures/Queue.hpp"

class FileManager
{
private:
    std::string lastError;

    static int pieceToCode(PieceType type);
    static bool codeToPiece(int code, PieceType& outType);
    static int colorToCode(PlayerColor color);
    static bool codeToColor(int code, PlayerColor& outColor);
    static std::string serializeMove(const Move& move);
    static bool deserializeMove(const std::string& line, Move& outMove);

public:
    FileManager();

    bool saveGame(const std::string& filePath, const Game& game);
    bool loadGame(const std::string& filePath, Game& outGame);
    bool exportMatchLog(const std::string& filePath, const Stack<Move>& history);
    bool loadMatchReplay(const std::string& filePath, Queue<Move>& outReplayQueue);

    std::string getLastError() const;
};

#endif // FILEMANAGER_HPP