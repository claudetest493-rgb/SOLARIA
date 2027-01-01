# SOLARIA — Godot 4

A mobile-first third-person 3D exploration prototype built with Godot 4 and GDScript.

## Open on Android
1. Install the official Godot Editor Android app: https://godotengine.org/download/android/
2. Download this repository as a ZIP and extract it.
3. Import the folder containing `project.godot` in Godot Editor.
4. Open and run `scenes/main.tscn`.

## Current gameplay
- Third-person explorer with keyboard and touch movement.
- Drag on the right half of the screen to rotate the camera; drag on the left to move.
- Collect 12 glowing sky crystals.
- Free six wandering light spirits using the magic pulse button (E on desktop).
- Activate the ancient gate by collecting at least six crystals and freeing three spirits.
- Local progress save in `user://solaria_save.cfg`.
- Stylized meadow, lake, forest, flower patches, rocks, gate, glow effects and animated character limbs.

## Export builds
GitHub Actions workflow **SOLARIA Godot exports** attempts to produce:
- Android arm64 APK
- Windows x86_64 EXE

Run it from the Actions tab with **Run workflow**, or push a project change to `main`.
Artifacts are temporary build outputs and expire after 14 days. The Windows artifact is packaged as a ZIP containing `SOLARIA.exe`; the Android artifact is `SOLARIA.apk`. Android signing currently uses the debug export configuration; a Play Store release needs a private release keystore and signing setup.

## Important
This is a playable-prototype codebase, not a finished commercial game. Builds must pass CI and then be installed and tested on real devices before claiming device compatibility.
