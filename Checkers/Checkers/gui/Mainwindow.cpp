#include "MainWindow.hpp"

#include <algorithm>
#include <cstdio>

namespace {
std::string formatTimer(int totalSeconds) {
    int mins = totalSeconds / 60;
    int secs = totalSeconds % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
    return std::string(buf);
}

Color fadeCol(Color c, float alpha) {
    return Color{ c.r, c.g, c.b, static_cast<unsigned char>(std::clamp(alpha, 0.0f, 1.0f) * c.a) };
}

bool hasCaptureInList(const sLinkedList<Move>& list) {
    for (int i = 0; i < list.size(); ++i) {
        if (!list.at(i).getCapturedPieces().empty()) return true;
    }
    return false;
}
} // namespace

MainWindow::MainWindow()
    : aiPlayer(AIPlayer::Difficulty::MediumMinimax),
      boardWidget(&game) {
    themes.push_back(Theme::classicBW());
    themes.push_back(Theme::minimalBW());
    themes.push_back(Theme::crimsonWood());
    themes.push_back(Theme::classicWood());
    themes.push_back(Theme::minimalWood());
    themes.push_back(Theme::terracotta());
    themes.push_back(Theme::copperNoir());
    themes.push_back(Theme::midnightSlate());
    themes.push_back(Theme::emeraldSage());
    themes.push_back(Theme::pixelWood());
    themes.push_back(Theme::pixelClassic());
    themes.push_back(Theme::pixelNavy());
    themes.push_back(Theme::pixelSage());
    themes.push_back(Theme::pixelSteel());

    boardWidget.setTheme(activeTheme());

    lastTrackedTurn = game.getCurrentTurn();
    refreshMoveHistory(true);
}

MainWindow::~MainWindow() {
}

const Theme& MainWindow::activeTheme() const {
    return themes[currentThemeIndex];
}

void MainWindow::showToast(const std::string& msg, bool isError) {
    toastText = msg;
    toastColor = isError ? activeTheme().dangerColor : activeTheme().accent;
    toastTimer = 2.8f;
}

void MainWindow::refreshMoveHistory(bool force) {
    int sz = game.getUndoStack().size();
    if (!force && sz == cachedHistorySize) return;

    cachedHistory.clear();
    // Copy stack safely (uses Stack's deep-copy constructor from required template spec)
    Stack<Move> copy = game.getUndoStack();
    while (!copy.empty()) {
        cachedHistory.push_back(copy.top().toNotation());
        copy.pop();
    }
    std::reverse(cachedHistory.begin(), cachedHistory.end());
    cachedHistorySize = sz;
    historyScrollY = 999999.0f; // Auto-scroll to latest move
}

Rectangle MainWindow::sidebarRect() const {
    float winW = static_cast<float>(GetScreenWidth());
    float winH = static_cast<float>(GetScreenHeight());
    float panelW = std::clamp(winW * 0.30f, 300.0f, 380.0f);
    return { winW - panelW, 0.0f, panelW, winH };
}

void MainWindow::handleShortcuts() {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (IsKeyPressed(KEY_T)) onCycleThemeClicked();
    if (IsKeyPressed(KEY_R)) onNewGameClicked();

    if (replayActive) {
        if (IsKeyPressed(KEY_SPACE)) onToggleReplayPauseClicked();
        if (IsKeyPressed(KEY_RIGHT) && !boardWidget.isAnimating() && !replayQueue.empty()) {
            replayPaused = true;
            stepReplayForward();
        }
        if (IsKeyPressed(KEY_BACKSPACE)) stopReplay(true);
        return;
    }

    if (IsKeyPressed(KEY_Z) && (ctrl || !IsKeyDown(KEY_LEFT_SHIFT))) onUndoClicked();
    if (IsKeyPressed(KEY_Y) && (ctrl || true)) onRedoClicked();
    if (IsKeyPressed(KEY_H)) onHintClicked();
    if (IsKeyPressed(KEY_S) && ctrl) onSaveGameClicked();
    if (IsKeyPressed(KEY_L) && ctrl) onLoadGameClicked();
    if (IsKeyPressed(KEY_P) && game.getStatus() == GameStatus::Ongoing) onReplayClicked();
}

void MainWindow::stopReplay(bool showMessage) {
    if (!replayActive) return;
    replayActive = false;
    replayPaused = false;
    replayStepTimer = 0.0f;
    replayQueue = Queue<Move>();
    replayStepIndex = 0;
    replayTotalMoves = 0;
    aiPending = false;
    lastTrackedTurn = game.getCurrentTurn();
    if (showMessage) {
        showToast("Replay stopped");
    }
}

void MainWindow::stepReplayForward() {
    if (!replayActive) return;

    if (replayQueue.empty()) {
        if (!boardWidget.isAnimating()) {
            int total = replayTotalMoves;
            stopReplay(false);
            showToast("Replay finished (" + std::to_string(total) + " moves)");
        }
        return;
    }

    Move next = replayQueue.front();
    replayQueue.pop();

    if (!game.executeCompleteMove(next)) {
        int failedMove = replayStepIndex + 1;
        stopReplay(false);
        showToast("Replay failed at move " + std::to_string(failedMove), true);
        return;
    }

    replayStepIndex++;
    replayStepTimer = 0.0f;
    boardWidget.startMoveAnimation(next);
    refreshMoveHistory(true);
}

void MainWindow::updateReplay(float dt) {
    if (!replayActive || replayPaused || boardWidget.isAnimating()) return;

    replayStepTimer += dt;
    if (replayStepTimer >= replayStepInterval) {
        stepReplayForward();
    }
}

void MainWindow::triggerAIMoveIfNeeded(float dt) {
    if (replayActive || !aiEnabled || game.getStatus() != GameStatus::Ongoing) {
        aiPending = false;
        return;
    }

    if (game.getCurrentTurn() != aiColor || boardWidget.isAnimating()) {
        aiPending = false;
        return;
    }

    if (!aiPending) {
        aiPending = true;
        aiDelayTimer = 0.40f;
        return;
    }

    aiDelayTimer -= dt;
    if (aiDelayTimer <= 0.0f) {
        aiPending = false;
        if (game.getCurrentLegalMoves().empty()) return;

        Move best = aiPlayer.chooseBestMove(game.getBoard(), aiColor);
        if (game.executeCompleteMove(best)) {
            boardWidget.startMoveAnimation(best);
            refreshMoveHistory(true);
        }
    }
}

void MainWindow::update(float dt) {
    handleShortcuts();

    if (toastTimer > 0.0f) {
        toastTimer = std::max(0.0f, toastTimer - dt);
    }

    // Update board bounds dynamically so resizing the window works seamlessly
    Rectangle panel = sidebarRect();
    float pad = 22.0f;
    Rectangle boardArea = { pad, pad, panel.x - pad * 2.0f, static_cast<float>(GetScreenHeight()) - pad * 2.0f };
    boardWidget.setBounds(boardArea);

    // Block board input during AI turn, replay playback, or Game Over modal
    bool aiTurnBlocked = (aiEnabled && game.getCurrentTurn() == aiColor && game.getStatus() == GameStatus::Ongoing);
    BoardClickEvent ev = boardWidget.handleInput(aiTurnBlocked || replayActive);
    if (ev.boardChanged) {
        refreshMoveHistory(false);
    }

    boardWidget.update(dt);

    // Turn timer resets cleanly whenever the active turn changes
    if (game.getCurrentTurn() != lastTrackedTurn) {
        lastTrackedTurn = game.getCurrentTurn();
        elapsedSeconds = 0;
        turnTimerAccum = 0.0f;
        boardWidget.clearHint();
    }
    if (!replayActive && game.getStatus() == GameStatus::Ongoing) {
        turnTimerAccum += dt;
        if (turnTimerAccum >= 1.0f) {
            elapsedSeconds += static_cast<int>(turnTimerAccum);
            turnTimerAccum -= static_cast<float>(static_cast<int>(turnTimerAccum));
        }
    }

    updateReplay(dt);
    triggerAIMoveIfNeeded(dt);
}

void MainWindow::onNewGameClicked() {
    stopReplay(false);
    boardWidget.cancelAnimations();
    boardWidget.clearHint();
    game.newGame();
    aiPending = false;
    elapsedSeconds = 0;
    turnTimerAccum = 0.0f;
    lastTrackedTurn = game.getCurrentTurn();
    refreshMoveHistory(true);
    showToast("New game started");
}

void MainWindow::onUndoClicked() {
    boardWidget.cancelAnimations();
    boardWidget.clearHint();
    aiPending = false;

    if (!game.undoTurn()) {
        showToast("Nothing to undo", true);
        return;
    }

    // In vs-AI mode, undo both the AI reply and the player's turn so control returns to the human
    if (aiEnabled && game.getCurrentTurn() == aiColor && !game.getUndoStack().empty()) {
        game.undoTurn();
    }

    lastTrackedTurn = game.getCurrentTurn();
    refreshMoveHistory(true);
    showToast("Turn undone");
}

void MainWindow::onRedoClicked() {
    boardWidget.cancelAnimations();
    boardWidget.clearHint();
    aiPending = false;

    if (!game.redoTurn()) {
        showToast("Nothing to redo", true);
        return;
    }

    // In vs-AI mode, advance past AI reply when possible
    if (aiEnabled && game.getCurrentTurn() == aiColor && game.getStatus() == GameStatus::Ongoing) {
        game.redoTurn();
    }

    lastTrackedTurn = game.getCurrentTurn();
    refreshMoveHistory(true);
    showToast("Turn redone");
}

void MainWindow::onHintClicked() {
    if (game.getStatus() != GameStatus::Ongoing || boardWidget.isAnimating()) return;
    if (aiEnabled && game.getCurrentTurn() == aiColor) return;
    if (game.getCurrentLegalMoves().empty()) return;

    Move hint = aiPlayer.chooseBestMove(game.getBoard(), game.getCurrentTurn());
    boardWidget.setHintMove(hint.getStart(), hint.getEnd());
    showToast("Hint: " + hint.toNotation());
}

void MainWindow::onSaveGameClicked() {
    if (fileManager.saveGame(saveFilePath, game)) {
        showToast("Saved to " + saveFilePath);
    } else {
        std::string err = fileManager.getLastError();
        showToast(err.empty() ? "Failed to save game" : err, true);
    }
}

void MainWindow::onLoadGameClicked() {
    Game loaded;
    if (fileManager.loadGame(saveFilePath, loaded)) {
        stopReplay(false);
        boardWidget.cancelAnimations();
        boardWidget.clearHint();
        game = loaded;
        aiPending = false;
        elapsedSeconds = 0;
        turnTimerAccum = 0.0f;
        lastTrackedTurn = game.getCurrentTurn();
        refreshMoveHistory(true);
        showToast("Loaded " + saveFilePath);
    } else {
        std::string err = fileManager.getLastError();
        showToast(err.empty() ? "No valid save file found" : err, true);
    }
}

void MainWindow::onExportLogClicked() {
    if (game.getUndoStack().empty()) {
        showToast("No moves to export yet", true);
        return;
    }
    if (fileManager.exportMatchLog(logFilePath, game.getUndoStack())) {
        showToast("Exported " + logFilePath);
    } else {
        std::string err = fileManager.getLastError();
        showToast(err.empty() ? "Failed to export log" : err, true);
    }
}

void MainWindow::onReplayClicked() {
    Queue<Move> loaded;
    if (!fileManager.loadMatchReplay(logFilePath, loaded)) {
        std::string err = fileManager.getLastError();
        showToast(err.empty() ? "No replay log found" : err, true);
        return;
    }

    int count = 0;
    Queue<Move> counter;
    counter = loaded;
    while (!counter.empty()) {
        counter.pop();
        ++count;
    }
    if (count == 0) {
        showToast("No replay moves found in " + logFilePath, true);
        return;
    }

    boardWidget.cancelAnimations();
    boardWidget.clearHint();
    game.newGame();
    aiPending = false;
    elapsedSeconds = 0;
    turnTimerAccum = 0.0f;
    lastTrackedTurn = game.getCurrentTurn();

    replayQueue = loaded;
    replayActive = true;
    replayPaused = false;
    replayStepTimer = 0.0f;
    replayStepIndex = 0;
    replayTotalMoves = count;

    refreshMoveHistory(true);
    showToast("Replaying " + std::to_string(count) + " moves (Space: pause, Right: step)");
}

void MainWindow::onToggleReplayPauseClicked() {
    if (!replayActive) return;
    replayPaused = !replayPaused;
    showToast(replayPaused ? "Replay paused" : "Replay resumed");
}

void MainWindow::onCycleThemeClicked() {
    currentThemeIndex = (currentThemeIndex + 1) % static_cast<int>(themes.size());
    boardWidget.setTheme(activeTheme());
    showToast("Theme: " + activeTheme().name);
}

void MainWindow::onToggleModeClicked() {
    aiEnabled = !aiEnabled;
    aiPending = false;
    showToast(aiEnabled ? "Mode: Player vs AI" : "Mode: 2 Players");
}

void MainWindow::onCycleDifficultyClicked() {
    switch (aiDifficulty) {
        case AIPlayer::Difficulty::EasyRandom:
            aiDifficulty = AIPlayer::Difficulty::MediumMinimax;
            showToast("AI: Medium");
            break;
        case AIPlayer::Difficulty::MediumMinimax:
            aiDifficulty = AIPlayer::Difficulty::HardMinimax;
            showToast("AI: Hard");
            break;
        case AIPlayer::Difficulty::HardMinimax:
            aiDifficulty = AIPlayer::Difficulty::EasyRandom;
            showToast("AI: Easy");
            break;
    }
    aiPlayer.setDifficulty(aiDifficulty);
}

bool MainWindow::drawButton(Rectangle rec, const char* label, bool enabled, Color customAccent) {
    const Theme& t = activeTheme();
    Vector2 mouse = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(mouse, rec);
    bool down = hovered && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    bool clicked = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    Color bg = !enabled ? t.buttonDisabledBg
             : down ? t.buttonPressed
             : hovered ? t.buttonHover
             : (customAccent.a > 0 ? customAccent : t.buttonBg);

    DrawRectangleRounded(rec, 0.22f, 6, bg);
    DrawRectangleRoundedLinesEx(rec, 0.22f, 6, 1.2f, hovered ? t.accent : t.cardBorder);

    int fontSize = 15;
    int tw = MeasureText(label, fontSize);
    Color txtCol = enabled ? t.textPrimary : fadeCol(t.textMuted, 0.55f);
    DrawText(label,
             static_cast<int>(rec.x + (rec.width - tw) * 0.5f),
             static_cast<int>(rec.y + (rec.height - fontSize) * 0.5f),
             fontSize,
             txtCol);

    return clicked;
}

void MainWindow::drawCapturedRow(Rectangle area, PlayerColor byPlayer, const std::string& label, int remaining) {
    const Theme& t = activeTheme();
    PieceType iconType = (byPlayer == PlayerColor::Red) ? PieceType::Red : PieceType::Black;

    boardWidget.drawPieceSprite(iconType, { area.x + 14.0f, area.y + 13.0f }, 22.0f, 1.0f);
    std::string header = label + " (" + std::to_string(remaining) + " left)";
    DrawText(header.c_str(), static_cast<int>(area.x + 32.0f), static_cast<int>(area.y + 5.0f), 15, t.textPrimary);

    // Mini thumbnails of pieces captured by this player
    const sLinkedList<PieceType>& captured = game.getCapturedPieces(byPlayer);
    float thumbSize = 19.0f;
    float spacing = 16.0f;
    float startX = area.x + 32.0f;
    float y = area.y + 32.0f;

    if (captured.empty()) {
        DrawText("None captured", static_cast<int>(startX), static_cast<int>(y - 7.0f), 13, fadeCol(t.textMuted, 0.7f));
    } else {
        for (int i = 0; i < captured.size(); ++i) {
            float x = startX + static_cast<float>(i) * spacing + thumbSize * 0.5f;
            if (x > area.x + area.width - thumbSize * 0.5f) break;
            boardWidget.drawPieceSprite(captured.at(i), { x, y }, thumbSize, 0.95f);
        }
    }
}

void MainWindow::drawSidebar(Rectangle panel, bool modalBlocking) {
    const Theme& t = activeTheme();
    DrawRectangleRec(panel, t.panelBg);
    DrawLine(static_cast<int>(panel.x), 0, static_cast<int>(panel.x), static_cast<int>(panel.height), t.cardBorder);

    float pad = 16.0f;
    float x = panel.x + pad;
    float w = panel.width - pad * 2.0f;
    float y = 16.0f;

    // 1. Title header
    DrawText("CHECKERS", static_cast<int>(x), static_cast<int>(y), 24, t.textPrimary);
    std::string subtitle = activeTheme().name + (replayActive ? "  |  Replay" : (aiEnabled ? "  |  vs AI" : "  |  2P"));
    DrawText(subtitle.c_str(), static_cast<int>(x), static_cast<int>(y + 26.0f), 13, t.textMuted);
    y += 48.0f;

    // 2. Turn Indicator card
    Rectangle turnCard = { x, y, w, 72.0f };
    DrawRectangleRounded(turnCard, 0.16f, 6, t.cardBg);
    DrawRectangleRoundedLinesEx(turnCard, 0.16f, 6, 1.2f, t.cardBorder);

    PlayerColor turn = game.getCurrentTurn();
    PieceType turnIcon = (turn == PlayerColor::Red) ? PieceType::Red : PieceType::Black;
    std::string turnName = (turn == PlayerColor::Red) ? t.firstPlayerName : t.secondPlayerName;
    boardWidget.drawPieceSprite(turnIcon, { x + 32.0f, y + 36.0f }, 42.0f, 1.0f);

    std::string turnTitle = (game.getStatus() == GameStatus::Ongoing)
                          ? (turnName + "'s Turn")
                          : "Game Over";
    DrawText(turnTitle.c_str(), static_cast<int>(x + 62.0f), static_cast<int>(y + 15.0f), 20, t.textPrimary);

    // Status sub-badge: Replay progress / Keep Jumping / Must Capture / Timer
    std::string timerStr = formatTimer(elapsedSeconds);
    int timerW = MeasureText(timerStr.c_str(), 15);
    DrawText(timerStr.c_str(), static_cast<int>(x + w - timerW - 14.0f), static_cast<int>(y + 17.0f), 15, t.textMuted);

    if (replayActive) {
        std::string replayBadge = "Replay " + std::to_string(replayStepIndex) + "/" + std::to_string(replayTotalMoves)
                                + (replayPaused ? " (Paused)" : "");
        DrawText(replayBadge.c_str(), static_cast<int>(x + 62.0f), static_cast<int>(y + 42.0f), 14, t.accent);
    } else if (game.getStatus() == GameStatus::Ongoing) {
        if (game.isInMultiJump()) {
            DrawText("KEEP JUMPING!", static_cast<int>(x + 62.0f), static_cast<int>(y + 42.0f), 14, t.mandatoryCaptureRing);
        } else if (hasCaptureInList(game.getCurrentLegalMoves())) {
            DrawText("Capture mandatory!", static_cast<int>(x + 62.0f), static_cast<int>(y + 42.0f), 14, t.mandatoryCaptureRing);
        } else if (aiEnabled && turn == aiColor) {
            DrawText("AI thinking...", static_cast<int>(x + 62.0f), static_cast<int>(y + 42.0f), 14, t.accent);
        } else {
            DrawText("Select a piece to move", static_cast<int>(x + 62.0f), static_cast<int>(y + 42.0f), 13, t.textMuted);
        }
    }
    y += 82.0f;

    // 3. Score & Captured Trays card
    Rectangle scoreCard = { x, y, w, 92.0f };
    DrawRectangleRounded(scoreCard, 0.14f, 6, t.cardBg);
    DrawRectangleRoundedLinesEx(scoreCard, 0.14f, 6, 1.2f, t.cardBorder);

    drawCapturedRow({ x + 10.0f, y + 6.0f, w - 20.0f, 38.0f },
                    PlayerColor::Red, t.firstPlayerName, game.getBoard().getPieceCount(PlayerColor::Red));
    DrawLine(static_cast<int>(x + 12.0f), static_cast<int>(y + 47.0f),
             static_cast<int>(x + w - 12.0f), static_cast<int>(y + 47.0f), fadeCol(t.cardBorder, 0.7f));
    drawCapturedRow({ x + 10.0f, y + 51.0f, w - 20.0f, 38.0f },
                    PlayerColor::Black, t.secondPlayerName, game.getBoard().getPieceCount(PlayerColor::Black));
    y += 102.0f;

    // 4. Primary Action Buttons
    float gap = 8.0f;
    float bw = (w - gap) * 0.5f;
    float bh = 36.0f;
    bool canUndo = (!game.getUndoStack().empty() || game.isInMultiJump()) && !modalBlocking && !replayActive;
    bool canRedo = !modalBlocking && !replayActive;
    bool canHint = (game.getStatus() == GameStatus::Ongoing && !modalBlocking && !replayActive && !(aiEnabled && turn == aiColor));

    if (drawButton({ x, y, bw, bh }, "New Game", !modalBlocking, fadeCol(t.accent, 0.30f))) onNewGameClicked();
    if (drawButton({ x + bw + gap, y, bw, bh }, "Undo (Z)", canUndo)) onUndoClicked();
    y += bh + gap;
    if (drawButton({ x, y, bw, bh }, "Redo (Y)", canRedo)) onRedoClicked();
    if (drawButton({ x + bw + gap, y, bw, bh }, "Hint (H)", canHint)) onHintClicked();
    y += bh + 10.0f;

    // 5. Mode / Difficulty & Theme row
    float smH = 32.0f;
    const char* modeLabel = aiEnabled ? "Mode: vs AI" : "Mode: 2P";
    if (drawButton({ x, y, bw, smH }, modeLabel, !modalBlocking && !replayActive)) onToggleModeClicked();
    const char* diffLabel = (aiDifficulty == AIPlayer::Difficulty::EasyRandom) ? "AI: Easy"
                          : (aiDifficulty == AIPlayer::Difficulty::MediumMinimax) ? "AI: Medium"
                          : "AI: Hard";
    if (drawButton({ x + bw + gap, y, bw, smH }, diffLabel, aiEnabled && !modalBlocking && !replayActive)) onCycleDifficultyClicked();
    y += smH + 6.0f;

    std::string themeBtn = "Theme: " + t.name;
    if (drawButton({ x, y, w, smH }, themeBtn.c_str(), !modalBlocking)) onCycleThemeClicked();
    y += smH + 8.0f;

    // 6. Save / Load / Export Log row
    float tw3 = (w - gap * 2.0f) / 3.0f;
    if (drawButton({ x, y, tw3, smH }, "Save", !modalBlocking && !replayActive)) onSaveGameClicked();
    if (drawButton({ x + tw3 + gap, y, tw3, smH }, "Load", !modalBlocking)) onLoadGameClicked();
    if (drawButton({ x + (tw3 + gap) * 2.0f, y, tw3, smH }, "Log", !modalBlocking && !replayActive)) onExportLogClicked();
    y += smH + 6.0f;

    // 7. Replay Log / Playback Controls row
    if (!replayActive) {
        if (drawButton({ x, y, w, smH }, "Replay Log (P)", !modalBlocking)) onReplayClicked();
    } else {
        const char* pauseLabel = replayPaused ? "Resume" : "Pause";
        if (drawButton({ x, y, tw3, smH }, pauseLabel, true, fadeCol(t.accent, 0.25f))) onToggleReplayPauseClicked();
        bool canStep = !replayQueue.empty() && !boardWidget.isAnimating();
        if (drawButton({ x + tw3 + gap, y, tw3, smH }, "Step", canStep)) {
            replayPaused = true;
            stepReplayForward();
        }
        if (drawButton({ x + (tw3 + gap) * 2.0f, y, tw3, smH }, "Stop", true, fadeCol(t.dangerColor, 0.25f))) stopReplay(true);
    }
    y += smH + 12.0f;

    // 8. Scrollable Move History panel fills remaining vertical space
    float bottomPad = 14.0f;
    float histH = panel.height - y - bottomPad;
    if (histH < 70.0f) return;

    Rectangle histBox = { x, y, w, histH };
    DrawRectangleRounded(histBox, 0.08f, 6, t.cardBg);
    DrawRectangleRoundedLinesEx(histBox, 0.08f, 6, 1.2f, t.cardBorder);
    DrawText("Move History", static_cast<int>(x + 12.0f), static_cast<int>(y + 8.0f), 14, t.textMuted);

    Rectangle listArea = { x + 6.0f, y + 28.0f, w - 12.0f, histH - 34.0f };
    float lineH = 21.0f;
    float contentH = static_cast<float>(cachedHistory.size()) * lineH;
    float maxScroll = std::max(0.0f, contentH - listArea.height);

    if (CheckCollisionPointRec(GetMousePosition(), histBox)) {
        historyScrollY -= GetMouseWheelMove() * 28.0f;
    }
    historyScrollY = std::clamp(historyScrollY, 0.0f, maxScroll);

    BeginScissorMode(static_cast<int>(listArea.x), static_cast<int>(listArea.y),
                     static_cast<int>(listArea.width), static_cast<int>(listArea.height));
    if (cachedHistory.empty()) {
        DrawText("No moves played yet", static_cast<int>(listArea.x + 8.0f), static_cast<int>(listArea.y + 8.0f),
                 13, fadeCol(t.textMuted, 0.65f));
    } else {
        for (size_t i = 0; i < cachedHistory.size(); ++i) {
            float ry = listArea.y + static_cast<float>(i) * lineH - historyScrollY;
            if (ry + lineH < listArea.y || ry > listArea.y + listArea.height) continue;
            if (i % 2 == 1) {
                DrawRectangle(static_cast<int>(listArea.x), static_cast<int>(ry),
                              static_cast<int>(listArea.width), static_cast<int>(lineH), fadeCol(WHITE, 0.03f));
            }
            std::string rowText = std::to_string(i + 1) + ".  " + cachedHistory[i];
            DrawText(rowText.c_str(), static_cast<int>(listArea.x + 8.0f), static_cast<int>(ry + 3.0f), 13, t.textPrimary);
        }
    }
    EndScissorMode();
}

void MainWindow::drawGameOverModal() {
    GameStatus st = game.getStatus();
    if (st == GameStatus::Ongoing) return;

    const Theme& t = activeTheme();
    float winW = static_cast<float>(GetScreenWidth());
    float winH = static_cast<float>(GetScreenHeight());

    DrawRectangle(0, 0, static_cast<int>(winW), static_cast<int>(winH), fadeCol(BLACK, 0.58f));

    float mw = 390.0f;
    float mh = 225.0f;
    Rectangle modal = { (winW - mw) * 0.5f, (winH - mh) * 0.5f, mw, mh };
    DrawRectangleRounded(modal, 0.10f, 8, t.panelBg);
    DrawRectangleRoundedLinesEx(modal, 0.10f, 8, 2.0f, t.accent);

    std::string title;
    if (st == GameStatus::RedWon)        title = t.firstPlayerName + " Wins!";
    else if (st == GameStatus::BlackWon) title = t.secondPlayerName + " Wins!";
    else                                 title = "Draw Game!";

    int tw = MeasureText(title.c_str(), 32);
    DrawText(title.c_str(), static_cast<int>(modal.x + (mw - tw) * 0.5f), static_cast<int>(modal.y + 32.0f), 32, t.textPrimary);

    std::string stats = "Moves: " + std::to_string(game.getUndoStack().size()) +
                        "   |   " + t.firstPlayerName + ": " + std::to_string(game.getBoard().getPieceCount(PlayerColor::Red)) +
                        "   |   " + t.secondPlayerName + ": " + std::to_string(game.getBoard().getPieceCount(PlayerColor::Black));
    int sw = MeasureText(stats.c_str(), 15);
    DrawText(stats.c_str(), static_cast<int>(modal.x + (mw - sw) * 0.5f), static_cast<int>(modal.y + 84.0f), 15, t.textMuted);

    float btnW = 152.0f;
    float btnH = 42.0f;
    float by = modal.y + mh - btnH - 28.0f;
    if (drawButton({ modal.x + 30.0f, by, btnW, btnH }, "New Game", true, fadeCol(t.accent, 0.35f))) {
        onNewGameClicked();
    }
    if (drawButton({ modal.x + mw - btnW - 30.0f, by, btnW, btnH }, "Undo Last", !game.getUndoStack().empty())) {
        onUndoClicked();
    }
}

void MainWindow::drawToast() {
    if (toastTimer <= 0.0f || toastText.empty()) return;
    float alpha = std::clamp(toastTimer / 0.5f, 0.0f, 1.0f);
    Rectangle panel = sidebarRect();

    int fontSize = 15;
    int tw = MeasureText(toastText.c_str(), fontSize);
    float boxW = static_cast<float>(tw) + 36.0f;
    float boxH = 34.0f;
    float bx = (panel.x - boxW) * 0.5f;
    float by = static_cast<float>(GetScreenHeight()) - boxH - 18.0f;

    Rectangle pill = { bx, by, boxW, boxH };
    DrawRectangleRounded(pill, 0.45f, 8, fadeCol({ 20, 22, 27, 235 }, alpha));
    DrawRectangleRoundedLinesEx(pill, 0.45f, 8, 1.5f, fadeCol(toastColor, alpha));
    DrawText(toastText.c_str(), static_cast<int>(bx + 18.0f), static_cast<int>(by + 9.0f), fontSize, fadeCol(WHITE, alpha));
}

void MainWindow::draw() {
    const Theme& t = activeTheme();
    ClearBackground(t.windowBg);

    boardWidget.draw();
    drawSidebar(sidebarRect(), game.getStatus() != GameStatus::Ongoing && !replayActive);
    if (!replayActive) drawGameOverModal();
    drawToast();
}