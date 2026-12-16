package hu.aidgames.aidengine.testbed

import android.content.Context
import android.view.MotionEvent
import android.view.KeyEvent
import android.view.InputDevice
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.util.AttributeSet

/**
 * Android surface and touch adapter only. The native engine owns the render loop.
 */
class NativeGameView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
    defStyleAttr: Int = 0
) : SurfaceView(context, attrs, defStyleAttr), SurfaceHolder.Callback {
    private val bridge = NativeBridge()
    private var nativeStarted = false
    private var activityResumed = false
    private var pendingControlLayout: FloatArray? = null

    init {
        holder.addCallback(this)
        isFocusable = true
        isFocusableInTouchMode = true
    }

    fun selectWeapon(index: Int) { if (nativeStarted) bridge.nativeSelectWeapon(index) }
    fun setGamePaused(paused: Boolean) { if (nativeStarted) bridge.nativeSetPaused(paused) }

    fun configureControlLayout(
        moveLeft: Float, moveTop: Float, moveRight: Float, moveBottom: Float,
        attackX: Float, attackY: Float, attackRadius: Float,
        sprintX: Float, sprintY: Float, sprintRadius: Float,
        reloadX: Float, reloadY: Float, reloadRadius: Float,
        joystickRadiusScale: Float, joystickSensitivity: Float
    ) {
        val values = floatArrayOf(
            moveLeft, moveTop, moveRight, moveBottom,
            attackX, attackY, attackRadius,
            sprintX, sprintY, sprintRadius,
            reloadX, reloadY, reloadRadius, joystickRadiusScale, joystickSensitivity
        )
        pendingControlLayout = values
        if (nativeStarted) applyPendingControlLayout()
    }

    fun onHostResume() {
        activityResumed = true
        startIfReady()
    }

    fun onHostPause() {
        activityResumed = false
        stopNative()
    }

    override fun surfaceCreated(holder: SurfaceHolder) {
        requestFocus()
        startIfReady()
    }

    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        // Surface is recreated on size/orientation changes; native EGL is restarted safely.
        if (nativeStarted) {
            stopNative()
            startIfReady()
        }
    }

    override fun surfaceDestroyed(holder: SurfaceHolder) {
        stopNative()
    }

    private fun startIfReady() {
        if (!activityResumed || !holder.surface.isValid || nativeStarted) return
        val activity = context as? android.app.Activity
        val customPath = activity?.intent?.getStringExtra("custom_level_path")
        val customJson = if (!customPath.isNullOrBlank()) {
            try {
                val file = java.io.File(customPath).canonicalFile
                val allowedRoot = java.io.File(context.filesDir, "levels").canonicalFile
                require(file.path.startsWith(allowedRoot.path + java.io.File.separator)) {
                    "Custom level path is outside the levels directory"
                }
                require(file.isFile && file.canRead()) { "Custom level file is missing or unreadable" }
                require(file.length() in 1L..(2L * 1024L * 1024L)) { "Custom level JSON is empty or exceeds 2 MiB" }
                file.readText(Charsets.UTF_8).also { json ->
                    require(json.isNotBlank()) { "Custom level JSON is empty" }
                }
            } catch (e: Exception) {
                android.util.Log.e("DoomEngine", "Cannot read custom level: ${e.message}", e)
                android.widget.Toast.makeText(context, "Level load failed: ${e.message}", android.widget.Toast.LENGTH_LONG).show()
                return
            }
        } else ""
        val textureDirectory = java.io.File(context.filesDir, "editor_textures").absolutePath
        val levelsDirectory = java.io.File(context.filesDir, "levels").absolutePath
        nativeStarted = bridge.nativeStart(holder.surface, context.assets, customJson, textureDirectory, levelsDirectory)
        if (nativeStarted) {
            applyPendingControlLayout()
        } else {
            android.util.Log.e("DoomEngine", "Native engine startup failed. Check LevelLoader/renderer logs.")
            android.widget.Toast.makeText(context, "Engine startup failed. Check DoomEngine log.", android.widget.Toast.LENGTH_LONG).show()
        }
    }

    private fun applyPendingControlLayout() {
        val v = pendingControlLayout ?: return
        bridge.nativeSetControlLayout(
            v[0], v[1], v[2], v[3], v[4], v[5], v[6],
            v[7], v[8], v[9], v[10], v[11], v[12], v[13], v[14]
        )
    }

    private fun stopNative() {
        if (nativeStarted) {
            bridge.nativeClearTouches()
            bridge.nativeStop()
            nativeStarted = false
        }
    }

    fun forwardTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN,
            MotionEvent.ACTION_POINTER_DOWN,
            MotionEvent.ACTION_MOVE -> {
                for (i in 0 until event.pointerCount) {
                    bridge.nativeTouch(
                        event.getPointerId(i),
                        event.getX(i),
                        event.getY(i),
                        true
                    )
                }
            }
            MotionEvent.ACTION_UP,
            MotionEvent.ACTION_POINTER_UP -> {
                val index = event.actionIndex
                bridge.nativeTouch(
                    event.getPointerId(index),
                    event.getX(index),
                    event.getY(index),
                    false
                )
            }
            MotionEvent.ACTION_CANCEL -> bridge.nativeClearTouches()
        }
        return true
    }

    // Touch input is owned by HudOverlayView from activity_main.xml.
    // Returning false lets the XML overlay receive and forward the full multi-touch stream.
    override fun onTouchEvent(event: MotionEvent): Boolean = false

    // Stable engine key IDs; Android key codes are translated at this adapter boundary.
    private fun toEngineKey(keyCode: Int): Int? {
        return when (keyCode) {
            KeyEvent.KEYCODE_W, KeyEvent.KEYCODE_DPAD_UP -> 0 // MoveUp
            KeyEvent.KEYCODE_S, KeyEvent.KEYCODE_DPAD_DOWN -> 1 // MoveDown
            KeyEvent.KEYCODE_A, KeyEvent.KEYCODE_DPAD_LEFT -> 2 // MoveLeft
            KeyEvent.KEYCODE_D, KeyEvent.KEYCODE_DPAD_RIGHT -> 3 // MoveRight
            KeyEvent.KEYCODE_SPACE, KeyEvent.KEYCODE_Z,
            KeyEvent.KEYCODE_ENTER, KeyEvent.KEYCODE_BUTTON_A -> 4 // Attack
            KeyEvent.KEYCODE_SHIFT_LEFT, KeyEvent.KEYCODE_SHIFT_RIGHT,
            KeyEvent.KEYCODE_BUTTON_B -> 5 // Sprint
            KeyEvent.KEYCODE_R, KeyEvent.KEYCODE_BUTTON_X -> 6 // Reload
            else -> null
        }
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent): Boolean {
        val engineKey = toEngineKey(keyCode) ?: return super.onKeyDown(keyCode, event)
        bridge.nativeKey(engineKey, true)
        return true
    }

    override fun onKeyUp(keyCode: Int, event: KeyEvent): Boolean {
        val engineKey = toEngineKey(keyCode) ?: return super.onKeyUp(keyCode, event)
        bridge.nativeKey(engineKey, false)
        return true
    }

    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        val isGamepad = (event.source and InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
        if (isGamepad && event.action == MotionEvent.ACTION_MOVE) {
            bridge.nativeGamepadAxis(0, event.getAxisValue(MotionEvent.AXIS_X))
            bridge.nativeGamepadAxis(1, event.getAxisValue(MotionEvent.AXIS_Y))
            bridge.nativeGamepadAxis(2, event.getAxisValue(MotionEvent.AXIS_Z))
            bridge.nativeGamepadAxis(3, event.getAxisValue(MotionEvent.AXIS_RZ))
            val hatX = event.getAxisValue(MotionEvent.AXIS_HAT_X)
            val hatY = event.getAxisValue(MotionEvent.AXIS_HAT_Y)
            if (kotlin.math.abs(hatX) > 0.1f || kotlin.math.abs(hatY) > 0.1f) {
                bridge.nativeGamepadAxis(0, hatX)
                bridge.nativeGamepadAxis(1, hatY)
            }
            return true
        }
        return super.onGenericMotionEvent(event)
    }

}
