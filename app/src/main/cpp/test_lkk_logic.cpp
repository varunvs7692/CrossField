// Standalone regression tests for LauKataKatiGameLogic.
// No test framework dependency — plain asserts with pass/fail reporting.
//
// Uses the "#define private public" trick to poke GameLogic's board_ /
// currentPlayer_ directly so we can construct specific scenarios (chain
// jumps, stalemate) without hand-deriving a full 20-move game sequence.
// This is test-only — production code / API is untouched.
//
// Build:  g++ -std=c++17 -DUNIT_TEST test_lkk_logic.cpp LauKataKatiGameLogic.cpp -o test_lkk
// Run:    ./test_lkk

#define private public
#include "LauKataKatiGameLogic.h"
#undef private

#include <cstdio>
#include <cstdlib>

using namespace lkk;

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, label)                                                   \
    do {                                                                     \
        if (cond) {                                                          \
            ++g_pass;                                                        \
        } else {                                                             \
            ++g_fail;                                                        \
            std::printf("  FAIL (line %d): %s\n", __LINE__, label);          \
        }                                                                    \
    } while (0)

static void ClearBoard(GameLogic& g) {
    for (int i = 0; i < GameLogic::kNodeCount; ++i) g.board_[i] = Player::None;
}

// ---------------------------------------------------------------------------

static void Test_ResetProducesStandardPosition() {
    std::printf("[Test] Reset() standard position\n");
    GameLogic g;
    for (int i = 0; i <= 8; ++i)  CHECK(g.GetNodeOwner(i) == Player::One, "nodes 0-8 should be Player::One");
    CHECK(g.GetNodeOwner(9) == Player::None, "node 9 should start empty");
    for (int i = 10; i <= 18; ++i) CHECK(g.GetNodeOwner(i) == Player::Two, "nodes 10-18 should be Player::Two");
    CHECK(g.GetCurrentPlayer() == Player::One, "Player One moves first");
    CHECK(g.GetState() == GameState::PIECE_SELECTION, "initial state is PIECE_SELECTION");
}

static void Test_ValidStepAndTurnSwitch() {
    std::printf("[Test] valid step move switches turn\n");
    GameLogic g;
    // Node 7's only empty neighbor at reset is node 9.
    auto targets = g.GetValidStepTargets(7);
    CHECK(targets.size() == 1 && targets[0] == 9, "node 7 should have exactly one valid step target: node 9");

    bool ok = g.ApplyMove(7, 9);
    CHECK(ok, "step 7->9 should succeed");
    CHECK(g.GetNodeOwner(9) == Player::One, "node 9 should now hold Player::One");
    CHECK(g.GetNodeOwner(7) == Player::None, "node 7 should now be empty");
    CHECK(g.GetCurrentPlayer() == Player::Two, "turn should pass to Player::Two after a plain step");
}

static void Test_IllegalMoveRejected() {
    std::printf("[Test] illegal move is rejected and state unchanged\n");
    GameLogic g;
    Player beforePlayer = g.GetCurrentPlayer();
    bool ok = g.ApplyMove(0, 2); // 0 and 2 aren't adjacent, and 2 isn't empty anyway
    CHECK(!ok, "moving 0->2 should be rejected (not adjacent, target occupied)");
    CHECK(g.GetNodeOwner(0) == Player::One, "node 0 should be untouched");
    CHECK(g.GetNodeOwner(2) == Player::One, "node 2 should be untouched");
    CHECK(g.GetCurrentPlayer() == beforePlayer, "current player must not change on a rejected move");
}

static void Test_SingleJumpCapture() {
    std::printf("[Test] single jump captures the jumped piece\n");
    GameLogic g;
    ClearBoard(g);
    g.currentPlayer_ = Player::Two;
    g.board_[11] = Player::Two;  // mover
    g.board_[9]  = Player::One;  // to be captured
    g.board_[7]  = Player::None; // landing node (empty)

    auto jumps = g.GetValidJumps(11);
    CHECK(jumps.size() == 1, "node 11 should have exactly one valid jump");
    if (!jumps.empty()) {
        CHECK(jumps[0].to == 7, "jump from 11 should land on 7");
        CHECK(jumps[0].captured == 9, "jump from 11 over 9 should capture node 9");
    }

    bool ok = g.ApplyMove(11, 7);
    CHECK(ok, "jump 11->7 (over 9) should succeed");
    CHECK(g.GetNodeOwner(7) == Player::Two, "node 7 should now hold the jumping piece");
    CHECK(g.GetNodeOwner(9) == Player::None, "captured node 9 should now be empty");
    CHECK(g.GetNodeOwner(11) == Player::None, "origin node 11 should now be empty");
    CHECK(g.GetCurrentPlayer() == Player::One, "turn should pass after a non-chaining jump");
}

static void Test_ChainJumpDoesNotPassTurnUntilExhausted() {
    std::printf("[Test] multi-jump chain keeps the turn until no jumps remain\n");
    GameLogic g;
    ClearBoard(g);
    g.currentPlayer_ = Player::One;
    // Vertical spine: 1, 4, 7, 9, 11, 14, 17
    g.board_[1]  = Player::One;  // mover
    g.board_[4]  = Player::Two;  // 1st capture
    g.board_[7]  = Player::None; // 1st landing
    g.board_[9]  = Player::Two;  // 2nd capture
    g.board_[11] = Player::None; // 2nd landing
    // node 14 left empty on purpose -> no 3rd jump available from 11

    bool ok1 = g.ApplyMove(1, 7);
    CHECK(ok1, "first jump 1->7 (over 4) should succeed");
    CHECK(g.GetNodeOwner(4) == Player::None, "node 4 should be captured");
    CHECK(g.IsMidJumpChain(), "engine should report mid jump-chain after a chaining capture");
    CHECK(g.GetCurrentPlayer() == Player::One, "turn must NOT pass while a chain is available");
    CHECK(g.GetSelectedPiece() == 7, "the jumping piece should remain selected at its new position (7)");

    // Attempting to move a different piece mid-chain must fail.
    g.board_[3] = Player::One; // an unrelated piece
    bool wrongPieceMove = g.ApplyMove(3, 6);
    CHECK(!wrongPieceMove, "mid-chain, only the jumping piece (7) may move");

    bool ok2 = g.ApplyMove(7, 11);
    CHECK(ok2, "second jump 7->11 (over 9) should succeed");
    CHECK(g.GetNodeOwner(9) == Player::None, "node 9 should be captured");
    CHECK(!g.IsMidJumpChain(), "chain should end once no further jump is available");
    CHECK(g.GetCurrentPlayer() == Player::Two, "turn should finally pass once the chain is exhausted");
}

static void Test_EndTurnStopsChainVoluntarily() {
    std::printf("[Test] EndTurn() stops a chain early\n");
    GameLogic g;
    ClearBoard(g);
    g.currentPlayer_ = Player::One;
    g.board_[1] = Player::One;
    g.board_[4] = Player::Two;
    g.board_[7] = Player::None;
    g.board_[9] = Player::Two;
    g.board_[11] = Player::None;

    g.ApplyMove(1, 7); // first jump, chain now available
    CHECK(g.IsMidJumpChain(), "should be mid-chain before EndTurn");
    g.EndTurn();
    CHECK(!g.IsMidJumpChain(), "EndTurn should clear mid-chain state");
    CHECK(g.GetCurrentPlayer() == Player::Two, "EndTurn should pass the turn");
    CHECK(g.GetNodeOwner(9) == Player::Two, "the un-taken second capture must NOT happen — node 9 stays Two's piece");
}

static void Test_EliminationWin() {
    std::printf("[Test] elimination win detection\n");
    GameLogic g;
    ClearBoard(g);
    g.board_[0] = Player::One; // One has a piece
    // Player::Two has zero pieces on the board.
    g.currentPlayer_ = Player::Two; // simulate "it's about to become Two's turn"
    g.EvaluateWinCondition();

    CHECK(g.GetState() == GameState::GAME_OVER, "state should be GAME_OVER on elimination");
    CHECK(g.GetWinReason() == WinReason::Elimination, "win reason should be Elimination");
    CHECK(g.GetWinner() == Player::One, "Player::One should be declared winner");
}

static void Test_StalemateWin() {
    std::printf("[Test] stalemate win detection\n");
    GameLogic g;
    ClearBoard(g);
    // Player::One has a single piece at node 0, fully boxed in:
    //   step targets (1, 3) both occupied by Two.
    //   jump 0->1->2 blocked because node 2 is occupied (not empty).
    //   jump 0->3->6 blocked because node 6 is occupied (not empty).
    g.board_[0] = Player::One;
    g.board_[1] = Player::Two;
    g.board_[2] = Player::Two;
    g.board_[3] = Player::Two;
    g.board_[6] = Player::Two;

    CHECK(g.GetValidStepTargets(0).empty(), "node 0 should have no step targets");
    CHECK(g.GetValidJumps(0).empty(), "node 0 should have no valid jumps");
    CHECK(!g.HasAnyLegalMove(Player::One), "Player::One should have no legal move at all");

    g.currentPlayer_ = Player::One; // simulate "it's now One's turn, and they're stuck"
    g.EvaluateWinCondition();

    CHECK(g.GetState() == GameState::GAME_OVER, "state should be GAME_OVER on stalemate");
    CHECK(g.GetWinReason() == WinReason::Stalemate, "win reason should be Stalemate");
    CHECK(g.GetWinner() == Player::Two, "Player::Two should win since Player::One is stuck");
}

static void Test_NoMovesAllowedAfterGameOver() {
    std::printf("[Test] ApplyMove is rejected once the game is over\n");
    GameLogic g;
    ClearBoard(g);
    g.board_[0] = Player::One;
    g.board_[1] = Player::None; // Two has 0 pieces left
    g.currentPlayer_ = Player::Two;
    g.EvaluateWinCondition(); // Player::One wins by elimination
    CHECK(g.GetState() == GameState::GAME_OVER, "state should be GAME_OVER");

    bool ok = g.ApplyMove(0, 3);
    CHECK(!ok, "no move should be accepted once GameState::GAME_OVER is reached");
}

static void Test_UndoMoveRestoresState() {
    std::printf("[Test] Undo() restores previous board state\n");
    GameLogic g;
    CHECK(!g.CanUndo(), "new game cannot undo");
    bool undoFail = g.Undo();
    CHECK(!undoFail, "undo on new game should return false");

    // Player 1 steps 7 -> 9
    bool ok = g.ApplyMove(7, 9);
    CHECK(ok, "step 7->9 succeeds");
    CHECK(g.CanUndo(), "can undo after move");
    CHECK(g.GetNodeOwner(9) == Player::One, "node 9 occupied");
    CHECK(g.GetNodeOwner(7) == Player::None, "node 7 empty");
    CHECK(g.GetCurrentPlayer() == Player::Two, "turn switched to Player Two");

    bool undoOk = g.Undo();
    CHECK(undoOk, "undo should succeed");
    CHECK(g.GetNodeOwner(7) == Player::One, "node 7 restored to Player One");
    CHECK(g.GetNodeOwner(9) == Player::None, "node 9 restored to None");
    CHECK(g.GetCurrentPlayer() == Player::One, "turn restored to Player One");
}

int main() {
    Test_ResetProducesStandardPosition();
    Test_ValidStepAndTurnSwitch();
    Test_IllegalMoveRejected();
    Test_SingleJumpCapture();
    Test_ChainJumpDoesNotPassTurnUntilExhausted();
    Test_EndTurnStopsChainVoluntarily();
    Test_EliminationWin();
    Test_StalemateWin();
    Test_NoMovesAllowedAfterGameOver();
    Test_UndoMoveRestoresState();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
