# SOLARIA — The Lost Colors

A colorful third-person 3D cartoon adventure built in C++.

## Current playable foundation
- Third-person follow camera and keyboard movement.
- Stylized meadow, rolling terrain, trees, distant hills and collectible crystals.
- 60 FPS target and a simple exploration HUD.
- Windows build workflow through GitHub Actions.

## Build on Windows
Install CMake and a C++ compiler, then run:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The project downloads raylib 5.5 at configure time. The game itself is C++ and uses raylib as a lightweight graphics/input/audio library, not a full game editor/engine.

## Controls
WASD or arrow keys to move. Walk close to glowing crystals to collect them.

## Status
Early playable foundation. Android packaging, touch controls, richer characters, animation, sound, quests, save data and expanded environments are not yet implemented.
