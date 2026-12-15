# Product Requirements Document (PRD) — Öland

- **Product Name:** Öland (Open-Source ESP32-S3 Handheld Console & Web Ecosystem)
- **Live Website:** [https://olandgames.vercel.app](https://olandgames.vercel.app)
- **Team:** Ethan Quigley ([@equigs8](https://github.com/equigs8)) & August ([@goosey999](https://github.com/goosey999))
- **Course:** MTEC 3200 — Project 2 (expanded from MTEC 2280 Physical Computing & MTEC 2250)
- **Last Updated:** December 15, 2026

---

## 1. Executive Summary & Vision

**Öland** is an open-source, pocket-sized gaming handheld built on the **ESP32-S3-DevKitC-1**, paired with a custom 2-layer KiCad PCB, a 3D-printable enclosure, a zero-flicker C++ Handheld Game SDK, and a companion web platform (`OlandSite`).

Most DIY microcontroller handhelds treat the raw hardware prototype as the finished product—leaving indie developers bogged down in raw SPI drivers, manual sprite byte arrays, and slow serial compile-flash loops, while intimidating casual players with exposed PCBs and command-line flashing tools. Öland hides embedded boilerplate behind an approachable shell, a 5-minute C++ SDK with Wokwi simulation, a browser-based Sprite Studio, and a 1-click USB-C Web Serial firmware installer.

---

## 2. Problem Statement & How Might We (HMW)

Grounded in our 4 user interviews (`P1` Will, `P2` Liam, `P3` Chloe, `P4` Marcus) and [Synthesis](MTEC%203200/docs/Synthesis.md):

- **Problem Statement:** Indie game developers and on-the-go players need a way to rapidly build, test, and play multiple small-scope games on constrained pocket hardware without getting blocked by embedded systems boilerplate, slow hardware iteration loops, hand-cramping ergonomics, or technical file-loading hurdles—because raw microcontroller friction stalls creative development and intimidates casual players from picking up the device or trying new games.
- **How Might We:** *How might we remove the low-level friction of developing, loading, and playing games on a microcontroller handheld so that indie developers can iterate and casual players can comfortably enjoy and swap games anywhere?*

---

## 3. Target Users & Needs

| Persona | Grounded In | Primary Goals | Key Pain Points Addressed |
| :--- | :--- | :--- | :--- |
| **Casual On-the-Go Player** | `P1` Will (25, marketing, Switch/mobile puzzle player) | Pick up a friendly, enclosed pocket device for 15–20 min train/couch sessions; try new games effortlessly. | Afraid of exposed PCBs/wires; gives up immediately on CLI tools, drivers, or manual SD formatting; dislikes cramped vertical layouts and stiff buttons. |
| **Indie Micro-Game Developer** | `P2` Liam (26, Godot/PICO-8 dev), `P3` Chloe (24, Unity/C++ dev), `P4` Marcus (27, JS/C retro dev) | Build focused, mechanics-first games inside fun hardware constraints and share them with friends. | Slow serial flash loop for every tweak; manual PNG-to-RGB565 byte-array conversion; SPI display flicker; walls of contextless Doxygen docs; single-game devices becoming "desk ornaments." |
| **DIY Hardware Maker** | Makerspace builders & students (see [StakeholderMap.md](MTEC%203200/StakeholderMap.md)) | Source parts, fabricate the PCB, print the case, solder cleanly, and flash working firmware quickly. | Outdated pinout diagrams, broken starter repos, and undocumented hardware gotchas. |

---

## 4. Scope & MVP Definition

Based on [MTEC 3200/docs/MVP.md](MTEC%203200/docs/MVP.md) and our v2.0 implementation:

### Must-Have (Shipped in v2.0)
1. **Handheld OS & Clean Multi-Game UI:** Animated main menu grid with automatic paging, consistent pixel typography, settings menu, and dedicated `HOME` return button.
2. **Öland C++ Handheld SDK (`FinalProject/src/sdk/`):** Clean `sdk::Game` lifecycle (`onEnter`, `onUpdate(dt)`, `onRender`, `onExit`), zero-flicker 320×240 RGB565 PSRAM/SRAM framebuffer, debounced input helper, non-blocking piezo audio, and automatic game discovery (`scripts/discover_games.py`).
3. **6 Built-In Games:** *Crypt Crawl* (roguelike), *Star Blaster* (space shooter), *Snake*, *Pocket Chess* (local + CPU + wired/ESP-NOW multiplayer), *Pocket Monsters*, and *Tic-Tac-Toe*.
4. **Desktop Simulation Workflow:** Preconfigured Wokwi + PlatformIO target (`-e wokwi`) so developers can iterate in seconds without flashing hardware.
5. **Asset Pipeline & Scaffolder:** Browser **Sprite Studio** (`/studio` and standalone `tools/sprite-studio.html`) + CLI `convert_image.py` to generate `PROGMEM` RGB565 `.h` files and starter game classes.
6. **Companion Web Platform (`OlandSite/`):**
   - Interactive 3D CAD viewer (`/`, `/assemble`)
   - Step-by-step hardware assembly guide, interactive BOM checklist, DigiKey cart link, and downloadable STL/STEP/Gerber files (`/assemble`)
   - **1-Click Web Serial Firmware Flasher** powered by `esptool-js` (`/assemble#flash`)
   - Copy-pasteable 5-minute SDK Quickstart & API docs (`/program`)
   - **Games Hub** with search, category filter, ZIP upload, and download counters (`/games`, backed by Supabase + local JSON fallback)

### Nice-to-Have / Next Iteration (Rev 2.0 Roadmap)
- **PCB Rev 2.0:** Native `ESP32-S3-DevKitC-1` footprint (fixing the S2 header pin mismatches documented in [HARDWARE_REVIEW.md](HARDWARE_REVIEW.md)), volume wiper moved to ADC1 (`GPIO 8`), strapping-pin clearance, transistor + flyback diode audio driver, and series Schottky power protection.
- **Horizontal Ergonomic Shell:** Wider horizontal grip to eliminate "Game Boy claw," crisp D-pad pivot, and rattle-free snap-fit backplate.
- **Zero-Rebuild Game Swapping:** Cloud firmware compilation or microSD / Wi-Fi OTA game loading so casual players can install individual community games without PlatformIO.
- **Creator Authentication:** Supabase Auth so developers can edit or push version updates to their published games.

### Out of Scope (Current Release)
- Paid storefront / payment processing for games.
- Custom injection-molded manufacturing or FCC wireless certification.
- Native iOS/Android companion apps (browser-first decision documented in [platform-decision.md](MTEC%203200/docs/platform-decision.md)).

---

## 5. Functional Requirements

### 5.1 Embedded Firmware & SDK (`FinalProject/`)
- **FR-1 (Auto-Discovery):** Dropping a folder into `FinalProject/src/games/<name>/` containing a subclass of `sdk::Game` automatically registers it in `GameList.h` on build via `scripts/discover_games.py`.
- **FR-2 (Dual-Target Build):** `platformio.ini` supports `-e wokwi` (simulator pinout/rotation 1), `-e hardware` (physical PCB pinout/rotation 3 + PSRAM), and `-e diag` (hardware test suite) with zero source edits.
- **FR-3 (Flicker-Free Rendering):** `sdk::Display` renders to a 320×240 RGB565 offscreen canvas by default and blits to the ILI9341 over SPI, with optional direct-to-TFT mode (`usesFramebuffer() == false`) for static puzzle/board games.
- **FR-4 (Input & Audio):** `sdk::Input` provides debounced `pressed()`, `held()`, `released()`, `repeated()`, and `axisX()`/`axisY()` across 8 buttons. `sdk::Audio` provides non-blocking piezo tones and preset SFX gated behind `-DENABLE_AUDIO=1`.
- **FR-5 (Global Exit):** Pressing `BTN_HOME` from any game cleanly calls `onExit()`, stops audio, clears input edges, and returns to the Main Menu.

### 5.2 Companion Website (`OlandSite/`)
- **FR-6 (1-Click Browser Flashing):** `/assemble#flash` connects to an ESP32-S3 over Chrome/Edge Web Serial (`esptool-js` at 460800 baud) and flashes `bootloader.bin` (`0x0`), `partitions.bin` (`0x8000`), and `firmware.bin` (`0x10000`) with live progress and serial logs.
- **FR-7 (3D Assembly & Downloads):** `/assemble` renders `oland-assembly.glb` in an interactive Three.js viewer with exploded-view controls and serves `oland-case.stl`, `oland-pcb.step`, `oland-pcb-gerbers.zip`, and `BoardConfig.h`.
- **FR-8 (Games Hub API):**
  - `GET /api/games` lists games sorted by newest/featured with category & search filtering.
  - `POST /api/games` validates multipart form data (`title`, `author`, `version`, `category`, `tagline`, `description`, `controls`, `.zip`/`.h`/`.bin` file) and stores metadata in Supabase Postgres + file in Supabase Storage (`game-files` bucket), falling back to `OlandSite/data/games.json` and `data/uploads/` when Supabase env vars are unset.
  - `GET /api/games/[id]/download` increments download count via atomic RPC (`increment_game_downloads`) and streams the package.
- **FR-9 (Integrated Sprite Studio):** `/studio` allows pixel-grid painting, PNG/JPG/GIF import with RGB565 quantization, transparency key selection, 1×/4× preview, `.h` export, and full `MyGame.h` scaffolding.

---

## 6. Non-Functional Requirements

- **Performance:** Target stable 30 FPS gameplay on ESP32-S3 (16 MHz reliable SPI clock on hardware, 40 MHz on Wokwi) with zero draw-loop heap allocations.
- **Onboarding Speed:** A developer should go from opening `/program` to compiling and running a custom game in Wokwi in **under 5 minutes** (directly answering `P3` Chloe's 30-minute red-flag threshold).
- **Zero-CLI Player UX:** Flashing prebuilt Öland OS from `/assemble#flash` must complete in **under 30 seconds** in Chromium browsers with zero CLI commands or manual driver installs.
- **Hardware Safety:** Documentation and build guides must explicitly call out power limits (4× NiMH AA or regulated 5V boost, not raw 6.4V alkaline directly into 5V), flyback diode protection on `GPIO 7`, and battery-switch-OFF during USB-C flashing.

---

## 7. System Architecture & Data Model

See [`MTEC 3200/docs/system-diagram.png`](MTEC%203200/docs/system-diagram.png) for the end-to-end visual flow across:
1. **Client (Browser):** Next.js 15 / React 19 UI (`Sprite Studio`, `Games Hub`, `Three.js 3D Stage`).
2. **Next.js API & Build Hooks:** `/api/games` routes + PlatformIO `discover_games.py` pipeline producing `.bin` firmware artifacts.
3. **Persistence (Supabase / Local Fallback):** Postgres `public.games` table ([`OlandSite/supabase/schema.sql`](OlandSite/supabase/schema.sql)), Storage `game-files` bucket, and static `public/firmware/*.bin`.
4. **Hardware Bridge:** Chrome Web Serial (`esptool-js`) for physical USB-C flashing + Wokwi simulator for fast desktop iteration.
5. **Öland Device:** ESP32-S3-DevKitC-1 running Öland OS + 6 games on a 2.4″ ILI9341 TFT, piezo audio, and ESP-NOW/Serial multiplayer link.

---

## 8. Key Assumptions & Validation Plan

1. **Publishing & Downloading Flow:** Can a first-time user find a game on `olandgames.vercel.app`, understand how to flash Öland OS over USB-C, and locate the Sprite Studio without external help? *(Tested via [usability-test-P1.md](MTEC%203200/docs/usability-test-P1.md))*
2. **5-Minute SDK Claim:** Can an indie developer unfamiliar with ESP32/SPI clone the template, draw a 16×16 icon in Sprite Studio, and run a playable game in Wokwi without reading `main.cpp`?
3. **Hardware Ergonomics:** Will the Rev 2.0 horizontal shell meaningfully reduce hand fatigue past the 20-minute mark compared to the Rev 1.0 vertical prototype?
