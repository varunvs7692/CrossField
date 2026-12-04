package com.example.game

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.view.WindowInsetsController
import android.widget.Button
import android.widget.ImageButton
import android.widget.TextView
import android.widget.Toast
import androidx.activity.viewModels
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.WindowCompat
import androidx.lifecycle.lifecycleScope
import com.google.android.gms.ads.AdView
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.launch

class GameActivity : AppCompatActivity() {

    private val viewModel: GameViewModel by viewModels()
    private lateinit var gameEngine: GameEngine
    private lateinit var boardView: BoardView
    private lateinit var turnInfo: TextView
    private lateinit var capturedInfo: TextView
    private lateinit var endTurnButton: Button
    private lateinit var adView: AdView

    private lateinit var adManager: AdManager
    private lateinit var billingManager: BillingManager

    // New UI elements
    private lateinit var cardPlayer1: com.google.android.material.card.MaterialCardView
    private lateinit var cardPlayer2: com.google.android.material.card.MaterialCardView
    private lateinit var tvP1Captured: TextView
    private lateinit var tvP2Captured: TextView
    private lateinit var badgeP1Turn: TextView
    private lateinit var badgeP2Turn: TextView
    private lateinit var turnAnnouncement: TextView
    private lateinit var btnUndo: ImageButton
    private lateinit var btnRestart: ImageButton

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val gameMode = intent.getIntExtra(MainMenuActivity.EXTRA_GAME_MODE, MainMenuActivity.MODE_HUMAN_VS_HUMAN)
        val botDifficulty = intent.getIntExtra(MainMenuActivity.EXTRA_BOT_DIFFICULTY, MainMenuActivity.DIFFICULTY_EASY)
        viewModel.init(gameMode, botDifficulty)

        WindowCompat.setDecorFitsSystemWindows(window, false)
        setContentView(R.layout.activity_game)

        // Set status bar icons color safely after layout
        window.decorView.post {
            WindowCompat.getInsetsController(window, window.decorView).apply {
                isAppearanceLightStatusBars = false
                isAppearanceLightNavigationBars = false
            }
        }

        // Initialize Ads and Billing
        adManager = AdManager.getInstance()
        billingManager = BillingManager.getInstance(this)
        billingManager.startConnection()

        gameEngine = viewModel.gameEngine

        // Core views
        boardView = findViewById(R.id.boardView)
        turnInfo = findViewById(R.id.turnInfo)
        capturedInfo = findViewById(R.id.capturedInfo)
        endTurnButton = findViewById(R.id.endTurnButton)
        adView = findViewById(R.id.adView)

        // Player cards
        cardPlayer1 = findViewById(R.id.cardPlayer1)
        cardPlayer2 = findViewById(R.id.cardPlayer2)
        tvP1Captured = findViewById(R.id.tvP1Captured)
        tvP2Captured = findViewById(R.id.tvP2Captured)
        badgeP1Turn = findViewById(R.id.badgeP1Turn)
        badgeP2Turn = findViewById(R.id.badgeP2Turn)

        // Accessibility
        turnAnnouncement = findViewById(R.id.turnAnnouncement)

        // Header buttons
        btnUndo = findViewById(R.id.btnUndo)
        btnRestart = findViewById(R.id.btnRestart)

        boardView.gameEngine = gameEngine
        boardView.onNodeClickListener = object : BoardView.OnNodeClickListener {
            override fun onNodeClick(nodeIndex: Int) {
                // Ignore clicks during move animations or bot turn
                if (boardView.isAnimating || viewModel.isBotThinking.value) return
                handleNodeClick(nodeIndex)
            }
        }

        endTurnButton.setOnClickListener {
            viewModel.endTurn()
            boardView.triggerHaptic()
        }

        btnUndo.setOnClickListener {
            if (viewModel.undo()) {
                boardView.previousMoveFrom = -1
                boardView.previousMoveTo = -1
                boardView.setSelectedNode(-1)
                boardView.triggerHaptic()
                Toast.makeText(this, "Move undone", Toast.LENGTH_SHORT).show()
            } else {
                // Offer Rewarded Ad to earn free Undo or show toast
                if (adManager.isRewardedAdLoaded() && !billingManager.isAdsRemoved.value) {
                    adManager.showRewarded(this) {
                        Toast.makeText(this, getString(R.string.reward_earned_undo), Toast.LENGTH_SHORT).show()
                        // Force an undo grant
                        if (gameEngine.canUndo()) {
                            gameEngine.undo()
                            viewModel.triggerUpdate()
                        }
                    }
                } else {
                    Toast.makeText(this, "No moves to undo", Toast.LENGTH_SHORT).show()
                }
            }
        }

        btnRestart.setOnClickListener {
            adManager.showInterstitial(this, billingManager.isAdsRemoved.value) {
                viewModel.resetGame()
                boardView.previousMoveFrom = -1
                boardView.previousMoveTo = -1
                boardView.setSelectedNode(-1)
                boardView.triggerHaptic()
                Toast.makeText(this, "New game started", Toast.LENGTH_SHORT).show()
            }
        }

        lifecycleScope.launch {
            viewModel.gameState.collectLatest {
                updateUI()
            }
        }

        lifecycleScope.launch {
            viewModel.botMoveEvent.collectLatest { move ->
                if (move != null) {
                    performBotMove(move.first, move.second)
                    viewModel.clearBotMoveEvent()
                }
            }
        }
        
        lifecycleScope.launch {
            viewModel.isBotThinking.collectLatest {
                updateUI() // Update "thinking" status
            }
        }

        lifecycleScope.launch {
            billingManager.isAdsRemoved.collectLatest { isRemoved ->
                adManager.loadBanner(adView, isRemoved)
            }
        }

        // Trigger initial bot check if it's bot turn at start
        viewModel.triggerUpdate()
    }

    private fun performBotMove(from: Int, to: Int) {
        // Re-select piece (engine state management)
        gameEngine.selectPiece(from)
        
        val owner = gameEngine.getNodeOwner(from)
        val result = gameEngine.moveTo(to)
        
        if (result.success) {
            boardView.triggerHaptic()
            boardView.previousMoveFrom = result.fromNode
            boardView.previousMoveTo = result.toNode

            boardView.animateMove(result.fromNode, result.toNode, owner) {
                viewModel.triggerUpdate() // This will check for next hop in chain or switch turn
            }
        } else {
            viewModel.triggerUpdate()
        }
    }

    private fun handleNodeClick(nodeIndex: Int) {
        val state = gameEngine.getState()
        if (state == GameEngine.GameState.GAME_OVER) return

        if (state == GameEngine.GameState.PIECE_SELECTION) {
            if (gameEngine.selectPiece(nodeIndex)) {
                val captures = gameEngine.getValidCaptures(nodeIndex)
                val moves = gameEngine.getValidMoves(nodeIndex)
                boardView.setSelectedNode(nodeIndex, captures + moves)
                boardView.triggerHaptic()
            }
        } else if ((state == GameEngine.GameState.MOVE_VALIDATION) || (state == GameEngine.GameState.JUMP_CHAIN)) {
            val fromNode = gameEngine.getSelectedPiece()
            val owner = gameEngine.getNodeOwner(fromNode)
            val result = gameEngine.moveTo(nodeIndex)
            
            if (result.success) {
                boardView.triggerHaptic()
                // Track previous move for trail
                boardView.previousMoveFrom = result.fromNode
                boardView.previousMoveTo = result.toNode

                // Animate!
                boardView.animateMove(result.fromNode, result.toNode, owner) {
                    viewModel.triggerUpdate()
                    if (result.jumpChainPossible) {
                        val captures = gameEngine.getValidCaptures(nodeIndex)
                        boardView.setSelectedNode(nodeIndex, captures)
                    } else {
                        boardView.setSelectedNode(-1)
                    }
                }
            } else {
                if (state != GameEngine.GameState.JUMP_CHAIN) {
                    if (nodeIndex == fromNode) {
                        // User tapped the currently selected piece: deselect
                        gameEngine.clearSelection()
                        boardView.setSelectedNode(-1)
                        boardView.triggerHaptic()
                    } else if (gameEngine.getNodeOwner(nodeIndex) == gameEngine.getCurrentPlayer()) {
                        // Switch selection to another of own pieces
                        if (gameEngine.selectPiece(nodeIndex)) {
                            val captures = gameEngine.getValidCaptures(nodeIndex)
                            val moves = gameEngine.getValidMoves(nodeIndex)
                            boardView.setSelectedNode(nodeIndex, captures + moves)
                            boardView.triggerHaptic()
                        }
                    }
                }
            }
        }
    }

    private fun updateUI() {
        val currentPlayer = gameEngine.getCurrentPlayer()
        val state = gameEngine.getState()

        // Captured counts
        val p1Lost = 9 - gameEngine.getPieceCount(0)
        val p2Lost = 9 - gameEngine.getPieceCount(1)
        tvP1Captured.text = getString(R.string.captured_label, p2Lost)  // P1's captures = P2's lost pieces
        tvP2Captured.text = getString(R.string.captured_label, p1Lost)  // P2's captures = P1's lost pieces

        // Keep legacy capturedInfo for compat
        capturedInfo.text = "P2 Captured: $p1Lost | P1 Captured: $p2Lost"

        if (state == GameEngine.GameState.GAME_OVER) {
            val winner = gameEngine.getWinner()
            val reason = gameEngine.getWinReason()
            val winnerName = if (winner == 0) getString(R.string.player_1) else getString(R.string.player_2)
            turnInfo.text = getString(R.string.player_wins, winnerName)
            if (turnInfo.visibility != View.VISIBLE) {
                turnInfo.visibility = View.VISIBLE
                Toast.makeText(this, getString(R.string.game_over_reason, reason), Toast.LENGTH_LONG).show()
                turnAnnouncement.text = getString(R.string.player_wins, winnerName)
                
                // Show Interstitial Ad on Game Over
                adManager.showInterstitial(this, billingManager.isAdsRemoved.value) {}
            }
        } else {
            turnInfo.visibility = View.GONE
            val playerName = if (currentPlayer == 0) getString(R.string.player_1) else getString(R.string.player_2)
            
            if (viewModel.isBotThinking.value) {
                turnAnnouncement.text = getString(R.string.ai_thinking)
            } else {
                turnAnnouncement.text = getString(R.string.turn_announcement, playerName)
            }
        }

        // Player card active states
        if (currentPlayer == 0) {
            cardPlayer1.strokeColor = getColor(R.color.brass_primary)
            cardPlayer1.strokeWidth = resources.getDimensionPixelSize(R.dimen.panel_border_width) * 3
            cardPlayer2.strokeColor = getColor(R.color.panel_border)
            cardPlayer2.strokeWidth = resources.getDimensionPixelSize(R.dimen.panel_border_width)
            
            badgeP1Turn.visibility = View.VISIBLE
            badgeP2Turn.visibility = View.GONE
        } else {
            cardPlayer1.strokeColor = getColor(R.color.panel_border)
            cardPlayer1.strokeWidth = resources.getDimensionPixelSize(R.dimen.panel_border_width)
            cardPlayer2.strokeColor = getColor(R.color.brass_primary)
            cardPlayer2.strokeWidth = resources.getDimensionPixelSize(R.dimen.panel_border_width) * 3
            
            badgeP1Turn.visibility = View.GONE
            badgeP2Turn.visibility = View.VISIBLE
        }

        // End turn button
        if (state == GameEngine.GameState.JUMP_CHAIN && !boardView.isAnimating) {
            endTurnButton.visibility = View.VISIBLE
        } else {
            endTurnButton.visibility = View.GONE
        }

        boardView.invalidate()
    }

    // ViewModel handles engine lifecycle

}
