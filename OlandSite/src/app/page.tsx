import Link from "next/link";
import { ArrowRight, Cpu, Code2, Gamepad2, Wrench, Download, Upload } from "lucide-react";
import OlandModelViewer from "@/components/OlandModelViewer";
import PixelGameIcon from "@/components/PixelGameIcon";
import ScrollReveal from "@/components/ScrollReveal";
import { readGames } from "@/lib/gamesStore";

export const dynamic = "force-dynamic";

const SPECS = [
  { label: "Microcontroller", value: "ESP32-S3-DevKitC-1 (Dual-core Xtensa LX7 @ 240 MHz)" },
  { label: "Memory", value: "8 MB Flash · 8 MB Octal PSRAM (offscreen 320×240 canvas)" },
  { label: "Display", value: "2.4″ ILI9341 SPI TFT · 320×240 RGB565 · Flicker-free 30 FPS" },
  { label: "Controls", value: "Ergonomic D-Pad · A & B · Select · Dedicated Home Menu button" },
  { label: "Audio", value: "PUI Audio Transducer (GPIO 7) + Hardware Volume Potentiometer" },
  { label: "Multiplayer", value: "Built-in Wi-Fi / ESP-NOW wireless + 3-Pin Wired Serial Link" },
  { label: "Power", value: "4× NiMH AA or 5V Regulated LiPo Boost + Physical Slide Switch" },
  { label: "Enclosure & PCB", value: "Open-source KiCad 2-layer PCB & 3D-printable horizontal shell" },
  { label: "Dev Ecosystem", value: "C++ Handheld SDK · Web Serial Flasher · PlatformIO · Sprite Studio" },
];

export default async function HomePage() {
  const games = await readGames();
  const showcaseGames = games.slice(0, 6);

  return (
    <div>
      {/* 1. HERO STAGE — Open Studio Slate (Playdate-inspired, frameless floating 3D hardware) */}
      <section className="bg-[#6b727c] text-white pt-24 pb-16 sm:pt-28 sm:pb-20 px-5 sm:px-8 overflow-x-clip">
        <div className="max-w-6xl mx-auto text-center">
          <div className="hero-rise inline-flex items-center gap-2 px-3.5 py-1.5 rounded-full bg-black/20 text-xs font-bold tracking-wide uppercase text-[#ff9347] mb-5">
            Open-Source ESP32-S3 Handheld
          </div>

          <h1 className="hero-rise hero-delay-1 text-5xl sm:text-7xl font-black tracking-tight leading-[0.98]">
            Say hello to <span className="text-[#ff7a1a]">Öland.</span>
          </h1>

          <p className="hero-rise hero-delay-2 mt-5 text-lg sm:text-2xl text-white/90 max-w-2xl mx-auto leading-snug font-medium">
            A tiny, cheerful pocket console you can{" "}
            <strong className="text-white font-extrabold">build yourself</strong>,{" "}
            <strong className="text-white font-extrabold">code games for in 5 minutes</strong>,
            and carry anywhere.
          </p>

          <div className="hero-rise hero-delay-3 mt-2 sm:mt-4">
            <div className="w-full max-w-5xl mx-auto">
              <OlandModelViewer
                variant="hero"
                theme="slate"
                heightClass="h-[460px] sm:h-[580px] lg:h-[620px]"
              />
            </div>
          </div>

          <div className="hero-rise hero-delay-4 mt-8 flex flex-wrap items-center justify-center gap-4">
            <Link
              href="/games"
              className="tactile-btn inline-flex items-center gap-2 px-7 py-3.5 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white font-extrabold text-base shadow-lg"
            >
              <Gamepad2 className="w-5 h-5" />
              Browse Games
            </Link>
            <Link
              href="/assemble"
              className="tactile-btn inline-flex items-center gap-2 px-7 py-3.5 rounded-full bg-white text-[#232220] hover:bg-[#faf8f5] font-extrabold text-base shadow-md"
            >
              <Wrench className="w-5 h-5" />
              Assemble One
            </Link>
            <Link
              href="/program"
              className="tactile-btn inline-flex items-center gap-2 px-7 py-3.5 rounded-full bg-black/25 hover:bg-black/35 text-white border border-white/25 font-bold text-base"
            >
              <Code2 className="w-5 h-5" />
              Program Games
            </Link>
          </div>
        </div>
      </section>

      {/* 2. FULL-BLEED ORANGE CHAPTER — The Philosophy */}
      <section className="bg-[#ff6b00] text-[#1c1b18] py-20 sm:py-28 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <ScrollReveal>
            <h2 className="text-4xl sm:text-6xl font-black tracking-tight leading-[1.0]">
              Small box. Big fun.
            </h2>
            <p className="mt-6 text-xl sm:text-2xl leading-relaxed max-w-3xl text-[#1c1b18]/90">
              Most DIY microcontroller handhelds stop at the raw prototype—exposed
              boards, flickering screens, and painful toolchains.{" "}
              <strong className="font-extrabold text-[#141311]">
                Öland hides the embedded boilerplate
              </strong>{" "}
              behind a finished enclosure, a multi-game launcher, and a clean
              C++ SDK so you can focus purely on play.
            </p>
          </ScrollReveal>

          <div className="mt-14 grid grid-cols-1 md:grid-cols-3 gap-6">
            <ScrollReveal delay={0}>
              <div className="card-lift h-full rounded-3xl bg-[#faf8f5] p-7 border-2 border-[#1c1b18]/10 shadow-sm">
                <div className="w-11 h-11 rounded-2xl bg-[#1c1b18] text-[#ff6b00] flex items-center justify-center mb-5">
                  <Gamepad2 className="w-6 h-6" />
                </div>
                <h3 className="text-xl font-extrabold tracking-tight">
                  Casual Gaming
                </h3>
                <p className="mt-2.5 text-sm sm:text-base text-[#232220]/80 leading-relaxed">
                  Play 8-bit games on the train while reliving the world of 8bit 80's handhelds 
                </p>
              </div>
            </ScrollReveal>

            <ScrollReveal delay={90}>
              <div className="card-lift h-full rounded-3xl bg-[#faf8f5] p-7 border-2 border-[#1c1b18]/10 shadow-sm">
                <div className="w-11 h-11 rounded-2xl bg-[#1c1b18] text-[#ff6b00] flex items-center justify-center mb-5">
                  <Code2 className="w-6 h-6" />
                </div>
                <h3 className="text-xl font-extrabold tracking-tight">
                  Zero-friction SDK.
                </h3>
                <p className="mt-2.5 text-sm sm:text-base text-[#232220]/80 leading-relaxed">
                  Write <code className="font-mono text-xs bg-black/10 px-1.5 py-0.5 rounded">onEnter</code>,{" "}
                  <code className="font-mono text-xs bg-black/10 px-1.5 py-0.5 rounded">onUpdate</code>, and{" "}
                  <code className="font-mono text-xs bg-black/10 px-1.5 py-0.5 rounded">onRender</code>.
                  Drop your folder in, build, and it appears in the menu automatically.
                </p>
              </div>
            </ScrollReveal>

            <ScrollReveal delay={180}>
              <div className="card-lift h-full rounded-3xl bg-[#faf8f5] p-7 border-2 border-[#1c1b18]/10 shadow-sm">
                <div className="w-11 h-11 rounded-2xl bg-[#1c1b18] text-[#ff6b00] flex items-center justify-center mb-5">
                  <Cpu className="w-6 h-6" />
                </div>
                <h3 className="text-xl font-extrabold tracking-tight">
                  Open hardware.
                </h3>
                <p className="mt-2.5 text-sm sm:text-base text-[#232220]/80 leading-relaxed">
                  Built around an off-the-shelf ESP32-S3 DevKit, 2.4&Prime; SPI screen,
                  custom KiCad PCB, and a 3D-printable case you can assemble at home.
                </p>
              </div>
            </ScrollReveal>
          </div>
        </div>
      </section>

      {/* 3. GAMES WALL — Warm Paper */}
      <section className="bg-[#faf8f5] py-20 sm:py-28 px-5 sm:px-8 border-b border-[#e6e2da]">
        <div className="max-w-5xl mx-auto">
          <ScrollReveal>
            <div className="flex flex-col sm:flex-row sm:items-end justify-between gap-4">
              <div>
                <h2 className="text-4xl sm:text-6xl font-black tracking-tight leading-[1.0]">
                  The Games.
                </h2>
                <p className="mt-4 text-lg sm:text-xl text-[#66635d] max-w-2xl">
                  Six built-in titles ready to flash today—plus a community hub where
                  anyone can upload and download new cartridges.
                </p>
              </div>
              <Link
                href="/games"
                className="inline-flex items-center gap-2 font-extrabold text-[#2554ff] hover:underline shrink-0"
              >
                See all games <ArrowRight className="w-4 h-4" />
              </Link>
            </div>
          </ScrollReveal>

          <div className="mt-12 grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-5">
            {showcaseGames.map((game, idx) => (
              <ScrollReveal key={game.id} delay={idx * 65}>
                <div className="card-lift group h-full rounded-3xl bg-white p-6 border border-[#e6e2da] hover:border-[#232220] flex flex-col justify-between">
                  <div>
                    <div className="flex items-start justify-between gap-3">
                      <PixelGameIcon
                        type={game.iconType}
                        accent={game.accentColor}
                        size={52}
                      />
                      <span className="px-2.5 py-1 rounded-full text-xs font-bold bg-[#faf8f5] border border-[#e6e2da] text-[#66635d]">
                        {game.category}
                      </span>
                    </div>
                    <h3 className="mt-4 text-xl font-extrabold tracking-tight text-[#232220]">
                      {game.title}
                    </h3>
                    <p className="mt-1.5 text-sm text-[#66635d] leading-relaxed">
                      {game.tagline}
                    </p>
                  </div>

                  <div className="mt-5 pt-4 border-t border-[#f0ede4] flex items-center justify-between text-xs font-semibold text-[#66635d]">
                    <span>v{game.version} · {game.downloads} downloads</span>
                    <a
                      href={`/api/games/${game.id}/download`}
                      className="inline-flex items-center gap-1 text-[#2554ff] hover:underline font-bold"
                    >
                      <Download className="w-3.5 h-3.5" />
                      Get
                    </a>
                  </div>
                </div>
              </ScrollReveal>
            ))}
          </div>

          <ScrollReveal delay={120}>
            <div className="mt-10 rounded-3xl bg-[#232220] text-white p-7 sm:p-9 flex flex-col sm:flex-row items-start sm:items-center justify-between gap-6">
              <div>
                <h3 className="text-2xl sm:text-3xl font-black tracking-tight">
                  Built something cool<span className="text-[#ff6b00]">?</span>
                </h3>
                <p className="mt-1.5 text-white/75 text-sm sm:text-base max-w-xl">
                  Upload your Öland game folder (.zip or .h) to the Games Hub so other
                  players can download and play it on their console.
                </p>
              </div>
              <Link
                href="/games#upload"
                className="tactile-btn inline-flex items-center gap-2 px-6 py-3 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white font-extrabold text-sm shrink-0"
              >
                <Upload className="w-4 h-4" />
                Upload a Game
              </Link>
            </div>
          </ScrollReveal>
        </div>
      </section>

      {/* 4. TWO PATHS — Assemble & Program */}
      <section className="bg-white py-20 sm:py-24 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <ScrollReveal>
            <h2 className="text-4xl sm:text-5xl font-black tracking-tight leading-[1.0]">
              Build it. Code it.
            </h2>
            <p className="mt-4 text-lg text-[#66635d] max-w-2xl">
              Everything you need is documented in plain language—whether you&apos;re
              soldering your first PCB or shipping a weekend pixel arcade game.
            </p>
          </ScrollReveal>

          <div className="mt-10 grid grid-cols-1 md:grid-cols-2 gap-6">
            <ScrollReveal delay={0}>
              <Link
                href="/assemble"
                className="card-lift group h-full rounded-3xl bg-[#faf8f5] p-8 border-2 border-[#e6e2da] hover:border-[#ff6b00] hover:bg-[#fff6ef] flex flex-col justify-between"
              >
                <div>
                  <span className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-[#ff6b00] text-white text-xs font-extrabold uppercase tracking-wider">
                    Hardware Guide
                  </span>
                  <h3 className="mt-5 text-3xl font-black tracking-tight">
                    Assemble your Öland.
                  </h3>
                  <p className="mt-3 text-[#66635d] leading-relaxed">
                    Interactive 3D exploded CAD assembly, parts checklist,
                    downloadable KiCad PCB Gerbers, ESP32-S3 pinout map, and power
                    &amp; audio safety notes.
                  </p>
                </div>
                <div className="mt-7 inline-flex items-center gap-2 font-extrabold text-[#232220] group-hover:translate-x-1 transition-transform">
                  Open Assembly Guide <ArrowRight className="w-4 h-4" />
                </div>
              </Link>
            </ScrollReveal>

            <ScrollReveal delay={100}>
              <Link
                href="/program"
                className="card-lift group h-full rounded-3xl bg-[#faf8f5] p-8 border-2 border-[#e6e2da] hover:border-[#2554ff] hover:bg-[#f4f7ff] flex flex-col justify-between"
              >
                <div>
                  <span className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-[#2554ff] text-white text-xs font-extrabold uppercase tracking-wider">
                    Developer SDK
                  </span>
                  <h3 className="mt-5 text-3xl font-black tracking-tight">
                    Program in 5 minutes.
                  </h3>
                  <p className="mt-3 text-[#66635d] leading-relaxed">
                    Write a game class in C++, draw flicker-free sprites using
                    the browser Sprite Studio, auto-register games with zero menu
                    editing, and flash straight over USB-C from your browser.
                  </p>
                </div>
                <div className="mt-7 inline-flex items-center gap-2 font-extrabold text-[#2554ff] group-hover:translate-x-1 transition-transform">
                  Read Programming Guide <ArrowRight className="w-4 h-4" />
                </div>
              </Link>
            </ScrollReveal>
          </div>
        </div>
      </section>

      {/* 5. DARK HARDWARE SPEC LEDGER */}
      <section className="bg-[#1c1b18] text-white py-20 sm:py-28 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <ScrollReveal>
            <div className="flex flex-col sm:flex-row sm:items-end justify-between gap-4">
              <h2 className="text-4xl sm:text-6xl font-black tracking-tight leading-[1.0]">
                The Specs<span className="text-[#ff6b00]">.</span>
              </h2>
              <p className="text-sm font-mono text-white/55">
                REV 1.1 · ESP32-S3-DEVKITC-1
              </p>
            </div>
          </ScrollReveal>

          <dl className="mt-12 divide-y divide-white/10 border-y border-white/10">
            {SPECS.map((spec, idx) => (
              <ScrollReveal key={spec.label} delay={idx * 45} variant="fade">
                <div className="py-5 grid grid-cols-1 sm:grid-cols-[220px_1fr] gap-2 sm:gap-8 items-baseline">
                  <dt className="text-sm font-extrabold uppercase tracking-wider text-[#ff852e]">
                    {spec.label}
                  </dt>
                  <dd className="text-base sm:text-lg text-white/90 font-medium">
                    {spec.value}
                  </dd>
                </div>
              </ScrollReveal>
            ))}
          </dl>
        </div>
      </section>
    </div>
  );
}
