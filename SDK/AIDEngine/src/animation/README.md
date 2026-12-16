# AID AnimationPlayer

`AnimationPlayer` is a platform-independent animation timeline. It does not depend on OpenGL, Android, or a particular game. The renderer supplies the sprite-sheet row (for example, facing direction), while the clip supplies frame-column indices.

```cpp
constexpr std::uint16_t walkFrames[] = {0, 1, 2, 3};
const aid2d::AnimationClip walk{walkFrames, 4, 0.12f, true};

player.play(walk, true);
player.update(fixedDeltaSeconds);
const std::uint16_t column = player.frame();
```

Use `looping=false` for one-shot clips such as attacks, hit reactions, and death animations. The `AnimationClip` and its frame array must outlive the `AnimationPlayer` reference to them; static clip definitions are recommended for built-in character animations.

The current `player.png` is a 4x4 sheet (four facing rows, four frame columns). Idle, Walk, Run, and Attack currently use different timing/playback behavior over the available frames. Distinct attack poses require a future expanded sprite asset.
