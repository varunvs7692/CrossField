#pragma once

#include "LauKataKatiGameLogic.h"
#include <vector>

namespace lkk {

class Bot {
public:
    struct Turn {
        int startNode;
        std::vector<int> path; // sequence of targets (steps or jumps)
    };

    // Returns the best turn for the current player in the given game state.
    static Turn FindBestTurn(const GameLogic& game, int depth);

private:
    static int Evaluate(const GameLogic& game, Player botPlayer);
    static int Minimax(const GameLogic& game, int depth, int alpha, int beta, bool maximizing, Player botPlayer);

    // Helper to get all possible "full turns" from the current state.
    // A turn is either a single step or a complete jump chain.
    static std::vector<Turn> GetPossibleTurns(const GameLogic& game);
    static void GetJumpChains(const GameLogic& game, int fromNode, const std::vector<int>& currentPath, std::vector<Turn>& results);
};

} // namespace lkk
