#pragma once

#include <raylib.h>
#include <string>
#include <vector>

#include "BoardWidget.hpp"
#include "StyleConfig.hpp"
#include "../game/Game.hpp"
#include "../bonus/AIPlayer.hpp"
#include "../bonus/FileManager.hpp"
#include "../data_structures/Queue.hpp"

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    void update(float dt);
    void draw();

private:
    // Owned backend subsystems matching InitialGameDesignLayout.pdf
    Game game;
    FileManager fileManager;
    AIPlayer aiPlayer;
    BoardWidget boardWidget;

    // Themes
    std::vector<Theme> themes;
    int currentThemeIndex = 0;

    // Mode & timer state
    bool aiEnabled = false;
    PlayerColor aiColor = PlayerColor::Black;
    AIPlayer::Difficulty aiDifficulty = AIPlayer::Difficulty::MediumMinimax;
    bool aiPending = false;
    float aiDelayTimer = 0.0f;

    float turnTimerAccum = 0.0f;
    int elapsedSeconds = 0;
    PlayerColor lastTrackedTurn = PlayerColor::Red;

    // Replay playback state
    Queue<Move> replayQueue;
    bool replayActive = false;
    bool replayPaused = false;
    float replayStepTimer = 0.0f;
    float replayStepInterval = 0.65f;
    int replayStepIndex = 0;
    int replayTotalMoves = 0;

    // Cached move history (rebuilt only when undoStack size changes)
    std::vector<std::string> cachedHistory;
    int cachedHistorySize = -1;
    float historyScrollY = 0.0f;

    // Toast notification banner
    std::string toastText;
    Color toastColor = { 52, 199, 115, 255 };
    float toastTimer = 0.0f;

    // Save paths
    const std::string saveFilePath = "checkers_save.txt";
    const std::string logFilePath = "match_log.txt";

    // Lifecycle helpers
    void handleShortcuts();
    void refreshMoveHistory(bool force = false);
    void showToast(const std::string& msg, bool isError = false);
    void triggerAIMoveIfNeeded(float dt);
    void stopReplay(bool showMessage = false);
    void stepReplayForward();
    void updateReplay(float dt);

    // Actions matching MainWindow blueprint
    void onNewGameClicked();
    void onUndoClicked();
    void onRedoClicked();
    void onHintClicked();
    void onSaveGameClicked();
    void onLoadGameClicked();
    void onExportLogClicked();
    void onReplayClicked();
    void onToggleReplayPauseClicked();
    void onCycleThemeClicked();
    void onToggleModeClicked();
    void onCycleDifficultyClicked();

    // Drawing helpers
    const Theme& activeTheme() const;
    Rectangle sidebarRect() const;
    bool drawButton(Rectangle rec, const char* label, bool enabled = true, Color customAccent = BLANK);
    void drawSidebar(Rectangle panel, bool modalBlocking);
    void drawCapturedRow(Rectangle area, PlayerColor byPlayer, const std::string& label, int remaining);
    void drawGameOverModal();
    void drawToast();
};