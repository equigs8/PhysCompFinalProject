"use client";

import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import {
  Check,
  Copy,
  Download,
  Eraser,
  FlipHorizontal2,
  Grid3X3,
  ImagePlus,
  PaintBucket,
  Paintbrush,
  Pipette,
  RotateCcw,
  Sparkles,
  Trash2,
  Undo2,
  Wand2,
} from "lucide-react";

const TRANSPARENT_KEY = 0xf81f;

const SWATCHES = [
  "#1c1b18",
  "#ffffff",
  "#ff6b00",
  "#ff9347",
  "#ffc600",
  "#22c55e",
  "#2554ff",
  "#0ea5e9",
  "#7a1fff",
  "#ec4899",
  "#ef4444",
  "#8b4513",
  "#475569",
  "#94a3b8",
  "#cbd5e1",
  "#38bdf8",
];

const SIZE_PRESETS = [
  { label: "8×8", desc: "Micro", w: 8, h: 8 },
  { label: "16×16", desc: "Menu Icon", w: 16, h: 16 },
  { label: "24×24", desc: "Character", w: 24, h: 24 },
  { label: "32×32", desc: "Large", w: 32, h: 32 },
];

type Tool = "draw" | "erase" | "fill" | "pick";

function buildDefaultStarship(): Array<string | null> {
  const art = [
    "................",
    ".......ww.......",
    "......wccw......",
    "......wccw......",
    ".....wccccw.....",
    ".....wcbccw.....",
    "....wccbbccw....",
    "....wccccccw....",
    "...oowccccwoo...",
    "..ooowccccwooo..",
    "..oo.wccccw.oo..",
    "..o..wwwwww..o..",
    ".....oo..oo.....",
    ".....yy..yy.....",
    "......y..y......",
    "................",
  ];
  const map: Record<string, string> = {
    w: "#ffffff",
    c: "#38bdf8",
    b: "#2554ff",
    o: "#ff6b00",
    y: "#ffc600",
  };
  const out = new Array<string | null>(16 * 16).fill(null);
  for (let y = 0; y < 16; y++) {
    for (let x = 0; x < 16; x++) {
      out[y * 16 + x] = map[art[y][x]] ?? null;
    }
  }
  return out;
}

function hexToRgb(hex: string): [number, number, number] {
  return [
    parseInt(hex.slice(1, 3), 16),
    parseInt(hex.slice(3, 5), 16),
    parseInt(hex.slice(5, 7), 16),
  ];
}

function rgbTo565(r: number, g: number, b: number): number {
  return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
}

function hex565(val: number): string {
  return "0x" + val.toString(16).toUpperCase().padStart(4, "0");
}

function sanitizeSymbol(str: string, fallback: string): string {
  let s = (str || "").replace(/[^A-Za-z0-9_]/g, "_").toUpperCase();
  if (!s || /^[0-9]/.test(s)) s = fallback;
  return s;
}

function sanitizeClassName(str: string): string {
  const parts = (str || "MyGame")
    .replace(/[^A-Za-z0-9 ]/g, " ")
    .trim()
    .split(/\s+/)
    .filter(Boolean);
  let name = parts.map((p) => p[0].toUpperCase() + p.slice(1)).join("");
  if (!name || /^[0-9]/.test(name)) name = "MyGame";
  if (!name.endsWith("Game")) name += "Game";
  return name;
}

function formatArrayRows(values: number[]): string {
  const rows: string[] = [];
  for (let i = 0; i < values.length; i += 16) {
    rows.push(
      "  " +
        values
          .slice(i, i + 16)
          .map(hex565)
          .join(", ") +
        ","
    );
  }
  return rows.join("\n");
}

export default function SpriteStudioClient() {
  const [activeTab, setActiveTab] = useState<"sprite" | "scaffolder">("sprite");

  // Grid & pixels
  const [gridW, setGridW] = useState(16);
  const [gridH, setGridH] = useState(16);
  const [inputW, setInputW] = useState("16");
  const [inputH, setInputH] = useState("16");
  const [pixels, setPixels] = useState<Array<string | null>>(() =>
    buildDefaultStarship()
  );
  const [history, setHistory] = useState<Array<Array<string | null>>>([]);

  // Editor state
  const [tool, setTool] = useState<Tool>("draw");
  const [currentColor, setCurrentColor] = useState("#ff6b00");
  const [showGrid, setShowGrid] = useState(true);
  const [dragOver, setDragOver] = useState(false);

  // Sprite export options
  const [symbolName, setSymbolName] = useState("MY_GAME_ICON");
  const [useTransparency, setUseTransparency] = useState(true);

  // Game scaffolder options
  const [gameTitle, setGameTitle] = useState("Space Dodge");
  const [gameClass, setGameClass] = useState("SpaceDodgeGame");
  const [gameBuffered, setGameBuffered] = useState(true);

  // Toast feedback
  const [copiedId, setCopiedId] = useState<string | null>(null);
  const [statusToast, setStatusToast] = useState<string | null>(null);

  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const preview4xRef = useRef<HTMLCanvasElement | null>(null);
  const preview1xRef = useRef<HTMLCanvasElement | null>(null);
  const scaffolderIconRef = useRef<HTMLCanvasElement | null>(null);
  const fileInputRef = useRef<HTMLInputElement | null>(null);
  const isDrawingRef = useRef(false);
  const strokeSavedRef = useRef(false);

  const flashToast = useCallback((msg: string) => {
    setStatusToast(msg);
    setTimeout(() => {
      setStatusToast((cur) => (cur === msg ? null : cur));
    }, 2400);
  }, []);

  const pushHistory = useCallback((snapshot: Array<string | null>) => {
    setHistory((prev) => [...prev.slice(-24), [...snapshot]]);
  }, []);

  // Resize grid while preserving top-left artwork
  function resizeGrid(nextW: number, nextH: number) {
    const clampedW = Math.max(4, Math.min(64, Math.round(nextW) || 16));
    const clampedH = Math.max(4, Math.min(64, Math.round(nextH) || 16));
    pushHistory(pixels);
    const next = new Array<string | null>(clampedW * clampedH).fill(null);
    const minW = Math.min(gridW, clampedW);
    const minH = Math.min(gridH, clampedH);
    for (let y = 0; y < minH; y++) {
      for (let x = 0; x < minW; x++) {
        next[y * clampedW + x] = pixels[y * gridW + x];
      }
    }
    setGridW(clampedW);
    setGridH(clampedH);
    setInputW(String(clampedW));
    setInputH(String(clampedH));
    setPixels(next);
    flashToast(`Resized canvas to ${clampedW}×${clampedH}`);
  }

  // Render main pixel canvas + previews
  useEffect(() => {
    const canvas = canvasRef.current;
    if (canvas) {
      const ctx = canvas.getContext("2d");
      if (ctx) {
        const cell = Math.max(6, Math.floor(Math.min(368 / gridW, 368 / gridH)));
        canvas.width = gridW * cell;
        canvas.height = gridH * cell;
        ctx.clearRect(0, 0, canvas.width, canvas.height);

        for (let y = 0; y < gridH; y++) {
          for (let x = 0; x < gridW; x++) {
            const col = pixels[y * gridW + x];
            if (col) {
              ctx.fillStyle = col;
              ctx.fillRect(x * cell, y * cell, cell, cell);
            }
          }
        }

        if (showGrid) {
          ctx.strokeStyle = "rgba(255,255,255,0.11)";
          ctx.lineWidth = 1;
          for (let x = 0; x <= gridW; x++) {
            ctx.beginPath();
            ctx.moveTo(x * cell + 0.5, 0);
            ctx.lineTo(x * cell + 0.5, canvas.height);
            ctx.stroke();
          }
          for (let y = 0; y <= gridH; y++) {
            ctx.beginPath();
            ctx.moveTo(0, y * cell + 0.5);
            ctx.lineTo(canvas.width, y * cell + 0.5);
            ctx.stroke();
          }
        }
      }
    }

    // Draw scaled preview helper
    const drawScaled = (targetCanvas: HTMLCanvasElement | null, targetSize: number) => {
      if (!targetCanvas) return;
      const ctx = targetCanvas.getContext("2d");
      if (!ctx) return;
      targetCanvas.width = targetSize;
      targetCanvas.height = targetSize;
      ctx.clearRect(0, 0, targetSize, targetSize);
      const scale = Math.min(targetSize / gridW, targetSize / gridH);
      const offX = Math.floor((targetSize - gridW * scale) / 2);
      const offY = Math.floor((targetSize - gridH * scale) / 2);
      for (let y = 0; y < gridH; y++) {
        for (let x = 0; x < gridW; x++) {
          const col = pixels[y * gridW + x];
          if (col) {
            ctx.fillStyle = col;
            ctx.fillRect(
              offX + x * scale,
              offY + y * scale,
              Math.ceil(scale),
              Math.ceil(scale)
            );
          }
        }
      }
    };

    drawScaled(preview4xRef.current, 64);
    drawScaled(scaffolderIconRef.current, 48);

    // 1x native pixel preview
    const p1 = preview1xRef.current;
    if (p1) {
      const ctx1 = p1.getContext("2d");
      if (ctx1) {
        p1.width = gridW;
        p1.height = gridH;
        ctx1.clearRect(0, 0, gridW, gridH);
        for (let y = 0; y < gridH; y++) {
          for (let x = 0; x < gridW; x++) {
            const col = pixels[y * gridW + x];
            if (col) {
              ctx1.fillStyle = col;
              ctx1.fillRect(x, y, 1, 1);
            }
          }
        }
      }
    }
  }, [pixels, gridW, gridH, showGrid, activeTab]);

  // Global pointerup cleanup
  useEffect(() => {
    const onUp = () => {
      isDrawingRef.current = false;
      strokeSavedRef.current = false;
    };
    window.addEventListener("pointerup", onUp);
    return () => window.removeEventListener("pointerup", onUp);
  }, []);

  // RGB565 conversion + generated C++ code
  const rgb565Values = useMemo(() => {
    return pixels.map((col) => {
      if (!col) return useTransparency ? TRANSPARENT_KEY : 0x0000;
      const [r, g, b] = hexToRgb(col);
      let val = rgbTo565(r, g, b);
      if (useTransparency && val === TRANSPARENT_KEY) val ^= 0x0020;
      return val;
    });
  }, [pixels, useTransparency]);

  const sanitizedSym = useMemo(
    () => sanitizeSymbol(symbolName, "MY_SPRITE"),
    [symbolName]
  );

  const spriteHeaderCode = useMemo(() => {
    return [
      "#pragma once",
      "",
      "#include <Arduino.h>",
      '#include "../../../sdk/Sprite.h"',
      "",
      `static const uint16_t ${sanitizedSym}_BITS[${gridW * gridH}] PROGMEM = {`,
      formatArrayRows(rgb565Values),
      "};",
      "",
      `static const sdk::Sprite ${sanitizedSym} = {`,
      `  ${sanitizedSym}_BITS, ${gridW}, ${gridH}, ${hex565(
        useTransparency ? TRANSPARENT_KEY : 0x0000
      )}, ${useTransparency ? "true" : "false"}`,
      "};",
      "",
    ].join("\n");
  }, [sanitizedSym, gridW, gridH, rgb565Values, useTransparency]);

  const scaffoldData = useMemo(() => {
    const cleanTitle = gameTitle.trim() || "My Game";
    const cls = sanitizeClassName(gameClass);
    const folderName =
      cls
        .replace(/Game$/, "")
        .replace(/([a-z])([A-Z])/g, "$1_$2")
        .toLowerCase() || "my_game";
    const iconSym = sanitizeSymbol(cls + "_ICON", "GAME_ICON");

    const gameCode = [
      "#pragma once",
      "",
      '#include "../../sdk/Game.h"',
      '#include "../../sdk/Console.h"',
      "",
      `static const uint16_t ${iconSym}_BITS[${gridW * gridH}] PROGMEM = {`,
      formatArrayRows(rgb565Values),
      "};",
      "",
      `class ${cls} : public sdk::Game {`,
      "public:",
      `  const char* title() const override { return "${cleanTitle.replace(/"/g, '\\"')}"; }`,
      "",
      "  sdk::Sprite icon() const override {",
      `    return { ${iconSym}_BITS, ${gridW}, ${gridH}, ${hex565(
        useTransparency ? TRANSPARENT_KEY : 0x0000
      )}, ${useTransparency ? "true" : "false"} };`,
      "  }",
      "",
      gameBuffered
        ? null
        : "  bool usesFramebuffer() const override { return false; }\n",
      "  void onEnter(sdk::Console& console) override {",
      "    (void)console;",
      "    playerX_ = 150.0f;",
      "    playerY_ = 110.0f;",
      "    score_ = 0;",
      "  }",
      "",
      "  void onUpdate(sdk::Console& console, float dt) override {",
      "    const float speed = 130.0f;",
      "    playerX_ = constrain(playerX_ + console.input.axisX() * speed * dt, 8.0f, 292.0f);",
      "    playerY_ = constrain(playerY_ + console.input.axisY() * speed * dt, 28.0f, 212.0f);",
      "",
      "    if (console.input.pressed(sdk::BTN_A)) {",
      "      ++score_;",
      "      console.audio.playSelect();",
      "    }",
      "  }",
      "",
      "  void onRender(sdk::Console& console) override {",
      "    auto& disp = console.display;",
      "    disp.clear(sdk::Colors::PanelBg);",
      "",
      "    char hud[32];",
      `    snprintf(hud, sizeof(hud), "${cleanTitle.replace(/"/g, '\\"')}  |  SCORE: %d", score_);`,
      "    disp.drawCenteredText(hud, 8, sdk::Colors::Yellow, 1);",
      "    disp.drawSprite(icon(), (int)playerX_, (int)playerY_, 2);",
      '    disp.drawCenteredText("D-PAD: Move   A: Action   HOME: Menu", 224, sdk::Colors::LightGray, 1);',
      "  }",
      "",
      "private:",
      "  float playerX_ = 150.0f;",
      "  float playerY_ = 110.0f;",
      "  int score_ = 0;",
      "};",
      "",
    ]
      .filter((l): l is string => l !== null)
      .join("\n");

    const pathInstructions = [
      `// 1. Save ${cls}.h into:`,
      `//    FinalProject/src/games/${folderName}/${cls}.h`,
      `//    (put any extra sprites in FinalProject/src/games/${folderName}/assets/)`,
      ``,
      `// 2. Build! PlatformIO automatically discovers your folder via`,
      `//    scripts/discover_games.py and adds it to the Öland Main Menu:`,
      `//    pio run -d FinalProject -e hardware`,
      ``,
      `// 3. Flash .pio/build/hardware/firmware.bin right from this site over USB-C!`,
    ].join("\n");

    return {
      cls,
      folderName,
      fileName: `${cls}.h`,
      displayPath: `${folderName}/${cls}.h`,
      gameCode,
      pathInstructions,
    };
  }, [gameTitle, gameClass, gameBuffered, gridW, gridH, rgb565Values, useTransparency]);

  // Pointer drawing logic
  function applyCanvasEvent(e: React.PointerEvent<HTMLCanvasElement>) {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();
    const x = Math.floor(((e.clientX - rect.left) / rect.width) * gridW);
    const y = Math.floor(((e.clientY - rect.top) / rect.height) * gridH);
    if (x < 0 || x >= gridW || y < 0 || y >= gridH) return;
    const idx = y * gridW + x;

    if (tool === "pick") {
      const picked = pixels[idx];
      if (picked) {
        setCurrentColor(picked);
        setTool("draw");
        flashToast(`Picked color ${picked}`);
      }
      return;
    }

    if (tool === "fill") {
      const targetColor = pixels[idx];
      if (targetColor === currentColor) return;
      pushHistory(pixels);
      const next = [...pixels];
      const stack: Array<[number, number]> = [[x, y]];
      while (stack.length) {
        const [cx, cy] = stack.pop()!;
        if (cx < 0 || cx >= gridW || cy < 0 || cy >= gridH) continue;
        const ci = cy * gridW + cx;
        if (next[ci] !== targetColor) continue;
        next[ci] = currentColor;
        stack.push([cx + 1, cy], [cx - 1, cy], [cx, cy + 1], [cx, cy - 1]);
      }
      setPixels(next);
      return;
    }

    const nextVal = tool === "draw" ? currentColor : null;
    if (pixels[idx] === nextVal) return;

    if (!strokeSavedRef.current) {
      pushHistory(pixels);
      strokeSavedRef.current = true;
    }
    setPixels((prev) => {
      if (prev[idx] === nextVal) return prev;
      const copy = [...prev];
      copy[idx] = nextVal;
      return copy;
    });
  }

  function handleUndo() {
    setHistory((prev) => {
      if (prev.length === 0) return prev;
      const last = prev[prev.length - 1];
      if (last.length === gridW * gridH) {
        setPixels(last);
      }
      return prev.slice(0, -1);
    });
  }

  function handleFlipHorizontal() {
    pushHistory(pixels);
    const next = new Array<string | null>(gridW * gridH).fill(null);
    for (let y = 0; y < gridH; y++) {
      for (let x = 0; x < gridW; x++) {
        next[y * gridW + (gridW - 1 - x)] = pixels[y * gridW + x];
      }
    }
    setPixels(next);
  }

  function handleClear() {
    pushHistory(pixels);
    setPixels(new Array<string | null>(gridW * gridH).fill(null));
  }

  function handleResetSample() {
    pushHistory(pixels);
    setGridW(16);
    setGridH(16);
    setInputW("16");
    setInputH("16");
    setPixels(buildDefaultStarship());
    flashToast("Loaded sample starship icon (16×16)");
  }

  function importImageFile(file: File) {
    const reader = new FileReader();
    reader.onload = () => {
      const img = new Image();
      img.onload = () => {
        const tmp = document.createElement("canvas");
        tmp.width = gridW;
        tmp.height = gridH;
        const tctx = tmp.getContext("2d");
        if (!tctx) return;
        tctx.imageSmoothingEnabled = false;
        tctx.drawImage(img, 0, 0, gridW, gridH);
        const data = tctx.getImageData(0, 0, gridW, gridH).data;
        const next = new Array<string | null>(gridW * gridH).fill(null);
        for (let i = 0; i < gridW * gridH; i++) {
          const r = data[i * 4];
          const g = data[i * 4 + 1];
          const b = data[i * 4 + 2];
          const a = data[i * 4 + 3];
          if (a < 128) {
            next[i] = null;
          } else {
            next[i] =
              "#" +
              [r, g, b].map((v) => v.toString(16).padStart(2, "0")).join("");
          }
        }
        pushHistory(pixels);
        setPixels(next);
        const base = file.name.replace(/\.[^.]+$/, "");
        setSymbolName(sanitizeSymbol(base + "_ICON", "MY_ICON"));
        flashToast(`Imported ${file.name} (${gridW}×${gridH})`);
      };
      if (typeof reader.result === "string") {
        img.src = reader.result;
      }
    };
    reader.readAsDataURL(file);
  }

  async function copyText(id: string, text: string, label: string) {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedId(id);
      flashToast(label);
      setTimeout(() => setCopiedId((cur) => (cur === id ? null : cur)), 1800);
    } catch {
      flashToast("Copy failed — select and copy manually.");
    }
  }

  function downloadText(filename: string, text: string) {
    const blob = new Blob([text], { type: "text/plain;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = filename;
    a.click();
    URL.revokeObjectURL(url);
    flashToast(`Downloaded ${filename}`);
  }

  const progmemBytes = gridW * gridH * 2;

  return (
    <div>
      {/* Studio Slate Hero Header */}
      <section className="bg-[#6b727c] text-white pt-24 pb-12 sm:pt-30 sm:pb-16 px-5 sm:px-8">
        <div className="max-w-6xl mx-auto flex flex-col md:flex-row md:items-end justify-between gap-6">
          <div>
            <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-black/25 text-[#ff9347] text-xs font-extrabold uppercase tracking-wider">
              <Sparkles className="w-3.5 h-3.5" />
              Öland Creator Suite
            </div>
            <h1 className="mt-4 text-5xl sm:text-6xl font-black tracking-tight leading-[0.98]">
              Sprite <span className="text-[#ff7a1a]">Studio.</span>
            </h1>
            <p className="mt-4 text-base sm:text-xl text-white/90 max-w-2xl leading-snug font-medium">
              Paint pixel art or drop any image to export RGB565{" "}
              <code className="font-mono text-sm bg-black/20 px-1.5 py-0.5 rounded">
                sdk::Sprite
              </code>{" "}
              headers and ready-to-compile Öland game files.
            </p>
          </div>

          {/* Clean Tab Switcher */}
          <div className="inline-flex rounded-full bg-black/25 p-1.5 border border-white/15 self-start md:self-end shrink-0">
            <button
              type="button"
              onClick={() => setActiveTab("sprite")}
              className={`inline-flex items-center gap-2 px-4 sm:px-5 py-2 rounded-full text-xs sm:text-sm font-extrabold transition-all cursor-pointer ${
                activeTab === "sprite"
                  ? "bg-[#ff6b00] text-white shadow-sm"
                  : "text-white/80 hover:text-white"
              }`}
            >
              <Paintbrush className="w-4 h-4" />
              1. Sprite &amp; Icon Editor
            </button>
            <button
              type="button"
              onClick={() => setActiveTab("scaffolder")}
              className={`inline-flex items-center gap-2 px-4 sm:px-5 py-2 rounded-full text-xs sm:text-sm font-extrabold transition-all cursor-pointer ${
                activeTab === "scaffolder"
                  ? "bg-[#ff6b00] text-white shadow-sm"
                  : "text-white/80 hover:text-white"
              }`}
            >
              <Wand2 className="w-4 h-4" />
              2. Game Scaffolder
            </button>
          </div>
        </div>
      </section>

      {/* Main Workspace */}
      <section className="bg-[#faf8f5] py-10 sm:py-14 px-5 sm:px-8">
        <div className="max-w-6xl mx-auto">
          {/* Live status banner */}
          <div className="h-7 mb-4 flex items-center justify-end">
            {statusToast && (
              <div className="tab-swap inline-flex items-center gap-2 px-3.5 py-1 rounded-full bg-[#1c1b18] text-[#ff852e] text-xs font-bold shadow-xs">
                <Check className="w-3.5 h-3.5 text-[#22c55e]" />
                {statusToast}
              </div>
            )}
          </div>

          {activeTab === "sprite" ? (
            <div
              key="sprite"
              className="tab-swap grid grid-cols-1 lg:grid-cols-2 gap-6 items-start"
            >
              {/* LEFT: Pixel Editor & Image Import */}
              <div className="rounded-3xl bg-white border border-[#e6e2da] p-6 sm:p-7 shadow-xs space-y-5">
                <div className="flex flex-wrap items-center justify-between gap-3">
                  <h2 className="text-xl font-black tracking-tight text-[#232220]">
                    Pixel Canvas.
                  </h2>

                  {/* Size presets */}
                  <div className="flex flex-wrap items-center gap-1.5">
                    {SIZE_PRESETS.map((p) => {
                      const active = gridW === p.w && gridH === p.h;
                      return (
                        <button
                          key={p.label}
                          type="button"
                          onClick={() => resizeGrid(p.w, p.h)}
                          title={`${p.label} (${p.desc})`}
                          className={`px-2.5 py-1 rounded-full text-xs font-extrabold cursor-pointer transition-colors ${
                            active
                              ? "bg-[#232220] text-[#ff852e]"
                              : "bg-[#faf8f5] text-[#66635d] border border-[#e6e2da] hover:border-[#232220]"
                          }`}
                        >
                          {p.label}
                        </button>
                      );
                    })}
                  </div>
                </div>

                {/* Custom W/H row */}
                <div className="flex flex-wrap items-center gap-2 text-xs font-bold text-[#66635d]">
                  <span>Custom:</span>
                  <input
                    type="number"
                    min={4}
                    max={64}
                    value={inputW}
                    onChange={(e) => setInputW(e.target.value)}
                    aria-label="Width"
                    className="w-16 px-2.5 py-1.5 rounded-xl bg-[#faf8f5] border border-[#dcd8cc] font-mono text-[#232220] focus:border-[#ff6b00] focus:outline-none"
                  />
                  <span>×</span>
                  <input
                    type="number"
                    min={4}
                    max={64}
                    value={inputH}
                    onChange={(e) => setInputH(e.target.value)}
                    aria-label="Height"
                    className="w-16 px-2.5 py-1.5 rounded-xl bg-[#faf8f5] border border-[#dcd8cc] font-mono text-[#232220] focus:border-[#ff6b00] focus:outline-none"
                  />
                  <button
                    type="button"
                    onClick={() => resizeGrid(Number(inputW), Number(inputH))}
                    className="px-3 py-1.5 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#dcd8cc] text-[#232220] font-extrabold cursor-pointer"
                  >
                    Resize
                  </button>
                </div>

                {/* Drag & Drop Image Importer */}
                <div
                  onClick={() => fileInputRef.current?.click()}
                  onDragOver={(e) => {
                    e.preventDefault();
                    setDragOver(true);
                  }}
                  onDragLeave={() => setDragOver(false)}
                  onDrop={(e) => {
                    e.preventDefault();
                    setDragOver(false);
                    const f = e.dataTransfer.files?.[0];
                    if (f) importImageFile(f);
                  }}
                  className={`rounded-2xl border-2 border-dashed px-4 py-3.5 text-center cursor-pointer transition-colors ${
                    dragOver
                      ? "border-[#ff6b00] bg-[#fff4eb] text-[#232220]"
                      : "border-[#d8d3c8] hover:border-[#ff6b00] bg-[#faf8f5] text-[#66635d]"
                  }`}
                >
                  <div className="flex items-center justify-center gap-2 text-xs sm:text-sm font-semibold">
                    <ImagePlus className="w-4 h-4 text-[#ff6b00] shrink-0" />
                    <span>
                      Drop any PNG / JPG / GIF here, or{" "}
                      <strong className="text-[#232220] underline">
                        choose an image
                      </strong>
                    </span>
                  </div>
                  <input
                    ref={fileInputRef}
                    type="file"
                    accept="image/*"
                    onChange={(e) => {
                      const f = e.target.files?.[0];
                      if (f) importImageFile(f);
                      e.target.value = "";
                    }}
                    className="sr-only"
                  />
                </div>

                {/* Drawing Toolbar */}
                <div className="flex flex-wrap items-center justify-between gap-2">
                  <div className="flex flex-wrap items-center gap-1.5">
                    {(
                      [
                        { id: "draw", label: "Brush", icon: Paintbrush },
                        { id: "erase", label: "Eraser", icon: Eraser },
                        { id: "fill", label: "Fill", icon: PaintBucket },
                        { id: "pick", label: "Pick", icon: Pipette },
                      ] as const
                    ).map((t) => {
                      const Icon = t.icon;
                      const active = tool === t.id;
                      return (
                        <button
                          key={t.id}
                          type="button"
                          onClick={() => setTool(t.id)}
                          className={`inline-flex items-center gap-1.5 px-3 py-1.5 rounded-full text-xs font-extrabold transition-colors cursor-pointer ${
                            active
                              ? "bg-[#ff6b00] text-white shadow-xs"
                              : "bg-[#faf8f5] text-[#232220] border border-[#e6e2da] hover:border-[#232220]"
                          }`}
                        >
                          <Icon className="w-3.5 h-3.5" />
                          {t.label}
                        </button>
                      );
                    })}

                    <label
                      title="Custom brush color"
                      className="inline-flex items-center gap-1.5 pl-1 pr-2.5 py-1 rounded-full bg-[#faf8f5] border border-[#e6e2da] cursor-pointer"
                    >
                      <input
                        type="color"
                        value={currentColor}
                        onChange={(e) => {
                          setCurrentColor(e.target.value);
                          setTool("draw");
                        }}
                        className="w-5 h-5 rounded-full border-0 bg-transparent cursor-pointer"
                      />
                      <span className="font-mono text-[11px] font-bold text-[#232220] uppercase">
                        {currentColor}
                      </span>
                    </label>
                  </div>

                  {/* Utility actions */}
                  <div className="flex items-center gap-1">
                    <button
                      type="button"
                      onClick={handleUndo}
                      disabled={history.length === 0}
                      title="Undo"
                      aria-label="Undo"
                      className="p-2 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#e6e2da] text-[#232220] disabled:opacity-40 cursor-pointer"
                    >
                      <Undo2 className="w-3.5 h-3.5" />
                    </button>
                    <button
                      type="button"
                      onClick={handleFlipHorizontal}
                      title="Flip horizontally"
                      aria-label="Flip horizontally"
                      className="p-2 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#e6e2da] text-[#232220] cursor-pointer"
                    >
                      <FlipHorizontal2 className="w-3.5 h-3.5" />
                    </button>
                    <button
                      type="button"
                      onClick={() => setShowGrid((g) => !g)}
                      title="Toggle grid lines"
                      aria-label="Toggle grid lines"
                      className={`p-2 rounded-full border cursor-pointer ${
                        showGrid
                          ? "bg-[#232220] text-[#ff852e] border-[#232220]"
                          : "bg-[#faf8f5] text-[#232220] border-[#e6e2da]"
                      }`}
                    >
                      <Grid3X3 className="w-3.5 h-3.5" />
                    </button>
                    <button
                      type="button"
                      onClick={handleResetSample}
                      title="Load sample icon"
                      aria-label="Load sample icon"
                      className="p-2 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#e6e2da] text-[#232220] cursor-pointer"
                    >
                      <RotateCcw className="w-3.5 h-3.5" />
                    </button>
                    <button
                      type="button"
                      onClick={handleClear}
                      title="Clear canvas"
                      aria-label="Clear canvas"
                      className="p-2 rounded-full bg-[#fef2f2] hover:bg-[#fee2e2] border border-[#fecaca] text-[#dc2626] cursor-pointer"
                    >
                      <Trash2 className="w-3.5 h-3.5" />
                    </button>
                  </div>
                </div>

                {/* Color Palette Swatches */}
                <div className="flex flex-wrap gap-1.5">
                  {SWATCHES.map((hex) => (
                    <button
                      key={hex}
                      type="button"
                      onClick={() => {
                        setCurrentColor(hex);
                        setTool("draw");
                      }}
                      title={hex}
                      aria-label={`Color ${hex}`}
                      className={`w-6 h-6 rounded-lg cursor-pointer transition-transform border-2 ${
                        currentColor.toLowerCase() === hex.toLowerCase() &&
                        tool !== "erase"
                          ? "border-[#232220] scale-115 shadow-sm"
                          : "border-black/15 hover:scale-105"
                      }`}
                      style={{ backgroundColor: hex }}
                    />
                  ))}
                </div>

                {/* Pixel Canvas Stage */}
                <div className="rounded-2xl bg-[#1c1b18] p-4 sm:p-5 flex items-center justify-center overflow-auto">
                  <canvas
                    ref={canvasRef}
                    onPointerDown={(e) => {
                      e.currentTarget.setPointerCapture(e.pointerId);
                      isDrawingRef.current = true;
                      strokeSavedRef.current = false;
                      applyCanvasEvent(e);
                    }}
                    onPointerMove={(e) => {
                      if (
                        isDrawingRef.current &&
                        (tool === "draw" || tool === "erase")
                      ) {
                        applyCanvasEvent(e);
                      }
                    }}
                    className="pixel-art cursor-crosshair touch-none rounded-md border border-white/20"
                    style={{
                      background:
                        "repeating-conic-gradient(#2c2a26 0% 25%, #201f1c 0% 50%) 50% / 16px 16px",
                    }}
                  />
                </div>
              </div>

              {/* RIGHT: Menu Tile Preview & C++ Export */}
              <div className="rounded-3xl bg-white border border-[#e6e2da] p-6 sm:p-7 shadow-xs space-y-5">
                <h2 className="text-xl font-black tracking-tight text-[#232220]">
                  Menu Preview &amp; C++ Export.
                </h2>

                {/* Authentic Öland Main Menu Tile Preview */}
                <div className="rounded-2xl bg-[#1c1b18] text-white p-4 sm:p-5 flex flex-wrap items-center gap-5">
                  {/* Selected 4x Launcher Tile */}
                  <div className="w-[74px] h-[74px] rounded-xl bg-[#ff6b00]/20 ring-2 ring-[#ff6b00] flex items-center justify-center shrink-0">
                    <canvas
                      ref={preview4xRef}
                      width={64}
                      height={64}
                      className="pixel-art"
                    />
                  </div>

                  {/* 1x Crisp Preview */}
                  <div className="p-2 rounded-xl bg-white/10 border border-white/15 flex items-center justify-center shrink-0">
                    <canvas
                      ref={preview1xRef}
                      className="pixel-art"
                      style={{
                        width: Math.min(48, gridW * 2),
                        height: Math.min(48, gridH * 2),
                      }}
                    />
                  </div>

                  <div className="min-w-0 flex-1">
                    <div className="text-sm font-extrabold text-white">
                      Öland Launcher Preview (4× Tile)
                    </div>
                    <div className="mt-1 font-mono text-xs text-[#ff852e]">
                      {gridW}×{gridH} px · {progmemBytes} bytes PROGMEM
                    </div>
                    <div className="mt-0.5 font-mono text-[11px] text-white/60">
                      Transparency key: {useTransparency ? "0xF81F" : "disabled"}
                    </div>
                  </div>
                </div>

                {/* Export Controls */}
                <div className="grid grid-cols-1 sm:grid-cols-2 gap-3 items-center">
                  <div>
                    <label
                      htmlFor="sprite-symbol"
                      className="block text-[11px] font-extrabold uppercase tracking-wider text-[#66635d] mb-1"
                    >
                      C++ Symbol Name
                    </label>
                    <input
                      id="sprite-symbol"
                      type="text"
                      value={symbolName}
                      onChange={(e) => setSymbolName(e.target.value)}
                      className="w-full px-3.5 py-2 rounded-xl bg-[#faf8f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none font-mono text-sm font-bold text-[#232220]"
                    />
                  </div>

                  <label className="inline-flex items-center gap-2.5 pt-4 text-xs sm:text-sm font-semibold text-[#232220] cursor-pointer select-none">
                    <input
                      type="checkbox"
                      checked={useTransparency}
                      onChange={(e) => setUseTransparency(e.target.checked)}
                      className="w-4 h-4 accent-[#ff6b00] rounded"
                    />
                    <span>
                      Transparent empty pixels (
                      <code className="font-mono text-xs">0xF81F</code>)
                    </span>
                  </label>
                </div>

                {/* Generated C++ Header */}
                <div className="rounded-2xl overflow-hidden bg-[#1c1b18] border border-black/15">
                  <div className="flex items-center justify-between px-4 py-2.5 bg-white/5 border-b border-white/10">
                    <span className="font-mono text-xs text-white/75 flex items-center gap-2">
                      <span className="w-2.5 h-2.5 rounded-full bg-[#ff6b00]" />
                      {sanitizedSym.toLowerCase()}.h
                    </span>
                    <span className="font-mono text-[11px] text-white/45">
                      RGB565 PROGMEM
                    </span>
                  </div>
                  <pre className="p-4 max-h-[340px] overflow-auto text-xs font-mono leading-relaxed text-[#f4f1e8]">
                    <code>{spriteHeaderCode}</code>
                  </pre>
                </div>

                {/* Action buttons */}
                <div className="flex flex-wrap gap-3">
                  <button
                    type="button"
                    onClick={() =>
                      downloadText(
                        `${sanitizedSym.toLowerCase()}.h`,
                        spriteHeaderCode
                      )
                    }
                    className="tactile-btn inline-flex items-center gap-2 px-5 py-2.5 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-sm font-extrabold cursor-pointer shadow-xs"
                  >
                    <Download className="w-4 h-4" />
                    Download .h File
                  </button>
                  <button
                    type="button"
                    onClick={() =>
                      copyText(
                        "sprite",
                        spriteHeaderCode,
                        "Copied C++ sprite header!"
                      )
                    }
                    className="tactile-btn inline-flex items-center gap-2 px-5 py-2.5 rounded-full bg-[#232220] hover:bg-black text-white text-sm font-extrabold cursor-pointer"
                  >
                    {copiedId === "sprite" ? (
                      <>
                        <Check className="w-4 h-4 text-[#22c55e]" />
                        Copied
                      </>
                    ) : (
                      <>
                        <Copy className="w-4 h-4" />
                        Copy C++ Header
                      </>
                    )}
                  </button>
                </div>
              </div>
            </div>
          ) : (
            <div
              key="scaffolder"
              className="tab-swap grid grid-cols-1 lg:grid-cols-2 gap-6 items-start"
            >
              {/* LEFT: Game Details */}
              <div className="rounded-3xl bg-white border border-[#e6e2da] p-6 sm:p-7 shadow-xs space-y-6">
                <div className="flex items-start justify-between gap-4">
                  <div>
                    <h2 className="text-xl font-black tracking-tight text-[#232220]">
                      New Game Details.
                    </h2>
                    <p className="mt-1 text-sm text-[#66635d]">
                      Your pixel artwork from Tab 1 is automatically embedded as
                      this game&apos;s Main Menu icon.
                    </p>
                  </div>

                  {/* Live icon badge from Tab 1 */}
                  <div className="w-14 h-14 rounded-2xl bg-[#1c1b18] ring-2 ring-[#ff6b00] flex items-center justify-center shrink-0">
                    <canvas
                      ref={scaffolderIconRef}
                      width={48}
                      height={48}
                      className="pixel-art"
                    />
                  </div>
                </div>

                <div className="space-y-4">
                  <div>
                    <label
                      htmlFor="scaffold-title"
                      className="block text-xs font-extrabold uppercase tracking-wider text-[#232220] mb-1.5"
                    >
                      Game Title (Main Menu Top Bar)
                    </label>
                    <input
                      id="scaffold-title"
                      type="text"
                      maxLength={20}
                      value={gameTitle}
                      onChange={(e) => {
                        setGameTitle(e.target.value);
                        setGameClass(sanitizeClassName(e.target.value));
                      }}
                      className="w-full px-4 py-2.5 rounded-xl bg-[#faf8f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-semibold"
                    />
                  </div>

                  <div>
                    <label
                      htmlFor="scaffold-class"
                      className="block text-xs font-extrabold uppercase tracking-wider text-[#232220] mb-1.5"
                    >
                      C++ Class Name
                    </label>
                    <input
                      id="scaffold-class"
                      type="text"
                      value={gameClass}
                      onChange={(e) => setGameClass(e.target.value)}
                      className="w-full px-4 py-2.5 rounded-xl bg-[#faf8f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none font-mono text-sm font-bold"
                    />
                  </div>

                  <label className="inline-flex items-center gap-2.5 text-sm font-semibold text-[#232220] cursor-pointer select-none">
                    <input
                      type="checkbox"
                      checked={gameBuffered}
                      onChange={(e) => setGameBuffered(e.target.checked)}
                      className="w-4 h-4 accent-[#ff6b00] rounded"
                    />
                    Use flicker-free 320×240 framebuffer (recommended for action games)
                  </label>
                </div>

                {/* Folder Placement Snippet */}
                <div className="pt-2">
                  <h3 className="text-sm font-extrabold uppercase tracking-wider text-[#66635d] mb-2.5">
                    Where to Save &amp; Build
                  </h3>
                  <div className="rounded-2xl overflow-hidden bg-[#1c1b18] border border-black/15">
                    <pre className="p-4 overflow-x-auto text-xs font-mono leading-relaxed text-[#f4f1e8]">
                      <code>{scaffoldData.pathInstructions}</code>
                    </pre>
                  </div>
                  <button
                    type="button"
                    onClick={() =>
                      copyText(
                        "reg",
                        scaffoldData.pathInstructions,
                        "Copied path instructions!"
                      )
                    }
                    className="tactile-btn mt-3 inline-flex items-center gap-2 px-4 py-2 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#dcd8cc] text-[#232220] text-xs font-extrabold cursor-pointer"
                  >
                    {copiedId === "reg" ? (
                      <>
                        <Check className="w-3.5 h-3.5 text-[#22c55e]" />
                        Copied
                      </>
                    ) : (
                      <>
                        <Copy className="w-3.5 h-3.5" />
                        Copy Path Instructions
                      </>
                    )}
                  </button>
                </div>
              </div>

              {/* RIGHT: Generated Complete Game Header */}
              <div className="rounded-3xl bg-white border border-[#e6e2da] p-6 sm:p-7 shadow-xs space-y-5">
                <div className="flex flex-wrap items-center justify-between gap-2">
                  <h2 className="text-xl font-black tracking-tight text-[#232220]">
                    Generated Game Header.
                  </h2>
                  <span className="px-3 py-1 rounded-full bg-[#fff4eb] border border-[#ff6b00]/30 font-mono text-xs font-bold text-[#c44d00]">
                    {scaffoldData.displayPath}
                  </span>
                </div>

                <div className="rounded-2xl overflow-hidden bg-[#1c1b18] border border-black/15">
                  <div className="flex items-center justify-between px-4 py-2.5 bg-white/5 border-b border-white/10">
                    <span className="font-mono text-xs text-white/75 flex items-center gap-2">
                      <span className="w-2.5 h-2.5 rounded-full bg-[#ff6b00]" />
                      {scaffoldData.fileName}
                    </span>
                    <span className="font-mono text-[11px] text-white/45">
                      sdk::Game
                    </span>
                  </div>
                  <pre className="p-4 max-h-[420px] overflow-auto text-xs font-mono leading-relaxed text-[#f4f1e8]">
                    <code>{scaffoldData.gameCode}</code>
                  </pre>
                </div>

                <div className="flex flex-wrap gap-3">
                  <button
                    type="button"
                    onClick={() =>
                      downloadText(scaffoldData.fileName, scaffoldData.gameCode)
                    }
                    className="tactile-btn inline-flex items-center gap-2 px-5 py-2.5 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-sm font-extrabold cursor-pointer shadow-xs"
                  >
                    <Download className="w-4 h-4" />
                    Download {scaffoldData.fileName}
                  </button>
                  <button
                    type="button"
                    onClick={() =>
                      copyText(
                        "game",
                        scaffoldData.gameCode,
                        "Copied complete game header!"
                      )
                    }
                    className="tactile-btn inline-flex items-center gap-2 px-5 py-2.5 rounded-full bg-[#232220] hover:bg-black text-white text-sm font-extrabold cursor-pointer"
                  >
                    {copiedId === "game" ? (
                      <>
                        <Check className="w-4 h-4 text-[#22c55e]" />
                        Copied
                      </>
                    ) : (
                      <>
                        <Copy className="w-4 h-4" />
                        Copy Game Code
                      </>
                    )}
                  </button>
                </div>
              </div>
            </div>
          )}
        </div>
      </section>
    </div>
  );
}
