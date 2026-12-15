# PROGRESS.md — Öland Development Log

> Running chronological log of hardware, firmware, website, and research milestones. AI coding agents and team members should append a new entry at the top of the log after each meaningful code or documentation change.

### Entry Template
```markdown
## YYYY-MM-DD — Short Title
- **Author / Agent:** Name
- **Area:** Firmware | OlandSite | Hardware/PCB | Docs/Research
- **Changes:** What was added, fixed, or refactored
- **Files:** Key files touched
- **Verification:** Commands run (`pio run`, `npm run build`, hardware test, etc.)
```

---

## 2026-12-15 — Course Deliverables, Project Docs & README Overhaul
- **Author / Agent:** Ethan Quigley + AI Assistant
- **Area:** Docs/Research
- **Changes:**
  - Rewrote root `README.md` with Öland overview, live site URL (`https://olandgames.vercel.app`), all 6 built-in games, hardware specs & pinout, PlatformIO commands, `OlandSite` setup, and verified repository links.
  - Organized legacy root web prototype files and moved icons into `Assets/` (`63b05cd`).
  - Added missing MTEC 3200 Project 2 documentation structure based on `ExampleFolderStructure.md`: `PRD.md`, `AGENTS.md`, `PROGRESS.md`, `reflection.md`, `.github/skills/`, and `MTEC 3200/docs/` artifacts (`platform-decision.md`, `storyboard-feedback-P2.md`, `usability-test-P1.md`, `system-diagram.png`, `wireframes.jpg`).
- **Files:** `README.md`, `PRD.md`, `AGENTS.md`, `PROGRESS.md`, `reflection.md`, `.github/skills/*`, `MTEC 3200/docs/*`
- **Verification:** Verified all relative Markdown links and asset files exist on disk.

## 2026-12-15 — Final Presentation & Site Polish
- **Author / Agent:** Ethan Quigley
- **Area:** OlandSite | Docs/Research
- **Changes:**
  - Updated `MTEC 3200/Final Presentation/Oland_Final_Presentation.html` and exported refreshed 11-slide PDF and PNG slide renders (`slides/slide-1.png`–`slide-11.png`).
  - Updated `OlandSite` favicon/icons (`apple-icon.png`, `favicon.ico`, `icon.svg`) and live site copy (`65b342d`, `0f3aa31`, `ac6284d`, `88dedb2`).
- **Files:** `MTEC 3200/Final Presentation/*`, `OlandSite/src/app/*`
- **Verification:** Deployed live to `https://olandgames.vercel.app`.

## 2026-12-11 — Physical PCB SPI MOSI Jumper Fix
- **Author / Agent:** Ethan Quigley
- **Area:** Firmware | Hardware/PCB
- **Changes:**
  - Updated `FinalProject/src/sdk/BoardConfig.h` hardware target to route `TFT_MOSI` to `GPIO 46` (matching physical PCB jumper wire fix) and `TFT_SPI_FREQ` to `16 MHz` for rock-solid display stability (`cdc8bf7`).
- **Files:** `FinalProject/src/sdk/BoardConfig.h`
- **Verification:** Flashed and verified display output on physical Öland hardware.

## 2026-12-08 — Next.js Companion Site, Sprite Studio & Hardware Diagnostics
- **Author / Agent:** Ethan Quigley & August
- **Area:** OlandSite | Firmware | Docs/Research
- **Changes:**
  - Built full Next.js 15 companion platform in `OlandSite/` (`23f4343`): interactive Three.js 3D hardware viewer (`OlandModelViewer.tsx`), `/assemble` guide with BOM checklist and `esptool-js` Web Serial USB-C flasher (`WebSerialFlasher.tsx`), `/program` SDK docs, and `/games` Games Hub with Supabase + JSON fallback (`gamesStore.ts`, `supabase/schema.sql`).
  - Integrated browser **Sprite Studio** directly into `/studio` (`SpriteStudioClient.tsx`) (`36a1d26`).
  - Added hardware diagnostic test firmware (`FinalProject/tools/diag/diag_main.cpp`) and `[env:diag]` target in `platformio.ini` (`74a3a16`).
  - Added prototype testing notes scaffold (`MTEC 3200/Interviews/Prototype Testing.md`) (`5aec02f`).
- **Files:** `OlandSite/**`, `FinalProject/tools/diag/diag_main.cpp`, `FinalProject/platformio.ini`, `MTEC 3200/Interviews/Prototype Testing.md`
- **Verification:** Verified Next.js build and deployed to Vercel; ran hardware diagnostics on physical ESP32-S3.

## 2026-12-01 to 2026-12-03 — Crypt Crawl Roguelike, Settings Menu & Audio Safety
- **Author / Agent:** Ethan Quigley
- **Area:** Firmware
- **Changes:**
  - Built **Crypt Crawl** (`FinalProject/src/games/roguelike/`) featuring procedural 32×24 dungeon floors, torchlight FOV, bump combat, minimap, custom sprite assets, and persistent NVS high scores (`1461936`, `c74d3e0`).
  - Improved Pocket Chess UI/gameplay (`1e8f065`), added interactive `SettingsMenu` (`3c43a01`), and disabled hardware piezo output by default until flyback diode protection is fitted (`e579722`).
- **Files:** `FinalProject/src/games/roguelike/*`, `FinalProject/src/games/chess/*`, `FinalProject/src/SettingsMenu.*`, `FinalProject/platformio.ini`
- **Verification:** Compiled and tested in Wokwi simulator (`pio run -d FinalProject -e wokwi`).

## 2026-11-24 — Major Firmware v2.0 Refactor: C++ Handheld SDK, Auto-Discovery & +2 Arcade Games
- **Author / Agent:** Ethan Quigley & August
- **Area:** Firmware | OlandSite
- **Changes:**
  - Refactored monolithic `main.cpp` into a modular C++ Handheld SDK (`FinalProject/src/sdk/`: `BoardConfig`, `Console`, `Display`, `Input`, `Audio`, `Settings`, `Game`, `GameRegistry`, `Sprite`) with a flicker-free 320×240 RGB565 offscreen framebuffer (`e165e6d`).
  - Added `scripts/discover_games.py` pre-build script to auto-generate `GameList.h` from `src/games/*/`.
  - Added `src/games/template/`, `snake/SnakeGame.h`, `star_blaster/StarBlasterGame.h`, `docs/DEV_GUIDE.md`, and standalone `tools/sprite-studio.html`.
  - Added animated Main Menu UI (`7a12547`) and initial website skeleton (`b9aca7f`).
- **Files:** `FinalProject/src/sdk/*`, `FinalProject/src/games/*`, `FinalProject/scripts/discover_games.py`, `FinalProject/tools/sprite-studio.html`, `FinalProject/docs/DEV_GUIDE.md`
- **Verification:** Built and tested all games in Wokwi (`pio run -d FinalProject -e wokwi`).

## 2026-10-27 to 2026-11-10 — MTEC 3200 User Research, Synthesis, Storyboard & MVP
- **Author / Agent:** Ethan Quigley & August
- **Area:** Docs/Research | Firmware | Hardware/PCB
- **Changes:**
  - Authored `HARDWARE_REVIEW.md` and `DebugingScreenProblems.md` auditing the Rev 1.0 PCB and firmware pinouts (`6f6b2d2`, `a33280f`).
  - Created `StakeholderMap.md`, `Interview Questions.md`, and completed 4 user interviews (`P1` Will, `P2` Liam, `P3` Chloe, `P4` Marcus) in `MTEC 3200/Interviews/Project 2 Interviews.md` (`89bea39`, `1069237`).
  - Synthesized research into `Affinity Map.md`, `Journey Map.md`, `Synthesis.md`, `Comparative Analysis.md`, `MVP.md`, and `Oland Gameboy storyboard.excalidraw.svg` (`d387cc3`, `e5e7e3d`, `f44374d`).
  - Added `convert_image.py`, QR code asset, and refreshed menu & Tic-Tac-Toe UI (`ec1324c`, `503cf16`, `765ba0a`).
- **Files:** `HARDWARE_REVIEW.md`, `DebugingScreenProblems.md`, `MTEC 3200/**`, `FinalProject/convert_image.py`
- **Verification:** Reviewed synthesis traceability against all 4 interview transcripts.

## 2025-11-12 to 2026-01-27 — MTEC 2280 Foundation: Hardware Prototype, KiCad PCB, 3D Case & v1.0 Games
- **Author / Agent:** Ethan Quigley & August
- **Area:** Hardware/PCB | Firmware
- **Changes:**
  - Prototyped ESP32-S3 + 2.4″ ILI9341 SPI TFT on breadboard and Wokwi (`00475bd`, `0b155e1`).
  - Designed and routed custom 2-layer KiCad PCB (`FinalProject_PCB/`) and 3D-printed enclosure (`FinalProject_Case/Full assembly.stl`, `.obj`, `.f3z`) (`8c9e320`, `8cb855d`, `c4c0c06`).
  - Implemented initial v1.0 prototypes of **Tic-Tac-Toe**, **Pocket Monsters**, and **Pocket Chess** (including early wired serial & ESP-NOW wireless experiments) (`55720d2`, `8de6826`, `8882a90`, `c489373`).
- **Files:** `FinalProject/*`, `FinalProject_PCB/*`, `FinalProject_Case/*`, `FinalProject_Arduino/*`
- **Verification:** Assembled and demonstrated working physical handheld for MTEC 2280 & MTEC 2250.
