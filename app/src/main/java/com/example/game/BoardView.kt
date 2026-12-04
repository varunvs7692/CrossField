package com.example.game

import android.animation.ValueAnimator
import android.content.Context
import android.graphics.*
import android.util.AttributeSet
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import android.view.animation.LinearInterpolator
import kotlin.math.sqrt

class BoardView @JvmOverloads constructor(
    context: Context, attrs: AttributeSet? = null, defStyleAttr: Int = 0
) : View(context, attrs, defStyleAttr) {

    init {
        // Required for BlurMaskFilter (shadows) to work with hardware acceleration
        setLayerType(LAYER_TYPE_SOFTWARE, null)
    }

    interface OnNodeClickListener {
        fun onNodeClick(nodeIndex: Int)
    }

    var onNodeClickListener: OnNodeClickListener? = null
    var gameEngine: GameEngine? = null

    // ── Node layout (fractional coords) ──
    private val nodeCoords = arrayOf(
        0.25f to 0.05f, 0.50f to 0.05f, 0.75f to 0.05f,
        0.30f to 0.20f, 0.50f to 0.20f, 0.70f to 0.20f,
        0.35f to 0.35f, 0.50f to 0.35f, 0.65f to 0.35f,
        0.50f to 0.50f,
        0.35f to 0.65f, 0.50f to 0.65f, 0.65f to 0.65f,
        0.30f to 0.80f, 0.50f to 0.80f, 0.70f to 0.80f,
        0.25f to 0.95f, 0.50f to 0.95f, 0.75f to 0.95f
    )

    // Row / column for accessibility labels
    private val nodeRowCol = arrayOf(
        1 to 1, 1 to 2, 1 to 3,
        2 to 1, 2 to 2, 2 to 3,
        3 to 1, 3 to 2, 3 to 3,
        4 to 1,
        5 to 1, 5 to 2, 5 to 3,
        6 to 1, 6 to 2, 6 to 3,
        7 to 1, 7 to 2, 7 to 3
    )

    private val adj = arrayOf(
        intArrayOf(1, 3),
        intArrayOf(0, 2, 4),
        intArrayOf(1, 5),
        intArrayOf(0, 4, 6),
        intArrayOf(1, 3, 5, 7),
        intArrayOf(2, 4, 8),
        intArrayOf(3, 7, 9),
        intArrayOf(4, 6, 8, 9),
        intArrayOf(5, 7, 9),
        intArrayOf(6, 7, 8, 10, 11, 12),
        intArrayOf(9, 11, 13),
        intArrayOf(9, 10, 12, 14),
        intArrayOf(9, 11, 15),
        intArrayOf(10, 14, 16),
        intArrayOf(11, 13, 15, 17),
        intArrayOf(12, 14, 18),
        intArrayOf(13, 17),
        intArrayOf(14, 16, 18),
        intArrayOf(15, 17)
    )

    // ── Colors ──
    private val colNavyDeep = Color.parseColor("#0B1426")
    private val colNavySurface = Color.parseColor("#121E38")
    private val colBrass = Color.parseColor("#C5A55A")
    private val colBrassLight = Color.parseColor("#E8D5A3")
    private val colCoralRed = Color.parseColor("#E85D4A")
    private val colCoralRedDim = Color.parseColor("#80E85D4A")
    private val colCyanTeal = Color.parseColor("#3DD6D0")
    private val colCyanTealDim = Color.parseColor("#803DD6D0")
    private val colGlowYellow = Color.parseColor("#FFD54F")
    private val colGlowGreen = Color.parseColor("#69F0AE")
    private val colHaloSoft = Color.parseColor("#33FFD54F")
    private val colMoveTrail = Color.parseColor("#44C5A55A")
    private val colSpecular = Color.parseColor("#55FFFFFF")
    private val colShadow = Color.parseColor("#44000000")

    // ── Paints ──
    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG)

    private val linePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colBrass
        strokeWidth = 3f
        style = Paint.Style.STROKE
        strokeCap = Paint.Cap.ROUND
    }

    private val nodeDotPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colBrassLight
        style = Paint.Style.FILL
        alpha = 100
    }

    // Player piece paints (filled circles)
    private val p1Paint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colCoralRed
        style = Paint.Style.FILL
    }
    private val p1DimPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colCoralRedDim
        style = Paint.Style.FILL
    }
    private val p2Paint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colCyanTeal
        style = Paint.Style.FILL
    }
    private val p2DimPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colCyanTealDim
        style = Paint.Style.FILL
    }

    // Shadow under pieces
    private val shadowPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colShadow
        style = Paint.Style.FILL
        maskFilter = BlurMaskFilter(8f, BlurMaskFilter.Blur.NORMAL)
    }

    // Specular highlight
    private val specularPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colSpecular
        style = Paint.Style.FILL
    }

    // Selection ring (dashed)
    private val selectionPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colGlowYellow
        style = Paint.Style.STROKE
        strokeWidth = 5f
        pathEffect = DashPathEffect(floatArrayOf(12f, 8f), 0f)
    }

    // Valid move target ring
    private val targetPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colGlowGreen
        style = Paint.Style.STROKE
        strokeWidth = 4f
    }

    // Halo for moveable pieces
    private val haloPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colHaloSoft
        style = Paint.Style.FILL
    }

    // Move trail (dashed)
    private val trailPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = colMoveTrail
        strokeWidth = 4f
        style = Paint.Style.STROKE
        strokeCap = Paint.Cap.ROUND
        pathEffect = DashPathEffect(floatArrayOf(10f, 10f), 0f)
    }

    // ── State ──
    private var selectedNode: Int = -1
    private var validTargets: IntArray = intArrayOf()
    var previousMoveFrom: Int = -1
    var previousMoveTo: Int = -1

    // Animation state
    private var animatingPieceOwner: Int = -1
    private var animX: Float = 0f
    private var animY: Float = 0f
    var isAnimating = false
        private set

    private val moveAnimator = ValueAnimator.ofFloat(0f, 1f).apply {
        duration = 300
        interpolator = LinearInterpolator()
    }

    // Pulse animation value (0..1)
    private var pulseAlpha = 1f
    private var bgGradient: RadialGradient? = null
    private var pieceGradient: RadialGradient? = null
    private val pieceGradPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val shaderMatrix = Matrix()
    
    private val pulseAnimator = ValueAnimator.ofFloat(0.3f, 1f).apply {
        duration = 900
        repeatCount = ValueAnimator.INFINITE
        repeatMode = ValueAnimator.REVERSE
        interpolator = LinearInterpolator()
        addUpdateListener { animation ->
            pulseAlpha = animation.animatedValue as Float
            invalidate()
        }
    }

    fun animateMove(from: Int, to: Int, owner: Int, onEnd: () -> Unit) {
        if ((from !in nodeCoords.indices) || (to !in nodeCoords.indices)) {
            onEnd()
            return
        }
        
        animatingPieceOwner = owner
        isAnimating = true
        
        val startX = nodeCoords[from].first
        val startY = nodeCoords[from].second
        val endX = nodeCoords[to].first
        val endY = nodeCoords[to].second

        moveAnimator.removeAllUpdateListeners()
        moveAnimator.removeAllListeners()
        
        moveAnimator.addUpdateListener { anim ->
            val fraction = anim.animatedValue as Float
            animX = startX + (endX - startX) * fraction
            animY = startY + (endY - startY) * fraction
            invalidate()
        }
        
        moveAnimator.addListener(object : android.animation.AnimatorListenerAdapter() {
            override fun onAnimationEnd(animation: android.animation.Animator) {
                isAnimating = false
                onEnd()
            }
        })
        
        moveAnimator.start()
    }

    fun setSelectedNode(node: Int, targets: IntArray = intArrayOf()) {
        selectedNode = node
        validTargets = targets
        if (targets.isNotEmpty() && !pulseAnimator.isRunning) {
            pulseAnimator.start()
        } else if (targets.isEmpty() && pulseAnimator.isRunning) {
            pulseAnimator.cancel()
            pulseAlpha = 1f
        }
        invalidate()
    }

    override fun onDetachedFromWindow() {
        super.onDetachedFromWindow()
        pulseAnimator.cancel()
        moveAnimator.cancel()
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        if (w <= 0 || h <= 0) return

        val cx = w / 2f
        val cy = h / 2f
        bgGradient = RadialGradient(
            cx, cy, w * 0.7f,
            colNavySurface, colNavyDeep,
            Shader.TileMode.CLAMP
        )

        val radius = w * 0.04f
        pieceGradient = RadialGradient(
            -radius * 0.3f, -radius * 0.3f, radius * 1.2f,
            Color.argb(60, 255, 255, 255),
            Color.argb(0, 0, 0, 0),
            Shader.TileMode.CLAMP
        )
        pieceGradPaint.shader = pieceGradient
        pieceGradPaint.style = Paint.Style.FILL
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val w = width.toFloat()
        val h = height.toFloat()
        val radius = w * 0.04f

        // ── Background: radial gradient ──
        bgPaint.shader = bgGradient
        canvas.drawRect(0f, 0f, w, h, bgPaint)

        // ── Draw previous move trail ──
        if (previousMoveFrom in nodeCoords.indices && previousMoveTo in nodeCoords.indices) {
            val (fx, fy) = nodeCoords[previousMoveFrom]
            val (tx, ty) = nodeCoords[previousMoveTo]
            canvas.drawLine(fx * w, fy * h, tx * w, ty * h, trailPaint)
        }

        // ── Draw edges (brass lines) ──
        for (i in adj.indices) {
            val (x1, y1) = nodeCoords[i]
            for (neighbor in adj[i]) {
                if (neighbor > i) {
                    val (x2, y2) = nodeCoords[neighbor]
                    canvas.drawLine(x1 * w, y1 * h, x2 * w, y2 * h, linePaint)
                }
            }
        }

        val currentPlayer = gameEngine?.getCurrentPlayer() ?: 0

        // ── Draw nodes and pieces ──
        for (i in nodeCoords.indices) {
            val (x, y) = nodeCoords[i]
            val nx = x * w
            val ny = y * h

            // Skip drawing the piece at 'previousMoveTo' if it's currently animating to there
            // But actually, game state is updated BEFORE animation in my current logic.
            // So we need to hide the piece at 'to' while animating.
            val owner = gameEngine?.getNodeOwner(i) ?: -1
            
            if (isAnimating && i == previousMoveTo) {
                // Draw base node dot while piece is animating towards this node
                canvas.drawCircle(nx, ny, radius * 0.35f, nodeDotPaint)
                continue
            }

            if (owner < 0) {
                // Empty node dot
                canvas.drawCircle(nx, ny, radius * 0.35f, nodeDotPaint)
            } else {
                drawPiece(canvas, nx, ny, radius, owner, owner == currentPlayer, i)
            }

            // ── Selection ring (dashed yellow) ──
            if (i == selectedNode) {
                canvas.drawCircle(nx, ny, radius * 1.3f, selectionPaint)
            }

            // ── Valid target glow (pulsing green ring) ──
            if (validTargets.contains(i)) {
                targetPaint.alpha = (pulseAlpha * 255).toInt()
                canvas.drawCircle(nx, ny, radius * 1.3f, targetPaint)
                targetPaint.alpha = 255
            }
        }

        // ── Draw animating piece ──
        if (isAnimating) {
            drawPiece(canvas, animX * w, animY * h, radius, animatingPieceOwner, true, -1)
        }
    }

    private fun drawPiece(canvas: Canvas, nx: Float, ny: Float, radius: Float, owner: Int, isInteractive: Boolean, nodeIndex: Int) {
        val piecePaint: Paint
        if (isInteractive) {
            piecePaint = if (owner == 0) p1Paint else p2Paint

            // Halo for pieces that can move (only if not animating)
            if (!isAnimating && nodeIndex != -1) {
                val captures = gameEngine?.getValidCaptures(nodeIndex) ?: intArrayOf()
                val moves = gameEngine?.getValidMoves(nodeIndex) ?: intArrayOf()
                if (captures.isNotEmpty() || moves.isNotEmpty()) {
                    canvas.drawCircle(nx, ny, radius * 1.6f, haloPaint)
                }
            }
        } else {
            piecePaint = if (owner == 0) p1DimPaint else p2DimPaint
        }

        // Drop shadow
        canvas.drawCircle(nx + 3f, ny + 3f, radius, shadowPaint)

        // Main piece body
        canvas.drawCircle(nx, ny, radius, piecePaint)

        // Radial gradient overlay for 3D look (translated shader)
        shaderMatrix.setTranslate(nx, ny)
        pieceGradient?.setLocalMatrix(shaderMatrix)
        canvas.drawCircle(nx, ny, radius, pieceGradPaint)

        // Specular highlight (small dot top-left)
        canvas.drawCircle(
            nx - radius * 0.25f,
            ny - radius * 0.25f,
            radius * 0.25f,
            specularPaint
        )
    }

    fun triggerHaptic() {
        performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY)
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action == MotionEvent.ACTION_DOWN) {
            val w = width.toFloat()
            val h = height.toFloat()
            // ~30dp invisible hit area
            val threshold = w * 0.12f

            var closestNode = -1
            var minDistance = Float.MAX_VALUE

            for (i in nodeCoords.indices) {
                val (nx, ny) = nodeCoords[i]
                val dx = event.x - nx * w
                val dy = event.y - ny * h
                val dist = sqrt(dx * dx + dy * dy)
                if (dist < threshold && dist < minDistance) {
                    minDistance = dist
                    closestNode = i
                }
            }

            if (closestNode != -1) {
                onNodeClickListener?.onNodeClick(closestNode)
                performClick()
                return true
            }
        }
        return super.onTouchEvent(event)
    }

    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
