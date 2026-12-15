import Link from "next/link";

export default function Footer() {
  return (
    <footer className="bg-[#1c1b18] text-white border-t border-white/10">
      <div className="max-w-6xl mx-auto px-5 sm:px-8 py-14">
        <div className="grid grid-cols-1 md:grid-cols-4 gap-10">
          <div className="md:col-span-2">
            <div className="text-3xl font-black tracking-tight text-white">
              öland<span className="text-[#ff6b00]">.</span>
            </div>
            <p className="mt-3 text-white/70 max-w-md leading-relaxed text-sm sm:text-base">
              A tiny, joyful, open-source ESP32-S3 handheld built for indie makers
              and casual pocket gaming. Build the hardware, code a game in five
              minutes, and share it with everyone.
            </p>
          </div>

          <div>
            <h3 className="text-xs font-bold uppercase tracking-widest text-[#ff852e]">
              Explore
            </h3>
            <ul className="mt-4 space-y-2.5 text-sm text-white/75">
              <li>
                <Link href="/" className="hover:text-white transition-colors">
                  Overview
                </Link>
              </li>
              <li>
                <Link href="/assemble" className="hover:text-white transition-colors">
                  Assemble Guide
                </Link>
              </li>
              <li>
                <Link href="/program" className="hover:text-white transition-colors">
                  Program Games
                </Link>
              </li>
              <li>
                <Link href="/games" className="hover:text-white transition-colors">
                  Games Hub
                </Link>
              </li>
            </ul>
          </div>

          <div>
            <h3 className="text-xs font-bold uppercase tracking-widest text-[#ff852e]">
              Maker Tools
            </h3>
            <ul className="mt-4 space-y-2.5 text-sm text-white/75">
              <li>
                <Link
                  href="/studio"
                  className="hover:text-white transition-colors"
                >
                  Sprite Studio
                </Link>
              </li>
              <li>
                <a
                  href="https://www.digikey.com/en/mylists/list/JAZ2C9N3GM"
                  target="_blank"
                  rel="noopener noreferrer"
                  className="hover:text-white transition-colors"
                >
                  Buy Components (DigiKey)
                </a>
              </li>
              <li>
                <a
                  href="/downloads/oland-game-template.zip"
                  download
                  className="hover:text-white transition-colors"
                >
                  Starter Template (.zip)
                </a>
              </li>
              <li>
                <a
                  href="/downloads/oland-case.stl"
                  download
                  className="hover:text-white transition-colors"
                >
                  3D Case Model (.stl)
                </a>
              </li>
              <li>
                <a
                  href="/downloads/oland-pcb-gerbers.zip"
                  download
                  className="hover:text-white transition-colors"
                >
                  PCB Gerbers (.zip)
                </a>
              </li>
              <li>
                <a
                  href="/downloads/BoardConfig.h"
                  download
                  className="hover:text-white transition-colors"
                >
                  BoardConfig.h
                </a>
              </li>
            </ul>
          </div>
        </div>

        <div className="mt-12 pt-6 border-t border-white/10 flex flex-col sm:flex-row items-start sm:items-center justify-between gap-3 text-xs text-white/50">
          <p>
            Öland Handheld · Built on ESP32-S3-DevKitC-1 &amp; Adafruit GFX · Open Hardware
          </p>
          <p>Made for short sessions, big ideas, and zero-friction indie games.</p>
        </div>
      </div>
    </footer>
  );
}
