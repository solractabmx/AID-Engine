package hu.aidgames.aidengine.testbed

import android.app.Activity
import android.os.Bundle
import android.view.View
import android.view.Window
import android.view.WindowManager
import android.content.pm.ActivityInfo

class GameActivity : Activity() {
    private lateinit var gameView: NativeGameView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
        window.requestFeature(Window.FEATURE_NO_TITLE)
        window.setFlags(
            WindowManager.LayoutParams.FLAG_FULLSCREEN,
            WindowManager.LayoutParams.FLAG_FULLSCREEN
        )
        setContentView(R.layout.activity_game)
        gameView = findViewById(R.id.game_surface)
        val weaponSlotIds = intArrayOf(R.id.weapon_slot_0, R.id.weapon_slot_1, R.id.weapon_slot_2, R.id.weapon_slot_3, R.id.weapon_slot_4)
        weaponSlotIds.forEachIndexed { index, id ->
            findViewById<View>(id).setOnClickListener {
                gameView.selectWeapon(index)
                val weaponNames = arrayOf("SERVICE PISTOL", "BOLT-ACTION RIFLE", "SUBMACHINE GUN", "COMBAT SHOTGUN", "COMBAT KNIFE")
                findViewById<android.widget.TextView>(R.id.weapon_label).text = weaponNames[index]
                weaponSlotIds.forEachIndexed { slot, slotId ->
                    findViewById<android.widget.ImageView>(slotId).setImageResource(
                        if (slot == index) R.drawable.mc_hotbar_selected else R.drawable.mc_hotbar_slot
                    )
                }
            }
        }

        var gamePaused = false
        findViewById<android.widget.Button>(R.id.pause_game).setOnClickListener { button ->
            gamePaused = !gamePaused
            gameView.setGamePaused(gamePaused)
            (button as android.widget.Button).text = if (gamePaused) "RESUME" else "PAUSE"
        }
        val root = findViewById<HudOverlayView>(R.id.game_root)
        root.bindTouchForwarder { event -> gameView.forwardTouchEvent(event) }
        root.addOnLayoutChangeListener { _, _, _, _, _, _, _, _, _ ->
            applyXmlControlLayout(root)
        }
        root.post { applyXmlControlLayout(root) }

        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            )
    }

    private fun applyXmlControlLayout(root: View) {
        if (root.width <= 0 || root.height <= 0) return
        val move = findViewById<View>(R.id.move_zone)
        val attack = findViewById<View>(R.id.attack_control)
        val sprint = findViewById<View>(R.id.sprint_control)
        val reload = findViewById<View>(R.id.reload_control)

        fun bounds(view: View): FloatArray {
            val x = view.x
            val y = view.y
            return floatArrayOf(x, y, view.width.toFloat(), view.height.toFloat())
        }
        val m = bounds(move)
        val a = bounds(attack)
        val s = bounds(sprint)
        val r = bounds(reload)
        val minSide = minOf(root.width, root.height).toFloat().coerceAtLeast(1f)
        val moveRightPx = minOf(m[0] + m[2], root.width * 0.50f)
        fun cx(b: FloatArray) = (b[0] + b[2] * 0.5f) / root.width
        fun cy(b: FloatArray) = (b[1] + b[3] * 0.5f) / root.height
        fun radius(b: FloatArray) = (minOf(b[2], b[3]) * 0.5f) / minSide

        gameView.configureControlLayout(
            (m[0] / root.width).coerceIn(0f, 1f),
            (m[1] / root.height).coerceIn(0f, 1f),
            (moveRightPx / root.width).coerceIn(0f, 1f),
            ((m[1] + m[3]) / root.height).coerceIn(0f, 1f),
            cx(a), cy(a), radius(a),
            cx(s), cy(s), radius(s),
            cx(r), cy(r), radius(r),
            resources.getInteger(R.integer.joystick_radius_permille) / 1000f,
            resources.getInteger(R.integer.joystick_sensitivity_percent) / 100f
        )
    }

    override fun onResume() {
        super.onResume()
        if (::gameView.isInitialized) gameView.onHostResume()
    }

    override fun onPause() {
        if (::gameView.isInitialized) gameView.onHostPause()
        super.onPause()
    }
}
