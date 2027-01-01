# SOLARIA ENGINELESS

A from-scratch C++ game project. No Unity, Godot, or Raylib.

## Targets
- Windows: native Win32 application.
- Android: Android NDK native C++ layer (scaffold is being added).
- Shared gameplay code lives in `engine/core`.

## Current milestone
This repository has been reset from the former Godot prototype. The first milestone establishes the portable game core and a native Windows window. It is **not yet a finished game or a 200 MB build**.

## Build on Windows
Install Visual Studio 2022 with the Desktop development with C++ workload, then:
```powershell
cmake -S . -B build
cmake --build build --config Release
```

The 200 MB target is a content budget for real environments, models, textures, animation, and audio—not filler files. Android packaging and gameplay rendering will be added in later milestones.
