---
name: oland-game-sdk
description: Build, modify, or debug ESP32-S3 games using the Öland C++ Handheld SDK (sdk::Game, auto-discovery, Wokwi, hardware targets, and RGB565 sprites). Use when adding a new game, editing existing games under FinalProject/src/games/, or converting pixel assets.
---

# Öland C++ Handheld Game SDK Workflow

Follow these instructions whenever adding or modifying games in `FinalProject/`.

## 1. Folder Structure & Auto-Discovery
Every game lives in its own folder under `FinalProject/src/games/<game_name>/`:
```text
FinalProject/src/games/<game_name>/
├── <GameName>Game.h         # Subclass of sdk::Game
├── <GameName>Game.cpp       # Optional implementation file
└── assets/
    ├── icon.h               # 16x16 PROGMEM RGB565 Main Menu icon
    └── sprites.h            # Optional game sprites
```
- **Never edit `FinalProject/src/games/GameList.h` by hand.** `FinalProject/scripts/discover_games.py` regenerates it automatically before every PlatformIO build.
- Folders named `template` or prefixed with `_`, or folders containing a `.disabled` file, are automatically skipped.

## 2. Game Lifecycle & Coding Rules
1. Subclass `sdk::Game` (`#include "../../sdk/Game.h"` and `"../../sdk/Console.h"`).
2. Implement `title()`, `icon()`, `onEnter(sdk::Console&)`, `onUpdate(sdk::Console&, float dt)`, and `onRender(sdk::Console&)`.
3. **Never call `delay()` inside `onUpdate()` or `onRender()`.** Use accumulated `dt` timers so input polling and `sdk::BTN_HOME` exit stay instant.
4. **Avoid heap allocation in `onRender()`.** Store sprites in `PROGMEM` (`sdk::Sprite`).
5. Use the default offscreen 320×240 RGB565 framebuffer (`usesFramebuffer() == true`) for action/animated games to guarantee zero flicker. Only override `usesFramebuffer() { return false; }` for static turn-based/board games that redraw selectively.
6. Keep all game state as class members (avoid globals that could collide across games).

## 3. Generating Sprites & Icons
- **CLI:**
  ```bash
  python FinalProject/convert_image.py icon.png --icon --name MY_ICON -o FinalProject/src/games/<game_name>/assets/icon.h
  python FinalProject/convert_image.py sprite.png --sdk --name HERO_SPRITE -W 24 -H 24 -o FinalProject/src/games/<game_name>/assets/hero.h
  ```
- **Browser:** Use `FinalProject/tools/sprite-studio.html` or `OlandSite` `/studio`.

## 4. Build & Verify
Always verify both targets compile cleanly when touching shared SDK code or game headers:
```bash
pio run -d FinalProject -e wokwi
pio run -d FinalProject -e hardware
```
Do **not** enable `-DENABLE_AUDIO=1` in `[env:hardware]` unless a flyback diode/transistor driver is confirmed installed on `GPIO 7` (see `HARDWARE_REVIEW.md`).
