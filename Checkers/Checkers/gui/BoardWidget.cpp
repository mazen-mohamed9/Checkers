#include "BoardWidget.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace {
constexpr float kPieceTextureScale = 0.90f; // Leaves crisp margin around 279/315 solid disc
constexpr float kDragThresholdPx   = 6.0f;

float easeOutCubic(float t) {
    float inv = 1.0f - std::clamp(t, 0.0f, 1.0f);
    return 1.0f - inv * inv * inv;
}

Color withAlpha(Color c, float alpha) {
    float a = std::clamp(alpha, 0.0f, 1.0f) * static_cast<float>(c.a);
    return Color{ c.r, c.g, c.b, static_cast<unsigned char>(a) };
}

bool isFirstPlayerPiece(PieceType t) {
    return t == PieceType::Red || t == PieceType::RedKing;
}

bool isKingPiece(PieceType t) {
    return t == PieceType::RedKing || t == PieceType::BlackKing;
}
} // namespace

BoardWidget::BoardWidget(Game* gamePtr)
    : game(gamePtr), currentTheme(Theme::classicBW()) {
    setTheme(currentTheme);
}

BoardWidget::~BoardWidget() {
    unloadTextures();
}

std::string BoardWidget::resolveAssetPath(const std::string& relativePath) {
    if (relativePath.empty()) return "";

    std::string appDir = GetApplicationDirectory();
    if (!appDir.empty() && appDir.back() != '/' && appDir.back() != '\\') {
        appDir += '/';
    }

    std::vector<std::string> candidates = {
        relativePath,
        "../" + relativePath,
        "../../" + relativePath,
        "../../../" + relativePath,
        appDir + relativePath,
        appDir + "../" + relativePath,
        appDir + "../../" + relativePath
    };

    // Also check assets/<filename> directly in case the images/ subfolder was skipped
    size_t slash = relativePath.find_last_of("/\\");
    if (slash != std::string::npos) {
        std::string flatRel = "assets/" + relativePath.substr(slash + 1);
        candidates.push_back(flatRel);
        candidates.push_back("../" + flatRel);
        candidates.push_back(appDir + flatRel);
    }

    for (const auto& p : candidates) {
        if (FileExists(p.c_str())) {
            return p;
        }
    }
    return "";
}

Texture2D BoardWidget::loadSmoothTexture(const std::string& relativePath, bool& outLoaded, bool pixelArt) {
    outLoaded = false;

    std::string resolved = resolveAssetPath(relativePath);

    // Default raylib disables JPG decoding; prefer a converted .png sibling if present
    size_t dot = relativePath.find_last_of('.');
    if (dot != std::string::npos) {
        std::string ext = relativePath.substr(dot);
        if (ext == ".jpg" || ext == ".JPG" || ext == ".jpeg" || ext == ".JPEG") {
            std::string pngAlt = relativePath.substr(0, dot) + ".png";
            std::string resolvedPng = resolveAssetPath(pngAlt);
            if (!resolvedPng.empty()) {
                resolved = resolvedPng;
            }
        }
    }

    if (resolved.empty()) {
        TraceLog(LOG_WARNING, "CHECKERS ASSET MISSING: %s (cwd: %s | exe: %s)",
                 relativePath.c_str(), GetWorkingDirectory(), GetApplicationDirectory());
        return Texture2D{};
    }

    Texture2D tex = LoadTexture(resolved.c_str());
    if (tex.id > 0) {
        if (pixelArt) {
            SetTextureFilter(tex, TEXTURE_FILTER_POINT); // Crisp pixels, no mipmap blur
        } else {
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
        }
        outLoaded = true;
        TraceLog(LOG_INFO, "CHECKERS ASSET LOADED: %s (%dx%d)", resolved.c_str(), tex.width, tex.height);
    } else {
        TraceLog(LOG_WARNING, "CHECKERS ASSET FAILED TO DECODE: %s (if .jpg, convert to .png)", resolved.c_str());
    }
    return tex;
}

void BoardWidget::safeUnload(Texture2D& tex, bool& flag) {
    if (flag && tex.id > 0) {
        UnloadTexture(tex);
    }
    tex = Texture2D{};
    flag = false;
}

void BoardWidget::unloadTextures() {
    safeUnload(boardTex, hasBoardTex);
    safeUnload(firstPieceTex, hasFirstPieceTex);
    safeUnload(secondPieceTex, hasSecondPieceTex);
    safeUnload(firstCrownTex, hasFirstCrownTex);
    safeUnload(secondCrownTex, hasSecondCrownTex);
}

void BoardWidget::setTheme(const Theme& theme) {
    unloadTextures();
    currentTheme = theme;

    boardTex      = loadSmoothTexture(currentTheme.boardImagePath, hasBoardTex, currentTheme.isPixelArt);
    firstPieceTex = loadSmoothTexture(currentTheme.firstPiecePath, hasFirstPieceTex, currentTheme.isPixelArt);

    if (currentTheme.useSpriteSheet) {
        secondPieceTex = Texture2D{};
        firstCrownTex  = Texture2D{};
        secondCrownTex = Texture2D{};
        hasSecondPieceTex = hasFirstCrownTex = hasSecondCrownTex = false;
    } else {
        secondPieceTex = loadSmoothTexture(currentTheme.secondPiecePath, hasSecondPieceTex, currentTheme.isPixelArt);
        firstCrownTex  = loadSmoothTexture(currentTheme.firstCrownPath, hasFirstCrownTex, currentTheme.isPixelArt);
        secondCrownTex = loadSmoothTexture(currentTheme.secondCrownPath, hasSecondCrownTex, currentTheme.isPixelArt);
    }

    recomputeGridRect();
}

void BoardWidget::setBounds(Rectangle outerRect) {
    float margin = currentTheme.drawExternalCoords ? std::max(24.0f, std::min(outerRect.width, outerRect.height) * 0.045f) : 0.0f;
    float side = std::max(64.0f, std::min(outerRect.width, outerRect.height) - margin * 2.0f);

    if (currentTheme.isPixelArt && hasBoardTex && boardTex.width > 0) {
        float scale = std::floor(side / static_cast<float>(boardTex.width));
        if (scale >= 1.0f) {
            side = scale * static_cast<float>(boardTex.width);
        }
    }

    boardDrawRect = {
        std::floor(outerRect.x + (outerRect.width - side) * 0.5f),
        std::floor(outerRect.y + (outerRect.height - side) * 0.5f),
        side,
        side
    };
    recomputeGridRect();
}

void BoardWidget::recomputeGridRect() {
    gridRect = {
        boardDrawRect.x + boardDrawRect.width * currentTheme.gridInsetLeft,
        boardDrawRect.y + boardDrawRect.height * currentTheme.gridInsetTop,
        boardDrawRect.width * currentTheme.gridSpan,
        boardDrawRect.height * currentTheme.gridSpan
    };
    cellSize = gridRect.width / 8.0f;
}

int BoardWidget::squareSize() const {
    return static_cast<int>(cellSize);
}

Rectangle BoardWidget::squareRect(int row, int col) const {
    return {
        gridRect.x + static_cast<float>(col) * cellSize,
        gridRect.y + static_cast<float>(row) * cellSize,
        cellSize,
        cellSize
    };
}

Vector2 BoardWidget::squareCenter(int row, int col) const {
    Rectangle r = squareRect(row, col);
    return { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
}

Position BoardWidget::screenToBoard(Vector2 point) const {
    if (cellSize <= 0.0f || !CheckCollisionPointRec(point, gridRect)) {
        return Position{ -1, -1 };
    }
    int col = static_cast<int>((point.x - gridRect.x) / cellSize);
    int row = static_cast<int>((point.y - gridRect.y) / cellSize);
    if (row < 0 || row >= 8 || col < 0 || col >= 8) {
        return Position{ -1, -1 };
    }
    return Position{ row, col };
}

bool BoardWidget::isAnimating() const {
    return !animQueue.empty();
}

void BoardWidget::cancelAnimations() {
    while (!animQueue.empty()) animQueue.pop();
    fadingPieces.clear();
    promoPulses.clear();
    pendingCaptures.clear();
    animHiddenSquare = Position{ -1, -1 };
    isPointerDown = false;
    isDragging = false;
    canDragPressSquare = false;
}

void BoardWidget::setHintMove(Position from, Position to) {
    hasHint = from.isValid() && to.isValid();
    hintFrom = from;
    hintTo = to;
}

void BoardWidget::clearHint() {
    hasHint = false;
    hintFrom = Position{ -1, -1 };
    hintTo = Position{ -1, -1 };
}

bool BoardWidget::isSquareHighlighted(Position pos) const {
    if (!game || !pos.isValid()) return false;
    sLinkedList<Position> dests = game->getHighlightedDestinations();
    return dests.contains(pos);
}

bool BoardWidget::hasMandatoryCapture() const {
    if (!game) return false;
    const sLinkedList<Move>& legal = game->getCurrentLegalMoves();
    for (int i = 0; i < legal.size(); ++i) {
        if (!legal.at(i).getCapturedPieces().empty()) {
            return true;
        }
    }
    return false;
}

bool BoardWidget::isSquareHiddenByAnimation(int row, int col) const {
    return !animQueue.empty() && animHiddenSquare.row == row && animHiddenSquare.col == col;
}

void BoardWidget::snapshotGrid(PieceType out[8][8]) const {
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            out[r][c] = game ? game->getBoard().getPiece(Position{ r, c }).getType() : PieceType::Empty;
        }
    }
}

void BoardWidget::enqueueDiffAnimation(const PieceType prev[8][8],
                                       Vector2 startOverride,
                                       bool useOverride,
                                       float duration,
                                       BoardClickEvent& ev) {
    if (!game) return;

    Position from{ -1, -1 };
    Position to{ -1, -1 };
    PieceType movingBefore = PieceType::Empty;
    PieceType movingAfter = PieceType::Empty;
    std::vector<PendingHiddenCapture> jumped;

    const Board& board = game->getBoard();
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            PieceType before = prev[r][c];
            PieceType after = board.getPiece(Position{ r, c }).getType();
            if (before == PieceType::Empty && after != PieceType::Empty) {
                to = Position{ r, c };
                movingAfter = after;
            }
        }
    }

    if (!to.isValid()) return; // Selection change only, no piece actually moved

    ev.boardChanged = true;
    bool moverIsFirst = isFirstPlayerPiece(movingAfter);

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            PieceType before = prev[r][c];
            PieceType after = board.getPiece(Position{ r, c }).getType();
            if (before != PieceType::Empty && after == PieceType::Empty) {
                if (isFirstPlayerPiece(before) == moverIsFirst) {
                    from = Position{ r, c };
                    movingBefore = before;
                } else {
                    jumped.push_back({ Position{ r, c }, before });
                }
            }
        }
    }

    if (!from.isValid()) return;

    ev.wasCapture = !jumped.empty();
    ev.wasPromotion = (!isKingPiece(movingBefore) && isKingPiece(movingAfter));

    // Spawn fade-out ghosts immediately for captured pieces on this hop
    for (const auto& cap : jumped) {
        fadingPieces.push_back({ cap.type, squareCenter(cap.pos.row, cap.pos.col), 0.0f, 0.28f });
    }

    AnimStep step;
    step.startPx = useOverride ? startOverride : squareCenter(from.row, from.col);
    step.endPx = squareCenter(to.row, to.col);
    step.displayPiece = movingBefore;
    step.finalPiece = movingAfter;
    step.hideSquare = to;
    step.causedPromotion = ev.wasPromotion;
    step.duration = duration;

    animHiddenSquare = to;
    animQueue.push(step);
}

void BoardWidget::startMoveAnimation(const Move& move) {
    if (!game) return;
    const sLinkedList<Position>& path = move.getPath();
    if (path.size() < 2) return;

    cancelAnimations();
    clearHint();

    const sLinkedList<CapturedPiece>& caps = move.getCapturedPieces();
    Position finalSquare = move.getEnd();
    PieceType finalType = game->getBoard().getPiece(finalSquare).getType();
    if (finalType == PieceType::Empty) return;

    // Pre-promotion appearance if this move promoted a regular piece
    PieceType preType = finalType;
    if (move.getCausedPromotion()) {
        preType = isFirstPlayerPiece(finalType) ? PieceType::Red : PieceType::Black;
    }

    // Keep captured pieces visible on screen until the sliding piece jumps over each one
    for (int i = 0; i < caps.size(); ++i) {
        pendingCaptures.push_back({ caps.at(i).pos, caps.at(i).type });
    }

    animHiddenSquare = finalSquare;
    for (int i = 0; i < path.size() - 1; ++i) {
        AnimStep step;
        step.startPx = squareCenter(path.at(i).row, path.at(i).col);
        step.endPx = squareCenter(path.at(i + 1).row, path.at(i + 1).col);
        step.displayPiece = preType;
        step.finalPiece = finalType;
        step.hideSquare = finalSquare;
        step.duration = 0.20f;

        if (i < caps.size()) {
            step.triggerCapture = true;
            step.capturePos = caps.at(i).pos;
            step.captureType = caps.at(i).type;
        }
        if (i == path.size() - 2 && move.getCausedPromotion()) {
            step.causedPromotion = true;
        }
        animQueue.push(step);
    }
}

void BoardWidget::update(float dt) {
    pulseTime += dt;

    // Advance sliding piece animation
    if (!animQueue.empty()) {
        AnimStep& cur = animQueue.front();
        cur.elapsed += dt;
        if (cur.elapsed >= cur.duration) {
            if (cur.triggerCapture) {
                // Remove from still-waiting captures and begin fade-out
                auto it = std::find_if(pendingCaptures.begin(), pendingCaptures.end(),
                                       [&](const PendingHiddenCapture& p) { return p.pos == cur.capturePos; });
                if (it != pendingCaptures.end()) {
                    pendingCaptures.erase(it);
                }
                fadingPieces.push_back({ cur.captureType, squareCenter(cur.capturePos.row, cur.capturePos.col), 0.0f, 0.28f });
            }
            if (cur.causedPromotion) {
                promoPulses.push_back({ cur.endPx, 0.0f, 0.48f });
            }
            animQueue.pop();
            if (animQueue.empty()) {
                animHiddenSquare = Position{ -1, -1 };
                pendingCaptures.clear();
            }
        }
    }

    // Advance captured-piece fade-out ghosts
    for (auto& fp : fadingPieces) fp.elapsed += dt;
    fadingPieces.erase(
        std::remove_if(fadingPieces.begin(), fadingPieces.end(),
                       [](const FadingPiece& fp) { return fp.elapsed >= fp.duration; }),
        fadingPieces.end());

    // Advance promotion pulse rings
    for (auto& pp : promoPulses) pp.elapsed += dt;
    promoPulses.erase(
        std::remove_if(promoPulses.begin(), promoPulses.end(),
                       [](const PromoPulse& pp) { return pp.elapsed >= pp.duration; }),
        promoPulses.end());
}

BoardClickEvent BoardWidget::handleInput(bool inputBlocked) {
    BoardClickEvent ev;
    if (!game) return ev;

    currentMousePos = GetMousePosition();

    // Always release drag safely even if input gets blocked mid-drag or mouse exits board
    if (inputBlocked || isAnimating() || game->getStatus() != GameStatus::Ongoing) {
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            isPointerDown = false;
            isDragging = false;
            canDragPressSquare = false;
        }
        return ev;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Position clicked = screenToBoard(currentMousePos);
        if (!clicked.isValid()) {
            return ev; // Out-of-bounds click ignored safely
        }

        PieceType prevGrid[8][8];
        snapshotGrid(prevGrid);
        int prevUndoSize = game->getUndoStack().size();

        // Clicking a highlighted legal destination executes immediately (snappy click-to-move)
        if (isSquareHighlighted(clicked)) {
            clearHint();
            if (game->selectSquare(clicked)) {
                enqueueDiffAnimation(prevGrid, Vector2{}, false, 0.17f, ev);
                ev.turnCompleted = (game->getUndoStack().size() > prevUndoSize);
            }
            isPointerDown = false;
            isDragging = false;
            canDragPressSquare = false;
            return ev;
        }

        // Otherwise select the clicked square (handles switching pieces or ignoring empty/blocked clicks)
        game->selectSquare(clicked);
        Position selected = game->getSelectedSquare();
        isPointerDown = true;
        isDragging = false;
        pressSquare = clicked;
        pressMousePos = currentMousePos;
        canDragPressSquare = (selected == clicked && !game->getHighlightedDestinations().empty());
    }

    // Begin dragging once pointer moves past threshold
    if (isPointerDown && canDragPressSquare && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        float dx = currentMousePos.x - pressMousePos.x;
        float dy = currentMousePos.y - pressMousePos.y;
        if ((dx * dx + dy * dy) > (kDragThresholdPx * kDragThresholdPx)) {
            isDragging = true;
        }
    }

    // Finish drag-and-drop on release
    if (isPointerDown && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        if (isDragging) {
            Position dropped = screenToBoard(currentMousePos);
            if (dropped.isValid() && !(dropped == pressSquare) && isSquareHighlighted(dropped)) {
                PieceType prevGrid[8][8];
                snapshotGrid(prevGrid);
                int prevUndoSize = game->getUndoStack().size();

                clearHint();
                if (game->selectSquare(dropped)) {
                    enqueueDiffAnimation(prevGrid, currentMousePos, true, 0.09f, ev);
                    ev.turnCompleted = (game->getUndoStack().size() > prevUndoSize);
                }
            } else {
                // Invalid drop target: smoothly snap back to origin
                PieceType originType = game->getBoard().getPiece(pressSquare).getType();
                if (originType != PieceType::Empty) {
                    AnimStep snap;
                    snap.startPx = currentMousePos;
                    snap.endPx = squareCenter(pressSquare.row, pressSquare.col);
                    snap.displayPiece = originType;
                    snap.finalPiece = originType;
                    snap.hideSquare = pressSquare;
                    snap.duration = 0.11f;
                    animHiddenSquare = pressSquare;
                    animQueue.push(snap);
                }
            }
        }
        isPointerDown = false;
        isDragging = false;
        canDragPressSquare = false;
    }

    return ev;
}

void BoardWidget::drawVectorCrown(Vector2 center, float size, Color fill, Color outline, float alpha) const {
    float w = size * 0.50f;
    float h = size * 0.36f;
    float baseY = center.y + h * 0.48f;
    float bandTopY = baseY - h * 0.24f;
    float topY = center.y - h * 0.52f;
    float sideTopY = center.y - h * 0.22f;

    auto drawPass = [&](Vector2 off, Color c, bool drawOutline) {
        Vector2 cPeak = { center.x + off.x, topY + off.y };
        Vector2 lPeak = { center.x - w + off.x, sideTopY + off.y };
        Vector2 rPeak = { center.x + w + off.x, sideTopY + off.y };
        Vector2 lBase = { center.x - w * 0.80f + off.x, bandTopY + off.y };
        Vector2 rBase = { center.x + w * 0.80f + off.x, bandTopY + off.y };
        Vector2 lMid  = { center.x - w * 0.30f + off.x, bandTopY + off.y };
        Vector2 rMid  = { center.x + w * 0.30f + off.x, bandTopY + off.y };

        // Counter-clockwise winding in screen space for raylib DrawTriangle
        DrawTriangle(lPeak, lBase, { center.x + off.x, bandTopY + off.y }, c);
        DrawTriangle(cPeak, lMid, rMid, c);
        DrawTriangle(rPeak, { center.x + off.x, bandTopY + off.y }, rBase, c);

        // Fill crown valleys neatly
        DrawTriangle(lMid, lBase, { center.x - w * 0.45f + off.x, bandTopY - h * 0.28f + off.y }, c);
        DrawTriangle(rMid, { center.x + w * 0.45f + off.x, bandTopY - h * 0.28f + off.y }, rBase, c);

        Rectangle band = { center.x - w * 0.80f + off.x, bandTopY + off.y, w * 1.60f, h * 0.28f };
        DrawRectangleRounded(band, 0.45f, 4, c);

        // Tip jewels
        float dotR = size * 0.048f;
        DrawCircleV(lPeak, dotR, c);
        DrawCircleV(cPeak, dotR * 1.15f, c);
        DrawCircleV(rPeak, dotR, c);

        if (drawOutline) {
            Color oc = withAlpha(outline, alpha);
            float thick = std::max(1.2f, size * 0.025f);
            DrawLineEx(lBase, lPeak, thick, oc);
            DrawLineEx(lPeak, { center.x - w * 0.42f + off.x, center.y + h * 0.02f + off.y }, thick, oc);
            DrawLineEx({ center.x - w * 0.42f + off.x, center.y + h * 0.02f + off.y }, cPeak, thick, oc);
            DrawLineEx(cPeak, { center.x + w * 0.42f + off.x, center.y + h * 0.02f + off.y }, thick, oc);
            DrawLineEx({ center.x + w * 0.42f + off.x, center.y + h * 0.02f + off.y }, rPeak, thick, oc);
            DrawLineEx(rPeak, rBase, thick, oc);
            DrawRectangleRoundedLinesEx(band, 0.45f, 4, thick, oc);
        }
    };

    // Drop shadow then solid gold crown with crisp border
    drawPass({ 0.0f, std::max(1.5f, size * 0.03f) }, withAlpha(BLACK, 0.38f * alpha), false);
    drawPass({ 0.0f, 0.0f }, withAlpha(fill, alpha), true);
}

void BoardWidget::drawPieceSprite(PieceType type, Vector2 center, float drawDiameter, float alpha) const {
    if (type == PieceType::Empty) return;

    bool isFirst = isFirstPlayerPiece(type);
    bool isKing = isKingPiece(type);

    // 4-frame horizontal pixel-art sprite sheet: [P1, P1King, P2, P2King]
    if (currentTheme.useSpriteSheet && hasFirstPieceTex && firstPieceTex.id > 0) {
        float frameW = static_cast<float>(firstPieceTex.width) / 4.0f;
        float frameH = static_cast<float>(firstPieceTex.height);
        int frameIdx = (isFirst ? 0 : 2) + (isKing ? 1 : 0);

        Rectangle src = { frameIdx * frameW, 0.0f, frameW, frameH };
        Rectangle dst = {
            std::floor(center.x - drawDiameter * 0.5f + 0.5f),
            std::floor(center.y - drawDiameter * 0.5f + 0.5f),
            drawDiameter,
            drawDiameter
        };
        Color tint = withAlpha(isFirst ? currentTheme.firstPieceTint : currentTheme.secondPieceTint, alpha);
        DrawTexturePro(firstPieceTex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
        return;
    }

    const Texture2D& tex = isFirst ? firstPieceTex : secondPieceTex;
    bool hasTex = isFirst ? hasFirstPieceTex : hasSecondPieceTex;
    Color tint = withAlpha(isFirst ? currentTheme.firstPieceTint : currentTheme.secondPieceTint, alpha);

    if (hasTex && tex.id > 0) {
        Rectangle src = { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
        Rectangle dst = { center.x - drawDiameter * 0.5f, center.y - drawDiameter * 0.5f, drawDiameter, drawDiameter };
        DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
    } else {
        // Fallback procedural piece if PNG asset is missing
        float r = drawDiameter * 0.42f;
        DrawCircleV({ center.x + 2.0f, center.y + 3.0f }, r, withAlpha(BLACK, 0.4f * alpha));
        DrawCircleV(center, r, isFirst ? withAlpha(RAYWHITE, alpha) : withAlpha({ 55, 58, 66, 255 }, alpha));
        DrawRing(center, r * 0.72f, r * 0.80f, 0.0f, 360.0f, 32, withAlpha(GRAY, 0.45f * alpha));
    }

    // Subtle rim around dark pieces improves contrast on dark checkerboard squares
    if (!isFirst && currentTheme.drawSecondPieceRim) {
        float solidR = drawDiameter * (279.0f / 315.0f) * 0.5f;
        DrawRing(center, solidR - 1.5f, solidR, 0.0f, 360.0f, 36, withAlpha(currentTheme.secondPieceRimColor, alpha));
    }

    // Crown overlay for Kings
    if (isKing) {
        const Texture2D& crownTex = isFirst ? firstCrownTex : secondCrownTex;
        bool hasCrown = isFirst ? hasFirstCrownTex : hasSecondCrownTex;
        if (hasCrown && crownTex.id > 0) {
            float crownSize = drawDiameter * 0.50f;
            Rectangle src = { 0.0f, 0.0f, static_cast<float>(crownTex.width), static_cast<float>(crownTex.height) };
            Rectangle dst = { center.x - crownSize * 0.5f, center.y - crownSize * 0.5f, crownSize, crownSize };
            DrawTexturePro(crownTex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, withAlpha(WHITE, alpha));
        } else {
            Color cFill = isFirst ? currentTheme.firstCrownColor : currentTheme.secondCrownColor;
            Color cOut  = isFirst ? currentTheme.firstCrownOutline : currentTheme.secondCrownOutline;
            drawVectorCrown(center, drawDiameter * 0.62f, cFill, cOut, alpha);
        }
    }
}

void BoardWidget::drawCoordinates() const {
    if (!currentTheme.drawExternalCoords) return;

    int fontSize = std::max(13, static_cast<int>(cellSize * 0.24f));
    float pad = std::max(8.0f, fontSize * 0.65f);

    for (int i = 0; i < 8; ++i) {
        std::string fileLabel(1, static_cast<char>('A' + i));
        int tw = MeasureText(fileLabel.c_str(), fontSize);
        float cx = gridRect.x + (static_cast<float>(i) + 0.5f) * cellSize - tw * 0.5f;
        DrawText(fileLabel.c_str(), static_cast<int>(cx), static_cast<int>(gridRect.y - fontSize - pad * 0.45f), fontSize, currentTheme.coordColor);
        DrawText(fileLabel.c_str(), static_cast<int>(cx), static_cast<int>(gridRect.y + gridRect.height + pad * 0.45f), fontSize, currentTheme.coordColor);

        std::string rankLabel = std::to_string(8 - i);
        int rw = MeasureText(rankLabel.c_str(), fontSize);
        float cy = gridRect.y + (static_cast<float>(i) + 0.5f) * cellSize - fontSize * 0.5f;
        DrawText(rankLabel.c_str(), static_cast<int>(gridRect.x - rw - pad * 0.7f), static_cast<int>(cy), fontSize, currentTheme.coordColor);
        DrawText(rankLabel.c_str(), static_cast<int>(gridRect.x + gridRect.width + pad * 0.7f), static_cast<int>(cy), fontSize, currentTheme.coordColor);
    }
}

void BoardWidget::draw() const {
    // 1. Subtle board frame & drop shadow
    Rectangle outerShadow = { boardDrawRect.x - 4.0f, boardDrawRect.y + 4.0f, boardDrawRect.width + 8.0f, boardDrawRect.height + 8.0f };
    DrawRectangleRounded(outerShadow, 0.015f, 4, withAlpha(BLACK, 0.42f));

    if (currentTheme.drawExternalCoords) {
        float framePad = std::max(22.0f, cellSize * 0.36f);
        Rectangle frame = {
            boardDrawRect.x - framePad,
            boardDrawRect.y - framePad,
            boardDrawRect.width + framePad * 2.0f,
            boardDrawRect.height + framePad * 2.0f
        };
        DrawRectangleRounded(frame, 0.02f, 6, currentTheme.frameColor);
        DrawRectangleRoundedLinesEx(frame, 0.02f, 6, 2.0f, currentTheme.cardBorder);
    }

    // 2. Board image (or procedural fallback grid)
    if (hasBoardTex && boardTex.id > 0) {
        Rectangle src = { 0.0f, 0.0f, static_cast<float>(boardTex.width), static_cast<float>(boardTex.height) };
        DrawTexturePro(boardTex, src, boardDrawRect, Vector2{ 0.0f, 0.0f }, 0.0f, currentTheme.boardTint);
    } else {
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                Color sqColor = ((r + c) % 2 == 1) ? Color{ 44, 46, 52, 255 } : Color{ 232, 232, 236, 255 };
                DrawRectangleRec(squareRect(r, c), sqColor);
            }
        }
        DrawRectangleLinesEx(gridRect, 2.0f, currentTheme.cardBorder);
    }

    drawCoordinates();
    if (!game) return;

    // 3. Last-move highlights from undoStack top
    if (!game->getUndoStack().empty()) {
        const Move& last = game->getUndoStack().top();
        if (last.getStart().isValid()) DrawRectangleRec(squareRect(last.getStart().row, last.getStart().col), currentTheme.lastMoveColor);
        if (last.getEnd().isValid()) DrawRectangleRec(squareRect(last.getEnd().row, last.getEnd().col), currentTheme.lastMoveColor);
    }

    // 4. Hint highlight (pulsing cyan outline)
    if (hasHint && game->getStatus() == GameStatus::Ongoing) {
        float pulse = 0.65f + 0.35f * std::sin(pulseTime * 6.0f);
        DrawRectangleRec(squareRect(hintFrom.row, hintFrom.col), withAlpha(currentTheme.hintColor, 0.30f * pulse));
        DrawRectangleLinesEx(squareRect(hintFrom.row, hintFrom.col), 3.5f, withAlpha(currentTheme.hintColor, pulse));
        DrawRectangleRec(squareRect(hintTo.row, hintTo.col), withAlpha(currentTheme.hintColor, 0.38f * pulse));
        DrawRectangleLinesEx(squareRect(hintTo.row, hintTo.col), 3.5f, withAlpha(currentTheme.hintColor, pulse));
    }

    // 5. Selected square highlight
    Position selected = game->getSelectedSquare();
    if (selected.isValid() && game->getStatus() == GameStatus::Ongoing) {
        Rectangle sr = squareRect(selected.row, selected.col);
        DrawRectangleRec(sr, currentTheme.selectedSquareColor);
        DrawRectangleLinesEx(sr, 3.0f, withAlpha({ 255, 224, 90, 255 }, 0.95f));
    }

    // 6. Subtle hover outline
    Position hovered = screenToBoard(currentMousePos);
    if (hovered.isValid() && !isDragging && game->getStatus() == GameStatus::Ongoing) {
        DrawRectangleLinesEx(squareRect(hovered.row, hovered.col), 2.0f, currentTheme.hoverOutlineColor);
    }

    // 7. Pulsing amber ring around pieces that are forced to capture this turn
    bool mustCap = hasMandatoryCapture();
    if (mustCap && game->getStatus() == GameStatus::Ongoing && !isAnimating()) {
        float pulse = 0.55f + 0.45f * std::sin(pulseTime * 5.0f);
        const sLinkedList<Move>& legal = game->getCurrentLegalMoves();
        for (int i = 0; i < legal.size(); ++i) {
            if (!legal.at(i).getCapturedPieces().empty()) {
                Position p = legal.at(i).getStart();
                if (game->isInMultiJump() && !(p == selected)) continue;
                Vector2 ctr = squareCenter(p.row, p.col);
                DrawRing(ctr, cellSize * 0.42f, cellSize * 0.46f, 0.0f, 360.0f, 36,
                         withAlpha(currentTheme.mandatoryCaptureRing, pulse));
            }
        }
    }

    // 8. Static board pieces
    float drawDiameter = currentTheme.useSpriteSheet ? cellSize : (cellSize * kPieceTextureScale);
    const Board& board = game->getBoard();
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (isSquareHiddenByAnimation(r, c)) continue;
            if (isDragging && pressSquare.row == r && pressSquare.col == c) continue;

            PieceType pt = board.getPiece(Position{ r, c }).getType();
            if (pt != PieceType::Empty) {
                drawPieceSprite(pt, squareCenter(r, c), drawDiameter, 1.0f);
            }
        }
    }

    // 9. Captured pieces still waiting to be jumped during multi-hop AI animations
    for (const auto& pc : pendingCaptures) {
        drawPieceSprite(pc.type, squareCenter(pc.pos.row, pc.pos.col), drawDiameter, 1.0f);
    }

    // 10. Fading captured pieces
    for (const auto& fp : fadingPieces) {
        float t = std::clamp(fp.elapsed / fp.duration, 0.0f, 1.0f);
        drawPieceSprite(fp.type, fp.center, drawDiameter * (1.0f - 0.30f * t), 1.0f - t);
    }

    // 11. Legal destination green dots (drawn on top of empty squares)
    if (selected.isValid() && game->getStatus() == GameStatus::Ongoing && !isAnimating()) {
        sLinkedList<Position> dests = game->getHighlightedDestinations();
        for (int i = 0; i < dests.size(); ++i) {
            Position d = dests.at(i);
            Vector2 ctr = squareCenter(d.row, d.col);
            if (mustCap) {
                DrawRing(ctr, cellSize * 0.16f, cellSize * 0.25f, 0.0f, 360.0f, 28, currentTheme.captureRingColor);
                DrawCircleV(ctr, cellSize * 0.11f, currentTheme.legalDestDotColor);
            } else {
                DrawCircleV(ctr, cellSize * 0.145f, currentTheme.legalDestDotColor);
                DrawRing(ctr, cellSize * 0.145f, cellSize * 0.175f, 0.0f, 360.0f, 24, withAlpha(BLACK, 0.25f));
            }
        }
    }

    // 12. King promotion flash rings
    for (const auto& pp : promoPulses) {
        float t = std::clamp(pp.elapsed / pp.duration, 0.0f, 1.0f);
        float innerR = cellSize * (0.28f + 0.34f * easeOutCubic(t));
        DrawRing(pp.center, innerR, innerR + 5.0f, 0.0f, 360.0f, 36,
                 withAlpha({ 255, 215, 64, 255 }, 1.0f - t));
    }

    // 13. Sliding animated piece on top
    if (!animQueue.empty()) {
        const AnimStep& cur = animQueue.front();
        float t = easeOutCubic(cur.elapsed / cur.duration);
        Vector2 pos = {
            cur.startPx.x + (cur.endPx.x - cur.startPx.x) * t,
            cur.startPx.y + (cur.endPx.y - cur.startPx.y) * t
        };
        float lift = 1.0f + 0.08f * std::sin(std::clamp(cur.elapsed / cur.duration, 0.0f, 1.0f) * PI);
        drawPieceSprite(cur.displayPiece, pos, drawDiameter * lift, 1.0f);
    }

    // 14. Dragged piece following the cursor
    if (isDragging) {
        PieceType pt = board.getPiece(pressSquare).getType();
        if (pt != PieceType::Empty) {
            drawPieceSprite(pt, currentMousePos, drawDiameter * 1.08f, 0.96f);
        }
    }
}