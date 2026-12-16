# InputSystem

`InputSystem` is a platform-independent C++ input-state module. It does not include Android headers. The Android `NativeGameView` collects platform events, translates Android key codes into stable engine key IDs, and forwards them through `NativeBridge`/JNI. The engine consumes `InputSnapshot` on its fixed-update thread.

## Current P0.9 controls

- Touch: left virtual joystick and right attack button; up to ten tracked touch pointers.
- Keyboard: WASD and D-pad for movement; Space, Z, Enter, and gamepad A for attack.
- Android joystick: left stick X/Y axes with an 18% dead zone.
- Attack state: held, pressed edge, and released edge.

## Threading contract

All public methods are synchronized internally. UI/JNI event producers may call `touch`, `setKey`, `setGamepadAxis`, and `clear` while the native fixed-update thread reads `snapshot`. Call `finishUpdate` after consuming edge-triggered actions in a fixed update.

## Porting to another game

Copy this directory into the target native project and add `InputSystem.cpp` to its CMake target. Keep the platform event adapter separate; another game can provide SDL, desktop, or another mobile adapter without changing this module.
