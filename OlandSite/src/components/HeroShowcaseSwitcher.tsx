"use client";

import { useState } from "react";
import { Box, Gamepad2 } from "lucide-react";
import OlandModelViewer from "@/components/OlandModelViewer";
import HandheldShowcase from "@/components/HandheldShowcase";

export default function HeroShowcaseSwitcher() {
  const [view, setView] = useState<"3d" | "screen">("3d");

  return (
    <div className="w-full max-w-5xl mx-auto">
      <div key={view} className="tab-swap">
        {view === "3d" ? (
          <OlandModelViewer
            variant="hero"
            theme="slate"
            heightClass="h-[460px] sm:h-[580px] lg:h-[620px]"
          />
        ) : (
          <div className="py-10 sm:py-16">
            <HandheldShowcase />
          </div>
        )}
      </div>

      {/* Subtle switch to interactive OS preview */}
      <div className="mt-2 flex justify-center">
        <button
          type="button"
          onClick={() => setView((v) => (v === "3d" ? "screen" : "3d"))}
          className="inline-flex items-center gap-2 text-xs sm:text-sm font-bold text-white/75 hover:text-white underline underline-offset-4 decoration-white/35 hover:decoration-white cursor-pointer transition-colors"
        >
          {view === "3d" ? (
            <>
              <Gamepad2 className="w-4 h-4 text-[#ff852e]" />
              Try the interactive OS screen preview
            </>
          ) : (
            <>
              <Box className="w-4 h-4 text-[#ff852e]" />
              Back to 3D product view
            </>
          )}
        </button>
      </div>
    </div>
  );
}
