"use client";

import { useEffect, useRef, useState } from "react";
import {
  AlertTriangle,
  CheckCircle2,
  Cpu,
  Download,
  FileCode2,
  Terminal,
  Usb,
  Zap,
} from "lucide-react";

export interface FlashTarget {
  title: string;
  subtitle: string;
  mode: "full-os" | "app-bin" | "custom-bin";
  /** URL to fetch a single .bin when mode === "app-bin" */
  binUrl?: string;
  /** Optional fallback download URL (e.g. source zip) */
  sourceUrl?: string;
  sourceLabel?: string;
}

interface WebSerialFlasherProps {
  target?: FlashTarget;
  compact?: boolean;
  onSuccess?: () => void;
}

type FlashState =
  | "idle"
  | "connecting"
  | "downloading"
  | "flashing"
  | "done"
  | "error";

interface SerialNavigator extends Navigator {
  serial?: {
    requestPort: (options?: {
      filters?: Array<{ usbVendorId?: number; usbProductId?: number }>;
    }) => Promise<unknown>;
  };
}

const DEFAULT_TARGET: FlashTarget = {
  title: "Öland OS + All 6 Built-In Games",
  subtitle:
    "Flashes bootloader (0x0000), partition table (0x8000), and full Öland ESP32-S3 firmware (0x10000) directly over USB-C.",
  mode: "full-os",
};

export default function WebSerialFlasher({
  target = DEFAULT_TARGET,
  compact = false,
  onSuccess,
}: WebSerialFlasherProps) {
  const [supported, setSupported] = useState<boolean | null>(null);
  const [state, setState] = useState<FlashState>("idle");
  const [statusText, setStatusText] = useState("Ready to connect via USB-C");
  const [progress, setProgress] = useState(0);
  const [chipLabel, setChipLabel] = useState<string | null>(null);
  const [errorMsg, setErrorMsg] = useState<string | null>(null);
  const [logs, setLogs] = useState<string[]>([]);
  const [showLogs, setShowLogs] = useState(false);

  const [baudRate, setBaudRate] = useState<number>(460800);
  const [eraseAll, setEraseAll] = useState<boolean>(false);
  const [activeTab, setActiveTab] = useState<"preset" | "custom">(
    target.mode === "custom-bin" ? "custom" : "preset"
  );
  const [customFile, setCustomFile] = useState<File | null>(null);
  const [customOffset, setCustomOffset] = useState<"0x10000" | "0x0000">(
    "0x10000"
  );

  const logEndRef = useRef<HTMLDivElement | null>(null);

  useEffect(() => {
    const nav = navigator as SerialNavigator;
    setSupported(typeof window !== "undefined" && Boolean(nav.serial));
  }, []);

  useEffect(() => {
    if (showLogs && logEndRef.current) {
      logEndRef.current.scrollIntoView({ behavior: "smooth", block: "nearest" });
    }
  }, [logs, showLogs]);

  function appendLog(line: string) {
    const cleaned = line.replace(/\r/g, "");
    if (!cleaned.trim()) return;
    setLogs((prev) => [...prev.slice(-140), cleaned]);
  }

  async function fetchBytes(url: string): Promise<Uint8Array> {
    const res = await fetch(url, { cache: "no-store" });
    if (!res.ok) {
      throw new Error(`Failed to fetch firmware image (${res.status}): ${url}`);
    }
    return new Uint8Array(await res.arrayBuffer());
  }

  async function handleFlash() {
    const nav = navigator as SerialNavigator;
    if (!nav.serial) {
      setErrorMsg(
        "Web Serial is not available in this browser. Please open this page in Chrome, Edge, or Brave on desktop."
      );
      setState("error");
      return;
    }

    if (activeTab === "custom" && !customFile) {
      setErrorMsg("Please choose a compiled .bin file first.");
      setState("error");
      return;
    }

    setErrorMsg(null);
    setLogs([]);
    setProgress(0);
    setChipLabel(null);
    setState("connecting");
    setStatusText("Select your Öland ESP32-S3 USB port...");

    let transport: { disconnect: () => Promise<void> } | null = null;

    try {
      const port = await nav.serial.requestPort();

      setStatusText("Preparing firmware images...");
      setState("downloading");

      const fileArray: Array<{ data: Uint8Array; address: number }> = [];

      if (activeTab === "custom" && customFile) {
        const bytes = new Uint8Array(await customFile.arrayBuffer());
        const address = customOffset === "0x0000" ? 0x0 : 0x10000;
        fileArray.push({ data: bytes, address });
        appendLog(
          `Loaded local binary "${customFile.name}" (${bytes.length.toLocaleString()} bytes) @ ${customOffset}`
        );
      } else if (target.mode === "app-bin" && target.binUrl) {
        const appBytes = await fetchBytes(target.binUrl);
        fileArray.push({ data: appBytes, address: 0x10000 });
        appendLog(
          `Loaded "${target.title}" binary (${appBytes.length.toLocaleString()} bytes) @ 0x10000`
        );
      } else {
        const [bootloader, partitions, firmware] = await Promise.all([
          fetchBytes("/firmware/bootloader.bin"),
          fetchBytes("/firmware/partitions.bin"),
          fetchBytes("/firmware/firmware.bin"),
        ]);
        fileArray.push(
          { data: bootloader, address: 0x0 },
          { data: partitions, address: 0x8000 },
          { data: firmware, address: 0x10000 }
        );
        appendLog(
          `Loaded Öland OS bundle: bootloader (${bootloader.length} B), partitions (${partitions.length} B), firmware (${firmware.length.toLocaleString()} B)`
        );
      }

      const totalBytes = fileArray.reduce((sum, f) => sum + f.data.length, 0);

      setState("connecting");
      setStatusText("Handshaking with ESP32-S3 bootloader...");

      const { ESPLoader, Transport } = await import("esptool-js");
      // eslint-disable-next-line @typescript-eslint/no-explicit-any
      const serialTransport = new Transport(port as any, false);
      transport = serialTransport;

      const terminal = {
        clean: () => setLogs([]),
        writeLine: (data: string) => appendLog(data),
        write: (data: string) => appendLog(data),
      };

      const loader = new ESPLoader({
        transport: serialTransport,
        baudrate: baudRate,
        romBaudrate: 115200,
        terminal,
      });

      const chip = await loader.main("default_reset");
      setChipLabel(chip);
      appendLog(`Connected to ${chip}`);

      setState("flashing");
      setStatusText(
        eraseAll
          ? "Erasing flash & writing firmware..."
          : `Flashing ${target.title} to ${chip}...`
      );

      const completedBeforeFile = fileArray.map((_, idx) =>
        fileArray
          .slice(0, idx)
          .reduce((sum, item) => sum + item.data.length, 0)
      );

      await loader.writeFlash({
        fileArray,
        flashMode: "keep",
        flashFreq: "keep",
        flashSize: "detect",
        eraseAll,
        compress: true,
        reportProgress: (fileIndex, written, total) => {
          const base = completedBeforeFile[fileIndex] ?? 0;
          const fileLen = fileArray[fileIndex]?.data.length ?? total;
          const fileFrac = total > 0 ? written / total : 0;
          const overall = Math.min(
            100,
            Math.round(((base + fileFrac * fileLen) / Math.max(totalBytes, 1)) * 100)
          );
          setProgress(overall);
          setStatusText(
            `Flashing image ${fileIndex + 1}/${fileArray.length} — ${overall}%`
          );
        },
      });

      setProgress(100);
      setStatusText("Rebooting Öland...");
      await loader.after("hard_reset");
      appendLog("Flash complete! Device reset.");

      setState("done");
      setStatusText("Flashed successfully! Your Öland is rebooting.");
      onSuccess?.();
    } catch (err) {
      const msg =
        err instanceof Error ? err.message : "Flashing failed unexpectedly.";
      if (msg.toLowerCase().includes("no port selected")) {
        setState("idle");
        setStatusText("Port selection canceled. Ready when you are.");
      } else {
        setState("error");
        setErrorMsg(
          `${msg} — Tip: make sure the battery switch is OFF, try a data-capable USB-C cable, or hold the BOOT button while plugging in.`
        );
        appendLog(`ERROR: ${msg}`);
      }
    } finally {
      if (transport) {
        try {
          await transport.disconnect();
        } catch {
          // ignore disconnect cleanup errors
        }
      }
    }
  }

  const isBusy =
    state === "connecting" || state === "downloading" || state === "flashing";

  return (
    <div
      className={`rounded-3xl bg-[#1c1b18] text-white border border-white/10 ${
        compact ? "p-5 sm:p-6" : "p-6 sm:p-8"
      }`}
    >
      {/* Header */}
      <div className="flex flex-col sm:flex-row sm:items-start justify-between gap-4">
        <div className="flex items-start gap-3.5">
          <div className="w-11 h-11 rounded-2xl bg-[#ff6b00] text-white flex items-center justify-center shrink-0">
            <Usb className="w-5 h-5" />
          </div>
          <div>
            <div className="inline-flex items-center gap-2 text-[11px] font-mono uppercase tracking-wider text-[#ff852e] font-bold">
              Web Serial · Direct USB-C Flash
              {chipLabel && (
                <span className="px-2 py-0.5 rounded-full bg-white/10 text-white">
                  {chipLabel}
                </span>
              )}
            </div>
            <h3 className="mt-1 text-xl sm:text-2xl font-black tracking-tight">
              {activeTab === "custom" ? "Flash Custom .bin" : target.title}
            </h3>
            <p className="mt-1 text-xs sm:text-sm text-white/70 max-w-2xl leading-relaxed">
              {activeTab === "custom"
                ? "Select any compiled ESP32-S3 .bin file from your computer and flash it directly over USB-C—no CLI tools required."
                : target.subtitle}
            </p>
          </div>
        </div>

        {/* Preset vs Custom .bin switch */}
        {target.mode !== "custom-bin" && (
          <div className="inline-flex rounded-full bg-white/10 p-1 self-start shrink-0">
            <button
              type="button"
              disabled={isBusy}
              onClick={() => setActiveTab("preset")}
              className={`px-3 py-1 rounded-full text-xs font-extrabold transition-colors cursor-pointer ${
                activeTab === "preset"
                  ? "bg-[#ff6b00] text-white"
                  : "text-white/70 hover:text-white"
              }`}
            >
              Official Image
            </button>
            <button
              type="button"
              disabled={isBusy}
              onClick={() => setActiveTab("custom")}
              className={`px-3 py-1 rounded-full text-xs font-extrabold transition-colors cursor-pointer ${
                activeTab === "custom"
                  ? "bg-[#ff6b00] text-white"
                  : "text-white/70 hover:text-white"
              }`}
            >
              Custom .bin
            </button>
          </div>
        )}
      </div>

      {/* Unsupported browser warning */}
      {supported === false && (
        <div className="mt-5 rounded-2xl bg-[#ff6b00]/15 border border-[#ff6b00]/40 p-4 flex items-start gap-3 text-xs sm:text-sm text-white/90">
          <AlertTriangle className="w-4 h-4 text-[#ff852e] shrink-0 mt-0.5" />
          <div>
            <strong>Web Serial requires Chrome, Edge, Opera, or Brave on desktop.</strong>{" "}
            Your current browser doesn&apos;t expose{" "}
            <code className="font-mono text-xs">navigator.serial</code>. Switch
            to a Chromium browser to flash via USB-C, or download the firmware
            files manually.
          </div>
        </div>
      )}

      {/* Custom .bin picker */}
      {activeTab === "custom" && (
        <div className="mt-5 grid grid-cols-1 sm:grid-cols-[1fr_auto] gap-3 items-center">
          <label className="flex items-center justify-between gap-3 px-4 py-3 rounded-2xl border border-dashed border-white/25 hover:border-[#ff6b00] bg-white/5 cursor-pointer transition-colors">
            <div className="flex items-center gap-3 min-w-0">
              <FileCode2 className="w-5 h-5 text-[#ff852e] shrink-0" />
              <div className="min-w-0">
                <div className="text-sm font-bold text-white truncate">
                  {customFile ? customFile.name : "Choose a compiled .bin file"}
                </div>
                <div className="text-[11px] text-white/55 font-mono">
                  {customFile
                    ? `${(customFile.size / 1024).toFixed(1)} KB`
                    : "e.g. .pio/build/hardware/firmware.bin"}
                </div>
              </div>
            </div>
            <span className="px-3 py-1 rounded-full bg-white/10 text-xs font-bold shrink-0">
              Browse
            </span>
            <input
              type="file"
              accept=".bin"
              disabled={isBusy}
              onChange={(e) => setCustomFile(e.target.files?.[0] ?? null)}
              className="sr-only"
            />
          </label>

          <select
            value={customOffset}
            disabled={isBusy}
            onChange={(e) =>
              setCustomOffset(e.target.value as "0x10000" | "0x0000")
            }
            aria-label="Flash offset address"
            className="px-3.5 py-3 rounded-2xl bg-white/10 border border-white/15 text-xs font-mono font-bold text-white focus:outline-none focus:border-[#ff6b00]"
          >
            <option value="0x10000" className="bg-[#1c1b18]">
              App Slot (0x10000)
            </option>
            <option value="0x0000" className="bg-[#1c1b18]">
              Merged Image (0x0000)
            </option>
          </select>
        </div>
      )}

      {/* Simple 3-step visual strip */}
      <div className="mt-5 grid grid-cols-1 sm:grid-cols-3 gap-2.5 text-xs">
        <div className="rounded-2xl bg-white/5 px-3.5 py-2.5 border border-white/10">
          <span className="font-mono font-black text-[#ff852e]">1.</span>{" "}
          <span className="text-white/85">
            Flip battery switch <strong>OFF</strong> &amp; plug in USB-C.
          </span>
        </div>
        <div className="rounded-2xl bg-white/5 px-3.5 py-2.5 border border-white/10">
          <span className="font-mono font-black text-[#ff852e]">2.</span>{" "}
          <span className="text-white/85">
            Click <strong>Connect &amp; Flash</strong> and pick the ESP32-S3 port.
          </span>
        </div>
        <div className="rounded-2xl bg-white/5 px-3.5 py-2.5 border border-white/10">
          <span className="font-mono font-black text-[#ff852e]">3.</span>{" "}
          <span className="text-white/85">
            Wait ~15 seconds—Öland reboots straight into the menu.
          </span>
        </div>
      </div>

      {/* Progress Bar */}
      {(isBusy || state === "done") && (
        <div className="mt-5">
          <div className="flex items-center justify-between text-xs font-mono mb-1.5">
            <span className="text-white/85">{statusText}</span>
            <span className="text-[#ff852e] font-bold">{progress}%</span>
          </div>
          <div className="w-full h-2.5 rounded-full bg-white/10 overflow-hidden">
            <div
              className={`h-full rounded-full transition-all duration-200 ${
                state === "done" ? "bg-[#22c55e]" : "bg-[#ff6b00]"
              }`}
              style={{ width: `${Math.max(progress, isBusy ? 6 : 0)}%` }}
            />
          </div>
        </div>
      )}

      {/* Success / Error callouts */}
      {state === "done" && (
        <div className="mt-4 flex items-center gap-2.5 px-4 py-3 rounded-2xl bg-[#22c55e]/15 border border-[#22c55e]/35 text-[#86efac] text-xs sm:text-sm font-semibold">
          <CheckCircle2 className="w-4 h-4 shrink-0" />
          Flash complete! Your Öland handheld is rebooting with the new software.
        </div>
      )}

      {errorMsg && (
        <div className="mt-4 flex items-start gap-2.5 px-4 py-3 rounded-2xl bg-[#ef4444]/15 border border-[#ef4444]/35 text-[#fca5a5] text-xs sm:text-sm font-medium">
          <AlertTriangle className="w-4 h-4 shrink-0 mt-0.5" />
          <span>{errorMsg}</span>
        </div>
      )}

      {/* Action Bar */}
      <div className="mt-6 flex flex-wrap items-center justify-between gap-4">
        <div className="flex flex-wrap items-center gap-3">
          <button
            type="button"
            disabled={isBusy || supported === false}
            onClick={handleFlash}
            className="tactile-btn inline-flex items-center gap-2 px-6 py-3 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] disabled:opacity-50 text-white font-extrabold text-sm shadow-md cursor-pointer"
          >
            <Zap className="w-4 h-4" />
            {isBusy ? "Flashing..." : "Connect & Flash Öland"}
          </button>

          {target.sourceUrl && (
            <a
              href={target.sourceUrl}
              download
              className="inline-flex items-center gap-1.5 px-4 py-2.5 rounded-full bg-white/10 hover:bg-white/15 text-white/90 text-xs font-bold transition-colors"
            >
              <Download className="w-3.5 h-3.5" />
              {target.sourceLabel ?? "Download File"}
            </a>
          )}
        </div>

        {/* Options & Log Toggle */}
        <div className="flex flex-wrap items-center gap-3 text-xs text-white/70">
          <label className="inline-flex items-center gap-1.5 cursor-pointer select-none">
            <input
              type="checkbox"
              checked={eraseAll}
              disabled={isBusy}
              onChange={(e) => setEraseAll(e.target.checked)}
              className="accent-[#ff6b00] rounded"
            />
            Erase flash
          </label>

          <select
            value={baudRate}
            disabled={isBusy}
            onChange={(e) => setBaudRate(Number(e.target.value))}
            aria-label="Serial baud rate"
            className="px-2.5 py-1 rounded-full bg-white/10 border border-white/15 text-[11px] font-mono text-white focus:outline-none"
          >
            <option value={460800} className="bg-[#1c1b18]">
              460800 baud
            </option>
            <option value={115200} className="bg-[#1c1b18]">
              115200 baud (safe)
            </option>
          </select>

          <button
            type="button"
            onClick={() => setShowLogs((s) => !s)}
            className="inline-flex items-center gap-1 px-2.5 py-1 rounded-full bg-white/10 hover:bg-white/15 text-white/80 font-mono text-[11px] cursor-pointer"
          >
            <Terminal className="w-3 h-3" />
            {showLogs ? "Hide Log" : "Serial Log"}
          </button>
        </div>
      </div>

      {/* Collapsible Serial Log */}
      {showLogs && (
        <div className="mt-4 rounded-2xl bg-black/50 border border-white/10 p-3.5 max-h-48 overflow-y-auto font-mono text-[11px] leading-relaxed text-white/75">
          {logs.length === 0 ? (
            <div className="flex items-center gap-2 text-white/45">
              <Cpu className="w-3.5 h-3.5" />
              Serial output will appear here once connected.
            </div>
          ) : (
            logs.map((line, i) => (
              <div key={i} className="whitespace-pre-wrap break-all">
                {line}
              </div>
            ))
          )}
          <div ref={logEndRef} />
        </div>
      )}
    </div>
  );
}
