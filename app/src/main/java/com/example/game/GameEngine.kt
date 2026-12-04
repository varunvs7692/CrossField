package com.example.game

class GameEngine : AutoCloseable {
    private var nativePtr: Long = nativeInit()

    data class MoveResult(
        val success: Boolean,
        val fromNode: Int,
        val toNode: Int,
        val capturedNode: Int,
        val jumpChainPossible: Boolean
    )

    enum class GameState {
        PIECE_SELECTION,
        MOVE_VALIDATION,
        JUMP_CHAIN,
        GAME_OVER
    }

    fun reset() = nativeReset(nativePtr)
    fun getState(): GameState = GameState.entries[nativeGetState(nativePtr)]
    fun getCurrentPlayer(): Int = nativeGetCurrentPlayer(nativePtr)
    fun getNodeOwner(node: Int): Int = nativeGetNodeOwner(nativePtr, node)
    fun getValidMoves(node: Int): IntArray = nativeGetValidMoves(nativePtr, node)
    fun getValidCaptures(node: Int): IntArray = nativeGetValidCaptures(nativePtr, node)
    fun getPieceCount(player: Int): Int = nativeGetPieceCount(nativePtr, player)
    fun selectPiece(node: Int): Boolean = nativeSelectPiece(nativePtr, node)
    fun moveTo(targetNode: Int): MoveResult = nativeMoveTo(nativePtr, targetNode)
    fun endTurn() = nativeEndTurn(nativePtr)
    fun getWinner(): Int = nativeGetWinner(nativePtr)
    fun getWinReason(): String = nativeGetWinReason(nativePtr)
    fun getSelectedPiece(): Int = nativeGetSelectedPiece(nativePtr)
    fun clearSelection() = nativeClearSelection(nativePtr)
    fun undo(): Boolean = nativeUndo(nativePtr)
    fun canUndo(): Boolean = nativeCanUndo(nativePtr)

    fun botChooseMove(difficulty: Int): IntArray = nativeBotChooseMove(nativePtr, difficulty)

    override fun close() {
        if (nativePtr != 0L) {
            nativeDestroy(nativePtr)
            nativePtr = 0L
        }
    }

    private external fun nativeInit(): Long
    private external fun nativeDestroy(ptr: Long)
    private external fun nativeReset(ptr: Long)
    private external fun nativeGetState(ptr: Long): Int
    private external fun nativeGetCurrentPlayer(ptr: Long): Int
    private external fun nativeGetNodeOwner(ptr: Long, node: Int): Int
    private external fun nativeGetValidMoves(ptr: Long, node: Int): IntArray
    private external fun nativeGetValidCaptures(ptr: Long, node: Int): IntArray
    private external fun nativeGetPieceCount(ptr: Long, player: Int): Int
    private external fun nativeSelectPiece(ptr: Long, node: Int): Boolean
    private external fun nativeMoveTo(ptr: Long, targetNode: Int): MoveResult
    private external fun nativeEndTurn(ptr: Long)
    private external fun nativeGetWinner(ptr: Long): Int
    private external fun nativeGetWinReason(ptr: Long): String
    private external fun nativeGetSelectedPiece(ptr: Long): Int
    private external fun nativeClearSelection(ptr: Long)
    private external fun nativeUndo(ptr: Long): Boolean
    private external fun nativeCanUndo(ptr: Long): Boolean
    private external fun nativeBotChooseMove(ptr: Long, difficulty: Int): IntArray

    companion object {
        init {
            System.loadLibrary("game")
        }
    }
}
