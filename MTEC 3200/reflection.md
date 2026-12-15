# Project Reflection — Öland (MTEC 3200 Project 2)

- **Team:** Ethan Quigley ([@equigs8](https://github.com/equigs8)) & August ([@goosey999](https://github.com/goosey999))
- **Product:** Öland — Open-Source ESP32-S3 Handheld Console & Web Ecosystem ([olandgames.vercel.app](https://olandgames.vercel.app))
- **Date:** December 15, 2026

---

## 1. What Changed Our Mind (Research Insights)

Going into MTEC 3200, we already had a working physical handheld prototype from Physical Computing (MTEC 2280). We initially assumed our biggest problem was **hardware power**—low RAM, a small 320×240 screen, only a few buttons, and a simple piezo buzzer.

Our 4 user interviews (`P1` Will, `P2` Liam, `P3` Chloe, `P4` Marcus) completely flipped that assumption:

1. **Constraints are a feature, not a bug:** Every developer we interviewed (`P2`, `P3`, `P4`) *loved* strict hardware limits because they kill scope creep and encourage tight, mechanics-first design (just like PICO-8 and Arduboy). What actually killed their momentum was **tooling friction**—slow serial compile-and-flash cycles, hand-converting sprites to RGB565 byte arrays, fighting SPI screen flicker, and walls of contextless auto-generated Doxygen docs.
2. **Casual players hit a wall at CLI flashing and exposed hardware:** `P1` (Will) told us plainly that if loading a game requires drivers, a command line, or formatting an SD card, he gives up immediately—and exposed circuit boards make him feel like he's going to break or shock himself.
3. **Ergonomics beat nostalgia:** Even participants who loved the nostalgic Game Boy look (`P1`, `P4`) agreed with heavy gamers (`P2`, `P3`) that vertical handhelds cause "Game Boy claw" after 15–30 minutes and that a wider horizontal grip with crisp buttons is essential for real play sessions.

Mapping `P2` Liam's experience on our [Journey Map](MTEC%203200/docs/Journey%20Map.md) revealed our exact **Design Target** (Step 4: the hardware compile-flash-debug loop). That single insight drove almost every engineering decision we made in the second half of the semester.

---

## 2. What Worked Well

- **Turning a Raw Prototype into a Real Platform (The v2.0 Refactor):** Refactoring `main.cpp` into a clean C++ SDK (`sdk::Game`, `sdk::Console`, PSRAM/SRAM offscreen framebuffer, and `scripts/discover_games.py` auto-discovery) transformed the codebase. Adding *Snake*, *Star Blaster*, and *Crypt Crawl* proved that the new SDK genuinely lets us build flicker-free games fast without touching display or menu plumbing.
- **Unifying Hardware + Web Ecosystem:** Choosing a web platform (`OlandSite` in Next.js) over a static wiki or native desktop app unlocked three high-impact features in one URL:
  1. **1-click Chrome Web Serial flashing** (`esptool-js`) directly addressing `P1` and `P3`'s zero-CLI requirement.
  2. **Browser Sprite Studio (`/studio`)** directly eliminating `P2`'s manual byte-array bottleneck.
  3. **Interactive 3D CAD viewer & Games Hub** (`/assemble`, `/games`) with Supabase persistence and a safe local JSON fallback so the site works both deployed on Vercel and offline locally.
- **Comparative Analysis as a Design Filter:** Studying Panic Playdate, Arduboy FX, and PICO-8 ([Comparative Analysis.md](MTEC%203200/docs/Comparative%20Analysis.md)) kept us from inventing weird abstractions—we borrowed PICO-8's `init/update/draw` simplicity, Playdate's simulator + web sideloading philosophy, and Arduboy FX's multi-game launcher + starter template.

---

## 3. Challenges & Trade-Offs

- **Rev 1.0 Hardware & PCB Pitfalls:** Conducting a deep electrical audit ([HARDWARE_REVIEW.md](HARDWARE_REVIEW.md)) revealed real Rev 1.0 PCB bugs we had to work around in firmware and hardware:
  - The KiCad schematic used an `ESP32-S2-DevKitC-1` footprint instead of `ESP32-S3-DevKitC-1`, shifting several header GPIOs (`PowerLED`, `CENTER`, `LEFT`).
  - `TFT_MOSI` required a physical jumper wire fix to `GPIO 46` and lowering the hardware SPI clock to `16 MHz` to prevent flaky terminal-block transfers.
  - The volume potentiometer landed on `GPIO 21` (which has no ADC on ESP32-S3), and the electromagnetic audio transducer (`AT-1224-TWT-5V-2-R`) needed a flyback diode on `GPIO 7`—leading us to safely disable hardware audio by default (`-DENABLE_AUDIO=1` opt-in).
  - **Trade-off:** Rather than risking a late-semester PCB respin that might not arrive in time for demos, we documented every fix cleanly in `HARDWARE_REVIEW.md`, stabilized Rev 1.0 in `BoardConfig.h`, and scoped a clean Rev 2.0 PCB for our next iteration.
- **True "1-Click Game Swapping" vs. ESP32 Compilation Reality:** On ESP32-S3 Arduino firmware, all games compile into a single `firmware.bin`. While our Web Serial flasher installs the full 6-game Öland OS in ~15 seconds with zero CLI, installing an arbitrary *new* community `.zip` game from the Games Hub still requires building with PlatformIO first. Bridging that gap with cloud compilation or a microSD/WASM/Lua runtime is the biggest remaining product gap for casual players (`P1`).
- **Usability Testing Timing:** Because we spent significant sprint time stabilizing the physical handheld, rebuilding 3 games + creating 3 new games, and deploying the Next.js + Supabase site, formal external usability testing across the entire dev-to-flash pipeline slipped late in the schedule. Running structured external tests with non-team participants is our top priority next.

---

## 4. Reflecting on Working with AI Coding Agents

Using AI agents alongside structured project files (`PRD.md`, `HARDWARE_REVIEW.md`, `DEV_GUIDE.md`, and `AGENTS.md`) dramatically accelerated cross-stack work—especially scaffolding the Next.js 15 / Three.js / `esptool-js` / Supabase web app, building the pixel-art Sprite Studio, and refactoring C++ games onto the new SDK.

At the same time, physical computing exposed the clear limits of AI assistance:
- An AI cannot feel a mushy D-pad, tighten a loose screw terminal on `J2`, notice that a physical DevKit is wired differently than its KiCad symbol, or measure a 6.4V AA battery pack with a multimeter.
- Keeping hardware truth anchored in `BoardConfig.h`, `HARDWARE_REVIEW.md`, and `DebugingScreenProblems.md`—and verifying every firmware build on both Wokwi and physical silicon—was essential so AI edits didn't silently break hardware pin mappings.

---

## 5. What We Would Do Differently Next Time

1. **Test wireframes and clickable prototypes with `P1`–`P4` *before* writing full backend/3D code:** Earlier storyboard and wireframe testing would have caught navigation or flashing-flow questions before we invested hours in polish.
2. **Validate physical PCB footprints against the exact DevKit datasheet before fabrication:** Checking every strapping pin (`GPIO 0, 3, 45, 46`), ADC1 channel, and inductive load on breadboard + schematic review first avoids bodge wires later.
3. **Design the horizontal enclosure alongside the PCB:** Treating the case and PCB as a single co-designed ergonomic system from day one will deliver the horizontal grip our interviewees asked for without retrofitting.

---

## 6. Next Steps

1. **PCB Rev 2.0:** Native `ESP32-S3-DevKitC-1` footprint, ADC1 volume (`GPIO 8`), strapping-pin clearance, transistor + flyback diode audio driver, and reverse-polarity / USB-backfeed protection.
2. **Horizontal Ergonomic Enclosure:** Wider two-handed grip, crisp pivoted D-pad, and snap-fit rattle-free battery backplate.
3. **Zero-Rebuild Community Game Loading:** Cloud build pipeline (GitHub Actions / server compile) or microSD/OTA loader so clicking "Install" on any Games Hub entry flashes straight to Öland.
4. **External Usability Testing & Creator Auth:** Complete moderated usability tests across both casual-player and indie-dev flows, and add Supabase Auth so creators can manage and update their published games.
