#pragma once

#include <raylib.h>
#include <string>

struct Theme {
    std::string name;

    // Display labels mapped to backend PlayerColor::Red (first player) and Black
    std::string firstPlayerName;   // "White", "Beige", or "Red"
    std::string secondPlayerName;  // "Black", "Brown", or "Clay"

    // Asset filenames inside assets/images/
    std::string boardImagePath;
    std::string firstPiecePath;    // Used for PlayerColor::Red
    std::string secondPiecePath;   // Used for PlayerColor::Black
    bool isPixelArt = false;       // Uses TEXTURE_FILTER_POINT and integer-snapped board size
    bool useSpriteSheet = false;   // 4-frame horizontal sheet [P1, P1King, P2, P2King]
    std::string firstCrownPath;    // Optional PNG overlay; vector crown used if missing
    std::string secondCrownPath;   // Optional PNG overlay; vector crown used if missing

    // Exact normalized rectangle of the playable 8x8 grid inside the board image
    float gridInsetLeft;
    float gridInsetTop;
    float gridSpan;
    bool drawExternalCoords;       // True only for borderless boards

    // Color tints applied when drawing textures
    Color boardTint;
    Color firstPieceTint;
    Color secondPieceTint;
    Color firstCrownColor;
    Color secondCrownColor;
    Color firstCrownOutline;
    Color secondCrownOutline;
    bool drawSecondPieceRim;
    Color secondPieceRimColor;

    // Highlights & indicators
    Color selectedSquareColor;
    Color lastMoveColor;
    Color legalDestDotColor;
    Color captureRingColor;
    Color mandatoryCaptureRing;
    Color hintColor;
    Color hoverOutlineColor;

    // Window & sidebar chrome
    Color windowBg;
    Color panelBg;
    Color cardBg;
    Color cardBorder;
    Color textPrimary;
    Color textMuted;
    Color accent;
    Color buttonBg;
    Color buttonHover;
    Color buttonPressed;
    Color buttonDisabledBg;
    Color dangerColor;
    Color frameColor;
    Color coordColor;

    static Theme classicBW() {
        Theme t;
        t.name = "Classic B&W";
        t.firstPlayerName = "White";
        t.secondPlayerName = "Black";
        t.boardImagePath = "assets/images/Checkers black and white-01.jpg";
        t.firstPiecePath = "assets/images/Checkers black and white-03.png";
        t.secondPiecePath = "assets/images/Checkers black and white-04.png";
        t.firstCrownPath = "assets/images/crown_white.png";
        t.secondCrownPath = "assets/images/crown_black.png";

        // Measured inner 8x8 area inside 1024x1024 labeled B&W board (pixels 41..982)
        t.gridInsetLeft = 41.0f / 1024.0f;
        t.gridInsetTop  = 41.0f / 1024.0f;
        t.gridSpan      = 942.0f / 1024.0f;
        t.drawExternalCoords = false;

        t.boardTint = WHITE;
        t.firstPieceTint = WHITE;
        t.secondPieceTint = WHITE;
        t.firstCrownColor = { 218, 162, 24, 255 };
        t.firstCrownOutline = { 92, 58, 8, 255 };
        t.secondCrownColor = { 255, 212, 68, 255 };
        t.secondCrownOutline = { 70, 48, 8, 255 };
        t.drawSecondPieceRim = true;
        t.secondPieceRimColor = { 235, 238, 245, 95 };

        t.selectedSquareColor = { 245, 210, 58, 165 };
        t.lastMoveColor = { 82, 160, 245, 85 };
        t.legalDestDotColor = { 46, 204, 113, 230 };
        t.captureRingColor = { 255, 112, 67, 235 };
        t.mandatoryCaptureRing = { 250, 178, 42, 215 };
        t.hintColor = { 56, 218, 245, 220 };
        t.hoverOutlineColor = { 255, 255, 255, 130 };

        t.windowBg = { 22, 24, 29, 255 };
        t.panelBg = { 30, 33, 40, 255 };
        t.cardBg = { 39, 43, 52, 255 };
        t.cardBorder = { 62, 68, 82, 255 };
        t.textPrimary = { 240, 242, 247, 255 };
        t.textMuted = { 155, 163, 178, 255 };
        t.accent = { 52, 199, 115, 255 };
        t.buttonBg = { 52, 57, 69, 255 };
        t.buttonHover = { 68, 75, 90, 255 };
        t.buttonPressed = { 42, 46, 56, 255 };
        t.buttonDisabledBg = { 36, 39, 47, 255 };
        t.dangerColor = { 226, 82, 82, 255 };
        t.frameColor = { 14, 15, 19, 255 };
        t.coordColor = { 210, 214, 224, 255 };
        return t;
    }

    static Theme minimalBW() {
        Theme t = classicBW();
        t.name = "Minimal B&W";
        t.boardImagePath = "assets/images/Checkers black and white-02.jpg";
        t.gridInsetLeft = 0.0f;
        t.gridInsetTop  = 0.0f;
        t.gridSpan      = 1.0f;
        t.drawExternalCoords = true;
        t.accent = { 84, 162, 255, 255 };
        t.frameColor = { 42, 46, 56, 255 };
        return t;
    }

    static Theme crimsonWood() {
        Theme t = minimalBW();
        t.name = "Crimson Wood";
        t.firstPlayerName = "Red";
        t.secondPlayerName = "Black";
        t.firstPieceTint = { 224, 62, 54, 255 };     // Tints light 03.png into shaded red
        t.secondPieceTint = { 232, 232, 238, 255 };
        t.firstCrownColor = { 255, 216, 72, 255 };
        t.firstCrownOutline = { 96, 34, 10, 255 };
        t.boardTint = { 238, 218, 188, 255 };        // Warm parchment tint on white squares
        t.secondPieceRimColor = { 255, 240, 215, 95 };

        t.windowBg = { 26, 20, 17, 255 };
        t.panelBg = { 36, 27, 23, 255 };
        t.cardBg = { 48, 36, 30, 255 };
        t.cardBorder = { 82, 62, 51, 255 };
        t.accent = { 224, 92, 66, 255 };
        t.buttonBg = { 66, 50, 42, 255 };
        t.buttonHover = { 86, 66, 56, 255 };
        t.buttonPressed = { 52, 39, 33, 255 };
        t.buttonDisabledBg = { 40, 31, 26, 255 };
        t.frameColor = { 58, 42, 32, 255 };
        t.coordColor = { 225, 204, 176, 255 };
        return t;
    }

    // --- New themes using Checkers brown and beige assets ---

    static Theme classicWood() {
        Theme t = classicBW();
        t.name = "Classic Wood";
        t.firstPlayerName = "Beige";
        t.secondPlayerName = "Brown";
        t.boardImagePath = "assets/images/Checkers brown and beige-03.jpg";
        t.firstPiecePath = "assets/images/Checkers brown and beige-01.png";
        t.secondPiecePath = "assets/images/Checkers brown and beige-02.png";

        // Measured inner 8x8 area inside 1024x1024 labeled brown board (118 px/square)
        t.gridInsetLeft = 39.5f / 1024.0f;
        t.gridInsetTop  = 37.5f / 1024.0f;
        t.gridSpan      = 944.0f / 1024.0f;
        t.drawExternalCoords = false;

        t.boardTint = WHITE;
        t.firstPieceTint = WHITE;
        t.secondPieceTint = WHITE;
        t.firstCrownColor = { 188, 128, 22, 255 };
        t.firstCrownOutline = { 76, 44, 8, 255 };
        t.secondCrownColor = { 248, 208, 92, 255 };
        t.secondCrownOutline = { 62, 34, 12, 255 };
        t.drawSecondPieceRim = true;
        t.secondPieceRimColor = { 242, 224, 202, 125 };

        t.selectedSquareColor = { 242, 198, 66, 165 };
        t.lastMoveColor = { 112, 178, 134, 95 };
        t.legalDestDotColor = { 64, 198, 118, 235 };
        t.captureRingColor = { 242, 108, 64, 240 };
        t.mandatoryCaptureRing = { 248, 188, 62, 225 };
        t.hintColor = { 98, 212, 224, 225 };
        t.hoverOutlineColor = { 248, 234, 214, 135 };

        t.windowBg = { 30, 22, 18, 255 };
        t.panelBg = { 42, 30, 24, 255 };
        t.cardBg = { 54, 39, 31, 255 };
        t.cardBorder = { 92, 68, 54, 255 };
        t.textPrimary = { 245, 236, 226, 255 };
        t.textMuted = { 188, 166, 148, 255 };
        t.accent = { 214, 152, 82, 255 };
        t.buttonBg = { 74, 54, 43, 255 };
        t.buttonHover = { 96, 71, 56, 255 };
        t.buttonPressed = { 58, 42, 34, 255 };
        t.buttonDisabledBg = { 46, 33, 27, 255 };
        t.dangerColor = { 226, 92, 76, 255 };
        t.frameColor = { 62, 42, 32, 255 };
        t.coordColor = { 232, 214, 196, 255 };
        return t;
    }

    static Theme minimalWood() {
        Theme t = classicWood();
        t.name = "Minimal Wood";
        t.boardImagePath = "assets/images/Checkers brown and beige-04.jpg";
        t.gridInsetLeft = 0.0f;
        t.gridInsetTop  = 0.0f;
        t.gridSpan      = 1.0f;
        t.drawExternalCoords = true;
        t.accent = { 196, 142, 92, 255 };
        t.frameColor = { 68, 46, 34, 255 };
        return t;
    }

    static Theme terracotta() {
        Theme t = classicWood();
        t.name = "Terracotta";
        t.firstPlayerName = "Beige";
        t.secondPlayerName = "Clay";
        t.secondPiecePath = "assets/images/Checkers brown and beige-05.png";
        // Stronger warm cream rim keeps mid-tone Clay separated from brown squares
        t.secondPieceRimColor = { 248, 228, 210, 165 };
        t.secondCrownColor = { 255, 224, 118, 255 };
        t.secondCrownOutline = { 78, 36, 20, 255 };

        t.windowBg = { 32, 21, 19, 255 };
        t.panelBg = { 44, 29, 26, 255 };
        t.cardBg = { 58, 38, 34, 255 };
        t.cardBorder = { 104, 70, 62, 255 };
        t.textMuted = { 196, 164, 152, 255 };
        t.accent = { 214, 112, 86, 255 };
        t.buttonBg = { 78, 52, 46, 255 };
        t.buttonHover = { 102, 68, 60, 255 };
        t.buttonPressed = { 62, 41, 36, 255 };
        t.buttonDisabledBg = { 48, 32, 29, 255 };
        return t;
    }

    static Theme copperNoir() {
        Theme t = minimalBW();
        t.name = "Copper Noir";
        t.firstPlayerName = "Beige";
        t.secondPlayerName = "Clay";
        t.firstPiecePath = "assets/images/Checkers brown and beige-01.png";
        t.secondPiecePath = "assets/images/Checkers brown and beige-05.png";
        t.boardTint = { 242, 226, 204, 255 };     // Soft parchment light squares vs dark charcoal
        t.firstCrownColor = { 188, 128, 22, 255 };
        t.firstCrownOutline = { 76, 44, 8, 255 };
        t.secondCrownColor = { 255, 220, 102, 255 };
        t.secondCrownOutline = { 68, 34, 18, 255 };
        t.drawSecondPieceRim = true;
        t.secondPieceRimColor = { 242, 214, 194, 125 };

        t.windowBg = { 24, 21, 20, 255 };
        t.panelBg = { 34, 29, 28, 255 };
        t.cardBg = { 45, 38, 36, 255 };
        t.cardBorder = { 82, 68, 63, 255 };
        t.textPrimary = { 244, 236, 229, 255 };
        t.textMuted = { 182, 165, 156, 255 };
        t.accent = { 196, 122, 98, 255 };
        t.buttonBg = { 62, 52, 48, 255 };
        t.buttonHover = { 82, 69, 64, 255 };
        t.buttonPressed = { 48, 40, 37, 255 };
        t.buttonDisabledBg = { 38, 32, 30, 255 };
        t.frameColor = { 48, 39, 36, 255 };
        t.coordColor = { 226, 210, 196, 255 };
        return t;
    }

    // --- Tinted themes reusing the existing neutral B&W assets ---

    static Theme midnightSlate() {
        Theme t = minimalBW();
        t.name = "Midnight Slate";
        t.firstPlayerName = "White";
        t.secondPlayerName = "Black";
        t.boardTint = { 192, 208, 232, 255 };     // Cool slate-blue light squares
        t.firstPieceTint = { 226, 236, 250, 255 };
        t.secondPieceTint = { 218, 226, 240, 255 };
        t.firstCrownColor = { 198, 156, 48, 255 };
        t.secondCrownColor = { 128, 206, 255, 255 };
        t.secondCrownOutline = { 18, 46, 78, 255 };
        t.secondPieceRimColor = { 148, 186, 232, 125 };

        t.selectedSquareColor = { 98, 178, 250, 155 };
        t.lastMoveColor = { 120, 150, 245, 90 };
        t.legalDestDotColor = { 72, 212, 186, 235 };

        t.windowBg = { 15, 20, 30, 255 };
        t.panelBg = { 21, 28, 41, 255 };
        t.cardBg = { 29, 38, 55, 255 };
        t.cardBorder = { 54, 70, 98, 255 };
        t.textPrimary = { 232, 240, 252, 255 };
        t.textMuted = { 142, 162, 192, 255 };
        t.accent = { 82, 174, 255, 255 };
        t.buttonBg = { 39, 51, 74, 255 };
        t.buttonHover = { 52, 68, 98, 255 };
        t.buttonPressed = { 31, 41, 60, 255 };
        t.buttonDisabledBg = { 26, 34, 49, 255 };
        t.frameColor = { 28, 38, 56, 255 };
        t.coordColor = { 188, 206, 232, 255 };
        return t;
    }

    static Theme emeraldSage() {
        Theme t = minimalBW();
        t.name = "Emerald Sage";
        t.firstPlayerName = "White";
        t.secondPlayerName = "Black";
        t.boardTint = { 208, 230, 206, 255 };     // Soft tournament sage light squares
        t.firstPieceTint = { 248, 244, 230, 255 };
        t.secondPieceTint = { 226, 234, 228, 255 };
        t.secondPieceRimColor = { 164, 214, 178, 125 };

        t.selectedSquareColor = { 242, 212, 74, 160 };
        t.lastMoveColor = { 102, 198, 146, 90 };
        t.legalDestDotColor = { 82, 224, 134, 235 };

        t.windowBg = { 16, 24, 20, 255 };
        t.panelBg = { 22, 34, 28, 255 };
        t.cardBg = { 30, 46, 38, 255 };
        t.cardBorder = { 56, 84, 68, 255 };
        t.textPrimary = { 234, 245, 238, 255 };
        t.textMuted = { 148, 178, 160, 255 };
        t.accent = { 76, 196, 126, 255 };
        t.buttonBg = { 41, 62, 51, 255 };
        t.buttonHover = { 55, 82, 68, 255 };
        t.buttonPressed = { 33, 49, 41, 255 };
        t.buttonDisabledBg = { 27, 40, 33, 255 };
        t.frameColor = { 32, 48, 39, 255 };
        t.coordColor = { 196, 222, 204, 255 };
        return t;
    }
    // --- Pixel-art themes (142x142 boards + 64x16 4-frame sprite sheets) ---

    static Theme pixelWood() {
        Theme t = classicWood();
        t.name = "Pixel Wood";
        t.firstPlayerName = "Cream";
        t.secondPlayerName = "Brown";
        t.boardImagePath = "assets/images/board_plain_05.png";
        t.firstPiecePath = "assets/images/checkers_topDown Wood_v.png";
        t.secondPiecePath = "";    // All 4 frames live in firstPiecePath
        t.firstCrownPath = "";
        t.secondCrownPath = "";

        // 142x142 board: 7px frame/inner border + 128px (8x16px) grid + 7px border
        t.gridInsetLeft = 7.0f / 142.0f;
        t.gridInsetTop  = 7.0f / 142.0f;
        t.gridSpan      = 128.0f / 142.0f;
        t.drawExternalCoords = false;
        t.drawSecondPieceRim = false;
        t.isPixelArt = true;
        t.useSpriteSheet = true;

        t.boardTint = WHITE;
        t.firstPieceTint = WHITE;
        t.secondPieceTint = WHITE;
        t.selectedSquareColor = { 242, 202, 72, 150 };
        t.lastMoveColor = { 102, 178, 128, 90 };
        t.legalDestDotColor = { 64, 210, 122, 235 };

        t.windowBg = { 34, 24, 23, 255 };
        t.panelBg = { 46, 32, 30, 255 };
        t.cardBg = { 60, 42, 39, 255 };
        t.cardBorder = { 120, 79, 72, 255 };
        t.textPrimary = { 234, 240, 216, 255 };
        t.textMuted = { 196, 176, 152, 255 };
        t.accent = { 226, 213, 161, 255 };
        t.buttonBg = { 80, 55, 51, 255 };
        t.buttonHover = { 104, 71, 65, 255 };
        t.buttonPressed = { 62, 43, 40, 255 };
        t.buttonDisabledBg = { 48, 34, 32, 255 };
        return t;
    }

    static Theme pixelClassic() {
        Theme t = pixelWood();
        t.name = "Pixel Classic";
        t.firstPlayerName = "Silver";
        t.secondPlayerName = "Slate";
        t.boardImagePath = "assets/images/board_plain_01.png";
        t.firstPiecePath = "assets/images/checkers_topDown.png";

        t.selectedSquareColor = { 245, 210, 62, 155 };
        t.lastMoveColor = { 102, 166, 242, 85 };

        t.windowBg = { 24, 27, 34, 255 };
        t.panelBg = { 33, 37, 46, 255 };
        t.cardBg = { 43, 48, 59, 255 };
        t.cardBorder = { 89, 96, 112, 255 };
        t.textPrimary = { 234, 240, 216, 255 };
        t.textMuted = { 150, 162, 179, 255 };
        t.accent = { 150, 162, 179, 255 };
        t.buttonBg = { 56, 62, 76, 255 };
        t.buttonHover = { 74, 82, 99, 255 };
        t.buttonPressed = { 44, 49, 60, 255 };
        t.buttonDisabledBg = { 36, 40, 49, 255 };
        return t;
    }

    static Theme pixelNavy() {
        Theme t = pixelClassic();
        t.name = "Pixel Navy";
        t.boardImagePath = "assets/images/board_plain_04.png"; // Deeper navy squares (69,77,95)

        t.windowBg = { 20, 23, 31, 255 };
        t.panelBg = { 28, 32, 43, 255 };
        t.cardBg = { 37, 42, 56, 255 };
        t.cardBorder = { 69, 77, 95, 255 };
        t.textPrimary = { 230, 234, 215, 255 };
        t.accent = { 108, 178, 224, 255 };
        t.buttonBg = { 49, 56, 73, 255 };
        t.buttonHover = { 65, 74, 96, 255 };
        t.buttonPressed = { 38, 44, 58, 255 };
        t.buttonDisabledBg = { 31, 35, 46, 255 };
        return t;
    }

    static Theme pixelSage() {
        Theme t = pixelClassic();
        t.name = "Pixel Sage";
        t.boardImagePath = "assets/images/board_plain_02.png"; // Light pastel sage & cream

        t.windowBg = { 30, 34, 30, 255 };
        t.panelBg = { 40, 45, 40, 255 };
        t.cardBg = { 51, 57, 50, 255 };
        t.cardBorder = { 108, 114, 102, 255 };
        t.textPrimary = { 234, 240, 216, 255 };
        t.textMuted = { 192, 196, 179, 255 };
        t.accent = { 156, 192, 132, 255 };
        t.buttonBg = { 64, 71, 62, 255 };
        t.buttonHover = { 82, 91, 79, 255 };
        t.buttonPressed = { 52, 58, 50, 255 };
        t.buttonDisabledBg = { 42, 47, 41, 255 };
        return t;
    }

    static Theme pixelSteel() {
        Theme t = pixelClassic();
        t.name = "Pixel Steel";
        t.boardImagePath = "assets/images/board_plain_03.png"; // Monochrome slate & steel blue

        t.windowBg = { 23, 27, 35, 255 };
        t.panelBg = { 32, 38, 48, 255 };
        t.cardBg = { 43, 50, 62, 255 };
        t.cardBorder = { 89, 96, 112, 255 };
        t.textPrimary = { 222, 230, 240, 255 };
        t.textMuted = { 150, 162, 179, 255 };
        t.accent = { 132, 172, 212, 255 };
        t.buttonBg = { 56, 65, 81, 255 };
        t.buttonHover = { 73, 84, 104, 255 };
        t.buttonPressed = { 44, 51, 64, 255 };
        t.buttonDisabledBg = { 36, 41, 52, 255 };
        return t;
    }
};