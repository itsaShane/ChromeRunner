# ChromeRunner

A minimalist, two-tone, pixel-art side-scrolling endless runner for Android, built with Godot 4.

## Play

- **Tap / click / Space / W / Up** — jump (release early for a shorter hop)
- Survive as long as you can; speed increases over time
- Best score is saved on device

## Run in the editor

1. Install [Godot 4.2+](https://godotengine.org/) (Standard edition, not .NET)
2. Open this folder as a project (or run `godot --path .`)
3. Press **F5**

Internal resolution is 320x180, stretched with nearest-neighbor filtering for crisp chunky pixels.

## Export to Android

1. In Godot: **Project > Export**, select the **Android** preset
2. Install the Android export templates (Editor > Manage Export Templates) and an Android SDK with a debug keystore
3. **Export Project** to `build/chrome-runner.apk`, then sideload onto a device

## Project layout

- `scenes/` — main, player, obstacle scenes
- `scripts/` — game logic (all sprites are generated at runtime from pixel maps, no binary assets)
- `export_presets.cfg` — Android export configuration
