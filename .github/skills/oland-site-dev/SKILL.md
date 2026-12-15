---
name: oland-site-dev
description: Develop, test, and maintain the Öland Next.js companion website (OlandSite/), including the Three.js 3D viewer, Web Serial flasher (esptool-js), Games Hub API (Supabase + JSON fallback), and integrated Sprite Studio.
---

# Öland Companion Website (`OlandSite/`) Workflow

Use this skill whenever editing files inside `OlandSite/`.

## 1. Architecture Overview
- **Framework:** Next.js 15 (App Router), React 19, TypeScript, Tailwind CSS v4.
- **Routes (`OlandSite/src/app/`):**
  - `/` — Overview, interactive 3D hardware stage (`OlandModelViewer`), specs, featured games.
  - `/assemble` — Exploded 3D CAD viewer, BOM checklist (`AssembleChecklist`), STL/STEP/Gerber downloads, and 1-click USB-C Web Serial flasher (`WebSerialFlasher`).
  - `/program` — 5-minute Handheld SDK guide, API reference, template download.
  - `/games` — Community Games Hub (`GamesHubClient`) backed by `/api/games` and `/api/games/[id]/download`.
  - `/studio` — Integrated pixel-art editor and C++ game scaffolder (`SpriteStudioClient`).

## 2. Key Guardrails
1. **Preserve Supabase optionality:** `src/lib/gamesStore.ts` must continue falling back cleanly to `OlandSite/data/games.json` and `OlandSite/data/uploads/` whenever `NEXT_PUBLIC_SUPABASE_URL` or `SUPABASE_SERVICE_ROLE_KEY` are unset.
2. **Web Serial flash offsets:** When updating firmware binaries in `OlandSite/public/firmware/` (`bootloader.bin`, `partitions.bin`, `firmware.bin`), confirm offsets in `src/components/WebSerialFlasher.tsx` (`0x0`, `0x8000`, `0x10000`) match the ESP32-S3 partition layout.
3. **Keep Sprite Studio output in sync:** Changes to RGB565 export format or generated `sdk::Game` templates in `src/components/SpriteStudioClient.tsx` should match `FinalProject/tools/sprite-studio.html` and `FinalProject/src/sdk/Sprite.h`.
4. **Visual consistency:** Match Öland's studio palette (`#ff6b00` orange, `#2554ff` cobalt, `#6b727c` slate, `#faf8f5` warm paper, `#1c1b18` dark ink).

## 3. Verification Checklist
Before finishing any `OlandSite/` edit:
```bash
cd OlandSite
npm run lint
npm run build
```
Then log the change in root `PROGRESS.md`.
