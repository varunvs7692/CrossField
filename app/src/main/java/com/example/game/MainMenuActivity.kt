package com.example.game

import android.content.Intent
import android.os.Bundle
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.WindowCompat
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.launch

class MainMenuActivity : AppCompatActivity() {

    companion object {
        const val EXTRA_GAME_MODE = "GAME_MODE"
        const val EXTRA_BOT_DIFFICULTY = "BOT_DIFFICULTY"
        
        const val MODE_HUMAN_VS_HUMAN = 0
        const val MODE_HUMAN_VS_BOT = 1
        
        const val DIFFICULTY_EASY = 0
        const val DIFFICULTY_MEDIUM = 1
    }

    private lateinit var billingManager: BillingManager
    private lateinit var adManager: AdManager

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        
        WindowCompat.setDecorFitsSystemWindows(window, false)
        window.statusBarColor = getColor(R.color.navy_deep)
        window.navigationBarColor = getColor(R.color.navy_deep)
        
        setContentView(R.layout.activity_main_menu)

        // Initialize Ads and Billing
        adManager = AdManager.getInstance()
        adManager.initialize(this)

        billingManager = BillingManager.getInstance(this)
        billingManager.startConnection()

        val btnVsHuman: Button = findViewById(R.id.btnVsHuman)
        val btnVsBot: Button = findViewById(R.id.btnVsBot)
        val btnRemoveAds: Button = findViewById(R.id.btnRemoveAds)
        val difficultyContainer: LinearLayout = findViewById(R.id.difficultyContainer)
        val btnEasy: Button = findViewById(R.id.btnEasy)
        val btnMedium: Button = findViewById(R.id.btnMedium)

        btnVsHuman.setOnClickListener {
            startGame(MODE_HUMAN_VS_HUMAN)
        }

        btnVsBot.setOnClickListener {
            difficultyContainer.visibility = View.VISIBLE
        }

        btnEasy.setOnClickListener {
            startGame(MODE_HUMAN_VS_BOT, DIFFICULTY_EASY)
        }

        btnMedium.setOnClickListener {
            startGame(MODE_HUMAN_VS_BOT, DIFFICULTY_MEDIUM)
        }

        btnRemoveAds.setOnClickListener {
            if (billingManager.isAdsRemoved.value) {
                Toast.makeText(this, getString(R.string.ads_removed), Toast.LENGTH_SHORT).show()
            } else {
                val launched = billingManager.launchPurchaseFlow(this)
                if (!launched) {
                    Toast.makeText(this, "Play Store is connecting...", Toast.LENGTH_SHORT).show()
                }
            }
        }

        lifecycleScope.launch {
            billingManager.isAdsRemoved.collectLatest { isRemoved ->
                if (isRemoved) {
                    btnRemoveAds.text = getString(R.string.ads_removed)
                    btnRemoveAds.isEnabled = false
                } else {
                    btnRemoveAds.text = getString(R.string.remove_ads)
                    btnRemoveAds.isEnabled = true
                }
            }
        }
    }

    private fun startGame(mode: Int, difficulty: Int = DIFFICULTY_EASY) {
        val intent = Intent(this, GameActivity::class.java).apply {
            putExtra(EXTRA_GAME_MODE, mode)
            putExtra(EXTRA_BOT_DIFFICULTY, difficulty)
        }
        startActivity(intent)
    }
}
