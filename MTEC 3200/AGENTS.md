# AGENTS.md — AI Agent Instructions for Öland (`PhysCompFinalProject`)

This file guides AI coding assistants working in this repository. Read this before modifying firmware, web app code, or documentation.

---

## 1. Repository Map

| Path | Stack / Purpose |
| :--- | :--- |
| `FinalProject/` | **ESP32-S3 Firmware & C++ Handheld SDK** (PlatformIO, Arduino framework, Adafruit GFX & ILI9341, Wokwi simulator) |
| `OlandSite/` | **Companion Website** (Next.js 15 App Router, React 19, TypeScript, Tailwind CSS v4, Three.js, `esptool-js`, Supabase) |
| `FinalProject_PCB/` | **Hardware PCB** (KiCad schematic, 2-layer PCB layout, STEP model, Gerber manufacturing files) |
| `FinalProject_Case/` | **3D Enclosure** (`Full assembly.stl`, `.obj`, `.f3z`) |
| `Assets/` | Source pixel art, tilesheets, Aseprite files, and sprites |
| `MTEC 3200/` | UX research, interviews, affinity/journey maps, synthesis, comparative analysis, storyboard, wireframes, system diagram, usability tests, and final presentation |
| `HARDWARE_REVIEW.md` | Critical electrical, pinout, and embedded review — consult before changing any pin or hardware config |
| `DebugingScreenProblems.md` | ILI9341 + ESP32-S3 display debugging reference |
| `PRD.md` | Product Requirements Document |
| `PROGRESS.md` | Running chronological change log — **update after every meaningful code or documentation change** |

---

## 2. Build, Run & Verification Commands

### Firmware (`FinalProject/`)
```bash
# Build for Wokwi simulator (default env)
pio run -d FinalProject -e wokwi

# Build for real ESP32-S3 hardware (PSRAM enabled)
pio run -d FinalProject -e hardware

# Flash physical hardware over USB-C
pio run -d FinalProject -e hardware -t upload

# Serial monitor (115200 baud)
pio device monitor -d FinalProject -b 115200

# Build hardware diagnostics tool
pio run -d FinalProject -e diag
```

### Companion Website (`OlandSite/`)
```bash
cd OlandSite
npm install
npm run dev       # Local dev server at http://localhost:3000
npm run lint      # ESLint check
npm run build     # Production Next.js build verification
npm run db:seed   # Seed Supabase public.games table (requires .env.local)
```

---

## 3. Critical Rules & Guardrails

### Firmware (`FinalProject/`)
1. **Never manually edit `FinalProject/src/games/GameList.h`.** It is auto-generated before every build by `FinalProject/scripts/discover_games.py`. To add a game, create a folder under `FinalProject/src/games/<game_name>/` containing a class inheriting from `sdk::Game`. To disable a game, place an empty `.disabled` file in its folder.
2. **Never call `delay()` inside `sdk::Game::onUpdate()` or `onRender()`.** Use accumulated `dt` (seconds) so inputs and `BTN_HOME` exit remain instantaneous.
3. **Store sprites in `PROGMEM`** using `sdk::Sprite` (`uint16_t` RGB565 arrays) rather than allocating large buffers on the heap or stack during the render loop.
4. **Respect dual-target pin configuration in `FinalProject/src/sdk/BoardConfig.h`:**
   - Do not merge `TARGET_WOKWI` and `TARGET_HARDWARE` pin blocks—physical hardware currently uses `TFT_MOSI = 46` (PCB jumper fix), `TFT_ROTATION = 3`, `TFT_SPI_FREQ = 16000000`, and swapped `PIN_SELECT` (`40`) / `PIN_HOME` (`39`).
   - Do **not** enable `-DENABLE_AUDIO=1` on `[env:hardware]` unless the user confirms a flyback diode/transistor driver is installed on `GPIO 7` (see `HARDWARE_REVIEW.md` §6).
   - Keep `PIN_VOLUME` on an **ADC1** pin (`GPIO 8`) so analog reads do not conflict with Wi-Fi / ESP-NOW.
5. **Thread safety for wireless games:** Any flags or structs shared between ESP-NOW callbacks (Core 0) and `loop()` (Core 1) must be marked `volatile` or synchronized safely.

### Companion Website (`OlandSite/`)
1. **Keep Supabase optional:** All Games Hub endpoints (`src/app/api/games/`) and `src/lib/gamesStore.ts` must continue working gracefully with the local `OlandSite/data/games.json` fallback when `NEXT_PUBLIC_SUPABASE_URL` / `SUPABASE_SERVICE_ROLE_KEY` are not configured.
2. **Keep firmware binaries synced:** When updating prebuilt firmware binaries in `OlandSite/public/firmware/` (`bootloader.bin`, `partitions.bin`, `firmware.bin`), verify flash offsets match `src/components/WebSerialFlasher.tsx` (`0x0`, `0x8000`, `0x10000`).
3. **Keep Sprite Studio synchronized:** Standalone `FinalProject/tools/sprite-studio.html` and the integrated `OlandSite/src/components/SpriteStudioClient.tsx` should generate identical `sdk::Sprite` C++ header output.
4. **Verify builds:** Run `npm run lint` and `npm run build` in `OlandSite/` after any TypeScript/React changes.

### Documentation & Workflow
1. **Always update `PROGRESS.md`** after completing a code, firmware, hardware, or documentation change with date, summary, modified files, and verification status.
2. **Never fabricate hardware test results or user interview quotes.** Clearly label any draft templates or unverified assumptions.
3. **Check `.github/skills/`** for specialized task workflows before adding games, modifying the site, or logging progress:
   - `.github/skills/oland-game-sdk/SKILL.md` — Adding or modifying ESP32-S3 games with the Öland SDK
   - `.github/skills/oland-site-dev/SKILL.md` — Working on `OlandSite` (Next.js, Web Serial, Supabase, Sprite Studio)
   - `.github/skills/progress-logger/SKILL.md` — Updating `PROGRESS.md` consistently after changes
