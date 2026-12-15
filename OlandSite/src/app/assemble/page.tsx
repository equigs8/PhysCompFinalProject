import type { Metadata } from "next";
import Link from "next/link";
import {
  AlertTriangle,
  Download,
  ArrowRight,
  Wrench,
  Usb,
  ShoppingCart,
  ExternalLink,
} from "lucide-react";
import AssembleChecklist from "@/components/AssembleChecklist";
import CodeBlock from "@/components/CodeBlock";
import OlandModelViewer from "@/components/OlandModelViewer";
import ScrollReveal from "@/components/ScrollReveal";
import WebSerialFlasher from "@/components/WebSerialFlasher";

export const metadata: Metadata = {
  title: "Assemble Öland — Hardware, 3D View & Web Serial Installer",
  description:
    "Step-by-step instructions, interactive 3D exploded CAD view, BOM checklist, PCB Gerbers, and 1-click Web Serial firmware flashing for your Öland handheld.",
};

const BUILD_STEPS = [
  {
    num: "01",
    title: "Fabricate the PCB & 3D-Print the Shell.",
    body: "Upload oland-pcb-gerbers.zip to your preferred board house (JLCPCB, PCBWay, or OSH Park) using standard 1.6 mm FR-4 settings. While the board ships, print the enclosure from the downloadable oland-case.stl in PLA or PETG at 0.2 mm layer height.",
  },
  {
    num: "02",
    title: "Solder Low-Profile Parts & Female Headers.",
    body: "Start shortest-to-tallest: solder the 330 Ω power LED resistor, the reverse-biased 1N4148 flyback diode across the audio pads, the tactile pushbuttons, power slide switch, and two 22-pin female headers so your ESP32-S3-DevKitC-1 remains removable.",
  },
  {
    num: "03",
    title: "Mount the 2.4″ ILI9341 SPI Display.",
    body: "Seat the 320×240 SPI TFT module onto the display header (CS → GPIO 5, DC → GPIO 4, SCK → GPIO 12, MOSI → GPIO 11, RST → ESP32 RST). Verify the screen sits flush against the front cutout before trimming pins.",
  },
  {
    num: "04",
    title: "Wire Audio, Volume & Safe 5V Power.",
    body: "Connect the PUI Audio transducer to GPIO 7 (with its flyback diode) and route the 10 kΩ volume potentiometer wiper to ADC1 pin GPIO 8 so analog reads stay rock-solid even while ESP-NOW Wi-Fi is active. Power via 4× NiMH AA cells (4.8V–5.4V) or a regulated 5V LiPo boost converter through a series 1N5817 Schottky diode.",
  },
  {
    num: "05",
    title: "Seat Everything Into the Shell.",
    body: "Drop the tactile button caps into the front faceplate, align the PCB screw bosses, route the battery pack into the rear cavity, and close the back shell and battery door. Check that every D-Pad direction and A/B/Select/Home clicks crisply without binding.",
  },
  {
    num: "06",
    title: "Install Öland OS Right From Your Browser.",
    body: "Connect your Öland to your computer with a USB-C cable (battery switch OFF) and click Connect & Flash Öland below. Web Serial installs the bootloader, partitions, and all 6 built-in games in ~15 seconds—no software or CLI tools required.",
  },
];

const CLI_FALLBACK = `# Optional: Build & flash from source using PlatformIO CLI
pio run -d FinalProject -e hardware -t upload

# Open serial monitor for hardware debug logs
pio device monitor -b 115200`;

export default function AssemblePage() {
  return (
    <div>
      {/* Full-bleed Orange Header Chapter */}
      <section className="bg-[#ff6b00] text-[#1c1b18] pt-24 pb-16 sm:pt-30 sm:pb-20 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-[#1c1b18] text-[#ff852e] text-xs font-extrabold uppercase tracking-wider">
            <Wrench className="w-3.5 h-3.5" />
            Hardware Build Guide
          </div>
          <h1 className="mt-5 text-5xl sm:text-6xl font-black tracking-tight leading-[0.98]">
            Assemble It.
          </h1>
          <p className="mt-5 text-lg sm:text-2xl text-[#1c1b18]/90 max-w-2xl leading-snug font-medium">
            Everything you need to build an Öland handheld from scratch—exploded
            3D CAD view, parts checklist, Gerber files, pinout map, and 1-click
            USB-C browser flashing.
          </p>

          {/* Quick Action & Download Strip */}
          <div className="mt-8 flex flex-wrap gap-3">
            <a
              href="#flash"
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-sm font-extrabold shadow-sm"
            >
              <Usb className="w-4 h-4" />
              Flash Öland OS (USB-C)
            </a>
            <a
              href="https://www.digikey.com/en/mylists/list/JAZ2C9N3GM"
              target="_blank"
              rel="noopener noreferrer"
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-white hover:bg-[#faf8f5] text-[#232220] text-sm font-extrabold border border-black/15 shadow-sm"
            >
              <ShoppingCart className="w-4 h-4 text-[#ff6b00]" />
              Buy Components (DigiKey)
              <ExternalLink className="w-3.5 h-3.5 text-[#66635d]" />
            </a>
            <a
              href="/downloads/oland-case.stl"
              download
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-[#1c1b18] hover:bg-black text-white text-sm font-extrabold shadow-sm"
            >
              <Download className="w-4 h-4 text-[#ff852e]" />
              3D Case (.stl)
            </a>
            <a
              href="/downloads/oland-pcb.step"
              download
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-[#1c1b18] hover:bg-black text-white text-sm font-extrabold shadow-sm"
            >
              <Download className="w-4 h-4 text-[#ff852e]" />
              3D PCB (.step)
            </a>
            <a
              href="/downloads/oland-pcb-gerbers.zip"
              download
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-white hover:bg-[#faf8f5] text-[#232220] text-sm font-extrabold border border-black/15"
            >
              <Download className="w-4 h-4 text-[#2554ff]" />
              PCB Gerbers (.zip)
            </a>
            <a
              href="/downloads/BoardConfig.h"
              download
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3 rounded-full bg-white hover:bg-[#faf8f5] text-[#232220] text-sm font-extrabold border border-black/15"
            >
              <Download className="w-4 h-4 text-[#2554ff]" />
              BoardConfig.h
            </a>
          </div>
        </div>
      </section>

      {/* Full-bleed Open Studio Slate Stage for Frameless 3D Exploded View */}
      <section className="bg-[#6b727c] text-white py-14 sm:py-20 px-5 sm:px-8 overflow-x-clip">
        <div className="max-w-6xl mx-auto">
          <ScrollReveal>
            <div className="text-center max-w-2xl mx-auto mb-2">
              <h2 className="text-3xl sm:text-5xl font-black tracking-tight leading-[1.0]">
                Inside <span className="text-[#ff7a1a]">Öland.</span>
              </h2>
              <p className="mt-3 text-sm sm:text-base text-white/85">
                Drag to orbit around the real Fusion 360 assembly, scrub Explode
                to separate every layer, or toggle parts below to inspect the PCB
                and ESP32-S3 inside.
              </p>
            </div>
          </ScrollReveal>
          <OlandModelViewer
            variant="assemble"
            theme="slate"
            defaultExploded={0.55}
            heightClass="h-[480px] sm:h-[600px]"
          />
        </div>
      </section>

      {/* Main Content */}
      <section className="bg-[#faf8f5] py-16 sm:py-24 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto space-y-20">
          {/* Interactive BOM + Pinout */}
          <ScrollReveal>
            <AssembleChecklist />
          </ScrollReveal>

          {/* Step-by-Step Instructions */}
          <div>
            <ScrollReveal>
              <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
                Step-by-Step Build.
              </h2>
              <p className="mt-2 text-[#69665e] max-w-2xl">
                Follow these six steps in order for a clean, reliable assembly in an
                afternoon.
              </p>
            </ScrollReveal>

            <div className="mt-8 grid grid-cols-1 md:grid-cols-2 gap-5">
              {BUILD_STEPS.map((step, idx) => (
                <ScrollReveal key={step.num} delay={(idx % 2) * 80}>
                  <div className="card-lift h-full rounded-3xl bg-white p-7 border border-[#e5e2d9] flex flex-col">
                    <span className="font-mono text-xs font-black tracking-widest text-[#2554ff] bg-[#2554ff]/10 px-2.5 py-1 rounded-full self-start">
                      STEP {step.num}
                    </span>
                    <h3 className="mt-4 text-xl font-extrabold tracking-tight text-[#2b2923]">
                      {step.title}
                    </h3>
                    <p className="mt-2.5 text-sm sm:text-base text-[#69665e] leading-relaxed">
                      {step.body}
                    </p>
                  </div>
                </ScrollReveal>
              ))}
            </div>
          </div>

          {/* Hardware Safety Notes */}
          <ScrollReveal>
            <div className="rounded-3xl bg-[#fff4eb] border-2 border-[#ff6b00] p-7 sm:p-9">
              <div className="flex items-start gap-4">
                <div className="w-10 h-10 rounded-2xl bg-[#1c1b18] text-[#ff6b00] flex items-center justify-center shrink-0 mt-0.5">
                  <AlertTriangle className="w-5 h-5" />
                </div>
                <div>
                  <h2 className="text-2xl font-black tracking-tight text-[#2b2923]">
                    Important Hardware Notes.
                  </h2>
                  <ul className="mt-4 space-y-3 text-sm sm:text-base text-[#2b2923]/85 leading-relaxed list-disc pl-5">
                    <li>
                      <strong>Flyback diode on the buzzer:</strong> The PUI{" "}
                      <code className="font-mono text-xs bg-black/10 px-1 py-0.5 rounded">
                        AT-1224-TWT-5V-2-R
                      </code>{" "}
                      is an inductive magnetic transducer, not a passive piezo. Always
                      place a reverse-biased{" "}
                      <code className="font-mono text-xs bg-black/10 px-1 py-0.5 rounded">
                        1N4148
                      </code>{" "}
                      diode across its terminals to protect GPIO 7 from back-EMF spikes.
                    </li>
                    <li>
                      <strong>Use ADC1 (GPIO 8) for volume:</strong> On the ESP32-S3,
                      GPIO 21 has no ADC and ADC2 conflicts with Wi-Fi / ESP-NOW. Wire
                      the volume slider wiper to <strong>GPIO 8</strong>.
                    </li>
                    <li>
                      <strong>Watch battery voltage:</strong> Four fresh alkaline AA
                      cells reach ~6.4V, which heats up the DevKit LDO. Use{" "}
                      <strong>4× NiMH rechargeable AAs (4.8V–5.4V)</strong> or a 5V
                      LiPo boost module with a series Schottky diode.
                    </li>
                    <li>
                      <strong>Boot strapping pin (GPIO 45):</strong> D-Pad UP sits on
                      GPIO 45—wire it active-LOW to GND with <em>no</em> external
                      pull-up resistor so flash voltage strapping stays at 3.3V.
                    </li>
                  </ul>
                </div>
              </div>
            </div>
          </ScrollReveal>

          {/* Default Install Method: Web Serial Direct Flash */}
          <ScrollReveal>
            <div id="flash" className="scroll-mt-24">
              <h2 className="text-3xl sm:text-4xl font-black tracking-tight">
                Install Öland OS via USB-C.
              </h2>
              <p className="mt-2 mb-6 text-[#69665e] max-w-2xl">
                Flash your assembled ESP32-S3 directly from this page using Web
                Serial—no drivers, IDEs, or command-line tools needed.
              </p>

              <WebSerialFlasher />

              <details className="mt-6 rounded-2xl bg-white border border-[#e6e2da] p-5">
                <summary className="cursor-pointer text-sm font-extrabold text-[#232220] select-none">
                  Prefer building from source with PlatformIO CLI?
                </summary>
                <div className="mt-4">
                  <CodeBlock
                    code={CLI_FALLBACK}
                    filename="PlatformIO CLI (optional)"
                    language="bash"
                  />
                </div>
              </details>

              <div className="mt-10 flex flex-wrap items-center justify-between gap-4 rounded-3xl bg-[#232220] text-white p-7">
                <div>
                  <h3 className="text-xl font-extrabold">Hardware ready?</h3>
                  <p className="text-sm text-white/75 mt-1">
                    Next up: write your own Öland game in under five minutes.
                  </p>
                </div>
                <Link
                  href="/program"
                  className="tactile-btn inline-flex items-center gap-2 px-6 py-3 rounded-full bg-[#ff6b00] hover:bg-[#e55c00] text-white font-extrabold text-sm"
                >
                  Go to Program Guide <ArrowRight className="w-4 h-4" />
                </Link>
              </div>
            </div>
          </ScrollReveal>
        </div>
      </section>
    </div>
  );
}
