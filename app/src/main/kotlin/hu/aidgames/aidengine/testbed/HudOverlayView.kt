package hu.aidgames.aidengine.testbed

import android.content.Context
import android.util.AttributeSet
import android.view.MotionEvent
import android.widget.FrameLayout
import android.view.View
import kotlin.math.hypot

/**
 * XML-declared HUD root. It owns joystick artwork and the crosshair view while
 * forwarding the original multi-touch stream to the native InputSystem.
 */
class HudOverlayView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
    defStyleAttr: Int = 0
) : FrameLayout(context, attrs, defStyleAttr) {
    private var touchForwarder: ((MotionEvent) -> Boolean)? = null
    private var movementPointerId: Int = MotionEvent.INVALID_POINTER_ID
    private var moveZone: View? = null
    private var joystickKnob: View? = null
    private var joystickRadiusPx: Float = 0f
    private var knobHomeX: Float = 0f
    private var knobHomeY: Float = 0f

    init {
        isClickable = true
        isFocusable = true
        clipChildren = false
        clipToPadding = false
    }

    fun bindTouchForwarder(forwarder: (MotionEvent) -> Boolean) {
        touchForwarder = forwarder
    }

    override fun onFinishInflate() {
        super.onFinishInflate()
        moveZone = findViewById(R.id.move_zone)
        joystickKnob = findViewById(R.id.joystick_knob)
        moveZone?.post { resetJoystick() }
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        post { resetJoystick() }
    }

    private fun resetJoystick() {
        val zone = moveZone ?: return
        val knob = joystickKnob ?: return
        if (zone.width <= 0 || zone.height <= 0 || knob.width <= 0 || knob.height <= 0) return
        knobHomeX = (zone.width - knob.width) * 0.5f
        knobHomeY = (zone.height - knob.height) * 0.5f
        joystickRadiusPx = (minOf(zone.width, zone.height) * 0.39f - knob.width * 0.5f).coerceAtLeast(1f)
        knob.x = knobHomeX
        knob.y = knobHomeY
    }

    private fun updateJoystick(x: Float, y: Float) {
        val zone = moveZone ?: return
        val knob = joystickKnob ?: return
        if (zone.width <= 0 || zone.height <= 0) return
        val localX = x - zone.x
        val localY = y - zone.y
        val centerX = zone.width * 0.5f
        val centerY = zone.height * 0.5f
        var dx = localX - centerX
        var dy = localY - centerY
        val distance = hypot(dx, dy)
        val limit = joystickRadiusPx.coerceAtLeast(1f)
        if (distance > limit) {
            val scale = limit / distance
            dx *= scale
            dy *= scale
        }
        knob.x = knobHomeX + dx
        knob.y = knobHomeY + dy
    }

    private fun isInsideMoveZone(x: Float, y: Float): Boolean {
        val zone = moveZone ?: return false
        return x >= zone.x && x <= zone.x + zone.width &&
            y >= zone.y && y <= zone.y + zone.height
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val index = event.actionIndex
                if (movementPointerId == MotionEvent.INVALID_POINTER_ID &&
                    isInsideMoveZone(event.getX(index), event.getY(index))) {
                    movementPointerId = event.getPointerId(index)
                    updateJoystick(event.getX(index), event.getY(index))
                }
            }
            MotionEvent.ACTION_MOVE -> {
                if (movementPointerId != MotionEvent.INVALID_POINTER_ID) {
                    val index = event.findPointerIndex(movementPointerId)
                    if (index >= 0) updateJoystick(event.getX(index), event.getY(index))
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                val index = event.actionIndex
                if (event.getPointerId(index) == movementPointerId) {
                    movementPointerId = MotionEvent.INVALID_POINTER_ID
                    resetJoystick()
                }
            }
            MotionEvent.ACTION_CANCEL -> {
                movementPointerId = MotionEvent.INVALID_POINTER_ID
                resetJoystick()
            }
        }
        touchForwarder?.invoke(event)
        return true
    }
}
