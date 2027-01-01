# SOLARIA — The Lost Colors

A colorful third-person 3D cartoon adventure written in C++17.

## Playable foundation
- Third-person follow camera and keyboard movement.
- Large stylized meadow with rolling color variation, flowers, forest trees, distant hills and floating islands.
- Daylight cycle, collectible glowing crystals, wandering magical wisps and a magic pulse to free them.
- An ancient gate opens after all meadow crystals and wisps are restored, giving exploration a clear ending goal.
- Offline save data remembers collected crystals and freed wisps between launches.
- Sprinting is available with Left Shift on keyboard; the forest tree count is reduced for smoother rendering.
- The hero has a gentle idle bounce and walking limb animation; the meadow includes a pond, mushrooms and scattered rocks.
- Exploration HUD and a 60 FPS target.
- Windows release build is automated with GitHub Actions.

## Build on Windows
Install CMake and a C++ compiler, then run:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

CMake downloads raylib 5.5 during configuration. Raylib is a lightweight graphics, input and audio library; this project does not use Unity or Unreal.

## Controls
- WASD / arrow keys: move.
- Space / left mouse click: magic pulse.
- Android touch: drag in the lower-left virtual joystick to move; tap the lower-right magic button to pulse.
- Walk close to crystals to collect them; approach wisps and use the pulse to free them.

## Current development status
The Windows CMake build has succeeded in GitHub Actions. The game is still an early playable prototype, not a finished commercial-scale open world. Android APK packaging still needs a dedicated Android toolchain workflow and device testing. Touch joystick input, a lower-right magic button, and right-side swipe camera control are included in the shared game code; character animation, sound design, quests, save data, and additional regions remain in development.
