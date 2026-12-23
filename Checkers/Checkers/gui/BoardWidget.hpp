#pragma once

#include <raylib.h>
#include <queue>
#include <string>
#include <vector>

#include "StyleConfig.hpp"
#include "../core/Board.hpp"
#include "../core/Move.hpp"
#include "../core/Types.hpp"
#include "../game/Game.hpp"

struct BoardClickEvent {
    bool boardChanged = false;    // True when a move or jump executed
    bool turnCompleted = false;   // True when undoStack grew (full turn finished)
    bool wasCapture = false;
    bool wasPromotion = false;
};

class BoardWidget {
public:
    explicit BoardWidget(Game* game);
    ~BoardWidget();

    // Non-copyable because this class owns GPU Texture2D handles
    BoardWidget(const BoardWidget&) = delete;
    BoardWidget& operator=(const BoardWidget&) = delete;

    void setBounds(Rectangle outerRect);
    void setTheme(const Theme& theme);
    void unloadTextures();

    void update(float dt);
    BoardClickEvent handleInput(bool inputBlocked);
    void draw() const;

    // Starts a multi-hop sliding animation (used for AI moves / complete moves)
    void startMoveAnimation(const Move& move);
    void cancelAnimations();

    // Optional Hint highlight
    void setHintMove(Position from, Position to);
    void clearHint();

    bool isAnimating() const;
    int squareSize() const;
    Rectangle squareRect(int row, int col) const;
    Position screenToBoard(Vector2 point) const;

    // Reusable helper so MainWindow can render matching piece icons in HUD & captured trays
    void drawPieceSprite(PieceType type, Vector2 center, float drawDiameter, float alpha = 1.0f) const;

private:
    struct AnimStep {
        Vector2 startPx{};
        Vector2 endPx{};
        PieceType displayPiece = PieceType::Empty;  // Piece shown during hop
        PieceType finalPiece = PieceType::Empty;    // Piece shown after promotion
        Position hideSquare{ -1, -1 };              // Board square hidden until sequence ends
        bool triggerCapture = false;
        Position capturePos{ -1, -1 };
        PieceType captureType = PieceType::Empty;
        bool causedPromotion = false;
        float elapsed = 0.0f;
        float duration = 0.18f;
    };

    struct FadingPiece {
        PieceType type = PieceType::Empty;
        Vector2 center{};
        float elapsed = 0.0f;
        float duration = 0.28f;
    };

    struct PromoPulse {
        Vector2 center{};
        float elapsed = 0.0f;
        float duration = 0.48f;
    };

    struct PendingHiddenCapture {
        Position pos{ -1, -1 };
        PieceType type = PieceType::Empty;
    };

    Game* game = nullptr;
    Theme currentTheme;

    // Layout geometry
    Rectangle boardDrawRect{};   // Full board image rectangle (including frame if any)
    Rectangle gridRect{};        // Exact 8x8 playable square area inside boardDrawRect
    float cellSize = 0.0f;

    // Textures
    Texture2D boardTex{};
    Texture2D firstPieceTex{};
    Texture2D secondPieceTex{};
    Texture2D firstCrownTex{};
    Texture2D secondCrownTex{};
    bool hasBoardTex = false;
    bool hasFirstPieceTex = false;
    bool hasSecondPieceTex = false;
    bool hasFirstCrownTex = false;
    bool hasSecondCrownTex = false;
    

    // Animation state
    std::queue<AnimStep> animQueue;
    std::vector<FadingPiece> fadingPieces;
    std::vector<PromoPulse> promoPulses;
    std::vector<PendingHiddenCapture> pendingCaptures;
    Position animHiddenSquare{ -1, -1 };
    float pulseTime = 0.0f;

    // Pointer / Drag-and-drop state
    bool isPointerDown = false;
    bool isDragging = false;
    bool canDragPressSquare = false;
    Position pressSquare{ -1, -1 };
    Vector2 pressMousePos{};
    Vector2 currentMousePos{};

    // Hint state
    bool hasHint = false;
    Position hintFrom{ -1, -1 };
    Position hintTo{ -1, -1 };

    // Internal helpers
    static std::string resolveAssetPath(const std::string& relativePath);
    static Texture2D loadSmoothTexture(const std::string& relativePath, bool& outLoaded);
    static Texture2D loadSmoothTexture(const std::string& relativePath, bool& outLoaded, bool pixelArt = false);
    static void safeUnload(Texture2D& tex, bool& flag);

    void recomputeGridRect();
    Vector2 squareCenter(int row, int col) const;
    bool isSquareHighlighted(Position pos) const;
    bool hasMandatoryCapture() const;
    bool isSquareHiddenByAnimation(int row, int col) const;
    void snapshotGrid(PieceType out[8][8]) const;
    void enqueueDiffAnimation(const PieceType prev[8][8], Vector2 startOverride, bool useOverride, float duration, BoardClickEvent& ev);
    void drawVectorCrown(Vector2 center, float size, Color fill, Color outline, float alpha) const;
    void drawCoordinates() const;
};