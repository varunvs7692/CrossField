#pragma once

#include <array>
#include <vector>
#include <cstdint>

namespace lkk {

// ---------------------------------------------------------------------------
// Lau Kata Kati (Indian Draughts / Damru Game) — Core Game Logic Engine
//
// Board: 19 nodes (0-18) forming an hourglass/damru of two triangles sharing
// apex node 9. Player 1 (Top/Black) starts on nodes 0-8, Player 2
// (Bottom/White) starts on nodes 10-18, node 9 starts empty.
//
// This module is intentionally rendering-agnostic (mirrors the split used in
// Tumhara Game: GameLogic is pure C++ state/rules, Renderer/JNI stay separate).
// ---------------------------------------------------------------------------

enum class Player : int8_t {
    None = 0,
    One  = 1, // Top / Black
    Two  = 2  // Bottom / White
};

enum class GameState {
    PIECE_SELECTION,   // waiting for a piece pick
    MOVE_VALIDATION,   // a piece is selected, waiting for a target node
    JUMP_CHAIN_CHECK,  // just completed a jump; more jumps may be available
    GAME_OVER
};

enum class WinReason {
    None,
    Elimination, // opponent has 0 pieces left
    Stalemate    // opponent has no legal step or jump on their turn
};

// A resolved, playable move. `captured` is -1 for a plain step move, or the
// node index of the opponent piece removed by a jump.
struct Move {
    int from;
    int to;
    int captured;
};

class GameLogic {
public:
    static constexpr int kNodeCount = 19;

    GameLogic();
    GameLogic(const GameLogic& other) = default; // Enable copying for simulation

    // Resets to the standard starting position (Player One on 0-8,
    // Player Two on 10-18, node 9 empty, Player One to move).
    void Reset();

    // --- Board / state queries -------------------------------------------
    Player GetNodeOwner(int node) const;
    Player GetCurrentPlayer() const { return currentPlayer_; }
    GameState GetState() const { return state_; }
    WinReason GetWinReason() const { return winReason_; }
    Player GetWinner() const { return winner_; }
    int GetSelectedPiece() const { return selectedNode_; }
    bool IsMidJumpChain() const { return midChain_; }
    int GetPieceCount(Player p) const;

    // --- Move queries (used to highlight valid destinations, à la the
    //     "yellow highlight" step in Tumhara Game) ---------------------------
    std::vector<int> GetValidStepTargets(int fromNode) const;
    std::vector<Move> GetValidJumps(int fromNode) const;
    bool HasAnyLegalMove(Player p) const;

    // Optional variant rule: forced capture. Not enforced by ApplyMove
    // unless you check this yourself before allowing a step — the rules
    // as given only say jumps "can" chain, not that capturing is mandatory.
    bool PlayerHasAnyJumpAvailable(Player p) const;

    // --- Turn actions -------------------------------------------------------
    // Attempts to select `node` for the current player. Fails if the node
    // isn't the current player's piece, or (mid-chain) isn't the piece
    // already jumping.
    bool SelectPiece(int node);
    void ClearSelection();

    // Applies a step or jump from `fromNode` to `toNode` for the current
    // player. Returns false if the move is illegal.
    //
    // On a jump that opens up a further jump from the landing node, the
    // turn does NOT pass: state becomes JUMP_CHAIN_CHECK, the same piece
    // stays selected at `toNode`, and the caller may call ApplyMove again
    // to continue the chain, or call EndTurn() to stop voluntarily.
    bool ApplyMove(int fromNode, int toNode);

    // Voluntarily ends the current turn while mid jump-chain (rules say a
    // player "can" continue chaining, not that they must).
    void EndTurn();

    // Undo functionality
    bool Undo();
    bool CanUndo() const { return !history_.empty(); }

private:
    struct Snapshot {
        std::array<Player, kNodeCount> board;
        Player currentPlayer;
        GameState state;
        WinReason winReason;
        Player winner;
        int selectedNode;
        bool midChain;
    };

    std::array<Player, kNodeCount> board_{};
    Player currentPlayer_ = Player::One;
    GameState state_ = GameState::PIECE_SELECTION;
    WinReason winReason_ = WinReason::None;
    Player winner_ = Player::None;
    int selectedNode_ = -1;
    bool midChain_ = false;
    std::vector<Snapshot> history_;

    void SaveSnapshot();
    void SwitchTurn();
    void EvaluateWinCondition();

    static const std::array<std::vector<int>, kNodeCount>& Adjacency();
    static const std::vector<std::vector<int>>& CollinearLines();
    // Precomputed (from, over, to) topology triplets, both directions,
    // derived once from CollinearLines(). Occupancy is checked at query time.
    static const std::vector<Move>& JumpTriplets();
};

} // namespace lkk
