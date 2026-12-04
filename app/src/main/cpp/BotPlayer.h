#pragma once

#include "LauKataKatiGameLogic.h"
#include <optional>

namespace lkk {

enum class BotDifficulty { Easy, Medium };

class BotPlayer {
public:
    static std::optional<Move> ChooseMove(const GameLogic& engine, Player botPlayer, BotDifficulty difficulty);

private:
    static std::optional<Move> ChooseEasyMove(const GameLogic& engine, Player botPlayer);
    static std::optional<Move> ChooseMediumMove(const GameLogic& engine, Player botPlayer);
    static int SimulateChainDepth(GameLogic engine, Move firstJump);
    static bool LeavesPieceHanging(GameLogic engine, Player botPlayer, Move move);
};

} // namespace lkk
