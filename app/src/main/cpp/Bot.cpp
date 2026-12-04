#include "Bot.h"
#include <algorithm>
#include <limits>

namespace lkk {

Bot::Turn Bot::FindBestTurn(const GameLogic& game, int depth) {
    auto turns = GetPossibleTurns(game);
    if (turns.empty()) return {-1, {}};

    Player botPlayer = game.GetCurrentPlayer();
    Turn bestTurn = turns[0];
    int bestValue = std::numeric_limits<int>::min();

    for (const auto& turn : turns) {
        GameLogic sim = game;
        sim.SelectPiece(turn.startNode);
        for (int node : turn.path) {
            sim.ApplyMove(sim.GetSelectedPiece(), node);
        }
        if (sim.IsMidJumpChain()) sim.EndTurn();

        int value = Minimax(sim, depth - 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false, botPlayer);
        if (value > bestValue) {
            bestValue = value;
            bestTurn = turn;
        }
    }

    return bestTurn;
}

int Bot::Minimax(const GameLogic& game, int depth, int alpha, int beta, bool maximizing, Player botPlayer) {
    if (depth == 0 || game.GetState() == GameState::GAME_OVER) {
        return Evaluate(game, botPlayer);
    }

    auto turns = GetPossibleTurns(game);
    if (turns.empty()) return Evaluate(game, botPlayer);

    if (maximizing) {
        int maxEval = std::numeric_limits<int>::min();
        for (const auto& turn : turns) {
            GameLogic sim = game;
            sim.SelectPiece(turn.startNode);
            for (int node : turn.path) sim.ApplyMove(sim.GetSelectedPiece(), node);
            if (sim.IsMidJumpChain()) sim.EndTurn();

            int eval = Minimax(sim, depth - 1, alpha, beta, false, botPlayer);
            maxEval = std::max(maxEval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        for (const auto& turn : turns) {
            GameLogic sim = game;
            sim.SelectPiece(turn.startNode);
            for (int node : turn.path) sim.ApplyMove(sim.GetSelectedPiece(), node);
            if (sim.IsMidJumpChain()) sim.EndTurn();

            int eval = Minimax(sim, depth - 1, alpha, beta, true, botPlayer);
            minEval = std::min(minEval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return minEval;
    }
}

int Bot::Evaluate(const GameLogic& game, Player botPlayer) {
    if (game.GetState() == GameState::GAME_OVER) {
        if (game.GetWinner() == botPlayer) return 10000;
        if (game.GetWinner() == Player::None) return 0;
        return -10000;
    }

    Player opponent = (botPlayer == Player::One) ? Player::Two : Player::One;

    int botPieces = game.GetPieceCount(botPlayer);
    int oppPieces = game.GetPieceCount(opponent);

    // Mobility (approximate) - Jumps are prioritized
    int botMobility = 0;
    int oppMobility = 0;
    for (int i = 0; i < 19; ++i) {
        Player owner = game.GetNodeOwner(i);
        if (owner == Player::None) continue;

        int steps = static_cast<int>(game.GetValidStepTargets(i).size());
        int jumps = static_cast<int>(game.GetValidJumps(i).size());

        int score = steps + (jumps * 5); // Jumps are 5x more valuable for mobility score

        if (owner == botPlayer) {
            botMobility += score;
        } else {
            oppMobility += score;
        }
    }

    return (botPieces - oppPieces) * 1000 + (botMobility - oppMobility) * 10;
}

std::vector<Bot::Turn> Bot::GetPossibleTurns(const GameLogic& game) {
    std::vector<Turn> results;
    Player p = game.GetCurrentPlayer();

    for (int i = 0; i < 19; ++i) {
        if (game.GetNodeOwner(i) != p) continue;

        // Steps
        for (int target : game.GetValidStepTargets(i)) {
            results.push_back({i, {target}});
        }

        // Jumps (chains)
        std::vector<Turn> chains;
        GetJumpChains(game, i, {}, chains);
        for(auto& chain : chains) {
            chain.startNode = i;
            results.push_back(chain);
        }
    }
    return results;
}

void Bot::GetJumpChains(const GameLogic& game, int fromNode, const std::vector<int>& currentPath, std::vector<Turn>& results) {
    auto jumps = game.GetValidJumps(fromNode);
    if (jumps.empty()) return;

    for (const auto& jump : jumps) {
        // We use a temporary logic object for state management if needed,
        // but here we just need to know if we can jump again.
        GameLogic sim = game;
        sim.ApplyMove(fromNode, jump.to); // This handles capture and state

        std::vector<int> nextPath = currentPath;
        nextPath.push_back(jump.to);

        results.push_back({-1, nextPath});

        if (sim.IsMidJumpChain()) {
            GetJumpChains(sim, jump.to, nextPath, results);
        }
    }
}

} // namespace lkk
