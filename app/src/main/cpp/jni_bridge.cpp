#include <jni.h>
#include <string>
#include <vector>
#include "LauKataKatiGameLogic.h"
#include "BotPlayer.h"

using namespace lkk;

extern "C" {

JNIEXPORT jintArray JNICALL
Java_com_example_game_GameEngine_nativeBotChooseMove(JNIEnv *env, jobject thiz, jlong ptr, jint difficulty) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return nullptr;

    auto move = BotPlayer::ChooseMove(*game, Player::Two, static_cast<BotDifficulty>(difficulty));

    jintArray result = env->NewIntArray(2);
    jint moveArr[2];
    if (move.has_value()) {
        moveArr[0] = move->from;
        moveArr[1] = move->to;
    } else {
        moveArr[0] = -1;
        moveArr[1] = -1;
    }
    env->SetIntArrayRegion(result, 0, 2, moveArr);
    return result;
}

JNIEXPORT jlong JNICALL
Java_com_example_game_GameEngine_nativeInit(JNIEnv *env, jobject thiz) {
    return reinterpret_cast<jlong>(new GameLogic());
}

JNIEXPORT void JNICALL
Java_com_example_game_GameEngine_nativeDestroy(JNIEnv *env, jobject thiz, jlong ptr) {
    if (ptr != 0) {
        delete reinterpret_cast<GameLogic *>(ptr);
    }
}

JNIEXPORT void JNICALL
Java_com_example_game_GameEngine_nativeReset(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (game) game->Reset();
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetState(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? static_cast<jint>(game->GetState()) : 0;
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetCurrentPlayer(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? static_cast<int>(game->GetCurrentPlayer()) - 1 : 0;
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetNodeOwner(JNIEnv *env, jobject thiz, jlong ptr, jint node) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? static_cast<int>(game->GetNodeOwner(node)) - 1 : -1;
}

JNIEXPORT jintArray JNICALL
Java_com_example_game_GameEngine_nativeGetValidMoves(JNIEnv *env, jobject thiz, jlong ptr, jint node) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return nullptr;
    auto moves = game->GetValidStepTargets(node);
    jintArray result = env->NewIntArray(static_cast<jsize>(moves.size()));
    if (!moves.empty()) {
        env->SetIntArrayRegion(result, 0, static_cast<jsize>(moves.size()), reinterpret_cast<const jint *>(moves.data()));
    }
    return result;
}

JNIEXPORT jintArray JNICALL
Java_com_example_game_GameEngine_nativeGetValidCaptures(JNIEnv *env, jobject thiz, jlong ptr, jint node) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return nullptr;
    auto captures = game->GetValidJumps(node);
    std::vector<jint> targets;
    targets.reserve(captures.size());
    for (const auto& jump : captures) targets.push_back(jump.to);
    jintArray result = env->NewIntArray(static_cast<jsize>(targets.size()));
    if (!targets.empty()) {
        env->SetIntArrayRegion(result, 0, static_cast<jsize>(targets.size()), targets.data());
    }
    return result;
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetPieceCount(JNIEnv *env, jobject thiz, jlong ptr, jint player) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return 0;
    return game->GetPieceCount(static_cast<Player>(player + 1));
}

JNIEXPORT jboolean JNICALL
Java_com_example_game_GameEngine_nativeSelectPiece(JNIEnv *env, jobject thiz, jlong ptr, jint node) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? game->SelectPiece(node) : false;
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetSelectedPiece(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? game->GetSelectedPiece() : -1;
}

JNIEXPORT jobject JNICALL
Java_com_example_game_GameEngine_nativeMoveTo(JNIEnv *env, jobject thiz, jlong ptr, jint target_node) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return nullptr;
    int fromNode = game->GetSelectedPiece();
    int capturedNode = -1;
    if (fromNode != -1) {
        for (const auto& jump : game->GetValidJumps(fromNode)) {
            if (jump.to == target_node) {
                capturedNode = jump.captured;
                break;
            }
        }
    }
    bool success = game->ApplyMove(fromNode, target_node);
    bool jumpChainPossible = game->IsMidJumpChain();
    jclass cls = env->FindClass("com/example/game/GameEngine$MoveResult");
    if (!cls) return nullptr;
    jmethodID constructor = env->GetMethodID(cls, "<init>", "(ZIIIZ)V");
    if (!constructor) return nullptr;
    return env->NewObject(cls, constructor, (jboolean)success, (jint)fromNode, (jint)target_node, (jint)capturedNode, (jboolean)jumpChainPossible);
}

JNIEXPORT void JNICALL
Java_com_example_game_GameEngine_nativeEndTurn(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (game) game->EndTurn();
}

JNIEXPORT jint JNICALL
Java_com_example_game_GameEngine_nativeGetWinner(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return -1;
    Player winner = game->GetWinner();
    return winner == Player::None ? -1 : static_cast<int>(winner) - 1;
}

JNIEXPORT jstring JNICALL
Java_com_example_game_GameEngine_nativeGetWinReason(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (!game) return env->NewStringUTF("None");
    std::string reason;
    switch (game->GetWinReason()) {
        case WinReason::Elimination: reason = "Elimination"; break;
        case WinReason::Stalemate: reason = "Stalemate"; break;
        default: reason = "None"; break;
    }
    return env->NewStringUTF(reason.c_str());
}

JNIEXPORT void JNICALL
Java_com_example_game_GameEngine_nativeClearSelection(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    if (game) game->ClearSelection();
}

JNIEXPORT jboolean JNICALL
Java_com_example_game_GameEngine_nativeUndo(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? game->Undo() : false;
}

JNIEXPORT jboolean JNICALL
Java_com_example_game_GameEngine_nativeCanUndo(JNIEnv *env, jobject thiz, jlong ptr) {
    auto *game = reinterpret_cast<GameLogic *>(ptr);
    return game ? game->CanUndo() : false;
}

}
