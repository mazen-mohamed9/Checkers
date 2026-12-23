#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>

#include "Types.hpp"
#include "Piece.hpp"
#include "Move.hpp"
#include "Board.hpp"
#include "MoveGenerator.hpp"

// ============================================================================
// Minimal Zero-Dependency Test Framework (No __FILE__ in failure output)
// ============================================================================

static int g_totalTests = 0;
static int g_failedTests = 0;
static int g_currentAssertionsFailed = 0;

#define EXPECT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "  [FAIL] " << __LINE__ \
                      << " - Expected true: " << #cond << "\n"; \
            ++g_currentAssertionsFailed; \
        } \
    } while (0)

#define EXPECT_FALSE(cond) \
    do { \
        if ((cond)) { \
            std::cerr << "  [FAIL] " << __LINE__ \
                      << " - Expected false: " << #cond << "\n"; \
            ++g_currentAssertionsFailed; \
        } \
    } while (0)

#define EXPECT_EQ(actual, expected) \
    do { \
        auto _a = (actual); \
        auto _e = (expected); \
        if (!(_a == _e)) { \
            std::cerr << "  [FAIL] " << __LINE__ \
                      << " - Expected (" << #actual << ") == (" << #expected << ")\n"; \
            ++g_currentAssertionsFailed; \
        } \
    } while (0)

#define EXPECT_NE(actual, expected) \
    do { \
        auto _a = (actual); \
        auto _e = (expected); \
        if (_a == _e) { \
            std::cerr << "  [FAIL] " << __LINE__ \
                      << " - Expected (" << #actual << ") != (" << #expected << ")\n"; \
            ++g_currentAssertionsFailed; \
        } \
    } while (0)

#define RUN_TEST(fn) \
    do { \
        ++g_totalTests; \
        g_currentAssertionsFailed = 0; \
        fn(); \
        if (g_currentAssertionsFailed == 0) { \
            std::cout << "[PASS] " << #fn << "\n"; \
        } else { \
            ++g_failedTests; \
            std::cout << "[FAIL] " << #fn << " (" << g_currentAssertionsFailed \
                      << " assertion(s) failed)\n"; \
        } \
    } while (0)

// ============================================================================
// Helpers
// ============================================================================

static Board makeEmptyBoard() {
    Board b;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            b.setPiece(Position{r, c}, Piece(PieceType::Empty));
        }
    }
    b.recountPieces();
    return b;
}

static bool boardsEqual(const Board& a, const Board& b) {
    if (a.getPieceCount(PlayerColor::Red) != b.getPieceCount(PlayerColor::Red)) return false;
    if (a.getPieceCount(PlayerColor::Black) != b.getPieceCount(PlayerColor::Black)) return false;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (a.getPiece(Position{r, c}).getType() != b.getPiece(Position{r, c}).getType()) {
                return false;
            }
        }
    }
    return true;
}

static bool countsMatchActualGrid(const Board& b) {
    int actualRed = 0;
    int actualBlack = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            PlayerColor col = b.getPiece(Position{r, c}).getColor();
            if (col == PlayerColor::Red) ++actualRed;
            else if (col == PlayerColor::Black) ++actualBlack;
        }
    }
    return b.getPieceCount(PlayerColor::Red) == actualRed &&
           b.getPieceCount(PlayerColor::Black) == actualBlack;
}

static bool containsMove(const sLinkedList<Move>& moves, Position start, Position end,
                         int expectedJumps = -1, int expectedPromotion = -1) {
    for (int i = 0; i < moves.size(); ++i) {
        const Move& m = moves.at(i);
        if (m.getStart() == start && m.getEnd() == end) {
            bool jumpsOk = (expectedJumps < 0) || (m.getJumpCount() == expectedJumps);
            bool promoOk = (expectedPromotion < 0) ||
                           (m.getCausedPromotion() == (expectedPromotion == 1));
            if (jumpsOk && promoOk) {
                return true;
            }
        }
    }
    return false;
}

static bool containsNotation(const sLinkedList<Move>& moves, const std::string& notation) {
    for (int i = 0; i < moves.size(); ++i) {
        if (moves.at(i).toNotation() == notation) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// 1. Move & sLinkedList Deep-Copy / Memory Safety Torture Tests
// ============================================================================

void testMoveDeepCopyIsolation() {
    Move original;
    original.setPlayer(PlayerColor::Red);
    original.addStep(Position{5, 0});
    original.addStep(Position{3, 2});
    original.addCapture(Position{4, 1}, PieceType::Black);

    {
        // Copy construction
        Move copyConstructed(original);
        copyConstructed.addStep(Position{1, 4});
        copyConstructed.addCapture(Position{2, 3}, PieceType::BlackKing);
        copyConstructed.setCausedPromotion(true);

        // Copy assignment
        Move copyAssigned;
        copyAssigned.addStep(Position{7, 7});
        copyAssigned = original;
        copyAssigned.addStep(Position{1, 0});
        copyAssigned.addCapture(Position{2, 1}, PieceType::Black);

        EXPECT_EQ(copyConstructed.getPath().size(), 3);
        EXPECT_EQ(copyConstructed.getJumpCount(), 2);
        EXPECT_EQ(copyAssigned.getPath().size(), 3);
        EXPECT_EQ(copyAssigned.getJumpCount(), 2);
    } // copyConstructed & copyAssigned destroyed here (catches shallow copy / double-free)

    // Original must remain completely intact and valid after copies are destroyed
    EXPECT_EQ(original.getStart(), (Position{5, 0}));
    EXPECT_EQ(original.getEnd(), (Position{3, 2}));
    EXPECT_EQ(original.getPath().size(), 2);
    EXPECT_EQ(original.getJumpCount(), 1);
    EXPECT_FALSE(original.getCausedPromotion());
    EXPECT_EQ(original.toNotation(), std::string("a3xc5"));
}

void testMoveSelfAssignment() {
    Move m;
    m.setPlayer(PlayerColor::Black);
    m.addStep(Position{2, 1});
    m.addStep(Position{4, 3});
    m.addCapture(Position{3, 2}, PieceType::Red);

    Move& alias = m;
    m = alias; // Classic Rule-of-Three crash if operator= deletes before self-check

    EXPECT_EQ(m.getStart(), (Position{2, 1}));
    EXPECT_EQ(m.getEnd(), (Position{4, 3}));
    EXPECT_EQ(m.getPath().size(), 2);
    EXPECT_EQ(m.getJumpCount(), 1);
    EXPECT_EQ(m.toNotation(), std::string("b6xd4"));
}

void testMoveNotationCornersAndEdgeFormats() {
    // All four corners: (0,0)=a8, (0,7)=h8, (7,0)=a1, (7,7)=h1
    Move topEdge(Position{0, 0}, Position{0, 7}, PlayerColor::Red);
    EXPECT_EQ(topEdge.toNotation(), std::string("a8-h8"));

    Move bottomEdge(Position{7, 0}, Position{7, 7}, PlayerColor::Black);
    EXPECT_EQ(bottomEdge.toNotation(), std::string("a1-h1"));

    // Single-step move (no separator)
    Move singleStep;
    singleStep.addStep(Position{4, 3});
    EXPECT_EQ(singleStep.getStart(), (Position{4, 3}));
    EXPECT_EQ(singleStep.getEnd(), (Position{4, 3}));
    EXPECT_EQ(singleStep.toNotation(), std::string("d4"));

    // Simple move upgraded into a capture via addCapture()
    Move upgraded(Position{5, 2}, Position{3, 4}, PlayerColor::Red);
    EXPECT_EQ(upgraded.toNotation(), std::string("c3-e5"));
    upgraded.addCapture(Position{4, 3}, PieceType::Black);
    EXPECT_TRUE(upgraded.getIsCapture());
    EXPECT_EQ(upgraded.toNotation(), std::string("c3xe5"));
}

// ============================================================================
// 2. Board Edge Cases & Bug Hunters
// ============================================================================

void testBoardIsDarkSquareNegativeAndOutOfBounds() {
    Board b;
    // Out-of-bounds coordinates should never be treated as valid dark squares,
    // and negative odd sums should behave consistently (in C++, (-1)%2 == -1).
    EXPECT_FALSE(b.isDarkSquare(-1, 0));
    EXPECT_FALSE(b.isDarkSquare(0, -1));
    EXPECT_FALSE(b.isDarkSquare(8, 1));
    EXPECT_FALSE(b.isDarkSquare(1, 8));
}

void testBoardApplyRevertPromotionFlagMismatch() {
    // Edge case: Move lands on Red's promotion row (row 0), but caller forgot
    // to call setCausedPromotion(true). applyMove() auto-promotes via
    // isPromotionRow(), so revertMove() must still restore the original board!
    Board b = makeEmptyBoard();
    b.setPiece(Position{1, 2}, Piece(PieceType::Red));
    b.recountPieces();
    Board original = b;

    Move m(Position{1, 2}, Position{0, 3}, PlayerColor::Red);
    // Intentionally NOT setting m.setCausedPromotion(true)
    b.applyMove(m);
    EXPECT_EQ(b.getPiece(Position{0, 3}).getType(), PieceType::RedKing);

    b.revertMove(m);
    EXPECT_TRUE(boardsEqual(b, original));
    EXPECT_EQ(b.getPiece(Position{1, 2}).getType(), PieceType::Red);
}

void testBoardApplyRevertKingLandingOnPromotionRow() {
    // An existing King moving onto its own promotion row must stay a King
    // after applyMove AND after revertMove.
    Board b = makeEmptyBoard();
    b.setPiece(Position{1, 2}, Piece(PieceType::RedKing));
    b.recountPieces();
    Board original = b;

    Move m(Position{1, 2}, Position{0, 3}, PlayerColor::Red);
    b.applyMove(m);
    EXPECT_EQ(b.getPiece(Position{0, 3}).getType(), PieceType::RedKing);

    b.revertMove(m);
    EXPECT_TRUE(boardsEqual(b, original));
    EXPECT_EQ(b.getPiece(Position{1, 2}).getType(), PieceType::RedKing);
}

void testBoardApplyEmptyStartOrBadDestinationDoesNotCorruptCounts() {
    // Malformed move: start square is Empty, destination square has a Black piece.
    // Piece counts must never drift out of sync with the grid!
    Board b = makeEmptyBoard();
    b.setPiece(Position{4, 3}, Piece(PieceType::Black));
    b.recountPieces();
    Board original = b;

    Move badMove(Position{5, 2}, Position{4, 3}, PlayerColor::Red);
    b.applyMove(badMove);
    EXPECT_TRUE(countsMatchActualGrid(b));
    EXPECT_TRUE(boardsEqual(b, original));
}

void testBoardApplyCaptureOnEmptySquareDoesNotGoNegative() {
    // Malformed move: claims to capture a Black piece on an empty square.
    // blackCount must never become negative or desync from the grid.
    Board b = makeEmptyBoard();
    b.setPiece(Position{5, 2}, Piece(PieceType::Red));
    b.recountPieces();

    Move ghostCapture(Position{5, 2}, Position{3, 4}, PlayerColor::Red);
    ghostCapture.addCapture(Position{4, 3}, PieceType::Black); // (4,3) is actually empty!

    b.applyMove(ghostCapture);
    EXPECT_TRUE(b.getPieceCount(PlayerColor::Black) >= 0);
    EXPECT_TRUE(countsMatchActualGrid(b));
}

void testBoardApplyOutOfBoundsCaptureAndEmptyMoveSafety() {
    Board b = makeEmptyBoard();
    b.setPiece(Position{5, 2}, Piece(PieceType::Red));
    b.recountPieces();
    Board original = b;

    // Empty move should be a complete no-op
    Move emptyMove;
    b.applyMove(emptyMove);
    EXPECT_TRUE(boardsEqual(b, original));
    b.revertMove(emptyMove);
    EXPECT_TRUE(boardsEqual(b, original));

    // Move with out-of-bounds captured coordinates should not crash or corrupt counts
    Move badCap(Position{5, 2}, Position{4, 3}, PlayerColor::Red);
    badCap.addCapture(Position{-1, 0}, PieceType::Black);
    badCap.addCapture(Position{8, 8}, PieceType::BlackKing);
    b.applyMove(badCap);
    EXPECT_TRUE(countsMatchActualGrid(b));
    b.revertMove(badCap);
    EXPECT_TRUE(boardsEqual(b, original));
}

// ============================================================================
// 3. MoveGenerator Edge Cases (Symmetry, Boundaries, Rules)
// ============================================================================

void testMoveGenBlackPromotionSimpleAndCaptureStop() {
    // Simple Black promotion on row 7
    Board b1 = makeEmptyBoard();
    b1.setPiece(Position{6, 3}, Piece(PieceType::Black));
    b1.setPiece(Position{6, 7}, Piece(PieceType::BlackKing));
    b1.recountPieces();

    sLinkedList<Move> moves1 = MoveGenerator::getAllLegalMoves(b1, PlayerColor::Black);
    EXPECT_TRUE(containsMove(moves1, Position{6, 3}, Position{7, 2}, 0, 1));
    EXPECT_TRUE(containsMove(moves1, Position{6, 3}, Position{7, 4}, 0, 1));
    // Existing BlackKing reaching row 7 must NOT flag causedPromotion
    EXPECT_TRUE(containsMove(moves1, Position{6, 7}, Position{7, 6}, 0, 0));

    // Black regular piece captures onto row 7 -> MUST promote and STOP immediately
    // even though another Red piece sits at (6, 5) with (5, 6) empty.
    Board b2 = makeEmptyBoard();
    b2.setPiece(Position{5, 2}, Piece(PieceType::Black));
    b2.setPiece(Position{6, 3}, Piece(PieceType::Red));
    b2.setPiece(Position{6, 5}, Piece(PieceType::Red));
    b2.recountPieces();

    sLinkedList<Move> moves2 = MoveGenerator::getAllLegalMoves(b2, PlayerColor::Black);
    EXPECT_EQ(moves2.size(), 1);
    EXPECT_TRUE(containsMove(moves2, Position{5, 2}, Position{7, 4}, 1, 1));
    EXPECT_FALSE(moves2.at(0).isMultiJump());
}

void testMoveGenKingCrossingPromotionRowContinuesMultiJump() {
    // RedKing at (2, 1) jumps (1, 2) -> lands on row 0 at (0, 3).
    // Because it is ALREADY a king, it MUST keep jumping:
    // (0, 3) -> over (1, 4) -> (2, 5) -> over (3, 4) -> (4, 3), with causedPromotion == false!
    Board b1 = makeEmptyBoard();
    b1.setPiece(Position{2, 1}, Piece(PieceType::RedKing));
    b1.setPiece(Position{1, 2}, Piece(PieceType::Black));
    b1.setPiece(Position{1, 4}, Piece(PieceType::Black));
    b1.setPiece(Position{3, 4}, Piece(PieceType::BlackKing));
    b1.recountPieces();

    sLinkedList<Move> redMoves = MoveGenerator::getAllLegalMoves(b1, PlayerColor::Red);
    EXPECT_EQ(redMoves.size(), 1);
    EXPECT_TRUE(containsMove(redMoves, Position{2, 1}, Position{4, 3}, 3, 0));
    EXPECT_EQ(redMoves.at(0).getCapturedPieces().at(2).type, PieceType::BlackKing);

    // Symmetric test for BlackKing landing on row 7 at (7, 4) and continuing to (5, 6)
    Board b2 = makeEmptyBoard();
    b2.setPiece(Position{5, 2}, Piece(PieceType::BlackKing));
    b2.setPiece(Position{6, 3}, Piece(PieceType::Red));
    b2.setPiece(Position{6, 5}, Piece(PieceType::RedKing));
    b2.recountPieces();

    sLinkedList<Move> blackMoves = MoveGenerator::getAllLegalMoves(b2, PlayerColor::Black);
    EXPECT_EQ(blackMoves.size(), 1);
    EXPECT_TRUE(containsMove(blackMoves, Position{5, 2}, Position{5, 6}, 2, 0));
    EXPECT_EQ(blackMoves.at(0).getCapturedPieces().at(1).type, PieceType::RedKing);
}

void testMoveGenOffBoardLandingBlockedAllFourEdges() {
    // Place enemies along all 4 edges adjacent to Kings: none may be jumped off-board.
    Board b = makeEmptyBoard();
    // Near top edge (row 0)
    b.setPiece(Position{1, 2}, Piece(PieceType::RedKing));
    b.setPiece(Position{0, 1}, Piece(PieceType::Black));
    b.setPiece(Position{0, 3}, Piece(PieceType::Black));
    // Near bottom edge (row 7)
    b.setPiece(Position{6, 5}, Piece(PieceType::RedKing));
    b.setPiece(Position{7, 4}, Piece(PieceType::Black));
    b.setPiece(Position{7, 6}, Piece(PieceType::Black));
    // Near left edge (col 0)
    b.setPiece(Position{4, 1}, Piece(PieceType::RedKing));
    b.setPiece(Position{3, 0}, Piece(PieceType::Black));
    b.setPiece(Position{5, 0}, Piece(PieceType::Black));
    // Near right edge (col 7)
    b.setPiece(Position{3, 6}, Piece(PieceType::RedKing));
    b.setPiece(Position{2, 7}, Piece(PieceType::Black));
    b.setPiece(Position{4, 7}, Piece(PieceType::Black));
    b.recountPieces();

    EXPECT_FALSE(MoveGenerator::hasAnyCapture(b, PlayerColor::Red));
    sLinkedList<Move> moves = MoveGenerator::getAllLegalMoves(b, PlayerColor::Red);
    for (int i = 0; i < moves.size(); ++i) {
        EXPECT_FALSE(moves.at(i).getIsCapture());
        EXPECT_TRUE(moves.at(i).getEnd().isValid());
    }
}

void testMoveGenCannotJumpFriendlyOrBlockedPieces() {
    Board b = makeEmptyBoard();
    // RedKing surrounded by friendly pieces + enemy pieces whose landing squares are occupied
    b.setPiece(Position{4, 3}, Piece(PieceType::RedKing));
    b.setPiece(Position{3, 2}, Piece(PieceType::Red));       // Friendly
    b.setPiece(Position{5, 2}, Piece(PieceType::RedKing));   // Friendly King
    b.setPiece(Position{3, 4}, Piece(PieceType::Black));     // Enemy...
    b.setPiece(Position{2, 5}, Piece(PieceType::Black));     // ...blocked by Enemy
    b.setPiece(Position{5, 4}, Piece(PieceType::Black));     // Enemy...
    b.setPiece(Position{6, 5}, Piece(PieceType::Red));       // ...blocked by Friendly
    b.recountPieces();

    EXPECT_FALSE(MoveGenerator::hasAnyCapture(b, PlayerColor::Red));
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(b, Position{4, 3}, PlayerColor::Red).size(), 0);
}

void testMoveGenMultipleCapturersSimultaneously() {
    Board b = makeEmptyBoard();
    // Capturer 1: Regular Red at (5, 0) can capture (4, 1) -> (3, 2)
    b.setPiece(Position{5, 0}, Piece(PieceType::Red));
    b.setPiece(Position{4, 1}, Piece(PieceType::Black));
    // Capturer 2: RedKing at (3, 6) can capture (4, 5) -> (5, 4)
    b.setPiece(Position{3, 6}, Piece(PieceType::RedKing));
    b.setPiece(Position{4, 5}, Piece(PieceType::BlackKing));
    // Non-capturer: Regular Red at (6, 7) has simple move only
    b.setPiece(Position{6, 7}, Piece(PieceType::Red));
    b.recountPieces();

    sLinkedList<Move> all = MoveGenerator::getAllLegalMoves(b, PlayerColor::Red);
    EXPECT_EQ(all.size(), 2);
    EXPECT_TRUE(containsMove(all, Position{5, 0}, Position{3, 2}, 1, 0));
    EXPECT_TRUE(containsMove(all, Position{3, 6}, Position{5, 4}, 1, 0));

    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(b, Position{5, 0}, PlayerColor::Red).size(), 1);
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(b, Position{3, 6}, PlayerColor::Red).size(), 1);
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(b, Position{6, 7}, PlayerColor::Red).size(), 0);
}

void testMoveGenInvalidPlayerAndOutOfBoundsQueries() {
    Board startBoard;
    EXPECT_EQ(MoveGenerator::getAllLegalMoves(startBoard, PlayerColor::None).size(), 0);
    EXPECT_FALSE(MoveGenerator::hasAnyCapture(startBoard, PlayerColor::None));

    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(startBoard, Position{-1, -1}, PlayerColor::Red).size(), 0);
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(startBoard, Position{8, 8}, PlayerColor::Red).size(), 0);
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(startBoard, Position{999, -999}, PlayerColor::Black).size(), 0);
    EXPECT_EQ(MoveGenerator::getLegalMovesForPiece(startBoard, Position{5, 0}, PlayerColor::None).size(), 0);
}

// ============================================================================
// 4. Extreme Multi-Jump, Cycles & Recursion Stress Tests
// ============================================================================

void testMoveGenKingClosedLoopReturnsToStartSquare() {
    // RedKing at (4, 1) jumps 4 Black pieces arranged in a diamond and lands
    // RIGHT BACK on its exact starting square (4, 1)!
    // Both clockwise and counter-clockwise 4-jump paths must be found,
    // and Board::applyMove / revertMove must survive start == end!
    Board b = makeEmptyBoard();
    b.setPiece(Position{4, 1}, Piece(PieceType::RedKing));
    b.setPiece(Position{3, 2}, Piece(PieceType::Black));
    b.setPiece(Position{3, 4}, Piece(PieceType::BlackKing));
    b.setPiece(Position{5, 4}, Piece(PieceType::Black));
    b.setPiece(Position{5, 2}, Piece(PieceType::BlackKing));
    b.recountPieces();
    Board snapshot = b;

    sLinkedList<Move> moves = MoveGenerator::getAllLegalMoves(b, PlayerColor::Red);
    EXPECT_EQ(moves.size(), 2);
    EXPECT_TRUE(containsNotation(moves, "b4xd6xf4xd2xb4"));
    EXPECT_TRUE(containsNotation(moves, "b4xd2xf4xd6xb4"));

    for (int i = 0; i < moves.size(); ++i) {
        const Move& m = moves.at(i);
        EXPECT_EQ(m.getStart(), (Position{4, 1}));
        EXPECT_EQ(m.getEnd(), (Position{4, 1}));
        EXPECT_EQ(m.getJumpCount(), 4);
        EXPECT_EQ(m.getPath().size(), 5);
        EXPECT_FALSE(m.getCausedPromotion());

        b.applyMove(m);
        EXPECT_EQ(b.getPiece(Position{4, 1}).getType(), PieceType::RedKing);
        EXPECT_EQ(b.getPieceCount(PlayerColor::Red), 1);
        EXPECT_EQ(b.getPieceCount(PlayerColor::Black), 0);
        EXPECT_TRUE(countsMatchActualGrid(b));

        b.revertMove(m);
        EXPECT_TRUE(boardsEqual(b, snapshot));
        EXPECT_EQ(b.getPiece(Position{3, 4}).getType(), PieceType::BlackKing);
        EXPECT_EQ(b.getPiece(Position{5, 2}).getType(), PieceType::BlackKing);
    }
}

void testMoveGenKingRevisitsStartMidChainAndBranches() {
    // RedKing at (4, 3) surrounded by 6 Black pieces at:
    // (3,2), (3,4), (5,2), (5,4), (1,2), (1,4).
    // Verified legal moves: 6 total!
    //   - 4 five-jump paths that loop around the top, pass BACK through (4,3),
    //     and then branch down to (6,1) or (6,5).
    //   - 2 one-jump paths directly down to (6,1) or (6,5).
    Board b = makeEmptyBoard();
    b.setPiece(Position{4, 3}, Piece(PieceType::RedKing));
    b.setPiece(Position{3, 2}, Piece(PieceType::Black));
    b.setPiece(Position{3, 4}, Piece(PieceType::Black));
    b.setPiece(Position{5, 2}, Piece(PieceType::Black));
    b.setPiece(Position{5, 4}, Piece(PieceType::Black));
    b.setPiece(Position{1, 2}, Piece(PieceType::Black));
    b.setPiece(Position{1, 4}, Piece(PieceType::Black));
    b.recountPieces();
    Board snapshot = b;

    sLinkedList<Move> moves = MoveGenerator::getAllLegalMoves(b, PlayerColor::Red);
    EXPECT_EQ(moves.size(), 6);

    int fiveJumpCount = 0;
    int oneJumpCount = 0;
    for (int i = 0; i < moves.size(); ++i) {
        const Move& m = moves.at(i);
        if (m.getJumpCount() == 5) ++fiveJumpCount;
        else if (m.getJumpCount() == 1) ++oneJumpCount;

        b.applyMove(m);
        EXPECT_TRUE(countsMatchActualGrid(b));
        b.revertMove(m);
        EXPECT_TRUE(boardsEqual(b, snapshot));
    }
    EXPECT_EQ(fiveJumpCount, 4);
    EXPECT_EQ(oneJumpCount, 2);
}

void testMoveGenFullBoardCompletelyLocked() {
    // Fill every single square of the 8x8 board (including light squares)
    Board b = makeEmptyBoard();
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            b.setPiece(Position{r, c}, Piece((r < 4) ? PieceType::BlackKing : PieceType::RedKing));
        }
    }
    b.recountPieces();
    EXPECT_EQ(b.getPieceCount(PlayerColor::Red), 32);
    EXPECT_EQ(b.getPieceCount(PlayerColor::Black), 32);
    EXPECT_EQ(MoveGenerator::getAllLegalMoves(b, PlayerColor::Red).size(), 0);
    EXPECT_EQ(MoveGenerator::getAllLegalMoves(b, PlayerColor::Black).size(), 0);
    EXPECT_FALSE(MoveGenerator::hasAnyCapture(b, PlayerColor::Red));
    EXPECT_FALSE(MoveGenerator::hasAnyCapture(b, PlayerColor::Black));
}

// ============================================================================
// 5. End-to-End Multi-Ply Game & Search-Tree Undo Stress Tests
// ============================================================================

void testStressSixtyPlyGameAndCompleteUndoStack() {
    Board b;
    std::vector<Board> snapshots;
    std::vector<Move> history;

    PlayerColor turn = PlayerColor::Red;
    unsigned int seed = 1337;

    for (int ply = 0; ply < 60; ++ply) {
        sLinkedList<Move> moves = MoveGenerator::getAllLegalMoves(b, turn);
        if (moves.empty()) {
            break;
        }

        // Deterministic pseudo-random move selection biased toward multi-jumps/promotions
        seed = seed * 1103515245u + 12345u;
        int chosenIdx = static_cast<int>((seed >> 16) % static_cast<unsigned int>(moves.size()));
        for (int i = 0; i < moves.size(); ++i) {
            if (moves.at(i).isMultiJump() || moves.at(i).getCausedPromotion()) {
                chosenIdx = i;
                break;
            }
        }

        Move chosen = moves.at(chosenIdx);
        snapshots.push_back(b);
        history.push_back(chosen);

        b.applyMove(chosen);
        EXPECT_TRUE(countsMatchActualGrid(b));

        turn = (turn == PlayerColor::Red) ? PlayerColor::Black : PlayerColor::Red;
    }

    EXPECT_TRUE(history.size() >= 20);

    // Unwind the entire game back to move 0 and verify EVERY intermediate state
    for (int i = static_cast<int>(history.size()) - 1; i >= 0; --i) {
        b.revertMove(history[i]);
        EXPECT_TRUE(countsMatchActualGrid(b));
        EXPECT_TRUE(boardsEqual(b, snapshots[i]));
    }
}

static int perftStress(Board& b, PlayerColor turn, int depth, bool& anyCorruption) {
    if (depth == 0) {
        return 1;
    }
    Board before = b;
    sLinkedList<Move> moves = MoveGenerator::getAllLegalMoves(b, turn);
    int nodes = 0;
    PlayerColor nextTurn = (turn == PlayerColor::Red) ? PlayerColor::Black : PlayerColor::Red;

    for (int i = 0; i < moves.size(); ++i) {
        const Move& m = moves.at(i);
        b.applyMove(m);
        if (!countsMatchActualGrid(b)) {
            anyCorruption = true;
        }
        nodes += perftStress(b, nextTurn, depth - 1, anyCorruption);
        b.revertMove(m);
        if (!boardsEqual(b, before)) {
            anyCorruption = true;
        }
    }
    return nodes;
}

void testStressMiniPerftTreeIntegrity() {
    // Mid-game tactical board with captures, kings, and promotion threats.
    // Exhaustively explores every sequence up to depth 4, testing hundreds of
    // applyMove/revertMove cycles for any state leak or count drift.
    Board b = makeEmptyBoard();
    b.setPiece(Position{5, 0}, Piece(PieceType::Red));
    b.setPiece(Position{5, 2}, Piece(PieceType::Red));
    b.setPiece(Position{4, 3}, Piece(PieceType::Black));
    b.setPiece(Position{2, 3}, Piece(PieceType::Black));
    b.setPiece(Position{1, 6}, Piece(PieceType::Red));
    b.setPiece(Position{2, 5}, Piece(PieceType::BlackKing));
    b.setPiece(Position{6, 5}, Piece(PieceType::Black));
    b.recountPieces();
    Board initial = b;

    bool corrupted = false;
    int leafNodes = perftStress(b, PlayerColor::Red, 4, corrupted);

    EXPECT_TRUE(leafNodes > 0);
    EXPECT_FALSE(corrupted);
    EXPECT_TRUE(boardsEqual(b, initial));
}

// ============================================================================
// Main
// ============================================================================

int main() {
    std::cout << "Running Checkers Engine Edge-Case & Breakage Tests...\n";
    std::cout << "-----------------------------------------------------\n";

    // 1. Move & sLinkedList Memory / Copy Safety
    RUN_TEST(testMoveDeepCopyIsolation);
    RUN_TEST(testMoveSelfAssignment);
    RUN_TEST(testMoveNotationCornersAndEdgeFormats);

    // 2. Board Edge Cases & Bug Hunters
    RUN_TEST(testBoardIsDarkSquareNegativeAndOutOfBounds);
    RUN_TEST(testBoardApplyRevertPromotionFlagMismatch);
    RUN_TEST(testBoardApplyRevertKingLandingOnPromotionRow);
    RUN_TEST(testBoardApplyEmptyStartOrBadDestinationDoesNotCorruptCounts);
    RUN_TEST(testBoardApplyCaptureOnEmptySquareDoesNotGoNegative);
    RUN_TEST(testBoardApplyOutOfBoundsCaptureAndEmptyMoveSafety);

    // 3. MoveGenerator Symmetry & Boundaries
    RUN_TEST(testMoveGenBlackPromotionSimpleAndCaptureStop);
    RUN_TEST(testMoveGenKingCrossingPromotionRowContinuesMultiJump);
    RUN_TEST(testMoveGenOffBoardLandingBlockedAllFourEdges);
    RUN_TEST(testMoveGenCannotJumpFriendlyOrBlockedPieces);
    RUN_TEST(testMoveGenMultipleCapturersSimultaneously);
    RUN_TEST(testMoveGenInvalidPlayerAndOutOfBoundsQueries);

    // 4. Extreme Multi-Jumps, Cycles & Stress
    RUN_TEST(testMoveGenKingClosedLoopReturnsToStartSquare);
    RUN_TEST(testMoveGenKingRevisitsStartMidChainAndBranches);
    RUN_TEST(testMoveGenFullBoardCompletelyLocked);

    // 5. Full Game & Search-Tree Integrity
    RUN_TEST(testStressSixtyPlyGameAndCompleteUndoStack);
    RUN_TEST(testStressMiniPerftTreeIntegrity);

    std::cout << "-----------------------------------------------------\n";
    std::cout << "Passed: " << (g_totalTests - g_failedTests) << " / " << g_totalTests << "\n";

    return (g_failedTests == 0) ? 0 : 1;
}