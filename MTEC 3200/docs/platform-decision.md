# Platform Decision — Why a Web Platform + Embedded SDK (`OlandSite` + `FinalProject`)

- **Project:** Öland — Open-Source ESP32-S3 Handheld Console
- **Related Artifacts:** [Oland Gameboy Storyboard](../Oland%20Gameboy%20storyboard.excalidraw.svg) · [Synthesis](Synthesis.md) · [Comparative Analysis](Comparative%20Analysis.md) · [MVP](MVP.md)
- **Decision Date:** November 2026 (Updated December 15, 2026)

---

## 1. The Platform Question

We already had a working physical ESP32-S3 handheld prototype from Physical Computing, but our user interviews (`P1` Will, `P2` Liam, `P3` Chloe, `P4` Marcus) showed that **the hardware alone does not solve the core problem**. Builders needed clear assembly instructions, indie developers needed a fast game-dev & sprite pipeline, and casual players refused to install drivers or run command-line tools to load games.

During our [Excalidraw storyboard exploration](../Oland%20Gameboy%20storyboard.excalidraw.svg), we evaluated **three candidate companion platforms** to sit alongside the physical ESP32-S3 handheld:

1. **Option A: Static Wiki / GitHub Docs (`Wiki`)**
2. **Option B: Native Desktop / Mobile App (`APP!`)**
3. **Option C: Interactive Web Application (`Website!`) — *Chosen***

---

## 2. Option Comparison Matrix

| Criterion | Option A: Static Wiki (`Wiki`) | Option B: Native Desktop/Mobile App (`APP!`) | Option C: Interactive Web App (`Website!` — Next.js) |
| :--- | :--- | :--- | :--- |
| **Zero-Install Casual Access (`P1` Will)** | High (just a URL), **but** cannot flash firmware—forces users back to CLI `esptool`. | Low — requires downloading an installer, OS security prompts, and maintaining macOS/Windows/Linux builds. | **Highest** — one URL ([olandgames.vercel.app](https://olandgames.vercel.app)), zero installation, works across OSes. |
| **USB-C Firmware Flashing (`P1`, `P3`, `P4`)** | Not supported directly in-page. | Supported via bundled `esptool`, but heavy to package and distribute. | **Supported natively in Chromium via Web Serial API (`esptool-js`)** — 1-click USB-C flashing in ~15 seconds. |
| **Browser Sprite & Asset Pipeline (`P2` Liam)** | Links to external Python scripts only; still requires local Python/Pillow setup. | Supported, but requires installing the app first. | **Built right into `/studio`** — HTML5 Canvas pixel editor + instant `PROGMEM` RGB565 `.h` export & game scaffolder. |
| **Interactive 3D Hardware Guide (Makers)** | Static screenshots/STL links only. | Possible, but heavyweight. | **Native Three.js GLB viewer** on `/` and `/assemble` with exploded CAD view + interactive BOM checklist. |
| **Community Games Hub (`P3`, `P4`)** | Static file list / manual PRs; poor discovery. | Requires backend API + app distribution anyway. | **Full-stack Next.js API + Supabase** (Postgres + Storage) for browsing, searching, uploading, and downloading game packages. |
| **Engineering Effort & Scope Fit** | Very low, but fails core HMW goal (does not remove CLI/tooling friction). | High — cross-platform packaging, signing, and mobile USB/BLE limitations eat the entire sprint. | **Optimal** — single TypeScript codebase deployed to Vercel, paired with PlatformIO + Wokwi for C++ firmware builds. |

---

## 3. Final Decision & Stack

We selected **Option C: Interactive Web Platform (`OlandSite`) + PlatformIO C++ Handheld SDK (`FinalProject`)**.

### Chosen Technology Stack

| Layer | Choice | Why We Chose It |
| :--- | :--- | :--- |
| **Companion Web App** | **Next.js 15 (App Router) + React 19 + Tailwind CSS v4** deployed on **Vercel** | Unified frontend + API routes (`/api/games`), fast iteration, zero-install access via [olandgames.vercel.app](https://olandgames.vercel.app). |
| **Hardware Flashing Bridge** | **Web Serial API + `esptool-js`** | Directly satisfies `P1` Will ("no drivers or CLI") and `P3` Chloe ("a web flasher in Chrome so non-technical friends can play"). |
| **3D Hardware Visualization** | **Three.js (`OlandModelViewer.tsx`)** | Lets makers inspect the full CAD assembly and exploded PCB/case fit before ordering parts from DigiKey or 3D-printing. |
| **Games Hub Backend** | **Supabase (Postgres + Storage) with local JSON fallback** | Persistent uploads and atomic download counters in production (`schema.sql`), while still running cleanly offline locally via `data/games.json`. |
| **Embedded Firmware & SDK** | **PlatformIO + Arduino ESP32-S3 + Adafruit GFX/ILI9341 + Wokwi** | Keeps standard C++ tooling familiar to `P2`–`P4` while eliminating raw SPI boilerplate via `sdk::Game`, PSRAM framebuffer, and `discover_games.py` auto-registration; Wokwi answers `P2`'s need for fast desktop iteration without serial flashes. |

---

## 4. Trade-Offs & Known Limitations

1. **Browser Compatibility for Flashing:** The Web Serial API currently works in desktop **Chrome, Edge, and Opera** (not Safari or mobile browsers). We mitigate this by showing a clear browser check in `WebSerialFlasher.tsx` and providing the 2-line PlatformIO CLI fallback right below it.
2. **Firmware Compilation Still Happens Locally for New C++ Games:** While flashing the prebuilt 6-game Öland OS is 1-click in the browser, compiling a *brand-new* uploaded C++ game package from the Games Hub still requires PlatformIO locally. Adding a cloud build worker or microSD/OTA loader is scoped for **Rev 2.0** (see [PRD.md](../../PRD.md)).
