"use client";

import { useState } from "react";
import { CheckCircle2, Circle, Cpu, ShoppingCart, ExternalLink } from "lucide-react";

interface BomItem {
  id: string;
  part: string;
  qty: string;
  notes: string;
}

const BOM_ITEMS: BomItem[] = [
  {
    id: "esp32",
    part: "ESP32-S3-DevKitC-1 (N8R8)",
    qty: "1×",
    notes: "8 MB Flash + 8 MB Octal PSRAM for flicker-free 320×240 canvas",
  },
  {
    id: "display",
    part: "2.4″ ILI9341 SPI TFT Display",
    qty: "1×",
    notes: "320×240 RGB565 SPI screen (CS, DC, SCK, MOSI, RST, LED)",
  },
  {
    id: "buttons",
    part: "Tactile Pushbuttons + 5-Way Nav / D-Pad",
    qty: "6–8×",
    notes: "UP, DOWN, LEFT, RIGHT, A, B, SELECT, and HOME (active-LOW)",
  },
  {
    id: "pcb",
    part: "Öland Custom 2-Layer PCB (or Protoboard)",
    qty: "1×",
    notes: "Order using the downloadable Gerber bundle above",
  },
  {
    id: "case",
    part: "3D-Printed Enclosure Shell",
    qty: "1 set",
    notes: "Printed in PLA or PETG from the downloadable 3D Case STL",
  },
  {
    id: "audio",
    part: "PUI Audio AT-1224-TWT-5V-2-R + 1N4148 Diode",
    qty: "1× each",
    notes: "5V magnetic transducer with reverse-biased flyback diode on GPIO 7",
  },
  {
    id: "pot",
    part: "10 kΩ Linear Volume Potentiometer",
    qty: "1×",
    notes: "Wiper wired to ADC1 pin GPIO 8 (compatible with Wi-Fi / ESP-NOW)",
  },
  {
    id: "power",
    part: "Power Switch + 4× NiMH AA (or 5V LiPo Boost)",
    qty: "1 set",
    notes: "Add a 1N5817 series Schottky diode + 100 µF bulk cap on 5V-IN",
  },
  {
    id: "led",
    part: "Power Indicator LED + 330 Ω Resistor",
    qty: "1×",
    notes: "Visual power-on status indicator",
  },
];

const PINOUT_ROWS = [
  { signal: "TFT CS", pin: "GPIO 5", role: "SPI Chip Select" },
  { signal: "TFT DC", pin: "GPIO 4", role: "SPI Data / Command" },
  { signal: "TFT SCK", pin: "GPIO 12", role: "Hardware SPI Clock" },
  { signal: "TFT MOSI", pin: "GPIO 11", role: "Hardware SPI Data" },
  { signal: "TFT RST", pin: "ESP32 RST", role: "Display Reset" },
  { signal: "D-Pad UP", pin: "GPIO 45", role: "Active-LOW (no external pull-up)" },
  { signal: "D-Pad DOWN", pin: "GPIO 2", role: "Active-LOW" },
  { signal: "D-Pad LEFT", pin: "GPIO 48", role: "Active-LOW" },
  { signal: "D-Pad RIGHT", pin: "GPIO 1", role: "Active-LOW" },
  { signal: "Button A", pin: "GPIO 41", role: "Primary Action" },
  { signal: "Button B", pin: "GPIO 42 (or 17)", role: "Secondary / Cancel" },
  { signal: "SELECT", pin: "GPIO 39 (or 16)", role: "Menu / Alternate" },
  { signal: "HOME", pin: "GPIO 40", role: "Instant Exit to Menu" },
  { signal: "Piezo Audio", pin: "GPIO 7", role: "LEDC PWM + Flyback Diode" },
  { signal: "Volume Pot", pin: "GPIO 8 (ADC1)", role: "Analog Volume Input" },
];

export default function AssembleChecklist() {
  const [checked, setChecked] = useState<Record<string, boolean>>({});

  const doneCount = Object.values(checked).filter(Boolean).length;

  function toggle(id: string) {
    setChecked((prev) => ({ ...prev, [id]: !prev[id] }));
  }

  return (
    <div className="space-y-16">
      {/* Interactive BOM Checklist */}
      <div>
        <div className="flex flex-col sm:flex-row sm:items-end justify-between gap-3 mb-6">
          <div>
            <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
              Parts Checklist.
            </h2>
            <p className="mt-2 text-[#69665e]">
              Check off each component as you gather it on your workbench.
            </p>
          </div>
          <div className="flex flex-wrap items-center gap-2.5">
            <a
              href="https://www.digikey.com/en/mylists/list/JAZ2C9N3GM"
              target="_blank"
              rel="noopener noreferrer"
              className="tactile-btn inline-flex items-center gap-2 px-4 py-2 rounded-full bg-[#ff6b00] hover:bg-[#e55c00] text-white text-sm font-extrabold shadow-sm"
            >
              <ShoppingCart className="w-4 h-4" />
              Order Parts on DigiKey
              <ExternalLink className="w-3.5 h-3.5 opacity-85" />
            </a>
            <div className="inline-flex items-center gap-2 px-4 py-2 rounded-full bg-white border border-[#e6e2da] text-sm font-bold">
              <span className="text-[#ff6b00]">{doneCount}</span>
              <span className="text-[#66635d]">/ {BOM_ITEMS.length} ready</span>
            </div>
          </div>
        </div>

        <div className="rounded-3xl bg-white border border-[#e5e2d9] overflow-hidden divide-y divide-[#f0ede4]">
          {BOM_ITEMS.map((item) => {
            const isDone = !!checked[item.id];
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => toggle(item.id)}
                className={`w-full text-left px-5 sm:px-6 py-4 flex items-start gap-4 transition-colors cursor-pointer ${
                  isDone ? "bg-[#f8fdf9]" : "hover:bg-[#faf9f5]"
                }`}
              >
                <span className="mt-0.5 shrink-0">
                  {isDone ? (
                    <CheckCircle2 className="w-5 h-5 text-[#16a34a]" />
                  ) : (
                    <Circle className="w-5 h-5 text-[#c7c3b8]" />
                  )}
                </span>
                <div className="flex-1 min-w-0">
                  <div className="flex flex-wrap items-center gap-2">
                    <span
                      className={`font-extrabold text-sm sm:text-base ${
                        isDone ? "line-through text-[#69665e]" : "text-[#2b2923]"
                      }`}
                    >
                      {item.part}
                    </span>
                    <span className="px-2 py-0.5 rounded-full bg-[#faf9f5] border border-[#e5e2d9] font-mono text-xs font-bold text-[#2b2923]">
                      {item.qty}
                    </span>
                  </div>
                  <p className="mt-1 text-xs sm:text-sm text-[#69665e]">
                    {item.notes}
                  </p>
                </div>
              </button>
            );
          })}
        </div>
      </div>

      {/* Pinout Reference Table */}
      <div>
        <div className="mb-6">
          <h2 className="text-3xl sm:text-4xl font-black tracking-tight flex items-center gap-3">
            <Cpu className="w-8 h-8 text-[#ff6b00]" />
            Pinout Map.
          </h2>
          <p className="mt-2 text-[#69665e]">
            Exact ESP32-S3 GPIO assignments from{" "}
            <code className="font-mono text-xs bg-black/5 px-1.5 py-0.5 rounded">
              FinalProject/src/sdk/BoardConfig.h
            </code>
            .
          </p>
        </div>

        <div className="rounded-3xl bg-[#1e1d19] text-white overflow-hidden border border-black/15">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-sm">
              <thead className="bg-white/5 text-xs uppercase tracking-wider text-[#ff852e]">
                <tr>
                  <th className="py-3.5 px-5 font-extrabold">Signal</th>
                  <th className="py-3.5 px-5 font-extrabold">ESP32-S3 Pin</th>
                  <th className="py-3.5 px-5 font-extrabold">Notes</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-white/10 font-mono text-xs sm:text-sm">
                {PINOUT_ROWS.map((row) => (
                  <tr key={row.signal} className="hover:bg-white/5">
                    <td className="py-3 px-5 font-sans font-bold text-white">
                      {row.signal}
                    </td>
                    <td className="py-3 px-5 text-[#ff852e] font-bold">
                      {row.pin}
                    </td>
                    <td className="py-3 px-5 font-sans text-white/70">
                      {row.role}
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      </div>
    </div>
  );
}
