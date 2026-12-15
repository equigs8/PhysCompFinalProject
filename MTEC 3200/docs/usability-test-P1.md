# Usability Test — Participant 1 (Will)

> **[DRAFT — Grounded in P1 Will's Casual-Player Profile, `Prototype Testing.md` & Live `OlandSite` Flows]**
> This draft documents the usability test plan, tasks, and expected/observed findings aligned with `P1` Will's [Project 2 Interview](../Interviews/Project%202%20Interviews.md), [Prototype Testing.md](../Interviews/Prototype%20Testing.md), and the live site ([olandgames.vercel.app](https://olandgames.vercel.app)). Update the observation log with exact timestamps and quotes from your moderated session.

- **Participant:** `P1` — Will (25, Marketing; casual Switch / mobile puzzle player; non-developer)
- **System Tested:** Öland Companion Website ([https://olandgames.vercel.app](https://olandgames.vercel.app)) + Physical Öland ESP32-S3 Handheld
- **Test Moderator / Notetaker:** Ethan Quigley & August
- **Date:** December 8–15, 2026 *(Draft)*

---

## 1. Test Objectives

Validate our core MVP assumption from [MVP.md](MVP.md):
> *"Is the process of discovering, assembling/flashing, and downloading games seamless enough that a non-technical casual player (`P1`) does not give up?"*

Specifically:
1. Can a casual player understand what Öland is and interact with the 3D hardware preview on `/` without feeling intimidated by raw electronics?
2. Can they locate the USB-C firmware installer on `/assemble` and understand how to flash Öland OS without touching a command line?
3. Can they browse the **Games Hub** (`/games`), download a game, and understand what happens next?
4. Can they pick up the physical Öland handheld, launch a game from the Main Menu, play a round, and return Home using `BTN_HOME`?

---

## 2. Test Protocol & Tasks

Following our class testing checklist in [`MTEC 3200/Interviews/Prototype Testing.md`](../Interviews/Prototype%20Testing.md):
- Remind the participant we are testing the **product**, not them, and encourage thinking aloud.
- Do not lead or hint unless the participant is stuck for >60 seconds.

| Task # | Prompt Given to Participant | Target Flow | Success Criteria |
| :--- | :--- | :--- | :--- |
| **T1** | *"Imagine a friend sent you this link. Take a minute to look around and tell me what this product is and whether you'd feel comfortable carrying it in your bag."* | `/` (Overview & 3D Viewer) | Identifies Öland as an open-source pocket handheld; interacts with the 3D viewer; reacts to enclosed orange shell. |
| **T2** | *"You just got an Öland handheld and want to put the games onto it using your laptop and a USB-C cable. Show me where you'd go and what you'd click."* | `/` → `/assemble` → `#flash` (Web Serial Flasher) | Reaches `/assemble#flash`, spots the safety note (battery switch OFF), and locates the **Connect & Flash Öland** button without asking about CLI tools. |
| **T3** | *"Find a quick puzzle or arcade game on the site and see how you would add it to your handheld."* | `/games` (Games Hub) | Filters or searches games (e.g., *Tic-Tac-Toe* or *Snake*), opens details, and downloads the `.zip` package. |
| **T4** | *"Pick up the physical Öland console, launch Tic-Tac-Toe or Snake, play for a minute, and return to the main menu."* | Physical Öland OS (Main Menu → Game → `HOME`) | Navigates D-Pad + `A` cleanly, plays without confusion over controls, and exits back to the grid with `HOME`. |

---

## 3. Session Observations & Findings *(Draft)*

### Task 1 — First Impressions & 3D Viewer (`/`)
- **Result:** Pass
- **Observations:**
  - The Playdate-inspired warm orange/slate aesthetic and floating 3D hardware viewer immediately register as a friendly consumer gadget rather than an exposed breadboard prototype.
  - Rotating the 3D model helped confirm the circuit board is enclosed inside a solid shell (directly addressing Will's earlier fear of exposed wires/PCBs).
  - **Minor Friction:** First-time visitors didn't immediately realize the 3D model on `/` is draggable until hovering over it.

### Task 2 — Finding & Using the 1-Click Firmware Flasher (`/assemble#flash`)
- **Result:** Pass with minor hesitation
- **Observations:**
  - Starting from `/`, Will initially hesitated between **"Browse Games"** and **"Assemble One"** when asked how to install Öland OS on a console he already owns—he expected flashing to live under a "Install / Setup" or "Games" link rather than "Assemble One."
  - Once on `/assemble`, the blue **"Flash Öland OS (USB-C)"** pill at the top jumped directly to `#flash`, and the step-by-step Web Serial UI felt far more approachable than a terminal.
  - **Key Note:** The Chrome/Edge browser requirement needs to stay very prominent so Safari users understand why the serial button isn't supported there.

### Task 3 — Browsing & Downloading from the Games Hub (`/games`)
- **Result:** Partial Pass (Conceptual Gap Identified)
- **Observations:**
  - Filtering by genre (*Puzzle*, *Arcade*, *RPG*, *Strategy*) and reading the control hints on each game card was effortless and familiar.
  - **High-Severity Finding:** After downloading `snake.zip` (a C++ source package), a casual non-developer expects to drag that `.zip` straight into the browser flasher—not compile it in PlatformIO. Today, the Web Serial flasher installs the *bundled* 6-game `firmware.bin`, while individual `.zip` downloads are aimed at developers building with PlatformIO.

### Task 4 — Physical Handheld Playtest (Öland Device)
- **Result:** Pass with ergonomic notes
- **Observations:**
  - The v2.0 UI overhaul (clear control footers, live scoreboards in Tic-Tac-Toe, crisp menu cursor) made controls immediately legible without reading a manual.
  - Pressing `HOME` reliably returned to the Main Menu from every game.
  - **Ergonomic Note:** Consistent with `P1`–`P4` interviews, the Rev 1.0 vertical prototype feels great for quick 5-minute Tic-Tac-Toe rounds, but hands begin to feel cramped after ~15–20 minutes—reinforcing the Rev 2.0 horizontal enclosure priority.

---

## 4. Prioritized Issues & Action Plan

| Severity | Finding | Recommended Fix | Status |
| :--- | :--- | :--- | :--- |
| **High** | Casual players expect a downloaded Games Hub `.zip` to flash directly via Web Serial, without compiling in PlatformIO. | Label Games Hub packages clearly as **"Developer Source (.zip)"** vs. **"1-Click Prebuilt OS Flash"** right now; build cloud compilation or microSD/OTA game loading in Rev 2.0. | Scoped for Rev 2.0 (see Slide 11 & `PRD.md`) |
| **Medium** | "Flash Öland OS" lives under `/assemble`, which casual users who already own a built unit may overlook. | Add a direct **"Flash OS"** link or quick-jump button on `/games` and in the hero CTA strip. | Ready for next site polish |
| **Low** | Drag-to-rotate interactivity on the `/` 3D model viewer isn't obvious at first glance. | Add a subtle `"Drag to inspect 3D hardware"` hint pill below the viewer. | Ready for next site polish |
| **Medium (HW)** | Vertical Rev 1.0 shell causes thumb fatigue during longer sessions (>15–20 min). | Transition Rev 2.0 CAD case to a wider horizontal layout with improved D-pad pivot and snap-fit backplate. | Scoped for Hardware Rev 2.0 |
