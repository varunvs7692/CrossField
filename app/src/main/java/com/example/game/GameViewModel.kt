package com.example.game

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import kotlin.time.Duration.Companion.milliseconds
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

class GameViewModel : ViewModel() {
    private val _gameEngine = GameEngine()
    val gameEngine: GameEngine get() = _gameEngine

    private val _gameState = MutableStateFlow(System.currentTimeMillis())
    val gameState: StateFlow<Long> = _gameState.asStateFlow()

    private val _isBotThinking = MutableStateFlow(false)
    val isBotThinking: StateFlow<Boolean> = _isBotThinking.asStateFlow()

    private val _botMoveEvent = MutableStateFlow<Pair<Int, Int>?>(null)
    val botMoveEvent: StateFlow<Pair<Int, Int>?> = _botMoveEvent.asStateFlow()

    private var gameMode = MainMenuActivity.MODE_HUMAN_VS_HUMAN
    private var botDifficulty = MainMenuActivity.DIFFICULTY_EASY

    fun init(mode: Int, difficulty: Int) {
        gameMode = mode
        botDifficulty = difficulty
    }

    fun triggerUpdate() {
        _gameState.value = System.currentTimeMillis()
        checkBotTurn()
    }

    fun resetGame() {
        _gameEngine.reset()
        triggerUpdate()
    }

    fun undo(): Boolean {
        if (_isBotThinking.value) return false
        
        // In bot mode, undoing one move (bot's) usually lands back on bot's turn.
        // We might want to undo twice to get back to human's turn.
        val success = _gameEngine.undo()
        if (success && gameMode == MainMenuActivity.MODE_HUMAN_VS_BOT && _gameEngine.getCurrentPlayer() == 1) {
            _gameEngine.undo()
        }
        
        if (success) {
            triggerUpdate()
        }
        return success
    }

    fun endTurn() {
        _gameEngine.endTurn()
        triggerUpdate()
    }

    private fun checkBotTurn() {
        if (gameMode == MainMenuActivity.MODE_HUMAN_VS_BOT && 
            _gameEngine.getCurrentPlayer() == 1 && 
            _gameEngine.getState() != GameEngine.GameState.GAME_OVER &&
            !_isBotThinking.value) {
            
            viewModelScope.launch {
                _isBotThinking.value = true
                delay(600.milliseconds)
                
                val move = _gameEngine.botChooseMove(botDifficulty)
                if (move[0] != -1 && move[1] != -1) {
                    _botMoveEvent.value = Pair(move[0], move[1])
                } else if (_gameEngine.getState() == GameEngine.GameState.JUMP_CHAIN) {
                    // Safety: if bot has no move mid-chain, end turn to avoid getting stuck
                    _gameEngine.endTurn()
                    triggerUpdate()
                }
                _isBotThinking.value = false
            }
        }
    }

    fun clearBotMoveEvent() {
        _botMoveEvent.value = null
    }

    override fun onCleared() {
        super.onCleared()
        _gameEngine.close()
    }
}
