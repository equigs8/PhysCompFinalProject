# Storyboard Feedback — Participant 2 (Liam)

> **[DRAFT — Grounded in P2 Liam's Interview & Team Storyboard]**
> This draft synthesizes feedback criteria directly from `P2` Liam's [Project 2 Interview](../Interviews/Project%202%20Interviews.md), [Journey Map](Journey%20Map.md), and our team's [Excalidraw Storyboard](../Oland%20Gameboy%20storyboard.excalidraw.svg). Review and replace/append with verbatim notes from your live storyboard review session.

- **Participant:** `P2` — Liam (26, Solo Indie Game Developer using Godot & PICO-8; retro handheld collector)
- **Artifact Reviewed:** [`MTEC 3200/Oland Gameboy storyboard.excalidraw.svg`](../Oland%20Gameboy%20storyboard.excalidraw.svg)
- **Session Focus:** Validating the end-to-end maker & developer journey across our 6 storyboard panels and early website concept (`Website!` vs `Wiki` vs `APP!`).
- **Date:** November 10, 2026 *(Draft)*

---

## 1. Storyboard Sequence Walked Through

Our Excalidraw storyboard traced a newcomer's journey from curiosity to playing on Öland:
1. **Panel 1:** *"Someone wants to get into electronics / They don't know how to get started."*
2. **Panel 2:** *"They find the site!"* (Choosing a unified **Website** over a plain **Wiki** or native **App**, organized into clear entry paths: Hardware First / Game Dev First / Player First).
3. **Panel 3:** *"They order the parts"* (Direct **DigiKey** parts list).
4. **Panel 4:** *"They read the build instructions"* (Step-by-step assembly & 3D reference).
5. **Panel 5:** *"Download the software"* (Getting Öland OS / games onto the handheld).
6. **Panel 6:** *"And have a new way to play games!"* (`Hello World!` → `You Did It!` + `Share Game!` library).

---

## 2. Reactions & Feedback by Storyboard Moment

### What Resonated
- **Single Website Hub over a Plain Wiki (Panel 2):** Liam strongly favored the unified `Website!` concept over a GitHub Wiki. Having explicit entry paths ("Hardware First", "Game Dev First", "Player First") immediately separates people who want to solder a kit from indie devs who just want to open the SDK and code.
- **Direct DigiKey Cart Link (Panel 3):** Linking straight to a curated DigiKey parts list eliminates the classic DIY hardware failure mode where makers accidentally buy the wrong switch footprint or display controller.
- **Celebratory "Hello World! → You Did It!" Milestone (Panels 5–6):** Seeing a 30-line copy-pasteable starter loop get something moving on screen right away matches what Liam said makes documentation work.

### Gaps & Friction Raised
1. **Missing Fast-Iteration Loop Before Hardware Arrives (Between Panels 2 & 5):**
   - *Feedback:* If an indie dev finds the site today, they don't want to wait 2 weeks for PCBs and DigiKey parts before testing a game idea. The storyboard jumps straight from "order parts" to "download software on hardware" without showing a **desktop simulator** step.
2. **"Download the Software" (Panel 5) Still Felt Ambiguous:**
   - *Feedback:* Liam himself doesn't mind `esptool` or PlatformIO if documented well, *but* he pointed out that casual friends (`P1` Will) won't touch a CLI—and even developers want a 1-click browser sanity-check flash to prove their soldered board works before writing custom code.
3. **Sprite / Asset Pipeline Missing from the Dev Flow:**
   - *Feedback:* Showing a `Library!` / `Upload` / `Share Game!` flow is exciting, but the storyboard didn't show how a developer turns pixel art into the C++ format the ESP32 expects without manually formatting byte arrays.
4. **Hardware Form Factor Reminder:**
   - *Feedback:* Looking at the vertical "Gameboy" sketch in the storyboard title, Liam flagged that while vertical looks iconic in a thumbnail, prolonged action gaming needs a **horizontal ergonomic grip** and reliable D-pad feel in the physical evolution.

---

## 3. Concrete Changes Made After Storyboard Review

| Feedback Point | Resulting Product / Design Change | Where Implemented |
| :--- | :--- | :--- |
| Developers need to test before hardware arrives | Added preconfigured **Wokwi Simulator** target (`pio run -e wokwi`) with keyboard controls and featured it on `/program`. | [`FinalProject/diagram.json`](../../FinalProject/diagram.json), [`DEV_GUIDE.md`](../../FinalProject/docs/DEV_GUIDE.md) |
| "Download the software" needs zero-CLI path | Built a **1-click Chrome Web Serial Flasher** (`esptool-js`) directly into `/assemble#flash` with PlatformIO CLI as an optional fallback. | [`WebSerialFlasher.tsx`](../../OlandSite/src/components/WebSerialFlasher.tsx) |
| Asset conversion wasn't shown in dev flow | Built **Browser Sprite Studio** (`/studio` + standalone `sprite-studio.html`) to paint 16×16 icons, convert PNGs to `PROGMEM` RGB565 `.h`, and scaffold `MyGame.h`. | [`SpriteStudioClient.tsx`](../../OlandSite/src/components/SpriteStudioClient.tsx), [`sprite-studio.html`](../../FinalProject/tools/sprite-studio.html) |
| Split audiences clearly in navigation | Organized `OlandSite` around four focused routes matching the storyboard personas: **Overview (`/`)**, **Assemble (`/assemble`)**, **Program (`/program`)**, **Games Hub (`/games`)**, plus **Sprite Studio (`/studio`)**. | [`Navbar.tsx`](../../OlandSite/src/components/Navbar.tsx) |
| Ergonomic horizontal layout | Scoped horizontal ergonomic shell & pivoted D-pad into Rev 2.0 roadmap while keeping Rev 1.0 fully enclosed (no exposed wires). | [`PRD.md`](../../PRD.md), Slide 11 |
