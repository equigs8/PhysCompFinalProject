import type { Metadata } from "next";
import Link from "next/link";
import {
  Code2,
  Download,
  ExternalLink,
  Layers,
  Sparkles,
  Upload,
} from "lucide-react";
import CodeBlock from "@/components/CodeBlock";
import ScrollReveal from "@/components/ScrollReveal";
import WebSerialFlasher from "@/components/WebSerialFlasher";

export const metadata: Metadata = {
  title: "Program Öland — 5-Minute Game Dev Guide",
  description:
    "Write games for the Öland ESP32-S3 handheld in under 5 minutes using the C++ Handheld SDK, browser Sprite Studio, and direct Web Serial USB-C flashing.",
};

const STARTER_GAME_CODE = `#pragma once
#include "../../sdk/Game.h"
#include "../../sdk/Console.h"
#include "assets/icon.h"

class MyGame : public sdk::Game {
public:
  const char* title() const override { return "My Game"; }
  sdk::Sprite icon() const override { return TEMPLATE_ICON; }

  void onEnter(sdk::Console& console) override {
    x_ = 150.0f;
    y_ = 110.0f;
  }

  void onUpdate(sdk::Console& console, float dt) override {
    // Smooth D-pad movement (120 pixels/sec)
    x_ += console.input.axisX() * 120.0f * dt;
    y_ += console.input.axisY() * 120.0f * dt;

    if (console.input.pressed(sdk::BTN_A)) {
      console.audio.playSelect();
    }
  }

  void onRender(sdk::Console& console) override {
    console.display.clear(sdk::Colors::PanelBg);
    console.display.drawCenteredText("HELLO ÖLAND!", 12, sdk::Colors::Yellow, 2);
    console.display.gfx().fillRoundRect((int)x_, (int)y_, 20, 20, 4, sdk::Colors::Cyan);
  }

private:
  float x_ = 150.0f, y_ = 110.0f;
};`;

const FOLDER_STRUCTURE = `FinalProject/src/games/my_game/
├── MyGame.h          (subclass of sdk::Game — auto-discovered!)
└── assets/
    ├── icon.h        (16×16 RGB565 Main Menu icon)
    └── hero.h        (optional PROGMEM sprites)`;

const CLI_SNIPPET = `# Compile your game into a flashable ESP32-S3 .bin image
pio run -d FinalProject -e hardware
# Output binary: FinalProject/.pio/build/hardware/firmware.bin
# Flash it directly below via Web Serial, or upload it to the Games Hub!

# Convert PNG images into PROGMEM C headers from the terminal
python FinalProject/convert_image.py icon.png --icon --name MY_ICON -o FinalProject/src/games/my_game/assets/icon.h
python FinalProject/convert_image.py hero.png --sdk --name HERO_SPRITE -W 24 -H 24 -o FinalProject/src/games/my_game/assets/hero.h`;

const DISPLAY_METHODS = [
  { method: "console.display.clear(color)", desc: "Fill the 320×240 canvas with an RGB565 color" },
  { method: "console.display.gfx()", desc: "Access full Adafruit_GFX (fillRect, drawCircle, fillRoundRect, drawLine...)" },
  { method: "console.display.drawSprite(s, x, y, scale, flipX)", desc: "Draw an sdk::Sprite with integer scaling and horizontal flip" },
  { method: "console.display.drawText(str, x, y, color, size)", desc: "Draw crisp pixel text at (x, y)" },
  { method: "console.display.drawCenteredText(str, y, color, size)", desc: "Horizontally center text on the 320px screen" },
  { method: "console.display.drawPanel(x, y, w, h, bg, border)", desc: "Render a bordered HUD bar or dialog box" },
  { method: "sdk::Colors::rgb(r, g, b)", desc: "Convert 0–255 RGB to RGB565 (plus presets: Yellow, Cyan, PanelBg, Red...)" },
];

const INPUT_METHODS = [
  { method: "console.input.pressed(btn)", desc: "True only on the single frame the button goes down (debounced)" },
  { method: "console.input.held(btn)", desc: "True continuously while held down" },
  { method: "console.input.released(btn)", desc: "True on the single frame released" },
  { method: "console.input.repeated(btn, delayMs, repeatMs)", desc: "Fires on press then repeats while held — ideal for cursors & menus" },
  { method: "console.input.axisX() / axisY()", desc: "Returns -1, 0, or +1 for smooth D-pad movement" },
];

const AUDIO_METHODS = [
  { method: "console.audio.tone(freqHz, durationMs)", desc: "Play a non-blocking tone without freezing your game loop" },
  { method: "console.audio.playSelect() / playMove()", desc: "Crisp menu selection and cursor tick sounds" },
  { method: "console.audio.playPickup() / playHit()", desc: "Arcade collect chime and damage thud" },
  { method: "console.audio.playWin() / playLose()", desc: "Victory fanfare and game-over SFX" },
];

export default function ProgramPage() {
  return (
    <div>
      {/* Studio Slate Header Chapter */}
      <section className="bg-[#6b727c] text-white pt-24 pb-16 sm:pt-30 sm:pb-20 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-black/25 text-[#ff9347] text-xs font-extrabold uppercase tracking-wider">
            <Code2 className="w-3.5 h-3.5" />
            Handheld SDK Guide
          </div>
          <h1 className="mt-5 text-5xl sm:text-6xl font-black tracking-tight leading-[0.98]">
            Program <span className="text-[#ff7a1a]">Games.</span>
          </h1>
          <p className="mt-5 text-lg sm:text-2xl text-white/90 max-w-2xl leading-snug font-medium">
            Build, flash over USB-C, and share your own game for Öland in under
            5 minutes—without touching SPI drivers, pinouts, button debouncing,
            or the main menu.
          </p>

          {/* Tool Shortcuts */}
          <div className="mt-8 flex flex-wrap gap-3">
            <a
              href="/tools/sprite-studio.html"
              target="_blank"
              rel="noreferrer"
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-[#ff6b00] hover:bg-[#e55c00] text-white text-sm font-extrabold shadow-sm"
            >
              <Sparkles className="w-4 h-4" />
              Open Sprite Studio
              <ExternalLink className="w-3.5 h-3.5" />
            </a>
            <a
              href="/downloads/oland-game-template.zip"
              download
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-white hover:bg-[#faf8f5] text-[#232220] text-sm font-extrabold"
            >
              <Download className="w-4 h-4 text-[#2554ff]" />
              Starter Template (.zip)
            </a>
            <Link
              href="/games#upload"
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-sm font-extrabold"
            >
              <Upload className="w-4 h-4" />
              Publish to Games Hub
            </Link>
          </div>
        </div>
      </section>

      {/* Main Content */}
      <section className="bg-[#faf8f5] py-16 sm:py-24 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto space-y-20">
          {/* 1. 5-Minute Quickstart */}
          <ScrollReveal>
            <div>
              <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
                Your First Game in 5 Minutes.
              </h2>
              <p className="mt-2 text-[#69665e] max-w-2xl">
                Every game lives in its own self-contained folder under{" "}
                <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                  FinalProject/src/games/
                </code>
                . Drop it in and compile—zero manual registration required.
              </p>

              <div className="mt-8 space-y-8">
                <div>
                  <div className="flex items-center gap-3 mb-3">
                    <span className="font-mono text-xs font-black px-2.5 py-1 rounded-full bg-[#ff6b00] text-white">
                      01
                    </span>
                    <h3 className="text-xl font-extrabold">
                      Create your game folder (or unzip the template).
                    </h3>
                  </div>
                  <CodeBlock code={FOLDER_STRUCTURE} filename="folder layout" language="text" />
                </div>

                <div>
                  <div className="flex items-center gap-3 mb-3">
                    <span className="font-mono text-xs font-black px-2.5 py-1 rounded-full bg-[#ff6b00] text-white">
                      02
                    </span>
                    <h3 className="text-xl font-extrabold">
                      Subclass <code className="font-mono text-lg text-[#2554ff]">sdk::Game</code>.
                    </h3>
                  </div>
                  <CodeBlock
                    code={STARTER_GAME_CODE}
                    filename="src/games/my_game/MyGame.h"
                    language="cpp"
                  />
                </div>

                <div>
                  <div className="flex items-center gap-3 mb-3">
                    <span className="font-mono text-xs font-black px-2.5 py-1 rounded-full bg-[#ff6b00] text-white">
                      03
                    </span>
                    <h3 className="text-xl font-extrabold">
                      Build your <code className="font-mono text-lg text-[#2554ff]">.bin</code> &amp; flash over Web Serial.
                    </h3>
                  </div>
                  <p className="text-sm sm:text-base text-[#69665e] mb-4 max-w-3xl">
                    Before every build,{" "}
                    <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                      scripts/discover_games.py
                    </code>{" "}
                    scans{" "}
                    <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                      src/games/*/
                    </code>{" "}
                    and automatically adds your game&apos;s 16×16 icon and title to the
                    3×2 Main Menu (with automatic paging once you exceed 6 games).
                    Pressing <strong>HOME</strong> always exits cleanly back to the menu.
                  </p>
                  <CodeBlock code={CLI_SNIPPET} filename="Build & Asset CLI" language="bash" />
                </div>
              </div>
            </div>
          </ScrollReveal>

          {/* 2. Flash Your Build Directly via Web Serial */}
          <ScrollReveal>
            <div>
              <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
                Flash Your Build Right Here.
              </h2>
              <p className="mt-2 mb-6 text-[#69665e] max-w-2xl">
                Once compiled, select your{" "}
                <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                  firmware.bin
                </code>{" "}
                to flash straight to your Öland over USB-C—or upload the{" "}
                <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                  .bin
                </code>{" "}
                to the Games Hub so anyone can flash it in one click.
              </p>
              <WebSerialFlasher
                target={{
                  title: "Flash Custom .bin",
                  subtitle:
                    "Pick your freshly compiled .pio/build/hardware/firmware.bin and flash directly to your ESP32-S3 via Web Serial.",
                  mode: "custom-bin",
                }}
              />
            </div>
          </ScrollReveal>

          {/* 3. SDK API Quick Reference */}
          <ScrollReveal>
            <div>
              <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
                SDK API Reference.
              </h2>
              <p className="mt-2 text-[#69665e] max-w-2xl">
                Every lifecycle method receives{" "}
                <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
                  sdk::Console&amp; console
                </code>{" "}
                with three clean subsystems: Display, Input, and Audio.
              </p>

              <div className="mt-8 space-y-6">
                {/* Display */}
                <div className="rounded-3xl bg-white border border-[#e5e2d9] overflow-hidden">
                  <div className="px-6 py-4 bg-[#2b2923] text-white flex items-center justify-between">
                    <span className="font-extrabold text-base">
                      Display{" "}
                      <span className="font-mono text-[#ff852e] text-sm ml-1">
                        console.display
                      </span>
                    </span>
                    <span className="text-xs font-mono text-white/60">
                      320×240 RGB565 Buffered
                    </span>
                  </div>
                  <div className="divide-y divide-[#f0ede4]">
                    {DISPLAY_METHODS.map((row) => (
                      <div
                        key={row.method}
                        className="px-6 py-3.5 grid grid-cols-1 md:grid-cols-[340px_1fr] gap-1 md:gap-6 items-baseline"
                      >
                        <code className="font-mono text-xs sm:text-sm font-bold text-[#2554ff]">
                          {row.method}
                        </code>
                        <span className="text-sm text-[#69665e]">{row.desc}</span>
                      </div>
                    ))}
                  </div>
                </div>

                {/* Input */}
                <div className="rounded-3xl bg-white border border-[#e5e2d9] overflow-hidden">
                  <div className="px-6 py-4 bg-[#2b2923] text-white flex items-center justify-between">
                    <span className="font-extrabold text-base">
                      Input{" "}
                      <span className="font-mono text-[#ff852e] text-sm ml-1">
                        console.input
                      </span>
                    </span>
                    <span className="text-xs font-mono text-white/60">
                      BTN_UP · DOWN · LEFT · RIGHT · A · B · SELECT · HOME
                    </span>
                  </div>
                  <div className="divide-y divide-[#f0ede4]">
                    {INPUT_METHODS.map((row) => (
                      <div
                        key={row.method}
                        className="px-6 py-3.5 grid grid-cols-1 md:grid-cols-[340px_1fr] gap-1 md:gap-6 items-baseline"
                      >
                        <code className="font-mono text-xs sm:text-sm font-bold text-[#2554ff]">
                          {row.method}
                        </code>
                        <span className="text-sm text-[#69665e]">{row.desc}</span>
                      </div>
                    ))}
                  </div>
                </div>

                {/* Audio */}
                <div className="rounded-3xl bg-white border border-[#e5e2d9] overflow-hidden">
                  <div className="px-6 py-4 bg-[#2b2923] text-white flex items-center justify-between">
                    <span className="font-extrabold text-base">
                      Audio{" "}
                      <span className="font-mono text-[#ff852e] text-sm ml-1">
                        console.audio
                      </span>
                    </span>
                    <span className="text-xs font-mono text-white/60">
                      Non-blocking LEDC Piezo
                    </span>
                  </div>
                  <div className="divide-y divide-[#f0ede4]">
                    {AUDIO_METHODS.map((row) => (
                      <div
                        key={row.method}
                        className="px-6 py-3.5 grid grid-cols-1 md:grid-cols-[340px_1fr] gap-1 md:gap-6 items-baseline"
                      >
                        <code className="font-mono text-xs sm:text-sm font-bold text-[#2554ff]">
                          {row.method}
                        </code>
                        <span className="text-sm text-[#69665e]">{row.desc}</span>
                      </div>
                    ))}
                  </div>
                </div>
              </div>
            </div>
          </ScrollReveal>

          {/* 4. Sprite Studio & Best Practices */}
          <ScrollReveal>
            <div className="grid grid-cols-1 md:grid-cols-2 gap-6">
              <div className="card-lift rounded-3xl bg-white p-7 border border-[#e5e2d9] flex flex-col justify-between">
                <div>
                  <div className="w-10 h-10 rounded-2xl bg-[#2554ff] text-white flex items-center justify-center mb-4">
                    <Sparkles className="w-5 h-5" />
                  </div>
                  <h3 className="text-2xl font-black tracking-tight">
                    Browser Sprite Studio.
                  </h3>
                  <p className="mt-2.5 text-sm sm:text-base text-[#69665e] leading-relaxed">
                    Never convert pixel arrays by hand. Paint pixel art or drag-and-drop
                    any PNG directly in your browser, preview at 1×/4× scale, and export
                    a ready-to-compile{" "}
                    <code className="font-mono text-xs bg-black/5 px-1 py-0.5 rounded">
                      icon.h
                    </code>{" "}
                    or complete{" "}
                    <code className="font-mono text-xs bg-black/5 px-1 py-0.5 rounded">
                      MyGame.h
                    </code>{" "}
                    scaffold.
                  </p>
                </div>
                <a
                  href="/tools/sprite-studio.html"
                  target="_blank"
                  rel="noreferrer"
                  className="tactile-btn mt-6 inline-flex items-center justify-center gap-2 px-5 py-3 rounded-full bg-[#1c1b18] hover:bg-black text-[#ff852e] font-extrabold text-sm"
                >
                  Launch Sprite Studio <ExternalLink className="w-4 h-4" />
                </a>
              </div>

              <div className="card-lift rounded-3xl bg-white p-7 border border-[#e5e2d9]">
                <div className="w-10 h-10 rounded-2xl bg-[#ff6b00] text-white flex items-center justify-center mb-4">
                  <Layers className="w-5 h-5" />
                </div>
                <h3 className="text-2xl font-black tracking-tight">
                  4 Rules for Smooth Games.
                </h3>
                <ul className="mt-3 space-y-2.5 text-sm text-[#69665e] leading-relaxed list-disc pl-5">
                  <li>
                    <strong className="text-[#2b2923]">Never call delay():</strong>{" "}
                    accumulate <code className="font-mono text-xs">dt</code> in seconds so
                    button reads and HOME exit stay instantaneous.
                  </li>
                  <li>
                    <strong className="text-[#2b2923]">Store art in PROGMEM:</strong>{" "}
                    keeps large sprites in Flash instead of precious SRAM.
                  </li>
                  <li>
                    <strong className="text-[#2b2923]">Keep state inside your class:</strong>{" "}
                    avoid globals so multiple games never collide.
                  </li>
                  <li>
                    <strong className="text-[#2b2923]">Need static board rendering?</strong>{" "}
                    Override <code className="font-mono text-xs">usesFramebuffer()</code>{" "}
                    to <code className="font-mono text-xs">false</code> for instant partial
                    direct-TFT updates.
                  </li>
                </ul>
              </div>
            </div>
          </ScrollReveal>
        </div>
      </section>
    </div>
  );
}
