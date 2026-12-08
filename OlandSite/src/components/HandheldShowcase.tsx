"use client";

import { useState } from "react";
import PixelGameIcon from "./PixelGameIcon";
import type { GameIconType } from "@/lib/gameTypes";

interface DemoGame {
  id: string;
  title: string;
  icon: GameIconType;
  accent: string;
  tagline: string;
  hudLeft: string;
  hudRight: string;
  controlsHint: string;
}

const DEMO_GAMES: DemoGame[] = [
  {
    id: "crypt-crawl",
    title: "Crypt Crawl",
    icon: "dungeon",
    accent: "#7a1fff",
    tagline: "FLR 3 · HP 14/16",
    hudLeft: "TORCH FOV",
    hudRight: "GOLD 240",
    controlsHint: "D-PAD MOVE · A NOVA · B MAP",
  },
  {
    id: "star-blaster",
    title: "Star Blaster",
    icon: "spaceship",
    accent: "#0ea5e9",
    tagline: "WAVE 4 · SPREAD x3",
    hudLeft: "SCORE 04820",
    hudRight: "NOVA READY",
    controlsHint: "D-PAD FLY · A FIRE · B NOVA",
  },
  {
    id: "snake",
    title: "Snake",
    icon: "snake",
    accent: "#22c55e",
    tagline: "LEN 14 · BEST 29",
    hudLeft: "SCORE 140",
    hudRight: "30 FPS",
    controlsHint: "D-PAD STEER · HOME MENU",
  },
  {
    id: "chess",
    title: "Pocket Chess",
    icon: "chess",
    accent: "#f59e0b",
    tagline: "WHITE TO MOVE · ESP-NOW",
    hudLeft: "LINK READY",
    hudRight: "E2 -> E4",
    controlsHint: "D-PAD CURSOR · A PICK · B UNDO",
  },
  {
    id: "pokemon",
    title: "Pocket Monsters",
    icon: "monster",
    accent: "#ef4444",
    tagline: "WILD FOE APPEARED!",
    hudLeft: "LV.12 EMBER",
    hudRight: "HP 32/32",
    controlsHint: "D-PAD SELECT · A ATTACK",
  },
  {
    id: "tictactoe",
    title: "Tic-Tac-Toe",
    icon: "grid",
    accent: "#ec4899",
    tagline: "PLAYER X TURN",
    hudLeft: "X: 2",
    hudRight: "O: 1",
    controlsHint: "D-PAD TILE · A PLACE",
  },
];

export default function HandheldShowcase() {
  const [selectedIdx, setSelectedIdx] = useState(0);
  const [mode, setMode] = useState<"menu" | "playing">("menu");
  const [flashBtn, setFlashBtn] = useState<string | null>(null);

  const activeGame = DEMO_GAMES[selectedIdx];

  function pulse(btn: string) {
    setFlashBtn(btn);
    setTimeout(() => setFlashBtn((cur) => (cur === btn ? null : cur)), 150);
  }

  function moveCursor(dx: number, dy: number) {
    if (mode === "playing") return;
    const col = selectedIdx % 3;
    const row = Math.floor(selectedIdx / 3);
    const nextCol = (col + dx + 3) % 3;
    const nextRow = (row + dy + 2) % 2;
    setSelectedIdx(nextRow * 3 + nextCol);
  }

  function pressDir(dir: "up" | "down" | "left" | "right") {
    pulse(dir);
    if (dir === "left") moveCursor(-1, 0);
    if (dir === "right") moveCursor(1, 0);
    if (dir === "up") moveCursor(0, -1);
    if (dir === "down") moveCursor(0, 1);
  }

  function pressA() {
    pulse("a");
    if (mode === "menu") {
      setMode("playing");
    }
  }

  function pressB() {
    pulse("b");
    if (mode === "playing") {
      setMode("menu");
    }
  }

  function pressHome() {
    pulse("home");
    setMode("menu");
  }

  function pressSelect() {
    pulse("select");
    if (mode === "menu") {
      setSelectedIdx((i) => (i + 1) % DEMO_GAMES.length);
    } else {
      setSelectedIdx((i) => (i + 1) % DEMO_GAMES.length);
    }
  }

  return (
    <div className="w-full max-w-[660px] mx-auto select-none">
      {/* Horizontal Öland Handheld Shell */}
      <div className="relative rounded-[34px] bg-[#ff6b00] p-4 sm:p-6 shadow-[0_28px_60px_rgba(20,19,15,0.38)] border-[3px] border-[#d95600] ring-1 ring-white/30">
        {/* Corner industrial screws */}
        <span className="hidden sm:block absolute top-3.5 left-4 w-2 h-2 rounded-full bg-[#bf4b00] shadow-inner" />
        <span className="hidden sm:block absolute top-3.5 right-4 w-2 h-2 rounded-full bg-[#bf4b00] shadow-inner" />
        <span className="hidden sm:block absolute bottom-3.5 left-4 w-2 h-2 rounded-full bg-[#bf4b00] shadow-inner" />
        <span className="hidden sm:block absolute bottom-3.5 right-4 w-2 h-2 rounded-full bg-[#bf4b00] shadow-inner" />

        {/* Main 3-column horizontal console layout */}
        <div className="grid grid-cols-[76px_1fr_76px] sm:grid-cols-[112px_1fr_112px] items-center gap-3 sm:gap-5">
          {/* LEFT: Power LED + D-Pad */}
          <div className="flex flex-col items-center gap-4">
            <div className="flex items-center gap-1.5">
              <span
                className="w-2 h-2 rounded-full bg-[#22c55e] shadow-[0_0_8px_#22c55e]"
                title="Power ON"
              />
              <span className="text-[9px] font-extrabold tracking-widest uppercase text-[#6e2a00]">
                PWR
              </span>
            </div>

            {/* Tactile D-Pad */}
            <div className="relative w-16 h-16 sm:w-24 sm:h-24">
              {/* Up */}
              <button
                type="button"
                onClick={() => pressDir("up")}
                aria-label="D-Pad Up"
                className={`absolute top-0 left-1/2 -translate-x-1/2 w-6 h-6 sm:w-8 sm:h-9 rounded-t-md bg-[#2b2923] hover:bg-[#3a372f] border border-black/40 shadow-md cursor-pointer transition-transform ${
                  flashBtn === "up" ? "scale-95 bg-[#1e1d19]" : ""
                }`}
              />
              {/* Down */}
              <button
                type="button"
                onClick={() => pressDir("down")}
                aria-label="D-Pad Down"
                className={`absolute bottom-0 left-1/2 -translate-x-1/2 w-6 h-6 sm:w-8 sm:h-9 rounded-b-md bg-[#2b2923] hover:bg-[#3a372f] border border-black/40 shadow-md cursor-pointer transition-transform ${
                  flashBtn === "down" ? "scale-95 bg-[#1e1d19]" : ""
                }`}
              />
              {/* Left */}
              <button
                type="button"
                onClick={() => pressDir("left")}
                aria-label="D-Pad Left"
                className={`absolute left-0 top-1/2 -translate-y-1/2 w-6 h-6 sm:w-9 sm:h-8 rounded-l-md bg-[#2b2923] hover:bg-[#3a372f] border border-black/40 shadow-md cursor-pointer transition-transform ${
                  flashBtn === "left" ? "scale-95 bg-[#1e1d19]" : ""
                }`}
              />
              {/* Right */}
              <button
                type="button"
                onClick={() => pressDir("right")}
                aria-label="D-Pad Right"
                className={`absolute right-0 top-1/2 -translate-y-1/2 w-6 h-6 sm:w-9 sm:h-8 rounded-r-md bg-[#2b2923] hover:bg-[#3a372f] border border-black/40 shadow-md cursor-pointer transition-transform ${
                  flashBtn === "right" ? "scale-95 bg-[#1e1d19]" : ""
                }`}
              />
              {/* Center pivot */}
              <div className="pointer-events-none absolute top-1/2 left-1/2 -translate-x-1/2 -translate-y-1/2 w-6 h-6 sm:w-8 sm:h-8 bg-[#2b2923] flex items-center justify-center">
                <span className="w-2.5 h-2.5 sm:w-3.5 sm:h-3.5 rounded-full bg-[#1e1d19] shadow-inner" />
              </div>
            </div>
          </div>

          {/* CENTER: 320x240 TFT Display Bezel */}
          <div className="rounded-2xl bg-[#1e1d19] p-2.5 sm:p-3.5 shadow-[inset_0_2px_10px_rgba(0,0,0,0.85)] border-2 border-[#35322b]">
            <div className="aspect-[4/3] w-full rounded-lg bg-[#121318] overflow-hidden flex flex-col border border-white/10 font-mono text-white">
              {/* Top status bar */}
              <div className="flex items-center justify-between px-2.5 py-1 bg-[#1e2029] border-b border-white/10 text-[9px] sm:text-[11px]">
                <span className="font-bold text-[#ff852e] truncate">
                  {mode === "menu" ? `ÖLAND OS · ${activeGame.title}` : activeGame.title}
                </span>
                <span className="text-white/60 shrink-0 ml-2">
                  {mode === "menu" ? "320×240" : "30 FPS"}
                </span>
              </div>

              {/* Screen viewport */}
              {mode === "menu" ? (
                <div className="flex-1 p-2 sm:p-3 flex flex-col justify-between bg-[#151722]">
                  <div className="grid grid-cols-3 gap-1.5 sm:gap-2.5 flex-1 items-center">
                    {DEMO_GAMES.map((game, idx) => {
                      const selected = idx === selectedIdx;
                      return (
                        <button
                          key={game.id}
                          type="button"
                          onClick={() => {
                            if (selected) {
                              setMode("playing");
                            } else {
                              setSelectedIdx(idx);
                            }
                          }}
                          className={`flex flex-col items-center justify-center p-1 sm:p-1.5 rounded-lg transition-all cursor-pointer ${
                            selected
                              ? "bg-[#ff6b00]/25 ring-2 ring-[#ff6b00] scale-[1.04]"
                              : "bg-white/5 hover:bg-white/10"
                          }`}
                        >
                          <PixelGameIcon
                            type={game.icon}
                            accent={game.accent}
                            size={34}
                          />
                          <span className="mt-1 text-[8px] sm:text-[9px] text-white/90 truncate max-w-full">
                            {game.title.split(" ")[0]}
                          </span>
                        </button>
                      );
                    })}
                  </div>
                  <div className="mt-1.5 flex items-center justify-between text-[8px] sm:text-[9px] text-white/55 border-t border-white/10 pt-1">
                    <span>[A] LAUNCH</span>
                    <span>[D-PAD] PICK</span>
                  </div>
                </div>
              ) : (
                <div
                  className="flex-1 p-2.5 sm:p-3.5 flex flex-col justify-between relative"
                  style={{
                    background: `radial-gradient(circle at 50% 45%, ${activeGame.accent}28, #121318 75%)`,
                  }}
                >
                  <div className="flex items-center justify-between text-[8px] sm:text-[10px] text-white/75">
                    <span>{activeGame.hudLeft}</span>
                    <span className="text-[#ff852e]">{activeGame.hudRight}</span>
                  </div>

                  <div className="flex flex-col items-center justify-center gap-2 my-auto py-1">
                    <div className="p-2 rounded-xl bg-black/40 border border-white/15">
                      <PixelGameIcon
                        type={activeGame.icon}
                        accent={activeGame.accent}
                        size={52}
                      />
                    </div>
                    <div className="text-[10px] sm:text-xs font-bold tracking-wide text-white text-center">
                      {activeGame.tagline}
                    </div>
                  </div>

                  <div className="flex items-center justify-between text-[7px] sm:text-[9px] text-white/60 border-t border-white/10 pt-1">
                    <span className="truncate">{activeGame.controlsHint}</span>
                    <button
                      type="button"
                      onClick={pressHome}
                      className="text-[#ff852e] hover:underline ml-2 shrink-0 cursor-pointer"
                    >
                      [HOME]
                    </button>
                  </div>
                </div>
              )}
            </div>

            {/* Tiny brand imprint under screen */}
            <div className="mt-1.5 flex items-center justify-between px-1">
              <span className="text-[8px] sm:text-[10px] font-black tracking-[0.22em] text-white/45 uppercase">
                ÖLAND ESP32-S3
              </span>
              <span className="text-[8px] font-mono text-white/35">ILI9341</span>
            </div>
          </div>

          {/* RIGHT: Speaker Grille + A/B Buttons */}
          <div className="flex flex-col items-center gap-4">
            {/* Speaker vents */}
            <div className="flex gap-1" aria-hidden="true">
              <span className="w-1 h-4 rounded-full bg-[#b54700]" />
              <span className="w-1 h-4 rounded-full bg-[#b54700]" />
              <span className="w-1 h-4 rounded-full bg-[#b54700]" />
              <span className="w-1 h-4 rounded-full bg-[#b54700]" />
            </div>

            {/* A & B Buttons (angled ergonomically) */}
            <div className="relative w-16 h-16 sm:w-24 sm:h-24">
              <button
                type="button"
                onClick={pressA}
                aria-label="Button A"
                className={`absolute top-0 right-0 w-8 h-8 sm:w-11 sm:h-11 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white font-black text-xs sm:text-sm shadow-[0_4px_0_#132f9e] active:translate-y-0.5 active:shadow-none cursor-pointer transition-all ${
                  flashBtn === "a" ? "translate-y-0.5 shadow-none" : ""
                }`}
              >
                A
              </button>
              <button
                type="button"
                onClick={pressB}
                aria-label="Button B"
                className={`absolute bottom-0 left-0 w-8 h-8 sm:w-11 sm:h-11 rounded-full bg-[#2b2923] hover:bg-[#3a372f] text-white font-black text-xs sm:text-sm shadow-[0_4px_0_#141310] active:translate-y-0.5 active:shadow-none cursor-pointer transition-all ${
                  flashBtn === "b" ? "translate-y-0.5 shadow-none" : ""
                }`}
              >
                B
              </button>
            </div>
          </div>
        </div>

        {/* Bottom pill controls: SELECT + HOME */}
        <div className="mt-4 flex items-center justify-center gap-5">
          <button
            type="button"
            onClick={pressSelect}
            className={`px-3.5 py-1 rounded-full bg-[#2b2923] hover:bg-[#3c3931] text-white text-[9px] sm:text-[10px] font-bold tracking-widest uppercase shadow-sm cursor-pointer transition-transform ${
              flashBtn === "select" ? "scale-95" : ""
            }`}
          >
            Select
          </button>
          <button
            type="button"
            onClick={pressHome}
            className={`px-3.5 py-1 rounded-full bg-[#2b2923] hover:bg-[#3c3931] text-[#ff852e] text-[9px] sm:text-[10px] font-bold tracking-widest uppercase shadow-sm cursor-pointer transition-transform ${
              flashBtn === "home" ? "scale-95" : ""
            }`}
          >
            Home
          </button>
        </div>
      </div>

      {/* Subtle interactive cue */}
      <p className="mt-4 text-center text-xs sm:text-sm text-white/80 font-medium">
        Interactive preview — press the{" "}
        <span className="font-bold text-[#ff852e]">D-Pad</span>,{" "}
        <span className="font-bold text-white">A</span>, or{" "}
        <span className="font-bold text-[#ff852e]">HOME</span> right on the handheld.
      </p>
    </div>
  );
}
