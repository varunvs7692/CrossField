#include "BotPlayer.h"
#include <random>
#include <vector>

namespace lkk {

namespace {

std::mt19937& Rng() {
    static std::mt19937 rng(std::random_device{}());
    return rng;
}

std::vector<Move> CollectAllJumps(const GameLogic& engine, Player p) {
    std::vector<Move> jumps;
    if (engine.IsMidJumpChain()) {
        int node = engine.GetSelectedPiece();
        if (node != -1 && engine.GetNodeOwner(node) == p) {
            auto nodeJumps = engine.GetValidJumps(node);
            jumps.insert(jumps.end(), nodeJumps.begin(), nodeJumps.end());
        }
        return jumps;
    }

    for (int node = 0; node < GameLogic::kNodeCount; ++node) {
        if (engine.GetNodeOwner(node) != p) continue;
        auto nodeJumps = engine.GetValidJumps(node);
        jumps.insert(jumps.end(), nodeJumps.begin(), nodeJumps.end());
    }
    return jumps;
}

std::vector<Move> CollectAllSteps(const GameLogic& engine, Player p) {
    std::vector<Move> steps;
    if (engine.IsMidJumpChain()) return steps; // steps not allowed mid-chain

    for (int node = 0; node < GameLogic::kNodeCount; ++node) {
        if (engine.GetNodeOwner(node) != p) continue;
        for (int target : engine.GetValidStepTargets(node)) {
            steps.push_back({node, target, -1});
        }
    }
    return steps;
}

Move PickRandom(const std::vector<Move>& moves) {
    std::uniform_int_distribution<size_t> dist(0, moves.size() - 1);
    return moves[dist(Rng())];
}

} // namespace

int BotPlayer::SimulateChainDepth(GameLogic engine, Move firstJump) {
    int captures = 0;
    Move current = firstJump;
    while (true) {
        if (!engine.ApplyMove(current.from, current.to)) break;
        ++captures;
        if (!engine.IsMidJumpChain()) break;
        auto next = engine.GetValidJumps(engine.GetSelectedPiece());
        if (next.empty()) break;
        current = next.front();
    }
    return captures;
}

bool BotPlayer::LeavesPieceHanging(GameLogic engine, Player botPlayer, Move move) {
    if (!engine.ApplyMove(move.from, move.to)) return false;
    Player opponent = (botPlayer == Player::One) ? Player::Two : Player::One;
    for (int node = 0; node < GameLogic::kNodeCount; ++node) {
        if (engine.GetNodeOwner(node) != opponent) continue;
        if (!engine.GetValidJumps(node).empty()) return true;
    }
    return false;
}

std::optional<Move> BotPlayer::ChooseEasyMove(const GameLogic& engine, Player botPlayer) {
    auto jumps = CollectAllJumps(engine, botPlayer);
    if (!jumps.empty()) return PickRandom(jumps);

    auto steps = CollectAllSteps(engine, botPlayer);
    if (steps.empty()) return std::nullopt;
    return PickRandom(steps);
}

std::optional<Move> BotPlayer::ChooseMediumMove(const GameLogic& engine, Player botPlayer) {
    auto jumps = CollectAllJumps(engine, botPlayer);
    if (!jumps.empty()) {
        Move best = jumps.front();
        int bestDepth = -1;
        for (const auto& jump : jumps) {
            int depth = SimulateChainDepth(engine, jump);
            if (depth > bestDepth) {
                bestDepth = depth;
                best = jump;
            }
        }
        return best;
    }

    auto steps = CollectAllSteps(engine, botPlayer);
    if (steps.empty()) return std::nullopt;

    std::vector<Move> safeSteps;
    for (const auto& step : steps) {
        if (!LeavesPieceHanging(engine, botPlayer, step)) safeSteps.push_back(step);
    }
    return PickRandom(safeSteps.empty() ? steps : safeSteps);
}

std::optional<Move> BotPlayer::ChooseMove(const GameLogic& engine, Player botPlayer, BotDifficulty difficulty) {
    switch (difficulty) {
        case BotDifficulty::Easy:   return ChooseEasyMove(engine, botPlayer);
        case BotDifficulty::Medium: return ChooseMediumMove(engine, botPlayer);
    }
    return std::nullopt;
}

} // namespace lkk
