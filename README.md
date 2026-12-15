# Öland — Open-Source ESP32-S3 Handheld Console

**Öland** is an open-source, pocket-sized gaming handheld powered by an **ESP32-S3-DevKitC-1**. It combines a custom 2-layer KiCad PCB, a 3D-printable enclosure, a flicker-free C++ Handheld Game SDK with automatic game discovery, and a full-featured Next.js companion website with 1-click browser firmware flashing and a built-in Sprite Studio.

Originally built as the final project for **MTEC 2280 (Physical Computing)** and expanded across **MTEC 2250** and **MTEC 3200**, this repository contains everything needed to fabricate, assemble, program, and share games for the console.

> **Live Companion Site:** [https://olandgames.vercel.app](https://olandgames.vercel.app) · **Wiki:** [GitHub Wiki](https://github.com/equigs8/PhysCompFinalProject/wiki) · **Team:** Ethan Quigley ([@equigs8](https://github.com/equigs8)) & August ([@goosey999](https://github.com/goosey999))

---

## Highlights

- **Custom Hardware:** 2-layer KiCad PCB (`FinalProject_PCB/`) and 3D-printable horizontal shell (`FinalProject_Case/`).
- **Zero-Flicker Handheld OS & C++ SDK:** 320×240 RGB565 offscreen framebuffer in PSRAM (on hardware) or SRAM (on Wokwi), debounced input handling, non-blocking piezo audio, and automatic game registration.
- **6 Built-In Games:** Ready to play out of the box, including wireless (ESP-NOW) and wired serial multiplayer Chess.
- **Wokwi Simulator Support:** Develop and test games in software before flashing physical hardware.
- **Companion Web App (`OlandSite/`):** Interactive 3D CAD assembly viewer, step-by-step build guide, Web Serial USB-C firmware installer, Sprite Studio, and a community Games Hub.

---

## Built-In Games

All games live under [`FinalProject/src/games/`](FinalProject/src/games/) and are auto-discovered at build time by [`scripts/discover_games.py`](FinalProject/scripts/discover_games.py):

| Game | Folder | Genre | Highlights |
| :--- | :--- | :--- | :--- |
| **Crypt Crawl** | [`roguelike/`](FinalProject/src/games/roguelike/) | RPG | Procedural 32×24 dungeon crawler with torchlight FOV, bump combat, minimap, and NVS high scores |
| **Star Blaster** | [`star_blaster/`](FinalProject/src/games/star_blaster/) | Arcade | Horizontal space shooter with 3-way spread lasers and Nova shockwaves |
| **Snake** | [`snake/`](FinalProject/src/games/snake/) | Arcade | Classic grid Snake with turn queueing and piezo SFX — cleanest SDK reference game |
| **Pocket Chess** | [`chess/`](FinalProject/src/games/chess/) | Strategy | Full-rules chess with local play, wired 3-pin serial link, and wireless ESP-NOW multiplayer |
| **Pocket Monsters** | [`pokemon/`](FinalProject/src/games/pokemon/) | RPG | Turn-based creature battle demo showcasing `PROGMEM` RGB565 sprite rendering |
| **Tic-Tac-Toe** | [`tictactoe/`](FinalProject/src/games/tictactoe/) | Puzzle | Instant 2-player tabletop quick match; minimalist direct-to-TFT reference |

---

## Hardware Overview

### Specifications

| Component | Details |
| :--- | :--- |
| **Microcontroller** | ESP32-S3-DevKitC-1 (`esp32-s3-devkitc1-n8r8` — Dual-core Xtensa LX7 @ 240 MHz, 8 MB Flash, 8 MB Octal PSRAM) |
| **Display** | 2.4″ ILI9341 SPI TFT (320×240 RGB565, landscape) |
| **Controls** | D-Pad (Up / Down / Left / Right), A, B, Select, and dedicated Home button |
| **Audio** | PUI Audio [`AT-1224-TWT-5V-2-R`](https://www.digikey.com/en/products/detail/pui-audio-inc/AT-1224-TWT-5V-2-R/5011404) transducer + 10 kΩ volume potentiometer |
| **Multiplayer** | Built-in Wi-Fi / ESP-NOW wireless + 3-pin wired serial link |
| **Power** | 4× NiMH AA (4.8V–5.4V) or regulated 5V LiPo boost converter + physical slide power switch |
| **PCB & Case** | Custom KiCad 2-layer PCB ([`FinalProject_PCB/`](FinalProject_PCB/)) & 3D-printed shell ([`Full assembly.stl`](FinalProject_Case/Full%20assembly.stl)) |

### Parts & Manufacturing Files

- **Bill of Materials:** [DigiKey Component List](https://www.digikey.com/en/mylists/list/JAZ2C9N3GM)
- **KiCad Project & Gerbers:** [`FinalProject_PCB/FinalProjectPCB.kicad_pro`](FinalProject_PCB/FinalProjectPCB.kicad_pro), [`FinalProject_PCB/Manufacturing Files.zip`](FinalProject_PCB/Manufacturing%20Files.zip), and [`FinalProject_PCB/FinalProjectPCB.step`](FinalProject_PCB/FinalProjectPCB.step)
- **3D Enclosure:** [`FinalProject_Case/Full assembly.stl`](FinalProject_Case/Full%20assembly.stl), [`Full assembly.obj`](FinalProject_Case/Full%20assembly.obj), and [`Full assembly.f3z`](FinalProject_Case/Full%20assembly.f3z)

### Pinout Summary

Defined in [`FinalProject/src/sdk/BoardConfig.h`](FinalProject/src/sdk/BoardConfig.h):

| Signal | Hardware PCB (`-e hardware`) | Wokwi Simulator (`-e wokwi`) |
| :--- | :---: | :---: |
| **TFT CS / DC / SCK** | `GPIO 5` / `GPIO 4` / `GPIO 12` | `GPIO 5` / `GPIO 4` / `GPIO 12` |
| **TFT MOSI** | `GPIO 46` *(jumper fix)* | `GPIO 11` |
| **TFT RST** | Hardware `RST` (`-1`) | `-1` |
| **D-Pad (Up / Down / Left / Right)** | `45` / `2` / `48` / `1` | `45` / `2` / `48` / `1` |
| **Buttons (A / B / Select / Home)** | `41` / `42` / `40` / `39` | `41` / `42` / `39` / `40` |
| **Audio (Piezo / Volume ADC)** | `GPIO 7` / `GPIO 8` | `GPIO 7` / `GPIO 8` |

> **Hardware Notes:** Before assembling or revising the PCB, see [`HARDWARE_REVIEW.md`](HARDWARE_REVIEW.md) (strapping pins, flyback diode for the inductive transducer, power protection, and jumper fixes) and [`DebugingScreenProblems.md`](DebugingScreenProblems.md) for ILI9341 troubleshooting.

---

## Firmware & Game Development (`FinalProject/`)

The firmware is a [PlatformIO](https://platformio.org/) project targeting `esp32-s3-devkitc1-n8r8` with three environments in [`FinalProject/platformio.ini`](FinalProject/platformio.ini):

```bash
# Build for Wokwi simulator (default environment)
pio run -d FinalProject -e wokwi

# Build & upload to physical ESP32-S3 hardware (PSRAM enabled)
pio run -d FinalProject -e hardware -t upload

# Open serial monitor
pio device monitor -d FinalProject -b 115200

# Build & upload hardware diagnostics sketch
pio run -d FinalProject -e diag -t upload
```

**Wokwi Simulator Controls (`FinalProject/diagram.json`):**
`W / A / S / D` = D-Pad · `G` = Button A · `H` = Button B · `Enter` = Select · `Backspace` = Home

### Writing a New Game

You can add a new game in under 5 minutes without touching SPI drivers, input debouncing, or the main menu:

1. Copy [`FinalProject/src/games/template/`](FinalProject/src/games/template/) to `FinalProject/src/games/<your_game>/` (or scaffold one in the browser using **Sprite Studio**).
2. Subclass `sdk::Game` and implement `title()`, `icon()`, `onEnter()`, `onUpdate()`, and `onRender()`.
3. Build with PlatformIO — `scripts/discover_games.py` automatically registers your game in `GameList.h` and adds its 16×16 icon to the Main Menu.

Read the full walkthrough and SDK API reference in [`FinalProject/docs/DEV_GUIDE.md`](FinalProject/docs/DEV_GUIDE.md).

### Sprite & Asset Tools

- **Browser Sprite Studio:** Open [`FinalProject/tools/sprite-studio.html`](FinalProject/tools/sprite-studio.html) (or visit `/studio` in `OlandSite`) to paint pixel art, convert PNG/JPG/GIF images to `PROGMEM` RGB565 headers, and scaffold new game `.h` files.
- **CLI Image Converter:** Use [`FinalProject/convert_image.py`](FinalProject/convert_image.py):
  ```bash
  # Generate a 16x16 Main Menu icon
  python FinalProject/convert_image.py icon.png --icon --name MY_ICON -o FinalProject/src/games/my_game/assets/icon.h

  # Generate a custom-sized SDK sprite
  python FinalProject/convert_image.py hero.png --sdk --name HERO_SPRITE -W 24 -H 24 -o FinalProject/src/games/my_game/assets/hero.h
  ```

---

## Companion Website (`OlandSite/`)

[`OlandSite/`](OlandSite/) is a **Next.js 15 / React 19 / Tailwind CSS 4** web application built as the public hub for Öland:

- **`/` (Overview):** Interactive Three.js 3D hardware viewer (`OlandModelViewer`), specs, and featured games.
- **`/assemble` (Hardware Build Guide):** Exploded 3D CAD viewer, interactive BOM checklist, downloadable STL/STEP/Gerber files, and a **1-click Web Serial Firmware Flasher** powered by `esptool-js` (flashes `bootloader.bin`, `partitions.bin`, and `firmware.bin` directly over USB-C).
- **`/program` (Developer Docs):** Handheld SDK quickstart, API docs, and downloadable starter template.
- **`/games` (Games Hub):** Browse, download, and upload community game packages (backed by local JSON storage by default, with optional Supabase database & storage support).
- **`/studio` (Sprite Studio):** Embedded pixel-art editor, image-to-RGB565 converter, and game scaffolder.

### Running Locally

```bash
cd OlandSite
npm install
npm run dev
```

Open `http://localhost:3000` in your browser.

*(Optional)* To enable persistent cloud uploads in the Games Hub via Supabase, run [`OlandSite/supabase/schema.sql`](OlandSite/supabase/schema.sql) and set the following environment variables in `OlandSite/.env.local`:

```env
NEXT_PUBLIC_SUPABASE_URL=your-supabase-project-url
SUPABASE_SERVICE_ROLE_KEY=your-service-role-key
SUPABASE_GAMES_BUCKET=game-files
```

Then seed the initial game catalog with:

```bash
npm run db:seed
```

---

## Repository Structure

```text
PhysCompFinalProject/
├── .github/skills/              # Project-specific AI agent skills (SDK, OlandSite, progress logging)
├── FinalProject/                # PlatformIO ESP32-S3 firmware, Handheld SDK, built-in games & tools
│   ├── docs/DEV_GUIDE.md        # SDK API reference & 5-minute game development guide
│   ├── scripts/                 # Auto-discovery build script (discover_games.py)
│   ├── src/
│   │   ├── main.cpp             # Öland OS launcher & main menu
│   │   ├── sdk/                 # BoardConfig, Console, Display, Input, Audio, Settings, GameRegistry
│   │   └── games/               # Built-in games + template/
│   ├── tools/                   # Standalone sprite-studio.html & hardware diagnostics (diag/)
│   ├── convert_image.py         # CLI image-to-RGB565 header converter
│   ├── diagram.json             # Wokwi circuit simulation diagram
│   └── platformio.ini           # PlatformIO environments (wokwi, hardware, diag)
├── FinalProject_PCB/            # KiCad schematic, PCB layout, STEP 3D model & Gerber manufacturing files
├── FinalProject_Case/           # 3D enclosure CAD files (Full assembly.stl, .obj, .f3z)
├── FinalProject_Arduino/        # Early Arduino IDE prototype sketch
├── OlandSite/                   # Next.js companion website (3D viewer, Web Serial flasher, Games Hub, Sprite Studio)
├── Assets/                      # Source pixel art, tilesheets, Aseprite files & sprites
├── MTEC 3200/                   # UX research, interviews, storyboard, wireframes, system diagram & final presentation
│   ├── Interviews/              # Interview Questions, Project 2 Interviews (P1–P4), Prototype Testing
│   ├── docs/                    # Affinity Map, Journey Map, Synthesis, Comparative Analysis, MVP, Platform Decision, Storyboard Feedback, Usability Test, Wireframes, System Diagram
│   └── Final Presentation/      # 11-slide interactive HTML deck, PDF & slide PNGs
├── MTEC2250/                    # Course presentation slides
├── PRD.md                       # Product Requirements Document
├── AGENTS.md                    # AI agent instructions & repository guardrails
├── PROGRESS.md                  # Running chronological development log
├── reflection.md                # Team reflection on research, hardware & AI-assisted engineering
├── HARDWARE_REVIEW.md           # Electrical, pinout, and embedded firmware review & fixes
└── DebugingScreenProblems.md    # ILI9341 + ESP32-S3 display troubleshooting checklist
```

---

## Documentation & Reference Links

### Project Docs & Course Deliverables
- [Product Requirements Document (PRD.md)](PRD.md)
- [AI Agent Instructions (AGENTS.md)](AGENTS.md) & [Agent Skills (.github/skills/)](.github/skills/)
- [Development Progress Log (PROGRESS.md)](PROGRESS.md)
- [Project Reflection (reflection.md)](reflection.md)
- [Handheld Game Developer Guide](FinalProject/docs/DEV_GUIDE.md)
- [Hardware & Embedded Systems Review](HARDWARE_REVIEW.md) & [Debugging Screen Problems](DebugingScreenProblems.md)
- **MTEC 3200 Research & Design Docs:**
  - [Project 2 Interviews (P1–P4)](MTEC%203200/Interviews/Project%202%20Interviews.md) · [Stakeholder Map](MTEC%203200/StakeholderMap.md)
  - [Affinity Map](MTEC%203200/docs/Affinity%20Map.md) · [Journey Map](MTEC%203200/docs/Journey%20Map.md) · [Synthesis](MTEC%203200/docs/Synthesis.md) · [Comparative Analysis](MTEC%203200/docs/Comparative%20Analysis.md)
  - [MVP](MTEC%203200/docs/MVP.md) · [Platform Decision](MTEC%203200/docs/platform-decision.md) · [Storyboard Feedback (P2)](MTEC%203200/docs/storyboard-feedback-P2.md) · [Usability Test (P1)](MTEC%203200/docs/usability-test-P1.md)
  - [UI Wireframes](MTEC%203200/docs/wireframes.jpg) · [System Data Flow Diagram](MTEC%203200/docs/system-diagram.png) · [Final Presentation (PDF)](MTEC%203200/Final%20Presentation/Oland_Final_Presentation.pdf)

### External References
- [ESP32-S3-DevKitC-1 v1.1 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html#getting-started)
- [Adafruit GFX Library Documentation](https://docs.arduino.cc/libraries/adafruit-gfx-library/#Compatibility)
- [ESP-IDF Partition Tables API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/storage/partition.html)
- [Adafruit PowerBoost / Battery Management](https://www.adafruit.com/product/4712) & [LiPo Protection Circuitry Guide](https://learn.adafruit.com/li-ion-and-lipoly-batteries/protection-circuitry)
- [PUI Audio AT-1224-TWT-5V-2-R Transducer (DigiKey)](https://www.digikey.com/en/products/detail/pui-audio-inc/AT-1224-TWT-5V-2-R/5011404)
- [Espressif Official KiCad Libraries](https://github.com/espressif/kicad-libraries)

---

## Authors

- **Ethan Quigley** — [@equigs8](https://github.com/equigs8)
- **August** — [@goosey999](https://github.com/goosey999)
