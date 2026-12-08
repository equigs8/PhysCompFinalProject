"use client";

import { useMemo, useState } from "react";
import {
  CheckCircle2,
  Download,
  FileArchive,
  Search,
  Upload,
  AlertCircle,
  Usb,
  X,
} from "lucide-react";
import PixelGameIcon from "@/components/PixelGameIcon";
import ScrollReveal from "@/components/ScrollReveal";
import WebSerialFlasher, { type FlashTarget } from "@/components/WebSerialFlasher";
import {
  formatBytes,
  type GameCategory,
  type GameEntry,
  type GameIconType,
} from "@/lib/gameTypes";

const CATEGORIES: Array<"All" | GameCategory> = [
  "All",
  "Arcade",
  "RPG",
  "Strategy",
  "Puzzle",
  "Action",
  "Community",
];

const ICON_OPTIONS: Array<{ value: GameIconType; label: string }> = [
  { value: "cartridge", label: "Cartridge" },
  { value: "spaceship", label: "Spaceship" },
  { value: "dungeon", label: "Dungeon" },
  { value: "snake", label: "Arcade" },
  { value: "chess", label: "Board" },
  { value: "monster", label: "RPG" },
  { value: "grid", label: "Puzzle" },
];

const ACCENT_SWATCHES = [
  "#ff6b00",
  "#2554ff",
  "#0ea5e9",
  "#22c55e",
  "#ef4444",
  "#ec4899",
  "#f59e0b",
];

interface GamesHubClientProps {
  initialGames: GameEntry[];
}

export default function GamesHubClient({ initialGames }: GamesHubClientProps) {
  const [games, setGames] = useState<GameEntry[]>(initialGames);
  const [selectedCategory, setSelectedCategory] = useState<"All" | GameCategory>("All");
  const [search, setSearch] = useState("");
  const [flashModalTarget, setFlashModalTarget] = useState<FlashTarget | null>(null);

  // Upload form state
  const [title, setTitle] = useState("");
  const [author, setAuthor] = useState("");
  const [version, setVersion] = useState("1.0.0");
  const [category, setCategory] = useState<GameCategory>("Community");
  const [tagline, setTagline] = useState("");
  const [description, setDescription] = useState("");
  const [controls, setControls] = useState("D-Pad: Move · A: Action · B: Back · HOME: Menu");
  const [iconType, setIconType] = useState<GameIconType>("cartridge");
  const [accentColor, setAccentColor] = useState("#ff6b00");
  const [file, setFile] = useState<File | null>(null);

  const [submitting, setSubmitting] = useState(false);
  const [errorMsg, setErrorMsg] = useState<string | null>(null);
  const [successMsg, setSuccessMsg] = useState<string | null>(null);

  const filteredGames = useMemo(() => {
    const q = search.trim().toLowerCase();
    return games.filter((g) => {
      const catMatch = selectedCategory === "All" || g.category === selectedCategory;
      const queryMatch =
        !q ||
        g.title.toLowerCase().includes(q) ||
        g.author.toLowerCase().includes(q) ||
        g.tagline.toLowerCase().includes(q) ||
        g.description.toLowerCase().includes(q);
      return catMatch && queryMatch;
    });
  }, [games, selectedCategory, search]);

  function handleDownloadClick(gameId: string) {
    setGames((prev) =>
      prev.map((g) => (g.id === gameId ? { ...g, downloads: g.downloads + 1 } : g))
    );
  }

  function openGameFlasher(game: GameEntry) {
    const isBinary = game.originalFileName.toLowerCase().endsWith(".bin");
    if (isBinary) {
      setFlashModalTarget({
        title: game.title,
        subtitle: `Flashes "${game.originalFileName}" (v${game.version}) directly to your Öland ESP32-S3 app partition (0x10000) via Web Serial.`,
        mode: "app-bin",
        binUrl: `/api/games/${game.id}/download`,
        sourceUrl: `/api/games/${game.id}/download`,
        sourceLabel: "Download .bin",
      });
    } else if (game.featured) {
      setFlashModalTarget({
        title: `${game.title} (Öland OS Bundle)`,
        subtitle: `${game.title} is built right into the official Öland OS firmware. Connect via USB-C to flash Öland OS with all 6 built-in games ready in the menu.`,
        mode: "full-os",
        sourceUrl: `/api/games/${game.id}/download`,
        sourceLabel: "Download Source (.zip)",
      });
    } else {
      setFlashModalTarget({
        title: `${game.title} — Flash via USB-C`,
        subtitle: `This community game was uploaded as source (${game.originalFileName}). Download the source to compile a .bin, or select your compiled .bin below to flash over Web Serial.`,
        mode: "custom-bin",
        sourceUrl: `/api/games/${game.id}/download`,
        sourceLabel: `Download ${game.originalFileName}`,
      });
    }
  }

  async function handleSubmit(e: React.FormEvent<HTMLFormElement>) {
    e.preventDefault();
    setErrorMsg(null);
    setSuccessMsg(null);

    if (!file) {
      setErrorMsg("Please choose a game file (.bin, .zip, .h, .cpp, or .ino) to upload.");
      return;
    }

    setSubmitting(true);
    try {
      const formData = new FormData();
      formData.append("title", title);
      formData.append("author", author);
      formData.append("version", version);
      formData.append("category", category);
      formData.append("tagline", tagline);
      formData.append("description", description);
      formData.append("controls", controls);
      formData.append("iconType", iconType);
      formData.append("accentColor", accentColor);
      formData.append("file", file);

      const res = await fetch("/api/games", {
        method: "POST",
        body: formData,
      });

      const data = await res.json();
      if (!res.ok) {
        setErrorMsg(data.error || "Upload failed. Please check your fields.");
        return;
      }

      setGames((prev) => [data.game as GameEntry, ...prev]);
      setSuccessMsg(`"${data.game.title}" is now live in the Öland Games Hub!`);
      setTitle("");
      setAuthor("");
      setVersion("1.0.0");
      setCategory("Community");
      setTagline("");
      setDescription("");
      setFile(null);

      const inputEl = document.getElementById("game-file-input") as HTMLInputElement | null;
      if (inputEl) inputEl.value = "";
    } catch {
      setErrorMsg("Network error while uploading. Please try again.");
    } finally {
      setSubmitting(false);
    }
  }

  return (
    <div className="space-y-20">
      {/* Web Serial Flash Modal */}
      {flashModalTarget && (
        <div
          className="fixed inset-0 z-[60] flex items-center justify-center p-4 bg-black/65 backdrop-blur-xs"
          role="dialog"
          aria-modal="true"
          onClick={() => setFlashModalTarget(null)}
        >
          <div
            className="tab-swap relative w-full max-w-2xl"
            onClick={(e) => e.stopPropagation()}
          >
            <button
              type="button"
              onClick={() => setFlashModalTarget(null)}
              aria-label="Close flasher"
              className="absolute -top-3 -right-3 z-10 w-9 h-9 rounded-full bg-white text-[#1c1b18] hover:bg-[#faf8f5] shadow-lg flex items-center justify-center cursor-pointer"
            >
              <X className="w-4 h-4" />
            </button>
            <WebSerialFlasher target={flashModalTarget} compact />
          </div>
        </div>
      )}

      {/* Search + Category Filter Bar */}
      <div>
        <div className="flex flex-col md:flex-row md:items-center justify-between gap-4">
          <div className="flex flex-wrap gap-2">
            {CATEGORIES.map((cat) => {
              const active = selectedCategory === cat;
              return (
                <button
                  key={cat}
                  type="button"
                  onClick={() => setSelectedCategory(cat)}
                  className={`px-4 py-2 rounded-full text-xs sm:text-sm font-extrabold transition-colors cursor-pointer ${
                    active
                      ? "bg-[#232220] text-[#ff852e]"
                      : "bg-white text-[#66635d] border border-[#e6e2da] hover:border-[#232220] hover:text-[#232220]"
                  }`}
                >
                  {cat}
                </button>
              );
            })}
          </div>

          <div className="relative w-full md:w-72">
            <Search className="w-4 h-4 text-[#69665e] absolute left-3.5 top-1/2 -translate-y-1/2" />
            <input
              type="search"
              value={search}
              onChange={(e) => setSearch(e.target.value)}
              placeholder="Search games or authors..."
              className="w-full pl-10 pr-4 py-2.5 rounded-full bg-white border border-[#e5e2d9] focus:border-[#ff6b00] focus:outline-none text-sm"
            />
          </div>
        </div>

        {/* Games Grid */}
        {filteredGames.length === 0 ? (
          <div className="mt-10 rounded-3xl bg-white border border-[#e5e2d9] p-12 text-center">
            <p className="text-lg font-extrabold text-[#2b2923]">
              No matching games found.
            </p>
            <p className="mt-1 text-sm text-[#69665e]">
              Try clearing your filter—or be the first to upload one below!
            </p>
          </div>
        ) : (
          <div
            key={`${selectedCategory}-${search}`}
            className="tab-swap mt-8 grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6"
          >
            {filteredGames.map((game) => {
              const isBin = game.originalFileName.toLowerCase().endsWith(".bin");
              return (
                <article
                  key={game.id}
                  className="card-lift rounded-3xl bg-white border border-[#e5e2d9] hover:border-[#2b2923] p-6 flex flex-col justify-between shadow-xs"
                >
                  <div>
                    <div className="flex items-start justify-between gap-3">
                      <PixelGameIcon
                        type={game.iconType}
                        accent={game.accentColor}
                        size={56}
                      />
                      <div className="flex flex-col items-end gap-1">
                        <span className="px-2.5 py-1 rounded-full text-xs font-extrabold bg-[#faf9f5] border border-[#e5e2d9] text-[#2b2923]">
                          {game.category}
                        </span>
                        <span className="font-mono text-[11px] text-[#69665e]">
                          v{game.version} · {formatBytes(game.fileSize)}
                          {isBin ? " · .bin" : ""}
                        </span>
                      </div>
                    </div>

                    <h3 className="mt-4 text-2xl font-black tracking-tight text-[#2b2923]">
                      {game.title}
                    </h3>
                    <p className="text-xs font-semibold text-[#69665e]">
                      by {game.author}
                    </p>

                    <p className="mt-3 text-sm text-[#2b2923]/85 leading-relaxed">
                      {game.description}
                    </p>

                    <div className="mt-4 rounded-xl bg-[#faf9f5] px-3 py-2 border border-[#efece3] font-mono text-[11px] text-[#69665e]">
                      {game.controls}
                    </div>
                  </div>

                  <div className="mt-6 pt-4 border-t border-[#f0ede4] flex items-center justify-between gap-2">
                    <span className="text-xs font-bold text-[#69665e]">
                      {game.downloads.toLocaleString()} installs
                    </span>
                    <div className="flex items-center gap-1.5">
                      <a
                        href={`/api/games/${game.id}/download`}
                        onClick={() => handleDownloadClick(game.id)}
                        title="Download file"
                        aria-label={`Download ${game.title}`}
                        className="tactile-btn inline-flex items-center justify-center p-2 rounded-full bg-[#faf8f5] hover:bg-[#efece4] border border-[#e5e2d9] text-[#232220]"
                      >
                        <Download className="w-3.5 h-3.5" />
                      </a>
                      <button
                        type="button"
                        onClick={() => openGameFlasher(game)}
                        className="tactile-btn inline-flex items-center gap-1.5 px-3.5 py-2 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-xs font-extrabold cursor-pointer"
                      >
                        <Usb className="w-3.5 h-3.5" />
                        Flash
                      </button>
                    </div>
                  </div>
                </article>
              );
            })}
          </div>
        )}
      </div>

      {/* Direct Web Serial Quick-Flash Bar */}
      <ScrollReveal>
        <div id="flash-hub" className="scroll-mt-24">
          <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
            Flash Directly Over USB-C.
          </h2>
          <p className="mt-2 mb-6 text-[#69665e] max-w-2xl">
            Install the latest Öland OS with all built-in games—or switch to{" "}
            <strong>Custom .bin</strong> to flash any compiled game binary right
            from your browser.
          </p>
          <WebSerialFlasher />
        </div>
      </ScrollReveal>

      {/* Upload Form Section */}
      <ScrollReveal>
        <div
          id="upload"
          className="scroll-mt-24 rounded-3xl bg-white border-2 border-[#2b2923] p-7 sm:p-10 shadow-sm"
        >
          <div className="flex flex-col sm:flex-row sm:items-center justify-between gap-4 pb-6 border-b border-[#e5e2d9]">
            <div>
              <span className="inline-flex items-center gap-1.5 px-3 py-1 rounded-full bg-[#ff6b00] text-white text-xs font-extrabold uppercase tracking-wider">
                <Upload className="w-3.5 h-3.5" />
                Share Your Cartridge
              </span>
              <h2 className="mt-3 text-3xl sm:text-4xl font-black tracking-tight">
                Upload a Game.
              </h2>
              <p className="mt-1.5 text-sm sm:text-base text-[#69665e]">
                Upload a compiled{" "}
                <code className="font-mono text-xs bg-black/5 px-1 py-0.5 rounded">
                  .bin
                </code>{" "}
                for instant 1-click Web Serial flashing, or a zipped source folder (
                <code className="font-mono text-xs">.zip</code>,{" "}
                <code className="font-mono text-xs">.h</code>,{" "}
                <code className="font-mono text-xs">.cpp</code>). It goes live
                immediately.
              </p>
            </div>

            <div className="flex items-center gap-3 px-4 py-3 rounded-2xl bg-[#faf9f5] border border-[#e5e2d9] self-start">
              <PixelGameIcon type={iconType} accent={accentColor} size={48} />
              <div className="min-w-0">
                <div className="text-sm font-extrabold text-[#2b2923] truncate max-w-[140px]">
                  {title || "Your Game"}
                </div>
                <div className="text-xs text-[#69665e] font-mono">
                  {category} · v{version || "1.0.0"}
                </div>
              </div>
            </div>
          </div>

          <form onSubmit={handleSubmit} className="mt-7 space-y-6">
            <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-4">
              <div className="sm:col-span-2">
                <label
                  htmlFor="game-title"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Game Title *
                </label>
                <input
                  id="game-title"
                  type="text"
                  required
                  minLength={2}
                  maxLength={64}
                  value={title}
                  onChange={(e) => setTitle(e.target.value)}
                  placeholder="e.g., Pixel Lander"
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-medium"
                />
              </div>

              <div>
                <label
                  htmlFor="game-author"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Author
                </label>
                <input
                  id="game-author"
                  type="text"
                  maxLength={48}
                  value={author}
                  onChange={(e) => setAuthor(e.target.value)}
                  placeholder="Your name or handle"
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-medium"
                />
              </div>

              <div>
                <label
                  htmlFor="game-version"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Version
                </label>
                <input
                  id="game-version"
                  type="text"
                  maxLength={20}
                  value={version}
                  onChange={(e) => setVersion(e.target.value)}
                  placeholder="1.0.0"
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-mono"
                />
              </div>
            </div>

            <div className="grid grid-cols-1 sm:grid-cols-3 gap-4">
              <div>
                <label
                  htmlFor="game-category"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Category
                </label>
                <select
                  id="game-category"
                  value={category}
                  onChange={(e) => setCategory(e.target.value as GameCategory)}
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-semibold"
                >
                  {CATEGORIES.filter((c) => c !== "All").map((c) => (
                    <option key={c} value={c}>
                      {c}
                    </option>
                  ))}
                </select>
              </div>

              <div className="sm:col-span-2">
                <label
                  htmlFor="game-tagline"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Short Tagline *
                </label>
                <input
                  id="game-tagline"
                  type="text"
                  required
                  minLength={4}
                  maxLength={140}
                  value={tagline}
                  onChange={(e) => setTagline(e.target.value)}
                  placeholder="One punchy sentence describing your game"
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-medium"
                />
              </div>
            </div>

            <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
              <div>
                <label
                  htmlFor="game-desc"
                  className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                >
                  Description
                </label>
                <textarea
                  id="game-desc"
                  rows={3}
                  value={description}
                  onChange={(e) => setDescription(e.target.value)}
                  placeholder="Tell players what makes your game fun, features, or tips..."
                  className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-medium"
                />
              </div>

              <div className="space-y-4">
                <div>
                  <label
                    htmlFor="game-controls"
                    className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
                  >
                    Controls
                  </label>
                  <input
                    id="game-controls"
                    type="text"
                    maxLength={140}
                    value={controls}
                    onChange={(e) => setControls(e.target.value)}
                    className="w-full px-4 py-2.5 rounded-xl bg-[#faf9f5] border border-[#dcd8cc] focus:border-[#ff6b00] focus:bg-white focus:outline-none text-sm font-mono"
                  />
                </div>

                <div className="flex flex-wrap items-center justify-between gap-4">
                  <div>
                    <span className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5">
                      Icon Style
                    </span>
                    <div className="flex flex-wrap gap-1.5">
                      {ICON_OPTIONS.map((opt) => (
                        <button
                          key={opt.value}
                          type="button"
                          onClick={() => setIconType(opt.value)}
                          className={`px-2.5 py-1 rounded-lg text-xs font-bold cursor-pointer ${
                            iconType === opt.value
                              ? "bg-[#232220] text-[#ff852e]"
                              : "bg-[#faf8f5] text-[#66635d] border border-[#e6e2da]"
                          }`}
                        >
                          {opt.label}
                        </button>
                      ))}
                    </div>
                  </div>

                  <div>
                    <span className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5">
                      Accent
                    </span>
                    <div className="flex items-center gap-1.5">
                      {ACCENT_SWATCHES.map((swatch) => (
                        <button
                          key={swatch}
                          type="button"
                          onClick={() => setAccentColor(swatch)}
                          aria-label={`Accent ${swatch}`}
                          className={`w-6 h-6 rounded-full cursor-pointer border-2 ${
                            accentColor === swatch
                              ? "border-[#2b2923] scale-110"
                              : "border-transparent"
                          }`}
                          style={{ backgroundColor: swatch }}
                        />
                      ))}
                    </div>
                  </div>
                </div>
              </div>
            </div>

            <div>
              <label
                htmlFor="game-file-input"
                className="block text-xs font-extrabold uppercase tracking-wider text-[#2b2923] mb-1.5"
              >
                Game Package File * (.bin recommended for 1-click USB flash · or .zip, .h, .cpp, .ino — max 10 MB)
              </label>
              <label
                htmlFor="game-file-input"
                className="flex flex-col sm:flex-row items-center justify-between gap-3 px-5 py-4 rounded-2xl border-2 border-dashed border-[#c9c4b6] hover:border-[#ff6b00] bg-[#faf8f5] cursor-pointer transition-colors"
              >
                <div className="flex items-center gap-3">
                  <FileArchive className="w-6 h-6 text-[#ff6b00] shrink-0" />
                  <div>
                    <div className="text-sm font-bold text-[#2b2923]">
                      {file ? file.name : "Click to select your game file"}
                    </div>
                    <div className="text-xs text-[#69665e]">
                      {file
                        ? formatBytes(file.size)
                        : "Upload a compiled .bin for instant browser flashing, or a zipped src/games/ folder"}
                    </div>
                  </div>
                </div>
                <span className="px-4 py-1.5 rounded-full bg-[#2b2923] text-white text-xs font-extrabold">
                  Choose File
                </span>
                <input
                  id="game-file-input"
                  type="file"
                  accept=".bin,.zip,.h,.hpp,.cpp,.c,.ino"
                  onChange={(e) => setFile(e.target.files?.[0] ?? null)}
                  className="sr-only"
                />
              </label>
            </div>

            {errorMsg && (
              <div className="flex items-center gap-2.5 px-4 py-3 rounded-xl bg-[#fef2f2] border border-[#fecaca] text-[#991b1b] text-sm font-semibold">
                <AlertCircle className="w-4 h-4 shrink-0" />
                {errorMsg}
              </div>
            )}

            {successMsg && (
              <div className="flex items-center gap-2.5 px-4 py-3 rounded-xl bg-[#f0fdf4] border border-[#bbf7d0] text-[#166534] text-sm font-semibold">
                <CheckCircle2 className="w-4 h-4 shrink-0" />
                {successMsg}
              </div>
            )}

            <div className="flex items-center justify-end">
              <button
                type="submit"
                disabled={submitting}
                className="tactile-btn inline-flex items-center gap-2 px-7 py-3.5 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] disabled:opacity-60 text-white font-extrabold text-sm shadow-sm cursor-pointer"
              >
                <Upload className="w-4 h-4" />
                {submitting ? "Uploading..." : "Publish Game"}
              </button>
            </div>
          </form>
        </div>
      </ScrollReveal>

      {/* How to Install a Game (Web Serial Default) */}
      <ScrollReveal>
        <div className="rounded-3xl bg-[#1e1d19] text-white p-7 sm:p-10">
          <h2 className="text-2xl sm:text-3xl font-black tracking-tight">
            How to Install Games on Öland<span className="text-[#ff6b00]">.</span>
          </h2>
          <div className="mt-6 grid grid-cols-1 md:grid-cols-3 gap-6">
            <div>
              <span className="font-mono text-xs font-black text-[#ff852e]">STEP 01</span>
              <h3 className="mt-1.5 text-lg font-extrabold">Plug in via USB-C</h3>
              <p className="mt-1.5 text-sm text-white/75 leading-relaxed">
                Flip your Öland&apos;s battery switch OFF and connect it to your
                computer in Chrome, Edge, or Brave.
              </p>
            </div>
            <div>
              <span className="font-mono text-xs font-black text-[#ff852e]">STEP 02</span>
              <h3 className="mt-1.5 text-lg font-extrabold">Click Flash</h3>
              <p className="mt-1.5 text-sm text-white/75 leading-relaxed">
                Press <strong>Flash</strong> on any game card above and choose
                your ESP32-S3 port—Web Serial handles the rest automatically.
              </p>
            </div>
            <div>
              <span className="font-mono text-xs font-black text-[#ff852e]">STEP 03</span>
              <h3 className="mt-1.5 text-lg font-extrabold">Unplug &amp; Play</h3>
              <p className="mt-1.5 text-sm text-white/75 leading-relaxed">
                Your Öland reboots straight into the launcher menu—no CLI tools
                or driver installs required.
              </p>
            </div>
          </div>
        </div>
      </ScrollReveal>
    </div>
  );
}
