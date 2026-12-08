import type { Metadata } from "next";
import { Gamepad2, Upload } from "lucide-react";
import GamesHubClient from "@/components/GamesHubClient";
import { readGames } from "@/lib/gamesStore";

export const dynamic = "force-dynamic";

export const metadata: Metadata = {
  title: "Öland Games Hub — Download & Upload Games",
  description:
    "Browse, download, and upload community-made games for the open-source Öland ESP32-S3 handheld.",
};

export default async function GamesPage() {
  const games = await readGames();

  return (
    <div>
      {/* Orange Header Chapter */}
      <section className="bg-[#ff6b00] text-[#1c1b18] pt-24 pb-16 sm:pt-30 sm:pb-20 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto flex flex-col sm:flex-row sm:items-end justify-between gap-6">
          <div>
            <div className="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-[#1c1b18] text-[#ff852e] text-xs font-extrabold uppercase tracking-wider">
              <Gamepad2 className="w-3.5 h-3.5" />
              Community Cartridges
            </div>
            <h1 className="mt-5 text-5xl sm:text-6xl font-black tracking-tight leading-[0.98]">
              The Games Hub.
            </h1>
            <p className="mt-5 text-lg sm:text-2xl text-[#1c1b18]/90 max-w-2xl leading-snug font-medium">
              Flash ready-to-play games directly to your Öland over USB-C, or
              share your own creation with the community.
            </p>
          </div>

          <div className="flex flex-wrap gap-3 self-start sm:self-end shrink-0">
            <a
              href="#flash-hub"
              className="tactile-btn inline-flex items-center gap-2 px-5 py-3.5 rounded-full bg-[#1c1b18] hover:bg-black text-white font-extrabold text-sm shadow-md"
            >
              Flash via USB-C
            </a>
            <a
              href="#upload"
              className="tactile-btn inline-flex items-center gap-2 px-6 py-3.5 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white font-extrabold text-sm shadow-md"
            >
              <Upload className="w-4 h-4" />
              Upload a Game
            </a>
          </div>
        </div>
      </section>

      {/* Hub Content */}
      <section className="bg-[#faf9f5] py-14 sm:py-20 px-5 sm:px-8">
        <div className="max-w-5xl mx-auto">
          <GamesHubClient initialGames={games} />
        </div>
      </section>
    </div>
  );
}
