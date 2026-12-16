package hu.aidgames.aidengine.testbed

import android.view.Surface
import android.content.res.AssetManager

/**
 * Thin JNI boundary. All gameplay and rendering code lives in AID Engine (C++20).
 */
class NativeBridge {
    external fun nativeStart(surface: Surface, assets: AssetManager, customLevelJson: String, customTextureDirectory: String, customLevelsDirectory: String): Boolean
    external fun nativeStop()
    external fun nativeSelectWeapon(weaponIndex: Int)
    external fun nativeSetPaused(paused: Boolean)
    external fun nativeTouch(pointerId: Int, x: Float, y: Float, down: Boolean)
    external fun nativeClearTouches()
    external fun nativeKey(keyCode: Int, down: Boolean)
    external fun nativeGamepadAxis(axis: Int, value: Float)
    external fun nativeSetControlLayout(
        moveLeft: Float, moveTop: Float, moveRight: Float, moveBottom: Float,
        attackX: Float, attackY: Float, attackRadius: Float,
        sprintX: Float, sprintY: Float, sprintRadius: Float,
        reloadX: Float, reloadY: Float, reloadRadius: Float,
        joystickRadiusScale: Float, joystickSensitivity: Float
    )

    companion object {
        init {
            System.loadLibrary("native-lib")
        }
    }
}
