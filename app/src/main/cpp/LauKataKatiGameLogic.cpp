#include "LauKataKatiGameLogic.h"

namespace lkk {

GameLogic::GameLogic() {
    Reset();
}

void GameLogic::Reset() {
    for (int i = 0; i <= 8; ++i)  board_[i] = Player::One;
    board_[9] = Player::None;
    for (int i = 10; i <= 18; ++i) board_[i] = Player::Two;

    currentPlayer_ = Player::One;
    state_ = GameState::PIECE_SELECTION;
    winReason_ = WinReason::None;
    winner_ = Player::None;
    selectedNode_ = -1;
    midChain_ = false;
    history_.clear();
}

Player GameLogic::GetNodeOwner(int node) const {
    if (node < 0 || node >= kNodeCount) return Player::None;
    return board_[node];
}

int GameLogic::GetPieceCount(Player p) const {
    int count = 0;
    for (int i = 0; i < kNodeCount; ++i) {
        if (board_[i] == p) ++count;
    }
    return count;
}

// --- Static topology data ---------------------------------------------------

const std::array<std::vector<int>, GameLogic::kNodeCount>& GameLogic::Adjacency() {
    static const std::array<std::vector<int>, kNodeCount> kAdj = {{
        /*0*/  {1, 3},
        /*1*/  {0, 2, 4},
        /*2*/  {1, 5},
        /*3*/  {0, 4, 6},
        /*4*/  {1, 3, 5, 7},
        /*5*/  {2, 4, 8},
        /*6*/  {3, 7, 9},
        /*7*/  {4, 6, 8, 9},
        /*8*/  {5, 7, 9},
        /*9*/  {6, 7, 8, 10, 11, 12},
        /*10*/ {9, 11, 13},
        /*11*/ {9, 10, 12, 14},
        /*12*/ {9, 11, 15},
        /*13*/ {10, 14, 16},
        /*14*/ {11, 13, 15, 17},
        /*15*/ {12, 14, 18},
        /*16*/ {13, 17},
        /*17*/ {14, 16, 18},
        /*18*/ {15, 17}
    }};
    return kAdj;
}

const std::vector<std::vector<int>>& GameLogic::CollinearLines() {
    static const std::vector<std::vector<int>> kLines = {
        {1, 4, 7, 9, 11, 14, 17},   // Vertical Spine
        {0, 3, 6, 9, 12, 15, 18},   // Left Diagonal Ray
        {2, 5, 8, 9, 10, 13, 16},   // Right Diagonal Ray
        {0, 1, 2},                  // Horizontal Rung (top base)
        {3, 4, 5},                  // Horizontal Rung (upper mid)
        {6, 7, 8},                  // Horizontal Rung (upper inner)
        {10, 11, 12},               // Horizontal Rung (lower inner)
        {13, 14, 15},               // Horizontal Rung (lower mid)
        {16, 17, 18}                // Horizontal Rung (bottom base)
    };
    return kLines;
}

const std::vector<Move>& GameLogic::JumpTriplets() {
    static const std::vector<Move> kTriplets = [] {
        std::vector<Move> triplets;
        for (const auto& line : CollinearLines()) {
            const int n = static_cast<int>(line.size());
            for (int i = 0; i + 2 < n; ++i) {
                // forward: line[i] jumps over line[i+1] onto line[i+2]
                // Move fields are (from, to, captured) — landing node goes in
                // `to`, the jumped-over node goes in `captured`.
                triplets.push_back({line[i], line[i + 2], line[i + 1]});
                // backward: same triplet, opposite direction
                triplets.push_back({line[i + 2], line[i], line[i + 1]});
            }
        }
        return triplets;
    }();
    return kTriplets;
}

// --- Move queries ------------------------------------------------------------

std::vector<int> GameLogic::GetValidStepTargets(int fromNode) const {
    std::vector<int> targets;
    if (fromNode < 0 || fromNode >= kNodeCount) return targets;
    if (board_[fromNode] == Player::None) return targets;

    for (int neighbor : Adjacency()[fromNode]) {
        if (board_[neighbor] == Player::None) {
            targets.push_back(neighbor);
        }
    }
    return targets;
}

std::vector<Move> GameLogic::GetValidJumps(int fromNode) const {
    std::vector<Move> jumps;
    if (fromNode < 0 || fromNode >= kNodeCount) return jumps;

    Player mover = board_[fromNode];
    if (mover == Player::None) return jumps;
    Player opponent = (mover == Player::One) ? Player::Two : Player::One;

    for (const auto& triplet : JumpTriplets()) {
        if (triplet.from != fromNode) continue;
        if (board_[triplet.captured /* 'over' node */] == opponent &&
            board_[triplet.to] == Player::None) {
            jumps.push_back({fromNode, triplet.to, triplet.captured});
        }
    }
    return jumps;
}

bool GameLogic::HasAnyLegalMove(Player p) const {
    for (int i = 0; i < kNodeCount; ++i) {
        if (board_[i] != p) continue;
        if (!GetValidStepTargets(i).empty()) return true;
        if (!GetValidJumps(i).empty()) return true;
    }
    return false;
}

bool GameLogic::PlayerHasAnyJumpAvailable(Player p) const {
    for (int i = 0; i < kNodeCount; ++i) {
        if (board_[i] == p && !GetValidJumps(i).empty()) return true;
    }
    return false;
}

// --- Turn actions ------------------------------------------------------------

bool GameLogic::SelectPiece(int node) {
    if (node < 0 || node >= kNodeCount) return false;
    if (board_[node] != currentPlayer_) return false;

    // Mid-chain: only the jumping piece may be reselected.
    if (midChain_ && node != selectedNode_) return false;

    const bool hasStep = !midChain_ && !GetValidStepTargets(node).empty();
    const bool hasJump = !GetValidJumps(node).empty();
    if (!hasStep && !hasJump) return false;

    selectedNode_ = node;
    state_ = GameState::MOVE_VALIDATION;
    return true;
}

void GameLogic::ClearSelection() {
    selectedNode_ = -1;
    midChain_ = false;
    if (state_ != GameState::GAME_OVER) {
        state_ = GameState::PIECE_SELECTION;
    }
}

bool GameLogic::ApplyMove(int fromNode, int toNode) {
    if (state_ == GameState::GAME_OVER) return false;
    if (fromNode < 0 || fromNode >= kNodeCount || toNode < 0 || toNode >= kNodeCount) return false;

    Player mover = board_[fromNode];
    if (mover != currentPlayer_) return false;
    if (midChain_ && fromNode != selectedNode_) return false;

    // Try a jump first.
    for (const auto& jump : GetValidJumps(fromNode)) {
        if (jump.to != toNode) continue;

        SaveSnapshot();

        board_[toNode] = mover;
        board_[fromNode] = Player::None;
        board_[jump.captured] = Player::None; // remove the captured piece

        selectedNode_ = toNode;

        if (!GetValidJumps(toNode).empty()) {
            // Chain continues — same player, same piece, does not pass turn.
            midChain_ = true;
            state_ = GameState::JUMP_CHAIN_CHECK;
        } else {
            midChain_ = false;
            SwitchTurn();
            EvaluateWinCondition();
        }
        return true;
    }

    // Otherwise try a plain step (not allowed mid-chain).
    if (!midChain_) {
        for (int target : GetValidStepTargets(fromNode)) {
            if (target != toNode) continue;

            SaveSnapshot();

            board_[toNode] = mover;
            board_[fromNode] = Player::None;

            ClearSelection();
            SwitchTurn();
            EvaluateWinCondition();
            return true;
        }
    }

    return false; // illegal move
}

void GameLogic::SaveSnapshot() {
    Snapshot snap;
    snap.board = board_;
    snap.currentPlayer = currentPlayer_;
    snap.state = state_;
    snap.winReason = winReason_;
    snap.winner = winner_;
    snap.selectedNode = selectedNode_;
    snap.midChain = midChain_;
    history_.push_back(snap);
}

bool GameLogic::Undo() {
    if (history_.empty()) return false;

    const Snapshot& snap = history_.back();
    board_ = snap.board;
    currentPlayer_ = snap.currentPlayer;
    state_ = snap.state;
    winReason_ = snap.winReason;
    winner_ = snap.winner;
    selectedNode_ = snap.selectedNode;
    midChain_ = snap.midChain;
    history_.pop_back();

    return true;
}

void GameLogic::EndTurn() {
    if (!midChain_) return;
    ClearSelection();
    SwitchTurn();
    EvaluateWinCondition();
}

void GameLogic::SwitchTurn() {
    currentPlayer_ = (currentPlayer_ == Player::One) ? Player::Two : Player::One;
}

void GameLogic::EvaluateWinCondition() {
    // currentPlayer_ has already been switched to whoever moves next.
    // If THAT player has zero pieces left, they've been eliminated.
    if (GetPieceCount(currentPlayer_) == 0) {
        winner_ = (currentPlayer_ == Player::One) ? Player::Two : Player::One;
        winReason_ = WinReason::Elimination;
        state_ = GameState::GAME_OVER;
        return;
    }

    if (!HasAnyLegalMove(currentPlayer_)) {
        // The player about to move is stuck: they lose.
        winner_ = (currentPlayer_ == Player::One) ? Player::Two : Player::One;
        winReason_ = WinReason::Stalemate;
        state_ = GameState::GAME_OVER;
        return;
    }

    state_ = GameState::PIECE_SELECTION;
}

} // namespace lkk
